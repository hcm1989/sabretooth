#include "mqtt_relays.h"

#include "i2c_scan.h"
#include "mqtt_contract.h"
#include "mqtt_status.h"
#include "pcf9535.h"

#include <cstdio>
#include <cstring>

// v0.3: channels 01–15 dry-run. Channel 00 live only if ENABLE_RELAYS=1
// and I2C scan ACKed. Active-LOW: ON=pin LOW, OFF=pin HIGH.
// Cite asteroid-m@3141b0b and @4f5dee7.

#ifndef ENABLE_RELAYS
#define ENABLE_RELAYS 0
#endif

static const uint8_t kLiveChannel = 0;
static const uint8_t kOutputAllOff = 0xFF;
static const uint8_t kConfigP00Only = 0xFE;  // bit0=0 output; rest inputs
static const uint8_t kConfigAllIn = 0xFF;

struct PendingSet {
  uint8_t channel;
  bool on;
};

static const uint8_t kQueueSize = 16;
static PendingSet queue[kQueueSize];
static uint8_t qHead = 0;
static uint8_t qTail = 0;
static uint8_t qCount = 0;

static bool shadowOn[kRelayCount];
static bool liveArmed = false;
static uint8_t out0 = kOutputAllOff;
static uint8_t out1 = kOutputAllOff;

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

static void logChannel(const char* tag, uint8_t channel, bool on) {
  Serial.print(tag);
  if (channel < 10) {
    Serial.print('0');
  }
  Serial.print(channel);
  Serial.print(' ');
  Serial.println(on ? kPayloadOn : kPayloadOff);
}

static bool applyLive00(bool on) {
  if (!liveArmed || !i2cHavePcf()) {
    return false;
  }
  uint8_t next0 = out0;
  if (on) {
    next0 = static_cast<uint8_t>(next0 & ~0x01);  // P0.0 LOW = ON
  } else {
    next0 = static_cast<uint8_t>(next0 | 0x01);   // P0.0 HIGH = OFF
  }
  const uint8_t next1 = kOutputAllOff;
  if (!pcf9535WriteOutputs(i2cPcfAddr(), next0, next1)) {
    Serial.println("LIVE relay 00 write fail");
    return false;
  }
  out0 = next0;
  out1 = next1;
  return true;
}

void mqttRelaysBeginLive() {
  liveArmed = false;
#if ENABLE_RELAYS
  if (!i2cHavePcf()) {
    Serial.println("I2C not_found; relay 00 stays DRY-RUN");
    return;
  }
  const uint8_t addr = i2cPcfAddr();
  // OFF latches first, then only P0.0 as output.
  if (!pcf9535WriteOutputs(addr, kOutputAllOff, kOutputAllOff)) {
    Serial.println("LIVE bring-up output fail; relay 00 stays DRY-RUN");
    return;
  }
  if (!pcf9535WriteConfig(addr, kConfigP00Only, kConfigAllIn)) {
    Serial.println("LIVE bring-up config fail; relay 00 stays DRY-RUN");
    return;
  }
  out0 = kOutputAllOff;
  out1 = kOutputAllOff;
  liveArmed = true;
  Serial.println("LIVE relay 00 armed (P0.0 only)");
#else
  Serial.println("ENABLE_RELAYS=0; all channels DRY-RUN");
#endif
}

void mqttRelaysOnConnected() {
  if (!mqttSubscribe(kRelaySetFilter, kRelayQos)) {
    Serial.println("relay sub failed");
    return;
  }
  Serial.println("relay sub");
  republishShadow();
#if ENABLE_RELAYS
  if (liveArmed) {
    // Drive P0.0 to match shadow 00 (default OFF).
    if (!applyLive00(shadowOn[kLiveChannel])) {
      // leave shadow as-is; state already republished
    }
  }
#endif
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
#if ENABLE_RELAYS
    if (cmd.channel == kLiveChannel && liveArmed) {
      if (!applyLive00(cmd.on)) {
        // Do not publish ON/OFF state on write fail.
        continue;
      }
      shadowOn[cmd.channel] = cmd.on;
      logChannel("LIVE relay ", cmd.channel, cmd.on);
      publishState(cmd.channel, cmd.on);
      continue;
    }
#endif
    shadowOn[cmd.channel] = cmd.on;
    logChannel("DRY-RUN relay ", cmd.channel, cmd.on);
    publishState(cmd.channel, cmd.on);
  }
}
