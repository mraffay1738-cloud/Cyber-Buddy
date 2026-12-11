// Cloud mode: the robot keeps a secure WebSocket open to the Cyber Buddy web platform.
//
//   ESP32 --wss--> /ws/device   hello (device id + token) -> welcome
//                               heartbeat every ~10 s (status for the website)
//                               state right away when the face/mood changes
//                               chat (Serial Monitor messages)
//         <------               thinking / chat_result / chat_error / set_emotion / set_personality
//
// The network runs in its own FreeRTOS task on core 0, so a slow server, a TLS
// handshake or a server waking up from sleep never freezes the face (core 1).
// loop() and the task only talk through queues and a small locked snapshot.

#include "config.h"
#if CONNECTION_MODE == CONNECTION_CLOUD

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <time.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <WebSocketsClient.h>
#include <esp_system.h>

#include "backend_client.h"
#include "chat_emotions.h"
#include "expression_controller.h"
#include "app_state.h"
#include "personality.h"
#if !__has_include("secrets.h")
#error "include/secrets.h is missing: copy include/secrets.example.h to include/secrets.h and fill in your details"
#endif
#include "secrets.h"

#if !defined(CLOUD_HOST) || !defined(CLOUD_DEVICE_TOKEN)
#error "Cloud mode needs CLOUD_HOST and CLOUD_DEVICE_TOKEN in include/secrets.h (see secrets.example.h)"
#endif
#ifndef CLOUD_PORT
#define CLOUD_PORT 443
#endif
#ifndef CLOUD_USE_TLS
#define CLOUD_USE_TLS 1
#endif
#ifndef CLOUD_DEVICE_ID
#define CLOUD_DEVICE_ID "cyber-buddy-01"
#endif
// Check the server's TLS certificate against server_ca.h (and that it is issued for
// CLOUD_HOST). Only set this to 0 in secrets.h to debug a certificate problem.
#ifndef CLOUD_VERIFY_CERT
#define CLOUD_VERIFY_CERT 1
#endif
#if CLOUD_USE_TLS && CLOUD_VERIFY_CERT
#include "server_ca.h"
#endif

// ---------------- the WebSocket client, with a peek at its connection state ----------------

class CloudSocket : public WebSocketsClient {
public:
  bool idle() const { return _client.status == WSC_NOT_CONNECTED; }
  bool handshaking() const { return _client.status == WSC_HEADER; }
};

static CloudSocket ws;

// ---------------- messages between loop() and the network task ----------------

static const size_t OUT_JSON_MAX = 1200;   // a 500-character message, escaped, fits

struct OutMsg {
  char json[OUT_JSON_MAX];
};

enum InKind : uint8_t {
  IN_CONNECTED,      // welcome received
  IN_DISCONNECTED,   // lost the server
  IN_THINKING,       // someone chats on the website: show the thinking face
  IN_RESULT,         // AI reply + emotion
  IN_ERROR,          // chat failed
  IN_SET_EMOTION,    // owner pressed an emotion button on the website
  IN_SET_PERSONALITY // owner switched the mode (also sent in "welcome")
};

struct InMsg {
  InKind kind;
  bool fromDevice;   // IN_RESULT: answer to a message typed on this robot
  char emotion[16];
  char mood[12];     // IN_RESULT: the personality's mood (KELA: NARAZ / MAAN_GAYA), may be empty
  char text[CHAT_REPLY_MAX_LEN + 1];
};

static QueueHandle_t outQueue = nullptr;
static QueueHandle_t inQueue = nullptr;

// What the website should know about the robot. Written by loop(), read by the task.
struct Snapshot {
  uint32_t uptimeS;
  const char *mood;          // string literals only, safe to share
  const char *expression;
  const char *chatEmotion;
  bool thinking;
  uint32_t lastInteractionS;
  const char *personality;
  bool reacting;
  const char *personaMood;
};

static portMUX_TYPE snapshotLock = portMUX_INITIALIZER_UNLOCKED;
static Snapshot snapshot = {0, "NEUTRAL", "IDLE", "NEUTRAL", false, 0, "NORMAL", false, ""};
static volatile Personality personalityForHello = PERS_NORMAL;   // set by loop(), read in the hello
static volatile bool snapshotChanged = false;

