#include "config.h"
#if CONNECTION_MODE == CONNECTION_LOCAL
// Local mode: HTTP to the laptop server. Cloud mode is in cloud_link.cpp.

#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <ESPmDNS.h>

#include "backend_client.h"
#include "chat_emotions.h"
#include "config.h"
#if !__has_include("secrets.h")
#error "include/secrets.h is missing: copy include/secrets.example.h to include/secrets.h and fill in your Wi-Fi details"
#endif
#include "secrets.h"

// ---------------- messages passed between loop() and the network task ----------------

struct ChatRequestItem
{
  char message[CHAT_MESSAGE_MAX_LEN + 1];
};

struct ChatResultItem
{
  bool ok;
  char reply[CHAT_REPLY_MAX_LEN + 1];
  char emotion[16];
  char error[192];
};

static QueueHandle_t requestQueue = nullptr;
static QueueHandle_t resultQueue = nullptr;
static bool busy = false;            // only touched from loop()
static unsigned long requestStartedAt = 0;

// ---------------- finding the laptop (runs inside the network task) ----------------
//
// If BACKEND_HOSTNAME is set in secrets.h, the laptop is looked up by name
// ("<name>.local", via mDNS), so a new IP from the hotspot doesn't need a
// re-upload. If the lookup fails, BACKEND_URL is used as a fallback.

#ifndef BACKEND_PORT
#define BACKEND_PORT 8000
#endif

static bool mdnsStarted = false;
static bool haveBackendIp = false;
static IPAddress backendIp;
static unsigned long lastLookupAt = 0;
static bool lookedUpOnce = false;
static const unsigned long LOOKUP_RETRY_MS = 60000;   // don't slow every message if the lookup fails

#ifdef BACKEND_HOSTNAME
static void resolveBackend()
{
  lookedUpOnce = true;
  lastLookupAt = millis();

  if (!mdnsStarted) {
    mdnsStarted = MDNS.begin("cyber-buddy");
    if (!mdnsStarted) Serial.println("[backend] Could not start mDNS");
  }

  // Ask up to 3 times: the first mDNS query on a fresh connection is often missed.
  for (int attempt = 0; attempt < 3 && mdnsStarted; attempt++) {
    IPAddress ip = MDNS.queryHost(BACKEND_HOSTNAME, 1500);
    if (ip != IPAddress(0, 0, 0, 0)) {
      backendIp = ip;
      haveBackendIp = true;
      Serial.printf("[backend] Found %s.local at %s\n", BACKEND_HOSTNAME, ip.toString().c_str());
      return;
    }
  }

  haveBackendIp = false;
  Serial.printf("[backend] Could not find %s.local, using BACKEND_URL instead (%s)\n",
                BACKEND_HOSTNAME, BACKEND_URL);
}
#endif

static String backendUrl()
{
#ifdef BACKEND_HOSTNAME
  if (!haveBackendIp && (!lookedUpOnce || millis() - lastLookupAt >= LOOKUP_RETRY_MS)) {
    resolveBackend();
  }
  if (haveBackendIp) {
    return String("http://") + backendIp.toString() + ":" + String(BACKEND_PORT) + "/chat";
  }
#endif
  return String(BACKEND_URL);
}

// Called when a connection fails, so the next request looks the laptop up again.
static void forgetBackendIp()
{
  haveBackendIp = false;
}

// ---------------- runs inside the network task ----------------

