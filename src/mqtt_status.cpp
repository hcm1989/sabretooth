#include "mqtt_status.h"

#include "mqtt_contract.h"
#include "box_io.h"
#include "mqtt_relays.h"
#include "secrets.h"
#include "sentinel.h"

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

  bool ok;
  if (MQTT_USER[0] == '\0') {
    ok = mqtt.connect(kMqttClientId);
  } else {
    ok = mqtt.connect(kMqttClientId, MQTT_USER, MQTT_PASSWORD);
  }
  if (!ok) {
    // v1.23: clear serial line on refusal. returnCode() is the CONNACK code
    // (5 = not authorized, 4 = bad user/pass); lastError() is the lib error.
    // Password is never printed. Backoff stays in main.cpp (3 s).
    Serial.print("mqtt connect failed rc=");
    Serial.print(static_cast<int>(mqtt.returnCode()));
    Serial.print(" err=");
    Serial.print(static_cast<int>(mqtt.lastError()));
    Serial.print(" user=");
    Serial.println(MQTT_USER[0] == '\0' ? "(anonymous)" : MQTT_USER);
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
  // v1.23: empty MQTT_USER keeps the legacy anonymous connect (bench order:
  // users first, ACL later), but say so loudly.
  if (MQTT_USER[0] == '\0') {
    Serial.println("mqtt auth: MQTT_USER empty -> ANONYMOUS (will be refused once allow_anonymous false)");
  } else {
    Serial.print("mqtt auth: user=");
    Serial.println(MQTT_USER);
  }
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