static volatile bool registered = false;   // welcome received, server accepts us

// ---------------- loop() side state ----------------

static bool busy = false;                  // waiting for our own Serial Monitor message
static unsigned long busySince = 0;
static unsigned long thinkingSince = 0;    // 0 = not thinking because of the server

// ---------------- names the server and website understand ----------------

static const char *moodName(Mood mood) {
  switch (mood) {
    case HAPPY: return "HAPPY";
    case SAD: return "SAD";
    case ANGRY: return "ANGRY";
    case SLEEPING: return "SLEEPING";
    default: return "NEUTRAL";
  }
}

static const char *expressionName(ActiveExpression e) {
  switch (e) {
    case EXPR_HAPPY: return "HAPPY";
    case EXPR_SAD: return "SAD";
    case EXPR_ANGRY: return "ANGRY";
    case EXPR_SLEEPING: return "SLEEPING";
    case EXPR_CURIOUS: return "CURIOUS";
    case EXPR_SURPRISED: return "SURPRISED";
    case EXPR_CONFUSED: return "CONFUSED";
    case EXPR_EXCITED: return "EXCITED";
    case EXPR_EMPATHETIC: return "EMPATHETIC";
    case EXPR_THINKING: return "THINKING";
    case EXPR_GF: return "GF";
    case EXPR_ROAST: return "ROAST";
    case EXPR_CRAZY: return "CRAZY";
    case EXPR_KELA: return "KELA";
    case EXPR_AMMI: return "AMMI";
    case EXPR_SHAYAR: return "SHAYAR";
    case EXPR_USTAD: return "USTAD";
    default: return "IDLE";
  }
}

static const char *chatEmotionName(ChatEmotion e) {
  switch (e) {
    case CHAT_HAPPY: return "HAPPY";
    case CHAT_SAD: return "SAD";
    case CHAT_ANGRY: return "ANGRY";
    case CHAT_CURIOUS: return "CURIOUS";
    case CHAT_SURPRISED: return "SURPRISED";
    case CHAT_CONFUSED: return "CONFUSED";
    case CHAT_EXCITED: return "EXCITED";
    case CHAT_EMPATHETIC: return "EMPATHETIC";
    default: return "NEUTRAL";
  }
}

// ======================================================================
//                       NETWORK TASK (core 0)
// ======================================================================

static unsigned long reconnectDelay = CLOUD_RECONNECT_MIN_MS;
static unsigned long nextAttemptAt = 0;
static bool attemptInProgress = false;
static unsigned long handshakeStartedAt = 0;
static bool rejectedByServer = false;
static unsigned long heartbeatIntervalMs = 10000;
static unsigned long lastHeartbeatAt = 0;
static unsigned long lastStateSentAt = 0;
static uint32_t wifiReconnects = 0;
static uint32_t serverConnects = 0;
static bool sentResetReason = false;

static void postIn(InKind kind, const char *emotion = "", const char *text = "", bool fromDevice = false,
                   const char *mood = "") {
  static InMsg msg;   // only used from the network task
  msg.kind = kind;
  msg.fromDevice = fromDevice;
  strlcpy(msg.emotion, emotion ? emotion : "", sizeof(msg.emotion));
  strlcpy(msg.mood, mood ? mood : "", sizeof(msg.mood));
  strlcpy(msg.text, text ? text : "", sizeof(msg.text));
  if (xQueueSend(inQueue, &msg, pdMS_TO_TICKS(50)) != pdTRUE) {
    Serial.println("[cloud] loop() is busy, dropped a message from the server");
  }
}

static void sendJson(JsonDocument &doc) {
  static char buffer[OUT_JSON_MAX];
  size_t length = serializeJson(doc, buffer, sizeof(buffer));
  if (length > 0 && length < sizeof(buffer)) ws.sendTXT(buffer, length);
}