static void doChatRequest(const ChatRequestItem &request, ChatResultItem &result)
{
  result.ok = false;
  result.reply[0] = '\0';
  result.emotion[0] = '\0';
  result.error[0] = '\0';

  if (WiFi.status() != WL_CONNECTED) {
    strlcpy(result.error, "Wi-Fi not connected", sizeof(result.error));
    return;
  }

  HTTPClient http;
  http.setConnectTimeout(5000);
  http.setTimeout(BACKEND_TIMEOUT_MS);

  String url = backendUrl();
  if (!http.begin(url)) {
    strlcpy(result.error, "Bad backend URL, check secrets.h", sizeof(result.error));
    return;
  }

  http.addHeader("Content-Type", "application/json");
  http.addHeader("X-Robot-Token", BACKEND_TOKEN);

  JsonDocument body;
  body["message"] = request.message;
  String payload;
  serializeJson(body, payload);

  int status = http.POST(payload);

  if (status == HTTPC_ERROR_READ_TIMEOUT) {
    // Connected fine, but no answer in time: the AI model was too slow.
    strlcpy(result.error, "Backend took too long to answer (slow AI model). Try again.",
            sizeof(result.error));
    http.end();
    return;
  }
  if (status <= 0) {
    forgetBackendIp();   // the laptop may have a new IP: look it up again next time
    snprintf(result.error, sizeof(result.error),
             "Could not reach backend (%s). Check the server is running with "
             "--host 0.0.0.0, the firewall, and BACKEND_URL in secrets.h.",
             http.errorToString(status).c_str());
    http.end();
    return;
  }

  String response = http.getString();
  http.end();

  if (status == 401) {
    strlcpy(result.error, "HTTP 401: BACKEND_TOKEN does not match ROBOT_TOKEN in server/.env",
            sizeof(result.error));
    return;
  }
  if (status == 502) {
    strlcpy(result.error, "HTTP 502: the AI model failed or was too slow. Try again.",
            sizeof(result.error));
    return;
  }
  if (status != 200) {
    snprintf(result.error, sizeof(result.error), "HTTP %d: %.90s", status, response.c_str());
    return;
  }

  JsonDocument doc;
  DeserializationError jsonError = deserializeJson(doc, response);
  if (jsonError) {
    snprintf(result.error, sizeof(result.error), "Bad JSON from backend: %s", jsonError.c_str());
    return;
  }

  const char *reply = doc["reply"] | "";
  const char *emotion = doc["emotion"] | "NEUTRAL";

  if (reply[0] == '\0') {
    strlcpy(result.error, "Backend reply was empty", sizeof(result.error));
    return;
  }

  strlcpy(result.reply, reply, sizeof(result.reply));
  strlcpy(result.emotion, emotion, sizeof(result.emotion));
  result.ok = true;
}

static void networkTask(void *)
{
  static ChatRequestItem request;   // static: keeps these big buffers off the task stack
  static ChatResultItem result;

#ifdef BACKEND_HOSTNAME
  // Find the laptop once at startup, so the Serial Monitor shows it early.
  for (int i = 0; i < 60 && WiFi.status() != WL_CONNECTED; i++) {   // up to 30 s
    vTaskDelay(pdMS_TO_TICKS(500));
  }
  if (WiFi.status() == WL_CONNECTED) {
    vTaskDelay(pdMS_TO_TICKS(2000));   // give the fresh connection a moment before mDNS
    resolveBackend();
  }
#endif

  for (;;) {
    if (xQueueReceive(requestQueue, &request, portMAX_DELAY) == pdTRUE) {
      doChatRequest(request, result);
      xQueueSend(resultQueue, &result, portMAX_DELAY);
    }
  }
}

// ---------------- called from setup() / loop() ----------------

void initBackendClient()
{
  requestQueue = xQueueCreate(1, sizeof(ChatRequestItem));
  resultQueue = xQueueCreate(1, sizeof(ChatResultItem));

  // Core 0 runs Wi-Fi; loop() (face, touch, servo) runs on core 1.
  xTaskCreatePinnedToCore(networkTask, "backend", 8192, nullptr, 1, nullptr, 0);
}

bool sendChatMessage(const char *message)
{
  if (busy) {
    Serial.println("[backend] Still waiting for the previous reply, try again in a moment.");
    return false;
  }
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[backend] Wi-Fi is not connected yet. Wait for \"Wi-Fi: connected\" and try again.");
    return false;
  }

  static ChatRequestItem request;
  strlcpy(request.message, message, sizeof(request.message));

  if (xQueueSend(requestQueue, &request, 0) != pdTRUE) {
    Serial.println("[backend] Could not queue the message.");
    return false;
  }

  busy = true;
  requestStartedAt = millis();
  setChatThinking(true);            // shows the thinking face until the reply
  Serial.println("[backend] Thinking...");
  return true;
}

bool isBackendBusy()
{
  return busy;
}

void updateBackendClient()
{
  static ChatResultItem result;

  if (xQueueReceive(resultQueue, &result, 0) != pdTRUE) return;

  busy = false;
  setChatThinking(false);
  unsigned long took = millis() - requestStartedAt;

  if (!result.ok) {
    Serial.printf("[backend] Error after %lu ms: %s\n", took, result.error);
    return;
  }

  Serial.printf("Buddy (%s, %lu ms): %s\n", result.emotion, took, result.reply);

  if (!applyChatEmotionName(result.emotion)) {
    Serial.printf("[backend] Unknown emotion \"%s\", face unchanged\n", result.emotion);
  }
}

#endif  // CONNECTION_MODE == CONNECTION_LOCAL
