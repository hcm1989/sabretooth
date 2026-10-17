#include "mqtt_status.h"

#include "mqtt_contract.h"
#include "box_io.h"
#include "mqtt_relays.h"
#include "secrets.h"
#include "sentinel.h"

// v1.23: dedicated broker user (paper v1.23 §7: user "sabretooth"). No
// anonymous fallback; credentials only from gitignored include/secrets.h.
#if !defined(MQTT_USER) || !defined(MQTT_PASSWORD)
#error "include/secrets.h must define MQTT_USER and MQTT_PASSWORD (v1.23: dedicated sabretooth user; see include/secrets.example.h)"
#endif

static MQTTClient mqtt(512);
static WiFiClient* net_ = nullptr;

static void onMessage(String& topic, String& payload) {
  mqttRelaysHandleMessage(topic, payload);
  boxIoHandleMessage(topic, payload);
}

static void publishBirth() {
  mqtt.publish(kStatusTopic, kPayloadOnline, kStatusRetain, kStatusQos);
}

static bool connectMqtt() {
  mqtt.setKeepAlive(kMqttKeepAliveSec);
  mqtt.setWill(kStatusTopic, kPayloadOffline, kStatusRetain, kStatusQos);

  static_assert(sizeof(MQTT_USER) > 1, "MQTT_USER must not be empty (v1.23: no anonymous)");
  static_assert(sizeof(MQTT_PASSWORD) > 1, "MQTT_PASSWORD must not be empty (v1.23)");
  const bool ok = mqtt.connect(kMqttClientId, MQTT_USER, MQTT_PASSWORD);
  if (!ok) {
    // v1.23: clear serial line on refusal. returnCode() is the CONNACK code
    // (5 = not authorized, 4 = bad user/pass); lastError() is the lib error.
    // Password is never printed. Backoff stays in main.cpp (3 s).
    Serial.print("mqtt connect failed rc=");
    Serial.print(static_cast<int>(mqtt.returnCode()));
    Serial.print(" err=");
    Serial.print(static_cast<int>(mqtt.lastError()));
    Serial.print(" user=");
    Serial.println(MQTT_USER);
    return false;
  }
  publishBirth();
  mqttRelaysOnConnected();
  boxIoOnConnected();
  sentinelOnConnected();
  return true;
}

void mqttStatusBegin(WiFiClient& net) {
  net_ = &net;
  Serial.print("mqtt auth: user=");
  Serial.println(MQTT_USER);
  mqtt.begin(MQTT_HOST, MQTT_PORT, net);
  mqtt.onMessage(onMessage);
}

bool mqttStatusEnsureConnected() {
  if (mqtt.connected()) {
    return true;
  }
  if (!WiFi.isConnected() || net_ == nullptr) {
    return false;
  }
  return connectMqtt();
}

void mqttStatusLoop() {
  mqtt.loop();
  mqttRelaysPoll();
  boxIoPoll();
  sentinelPoll();
}

bool mqttPublish(const char* topic, const char* payload, bool retain, int qos) {
  if (!mqtt.connected()) {
    return false;
  }
  return mqtt.publish(topic, payload, retain, qos);
}

bool mqttSubscribe(const char* topic, int qos) {
  if (!mqtt.connected()) {
    return false;
  }
  return mqtt.subscribe(topic, qos);
}