static void sendState(const char *type) {
  Snapshot s;
  portENTER_CRITICAL(&snapshotLock);
  s = snapshot;
  snapshotChanged = false;
  portEXIT_CRITICAL(&snapshotLock);

  JsonDocument doc;
  doc["type"] = type;
  doc["uptime_s"] = s.uptimeS;
  doc["mood"] = s.mood;
  doc["expression"] = s.expression;
  doc["chat_emotion"] = s.chatEmotion;
  doc["thinking"] = s.thinking;
  doc["last_interaction_s"] = s.lastInteractionS;
  doc["personality"] = s.personality;
  doc["reacting"] = s.reacting;
  doc["persona_mood"] = s.personaMood;
  doc["rssi"] = WiFi.RSSI();
  doc["ssid"] = WiFi.SSID();
  doc["ip"] = WiFi.localIP().toString();
  doc["free_heap"] = ESP.getFreeHeap();
  doc["wifi_reconnects"] = wifiReconnects;
  doc["server_reconnects"] = serverConnects > 0 ? serverConnects - 1 : 0;
  sendJson(doc);
  lastStateSentAt = millis();
  if (strcmp(type, "heartbeat") == 0) lastHeartbeatAt = millis();
}

static void reportResetReasonOnce() {
  if (sentResetReason) return;
  sentResetReason = true;
  esp_reset_reason_t reason = esp_reset_reason();
  const char *text = nullptr;
  if (reason == ESP_RST_BROWNOUT) text = "Last restart was a brownout (power dip). Consider a separate 5 V supply for the servo.";
  else if (reason == ESP_RST_PANIC) text = "Last restart was a crash (panic).";
  else if (reason == ESP_RST_TASK_WDT || reason == ESP_RST_INT_WDT || reason == ESP_RST_WDT) text = "Last restart was a watchdog reset.";
  if (!text) return;

  JsonDocument doc;
  doc["type"] = "error";
  doc["message"] = text;
  sendJson(doc);
}

static void handleServerMessage(uint8_t *payload, size_t length) {
  JsonDocument doc;
  if (deserializeJson(doc, payload, length)) {
    Serial.println("[cloud] Ignored a message that wasn't valid JSON");
    return;
  }
  const char *type = doc["type"] | "";

  if (strcmp(type, "welcome") == 0) {
    registered = true;
    attemptInProgress = false;
    rejectedByServer = false;
    reconnectDelay = CLOUD_RECONNECT_MIN_MS;
    serverConnects++;
    unsigned long interval = (doc["heartbeat_interval_s"] | 10) * 1000UL;
    heartbeatIntervalMs = constrain(interval, 3000UL, 60000UL);
    Serial.printf("[cloud] Connected to %s as %s\n", CLOUD_HOST, CLOUD_DEVICE_ID);
    sendState("heartbeat");          // the website shows "online" right away
    reportResetReasonOnce();
    postIn(IN_CONNECTED);
    if (doc["personality"].is<const char *>()) postIn(IN_SET_PERSONALITY, doc["personality"] | "NORMAL");
  }
  else if (strcmp(type, "rejected") == 0) {
    rejectedByServer = true;
    Serial.printf("[cloud] The server refused the robot: %s\n", (const char *)(doc["reason"] | "unknown reason"));
  }
  else if (strcmp(type, "thinking") == 0) {
    postIn(IN_THINKING);
  }
  else if (strcmp(type, "chat_result") == 0) {
    const char *source = doc["source"] | "web";
    postIn(IN_RESULT, doc["emotion"] | "NEUTRAL", doc["reply"] | "", strcmp(source, "device") == 0,
           doc["mood"] | "");
  }
  else if (strcmp(type, "chat_error") == 0) {
    postIn(IN_ERROR, "", doc["error"] | "Chat failed");
  }
  else if (strcmp(type, "set_emotion") == 0) {
    postIn(IN_SET_EMOTION, doc["emotion"] | "NEUTRAL");
  }
  else if (strcmp(type, "set_personality") == 0) {
    postIn(IN_SET_PERSONALITY, doc["personality"] | "NORMAL");
  }
}

