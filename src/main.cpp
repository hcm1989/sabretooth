#include <Arduino.h>
#include <WiFi.h>

#include "i2c_scan.h"
#include "mqtt_status.h"
#include "secrets.h"

#ifndef ENABLE_RELAYS
#define ENABLE_RELAYS 0
#endif

static WiFiClient net;
static uint32_t lastWifiAttemptMs = 0;
static uint32_t lastMqttAttemptMs = 0;
static bool mqttAnnounced = false;

static void connectWifi() {
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.println("wifi connecting");
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println();
  Serial.println("sabretooth v0.2 relays dry-run");
  Serial.print("ENABLE_RELAYS=");
  Serial.println(ENABLE_RELAYS);
  Serial.println("cite asteroid-m@4f5dee7");
  Serial.println("i2c scan only; no PCF9535 config/output writes");

  i2cScanOnce();
  connectWifi();
  mqttStatusBegin(net);
}

void loop() {
  const uint32_t now = millis();

  if (!WiFi.isConnected()) {
    mqttAnnounced = false;
    if (now - lastWifiAttemptMs > 5000) {
      lastWifiAttemptMs = now;
      Serial.println("wifi retry");
      WiFi.disconnect();
      WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    }
    delay(50);
    return;
  }

  if (lastMqttAttemptMs == 0 || now - lastMqttAttemptMs > 3000) {
    lastMqttAttemptMs = now == 0 ? 1 : now;
    if (mqttStatusEnsureConnected()) {
      if (!mqttAnnounced) {
        mqttAnnounced = true;
        Serial.println("mqtt connected");
      }
    } else {
      mqttAnnounced = false;
      Serial.println("mqtt retry");
    }
  }

  mqttStatusLoop();
  delay(10);
}
