#include <Arduino.h>
#include <WiFi.h>
#include <esp_system.h>

#include "box_io.h"
#include "i2c_scan.h"
#include "mqtt_relays.h"
#include "mqtt_status.h"
#include "secrets.h"
#include "sentinel.h"

#ifndef ENABLE_RELAYS
#define ENABLE_RELAYS 0
#endif
#ifndef ENABLE_BOX_IO
#define ENABLE_BOX_IO 0
#endif
#ifndef ENABLE_SENTINEL
#define ENABLE_SENTINEL 0
#endif

static WiFiClient net;
static uint32_t lastWifiAttemptMs = 0;
static uint32_t lastMqttAttemptMs = 0;
static bool mqttAnnounced = false;
static bool wifiWasUp = false;

// v0.14: serial-only boot reset reason (IDF 4.4 esp_reset_reason_t).
static const char* resetReasonName(esp_reset_reason_t r) {
  switch (r) {
    case ESP_RST_UNKNOWN: return "UNKNOWN";
    case ESP_RST_POWERON: return "POWERON";
    case ESP_RST_EXT: return "EXT";
    case ESP_RST_SW: return "SW";
    case ESP_RST_PANIC: return "PANIC";
    case ESP_RST_INT_WDT: return "INT_WDT";
    case ESP_RST_TASK_WDT: return "TASK_WDT";
    case ESP_RST_WDT: return "WDT";
    case ESP_RST_DEEPSLEEP: return "DEEPSLEEP";
    case ESP_RST_BROWNOUT: return "BROWNOUT";
    case ESP_RST_SDIO: return "SDIO";
    default: return "?";
  }
}

static void connectWifi() {
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);  // v0.14: modem sleep off (DTIM latency drove the churn)
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.println("wifi connecting");
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println();
  Serial.printf("sabretooth v%s Sentinel + live16\n", SABRETOOTH_FW_VERSION);
  const esp_reset_reason_t rr = esp_reset_reason();
  Serial.printf("reset reason=%s(%d)\n", resetReasonName(rr), static_cast<int>(rr));
  Serial.print("ENABLE_RELAYS=");
  Serial.println(ENABLE_RELAYS);
  Serial.print("ENABLE_BOX_IO=");
  Serial.println(ENABLE_BOX_IO);
  Serial.print("ENABLE_SENTINEL=");
  Serial.println(ENABLE_SENTINEL);
  Serial.println("cite asteroid-m@3141b0b @4f5dee7 @c406192 @a9bf6e1 @44702c4");
  Serial.println(
      "MQTT ON=coil ON; fans ON/OFF boot OFF; FastLED fill/off; DHT defer");
  Serial.println(
      "Sentinel: PCF8575×2 Wire1 GPIO16/17 read-only; pub-only; no /set");

  boxIoBegin();
  sentinelBegin();
  i2cScanOnce();
  mqttRelaysBeginLive();
  connectWifi();
  mqttStatusBegin(net);
}

void loop() {
  const uint32_t now = millis();

  if (!WiFi.isConnected()) {
    mqttAnnounced = false;
    if (wifiWasUp) {
      wifiWasUp = false;
      Serial.printf("wifi lost status=%d rssi=%d up=%lus\n", static_cast<int>(WiFi.status()),
                    static_cast<int>(WiFi.RSSI()), static_cast<unsigned long>(now / 1000));
    }
    if (now - lastWifiAttemptMs > 5000) {
      lastWifiAttemptMs = now;
      Serial.println("wifi retry");
      WiFi.disconnect();
      WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    }
    delay(50);
    return;
  }
  wifiWasUp = true;

  if (lastMqttAttemptMs == 0 || now - lastMqttAttemptMs > 3000) {
    lastMqttAttemptMs = now == 0 ? 1 : now;
    if (mqttStatusEnsureConnected()) {
      if (!mqttAnnounced) {
        mqttAnnounced = true;
        const esp_reset_reason_t rr = esp_reset_reason();
        Serial.printf("mqtt connected boot_reset=%s(%d) up=%lus\n", resetReasonName(rr),
                      static_cast<int>(rr), static_cast<unsigned long>(millis() / 1000));
      }
    } else {
      mqttAnnounced = false;
      Serial.println("mqtt retry");
    }
  }

  mqttStatusLoop();
  delay(10);
}