static void onSocketEvent(WStype_t type, uint8_t *payload, size_t length) {
  switch (type) {
    case WStype_CONNECTED: {
      // Introduce ourselves; the server answers with "welcome" (or "rejected").
      JsonDocument hello;
      hello["type"] = "hello";
      hello["device_id"] = CLOUD_DEVICE_ID;
      hello["token"] = CLOUD_DEVICE_TOKEN;
      hello["firmware"] = FIRMWARE_VERSION;
      hello["personality"] = personalityName(personalityForHello);   // kept after a server restart
      sendJson(hello);
      break;
    }
    case WStype_TEXT:
      handleServerMessage(payload, length);
      break;
    case WStype_DISCONNECTED:
      if (registered) {
        registered = false;
        Serial.println("[cloud] Lost the connection to the server, reconnecting...");
        postIn(IN_DISCONNECTED);
      }
      break;
    default:
      break;
  }
}

// Called when an attempt ends without a welcome: wait longer before the next one.
static void attemptFailed() {
  attemptInProgress = false;
  unsigned long wait = rejectedByServer ? CLOUD_RECONNECT_MAX_MS : reconnectDelay;
  wait = wait * (85 + esp_random() % 30) / 100;   // +/-15% so restarts don't sync up
  nextAttemptAt = millis() + wait;
  Serial.printf("[cloud] Can't reach %s yet, next try in %lu s\n", CLOUD_HOST, wait / 1000);
  reconnectDelay = min(reconnectDelay * 2, (unsigned long)CLOUD_RECONNECT_MAX_MS);
}

#if CLOUD_KEEP_AWAKE_MIN > 0
// Free hosts sleep without web requests; WebSocket traffic may not count.
static void keepServerAwake() {
  static unsigned long lastPing = millis();   // first ping one interval after start
  if (millis() - lastPing < CLOUD_KEEP_AWAKE_MIN * 60000UL) return;
  lastPing = millis();

  HTTPClient http;
  http.setConnectTimeout(5000);
  http.setTimeout(10000);
#if CLOUD_USE_TLS
  static WiFiClientSecure client;
#if CLOUD_VERIFY_CERT
  client.setCACert(SERVER_ROOT_CAS);
#else
  client.setInsecure();
#endif
  String url = String("https://") + CLOUD_HOST + ":" + CLOUD_PORT + "/api/health";
#else
  static WiFiClient client;
  String url = String("http://") + CLOUD_HOST + ":" + CLOUD_PORT + "/api/health";
#endif
  if (http.begin(client, url)) {
    int code = http.GET();
    if (code != 200) Serial.printf("[cloud] Keep-awake ping: %s\n", code > 0 ? String(code).c_str() : http.errorToString(code).c_str());
    http.end();
  }
}
#endif

