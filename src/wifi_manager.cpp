#include <Arduino.h>
#include <WiFi.h>
#include "wifi_manager.h"
#include "config.h"
#if !__has_include("secrets.h")
#error "include/secrets.h is missing: copy include/secrets.example.h to include/secrets.h and fill in your Wi-Fi details"
#endif
#include "secrets.h"

static unsigned long lastRetryTime = 0;
static bool wasConnected = false;

// Prints why Wi-Fi refused or dropped the connection (wrong password,
// network not found, ...). A repeated reason is printed at most every 5 s.
static void onWifiDisconnected(WiFiEvent_t, WiFiEventInfo_t info)
{
  static uint8_t lastReason = 0;
  static unsigned long lastPrint = 0;
  uint8_t reason = info.wifi_sta_disconnected.reason;
  if (reason == lastReason && millis() - lastPrint < 5000) return;
  lastReason = reason;
  lastPrint = millis();

  const char *hint = "";
  switch (reason) {
    case WIFI_REASON_NO_AP_FOUND:
      hint = " -> network not found: is the hotspot on and set to 2.4 GHz?"; break;
    case WIFI_REASON_AUTH_FAIL:
    case WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT:
    case WIFI_REASON_HANDSHAKE_TIMEOUT:
      hint = " -> usually a wrong WIFI_PASSWORD in secrets.h"; break;
    case WIFI_REASON_ASSOC_TOOMANY:
      hint = " -> the hotspot is full: disconnect another device"; break;
    case WIFI_REASON_ASSOC_FAIL:
    case WIFI_REASON_AUTH_EXPIRE:
    case WIFI_REASON_ASSOC_EXPIRE:
      hint = " -> the hotspot refused the ESP32: turn the hotspot off and on"; break;
    default: break;
  }
  Serial.printf("\nWi-Fi: disconnected, reason %u (%s)%s\n",
                reason, WiFi.disconnectReasonName((wifi_err_reason_t)reason), hint);
}

bool initWifi()
{
  WiFi.onEvent(onWifiDisconnected, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  WiFi.setTxPower(WIFI_TX_POWER);

  Serial.printf("Wi-Fi: connecting to \"%s\"", WIFI_SSID);

  // A phone hotspot can refuse a quickly restarted ESP32 for ~10 s (it still
  // remembers the old connection), so wait long enough to get through that.
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < WIFI_CONNECT_TIMEOUT_MS) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();

  if (!isWifiConnected()) {
    Serial.println("Wi-Fi: not connected yet, still trying in the background");
  }

  lastRetryTime = millis();
  updateWifi();   // prints the result
  return isWifiConnected();
}

void updateWifi()
{
  bool connected = isWifiConnected();

  if (connected && !wasConnected) {
    Serial.printf("Wi-Fi: connected, ESP32 IP %s, signal %d dBm\n",
                  WiFi.localIP().toString().c_str(), WiFi.RSSI());
  }
  else if (!connected && wasConnected) {
    Serial.println("Wi-Fi: disconnected, will keep retrying");
  }
  wasConnected = connected;

  // Auto-reconnect normally handles this. As a safety net, nudge it now and
  // then; not too often, or we would cut off an attempt that is about to work.
  if (connected) {
    lastRetryTime = millis();
  }
  else if (millis() - lastRetryTime >= WIFI_RETRY_INTERVAL_MS) {
    lastRetryTime = millis();
    WiFi.reconnect();
  }
}

bool isWifiConnected()
{
  return WiFi.status() == WL_CONNECTED;
}
