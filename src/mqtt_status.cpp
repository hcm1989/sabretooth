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
static bool wasConnected = false;

// v0.14: MQTT command timeout (ms). Tuning, not contract: lwIP's first RTO is
// 3 s (CONFIG_LWIP_TCP_RTO_TIME=3000), so 5 s survives one retransmission.
static const int kMqttCommandTimeoutMs = 5000;

// v0.14: serial-only diagnostics (lwmqtt 2.5.2 enums). No password printed.
static const char* errName(lwmqtt_err_t e) {
  switch (e) {
    case LWMQTT_SUCCESS: return "SUCCESS";
    case LWMQTT_BUFFER_TOO_SHORT: return "BUFFER_TOO_SHORT";
    case LWMQTT_VARNUM_OVERFLOW: return "VARNUM_OVERFLOW";
    case LWMQTT_NETWORK_FAILED_CONNECT: return "NETWORK_FAILED_CONNECT";
    case LWMQTT_NETWORK_TIMEOUT: return "NETWORK_TIMEOUT";
    case LWMQTT_NETWORK_FAILED_READ: return "NETWORK_FAILED_READ";
    case LWMQTT_NETWORK_FAILED_WRITE: return "NETWORK_FAILED_WRITE";
    case LWMQTT_REMAINING_LENGTH_OVERFLOW: return "REMAINING_LENGTH_OVERFLOW";
    case LWMQTT_REMAINING_LENGTH_MISMATCH: return "REMAINING_LENGTH_MISMATCH";
    case LWMQTT_MISSING_OR_WRONG_PACKET: return "MISSING_OR_WRONG_PACKET";
    case LWMQTT_CONNECTION_DENIED: return "CONNECTION_DENIED";
    case LWMQTT_FAILED_SUBSCRIPTION: return "FAILED_SUBSCRIPTION";
    case LWMQTT_SUBACK_ARRAY_OVERFLOW: return "SUBACK_ARRAY_OVERFLOW";
    case LWMQTT_PONG_TIMEOUT: return "PONG_TIMEOUT";
    default: return "?";
  }
}

static const char* rcName(lwmqtt_return_code_t rc) {
  switch (rc) {
    case LWMQTT_CONNECTION_ACCEPTED: return "CONNECTION_ACCEPTED";
    case LWMQTT_UNACCEPTABLE_PROTOCOL: return "UNACCEPTABLE_PROTOCOL";
    case LWMQTT_IDENTIFIER_REJECTED: return "IDENTIFIER_REJECTED";
    case LWMQTT_SERVER_UNAVAILABLE: return "SERVER_UNAVAILABLE";
    case LWMQTT_BAD_USERNAME_OR_PASSWORD: return "BAD_USERNAME_OR_PASSWORD";
    case LWMQTT_NOT_AUTHORIZED: return "NOT_AUTHORIZED";
    case LWMQTT_UNKNOWN_RETURN_CODE: return "UNKNOWN_RETURN_CODE";
    default: return "?";
  }
}

// Prints " rc=NAME(n) err=NAME(n)" (rcFirst, the v1.23 connect-fail order) or
// " err=NAME(n) rc=NAME(n)", then " wifi=S rssi=R up=Ns" (no newline).
static void printLinkDiag(bool rcFirst) {
  const lwmqtt_err_t e = mqtt.lastError();
  const lwmqtt_return_code_t rc = mqtt.returnCode();
  if (rcFirst) {
    Serial.printf(" rc=%s(%d) err=%s(%d)", rcName(rc), static_cast<int>(rc), errName(e), static_cast<int>(e));
  } else {
    Serial.printf(" err=%s(%d) rc=%s(%d)", errName(e), static_cast<int>(e), rcName(rc), static_cast<int>(rc));
  }
  Serial.printf(" wifi=%d rssi=%d up=%lus", static_cast<int>(WiFi.status()), static_cast<int>(WiFi.RSSI()),
                static_cast<unsigned long>(millis() / 1000));
}

static void onMessage(String& topic, String& payload) {
  mqttRelaysHandleMessage(topic, payload);
  boxIoHandleMessage(topic, payload);
}

static void publishBirth() {
  mqtt.publish(kStatusTopic, kPayloadOnline, kStatusRetain, kStatusQos);
}

static bool connectMqtt() {
  mqtt.setKeepAlive(kMqttKeepAliveSec);
  mqtt.setTimeout(kMqttCommandTimeoutMs);
  mqtt.setWill(kStatusTopic, kPayloadOffline, kStatusRetain, kStatusQos);

  static_assert(sizeof(MQTT_USER) > 1, "MQTT_USER must not be empty (v1.23: no anonymous)");
  static_assert(sizeof(MQTT_PASSWORD) > 1, "MQTT_PASSWORD must not be empty (v1.23)");
  const bool ok = mqtt.connect(kMqttClientId, MQTT_USER, MQTT_PASSWORD);
  if (!ok) {
    // v1.23: clear serial line on refusal. returnCode() is the CONNACK code
    // (5 = not authorized, 4 = bad user/pass); lastError() is the lib error.
    // Password is never printed. Backoff stays in main.cpp (3 s).
    Serial.print("mqtt connect failed");
    printLinkDiag(true);
    Serial.print(" user=");
    Serial.println(MQTT_USER);
    return false;
  }
  publishBirth();
  mqttRelaysOnConnected();
  boxIoOnConnected();
  sentinelOnConnected();
  wasConnected = mqtt.connected();
  if (!wasConnected) {
    // v0.14: the session died during the post-connect burst (log only).
    Serial.print("mqtt burst failed");
    printLinkDiag(false);
    Serial.println();
  }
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
  if (wasConnected) {
    // v0.14: an established session was lost (log only).
    wasConnected = false;
    Serial.print("mqtt lost");
    printLinkDiag(false);
    Serial.println();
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

bool mqttConnectedNow() {
  return mqtt.connected();
}
