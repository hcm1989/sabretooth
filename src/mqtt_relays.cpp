#include "mqtt_relays.h"

#include "mqtt_contract.h"
#include "mqtt_status.h"

#include <cstdio>
#include <cstring>

// v0.2 dry-run: subscribe set, update RAM shadow, log DRY-RUN, publish state.
// I2C scan is separate (read-only). No PCF9535 config/output writes.
// Pins for later: SDA=GPIO8 SCL=GPIO9.

#ifndef ENABLE_RELAYS
#define ENABLE_RELAYS 0
#endif
#if ENABLE_RELAYS
#error "Live coils (ENABLE_RELAYS=1) are out of scope. v0.2 dry-run only; do not write PCF9535."
#endif

struct PendingSet {
  uint8_t channel;
  bool on;
};

static const uint8_t kQueueSize = 16;
static PendingSet queue[kQueueSize];
static uint8_t qHead = 0;
static uint8_t qTail = 0;
static uint8_t qCount = 0;

// Logical shadow: false=OFF, true=ON. Power-on all OFF.
static bool shadowOn[kRelayCount];

static bool parseRelayChannel(const char* topic, uint8_t* channel) {
  const size_t prefixLen = sizeof(kRelayTopicPrefix) - 1;
  const size_t suffixLen = sizeof(kRelaySetSuffix) - 1;
  const size_t topicLen = strlen(topic);
  if (topicLen != prefixLen + 2 + suffixLen) {
    return false;
  }
  if (strncmp(topic, kRelayTopicPrefix, prefixLen) != 0) {
    return false;
  }
  if (strcmp(topic + prefixLen + 2, kRelaySetSuffix) != 0) {
    return false;
  }
  const char d0 = topic[prefixLen];
  const char d1 = topic[prefixLen + 1];
  if (d0 < '0' || d0 > '9' || d1 < '0' || d1 > '9') {
    return false;
  }
  const int ch = (d0 - '0') * 10 + (d1 - '0');
  if (ch < 0 || ch >= kRelayCount) {
    return false;
  }
  *channel = static_cast<uint8_t>(ch);
  return true;
}

static bool parsePayload(const String& payload, bool* on) {
  if (payload == kPayloadOn) {
    *on = true;
    return true;
  }
  if (payload == kPayloadOff) {
    *on = false;
    return true;
  }
  return false;
}

static void logIgnored(const String& topic, const String& payload) {
  Serial.print("relay set ignored ");
  Serial.print(topic);
  Serial.print(' ');
  Serial.println(payload);
}

static bool enqueue(uint8_t channel, bool on) {
  if (qCount >= kQueueSize) {
    return false;
  }
  queue[qTail].channel = channel;
  queue[qTail].on = on;
  qTail = static_cast<uint8_t>((qTail + 1) % kQueueSize);
  qCount++;
  return true;
}

static bool dequeue(PendingSet* out) {
  if (qCount == 0) {
    return false;
  }
  *out = queue[qHead];
  qHead = static_cast<uint8_t>((qHead + 1) % kQueueSize);
  qCount--;
  return true;
}

static void publishState(uint8_t channel, bool on) {
  char topic[48];
  snprintf(topic, sizeof(topic), "%s%02u%s", kRelayTopicPrefix, channel,
           kRelayStateSuffix);
  const char* payload = on ? kPayloadOn : kPayloadOff;
  mqttPublish(topic, payload, kRelayStateRetain, kRelayQos);
}

static void republishShadow() {
  for (uint8_t ch = 0; ch < kRelayCount; ch++) {
    publishState(ch, shadowOn[ch]);
  }
  Serial.println("relay shadow republished");
}

void mqttRelaysOnConnected() {
  if (!mqttSubscribe(kRelaySetFilter, kRelayQos)) {
    Serial.println("relay sub failed");
    return;
  }
  Serial.println("relay sub");
  republishShadow();
}

void mqttRelaysHandleMessage(String& topic, String& payload) {
  uint8_t channel = 0;
  bool on = false;
  if (!parseRelayChannel(topic.c_str(), &channel) || !parsePayload(payload, &on)) {
    logIgnored(topic, payload);
    return;
  }
  if (!enqueue(channel, on)) {
    Serial.println("relay set dropped");
  }
}

void mqttRelaysPoll() {
  PendingSet cmd;
  while (dequeue(&cmd)) {
    shadowOn[cmd.channel] = cmd.on;
    const char* payload = cmd.on ? kPayloadOn : kPayloadOff;

    Serial.print("DRY-RUN relay ");
    if (cmd.channel < 10) {
      Serial.print('0');
    }
    Serial.print(cmd.channel);
    Serial.print(' ');
    Serial.println(payload);

    publishState(cmd.channel, cmd.on);
  }
}
