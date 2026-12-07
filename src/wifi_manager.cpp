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

bool initWifi()
{
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  WiFi.setTxPower(WIFI_TX_POWER);

  Serial.printf("Wi-Fi: connecting to \"%s\"", WIFI_SSID);

  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < WIFI_CONNECT_TIMEOUT_MS) {
    delay(250);
    Serial.print(".");
  }
  Serial.println();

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

  if (!connected && millis() - lastRetryTime >= WIFI_RETRY_INTERVAL_MS) {
    lastRetryTime = millis();
    WiFi.disconnect();
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  }
}

bool isWifiConnected()
{
  return WiFi.status() == WL_CONNECTED;
}