static void networkTask(void *) {
  ws.onEvent(onSocketEvent);
  ws.setReconnectInterval(0);   // we decide when to retry (exponential backoff below)
  ws.enableHeartbeat(CLOUD_PING_INTERVAL_MS, CLOUD_PONG_TIMEOUT_MS, 2);
#if CLOUD_USE_TLS && CLOUD_VERIFY_CERT
  // Encrypted AND verified: the server must prove it is CLOUD_HOST with a certificate
  // from one of the roots in server_ca.h, or the connection is refused.
  ws.beginSslWithCA(CLOUD_HOST, CLOUD_PORT, "/ws/device", SERVER_ROOT_CAS);
#elif CLOUD_USE_TLS
  ws.beginSSL(CLOUD_HOST, CLOUD_PORT, "/ws/device");   // encrypted, NOT verified (debug only)
  Serial.println("[cloud] WARNING: CLOUD_VERIFY_CERT is 0, the server's certificate is not checked");
#else
  ws.begin(CLOUD_HOST, CLOUD_PORT, "/ws/device");
#endif

  bool wifiWasUp = false;
#if CLOUD_USE_TLS && CLOUD_VERIFY_CERT
  // Certificates are only valid between two dates, so the clock must be right before
  // the first secure connection: ask internet time servers once Wi-Fi is up.
  bool timeSynced = false;
  bool ntpStarted = false;
  unsigned long ntpStartedAt = 0;
  uint32_t failedAttempts = 0;
#endif
  static OutMsg out;

  for (;;) {
    bool wifiUp = WiFi.status() == WL_CONNECTED;
    if (wifiWasUp && !wifiUp) {
      wifiReconnects++;
      if (!ws.idle()) ws.disconnect();
      registered = false;
    }
    if (!wifiWasUp && wifiUp) {
      reconnectDelay = CLOUD_RECONNECT_MIN_MS;   // fresh network: try soon
      nextAttemptAt = millis() + 1000;
    }
    wifiWasUp = wifiUp;

#if CLOUD_USE_TLS && CLOUD_VERIFY_CERT
    if (wifiUp && !timeSynced) {
      if (!ntpStarted) {
        configTime(0, 0, "pool.ntp.org", "time.google.com", "time.cloudflare.com");
        ntpStarted = true;
        ntpStartedAt = millis();
      }
      if (time(nullptr) > 1700000000) {          // any date after Nov 2023 means synced
        timeSynced = true;
        Serial.println("[cloud] Clock synced, certificates can be checked");
      } else if (millis() - ntpStartedAt < 15000) {
        vTaskDelay(pdMS_TO_TICKS(100));          // wait for the time before connecting
        continue;
      } else {
        timeSynced = true;                       // try anyway; the log will say if it fails
        Serial.println("[cloud] Couldn't get the time from the internet; certificate checks may fail");
      }
    }
#endif

    if (wifiUp) {
      if (ws.idle()) {
        if (attemptInProgress) attemptFailed();
        if ((long)(millis() - nextAttemptAt) >= 0) {
          attemptInProgress = true;
          handshakeStartedAt = millis();
          ws.loop();                     // connects (blocks this task only, up to ~5 s)
          if (ws.idle()) {
            attemptFailed();
#if CLOUD_USE_TLS && CLOUD_VERIFY_CERT
            if (++failedAttempts == 5) {
              Serial.println("[cloud] Still can't connect. If the internet works, the server's certificate may not be "
                             "trusted: see include/server_ca.h");
            }
#endif
          }
#if CLOUD_USE_TLS && CLOUD_VERIFY_CERT
          else failedAttempts = 0;
#endif
        }
      } else {
        ws.loop();
        // A waking server holds the request open; give up only after a long wait.
        if (!registered && millis() - handshakeStartedAt > 75000) {
          Serial.println("[cloud] Server didn't answer in time");
          ws.disconnect();
        }
      }
    }

    if (registered) {
      while (xQueueReceive(outQueue, &out, 0) == pdTRUE) ws.sendTXT(out.json);
      if (millis() - lastHeartbeatAt >= heartbeatIntervalMs) sendState("heartbeat");
      else if (snapshotChanged && millis() - lastStateSentAt >= 250) sendState("state");
#if CLOUD_KEEP_AWAKE_MIN > 0
      keepServerAwake();
#endif
    }

    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

// ======================================================================
//                         loop() SIDE (core 1)
// ======================================================================

void initBackendClient() {
  outQueue = xQueueCreate(3, sizeof(OutMsg));
  inQueue = xQueueCreate(3, sizeof(InMsg));
  personalityForHello = getPersonality();   // the first hello already carries the saved mode
  Serial.printf("[cloud] Cloud mode: server %s:%d (%s)\n", CLOUD_HOST, CLOUD_PORT, CLOUD_USE_TLS ? "secure" : "not encrypted");
  // Core 0 runs Wi-Fi; loop() (face, touch, servo) runs on core 1. TLS needs a big stack.
  xTaskCreatePinnedToCore(networkTask, "cloud", 12288, nullptr, 1, nullptr, 0);
}

bool sendChatMessage(const char *message) {
  if (busy) {
    Serial.println("[cloud] Still waiting for the previous reply, try again in a moment.");
    return false;
  }
  if (!registered) {
    Serial.println("[cloud] Not connected to the server yet (a sleeping server can take a minute to wake). Try again soon.");
    return false;
  }

  static OutMsg out;
  JsonDocument doc;
  doc["type"] = "chat";
  doc["message"] = message;
  size_t length = serializeJson(doc, out.json, sizeof(out.json));
  if (length == 0 || length >= sizeof(out.json)) {
    Serial.println("[cloud] Message is too long.");
    return false;
  }
  if (xQueueSend(outQueue, &out, 0) != pdTRUE) {
    Serial.println("[cloud] Could not queue the message.");
    return false;
  }

  busy = true;
  busySince = millis();
  thinkingSince = millis();
  setChatThinking(true);
  Serial.println("[cloud] Thinking...");
  return true;
}

bool isBackendBusy() {
  return busy;
}

static void stopThinking() {
  if (thinkingSince) setChatThinking(false);
  thinkingSince = 0;
}

static void updateSnapshot() {
  static unsigned long lastUpdate = 0;
  if (millis() - lastUpdate < 200) return;
  lastUpdate = millis();

  Snapshot s;
  s.uptimeS = millis() / 1000;
  s.mood = moodName(currentMood);
  s.expression = expressionName(expressionToDisplay);
  s.chatEmotion = chatEmotionName(getChatEmotion());
  s.thinking = isChatThinking();
  s.lastInteractionS = (millis() - lastInteractionTime) / 1000;
  s.personality = personalityName(getPersonality());
  s.reacting = personalityReactAge() >= 0;
  s.personaMood = personalityMoodName();
  personalityForHello = getPersonality();

  portENTER_CRITICAL(&snapshotLock);
  bool changed = s.mood != snapshot.mood || s.expression != snapshot.expression ||
                 s.chatEmotion != snapshot.chatEmotion || s.thinking != snapshot.thinking ||
                 s.personality != snapshot.personality || s.reacting != snapshot.reacting ||
                 s.personaMood != snapshot.personaMood;
  snapshot = s;
  if (changed) snapshotChanged = true;
  portEXIT_CRITICAL(&snapshotLock);
}

void updateBackendClient() {
  static InMsg in;

  while (xQueueReceive(inQueue, &in, 0) == pdTRUE) {
    switch (in.kind) {
      case IN_CONNECTED:
        break;   // already printed by the network task

      case IN_DISCONNECTED:
        if (busy) Serial.println("[cloud] The reply was lost with the connection, please ask again.");
        busy = false;
        stopThinking();
        break;

      case IN_THINKING:
        thinkingSince = millis();
        setChatThinking(true);
        break;

      case IN_RESULT:
        if (in.fromDevice) {
          busy = false;
          Serial.printf("Buddy (%s, %lu ms): %s\n", in.emotion, millis() - busySince, in.text);
        } else {
          Serial.printf("[website chat] Buddy (%s): %s\n", in.emotion, in.text);
        }
        stopThinking();
        if (isSpecialPersonality()) {
          applyPersonalityMood(in.mood);   // KELA: naraz or maan gaya, decided by the AI
          personalityReact();          // the mode's own reaction replaces emotions
        } else if (!applyChatEmotionName(in.emotion)) {
          Serial.printf("[cloud] Unknown emotion \"%s\", face unchanged\n", in.emotion);
        }
        break;

      case IN_ERROR:
        Serial.printf("[cloud] Chat error: %s\n", in.text);
        busy = false;
        stopThinking();
        break;

      case IN_SET_EMOTION:
        if (isSpecialPersonality()) {
          Serial.printf("[cloud] Ignored emotion %s: emotions are off in %s mode\n", in.emotion,
                        personalityName(getPersonality()));
          break;
        }
        Serial.printf("[cloud] Website set the emotion to %s\n", in.emotion);
        applyChatEmotionName(in.emotion);
        break;

      case IN_SET_PERSONALITY:
        if (!applyPersonalityName(in.emotion)) {
          Serial.printf("[cloud] Unknown personality \"%s\", mode unchanged\n", in.emotion);
        }
        break;
    }
  }

  // Never leave the thinking face up forever (e.g. the server restarted mid-reply).
  if (thinkingSince && millis() - thinkingSince > BACKEND_TIMEOUT_MS + 15000) {
    if (busy) Serial.println("[cloud] No reply in time, please ask again.");
    busy = false;
    stopThinking();
  }

  updateSnapshot();
}

#endif  // CONNECTION_MODE == CONNECTION_CLOUD
