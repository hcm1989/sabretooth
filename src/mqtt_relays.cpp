#include "mqtt_relays.h"

#include "i2c_scan.h"
#include "mqtt_contract.h"
#include "mqtt_status.h"
#include "pcf9535.h"

#include <cstdio>
#include <cstring>

// v0.4 polarity correction (Helder bench 2026-09-16 on d4e003e):
// HIGH energizes / LOW releases on this board. Idle 0xFF was all-on (unsafe).
// Idle released = 0x00,0x00. MQTT ON = bit set (HIGH) = coil ON; OFF = bit clear.
// Cite asteroid-m@3141b0b and @4f5dee7. Not sabretooth#6 as-is — new accepted paper.

#ifndef ENABLE_RELAYS
#define ENABLE_RELAYS 0
#endif

static const uint8_t kOutputAllReleased = 0x00;  // all released (LOW); ON sets bit HIGH
static const uint8_t kConfigAllOut = 0x00;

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
static uint8_t out0 = kOutputAllReleased;
static uint8_t out1 = kOutputAllReleased;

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

// ON sets bit (pin HIGH = coil ON), OFF clears bit (pin LOW = released).
static void setChannelBit(uint8_t channel, bool on, uint8_t* p0, uint8_t* p1) {
  uint8_t* port = (channel < 8) ? p0 : p1;
  const uint8_t bit = static_cast<uint8_t>(1u << (channel % 8));
  if (on) {
    *port = static_cast<uint8_t>(*port | bit);
  } else {
    *port = static_cast<uint8_t>(*port & ~bit);
  }
}

static bool applyLive(uint8_t channel, bool on) {
  if (!liveArmed || !i2cHavePcf() || channel >= kRelayCount) {
    return false;
  }
  uint8_t next0 = out0;
  uint8_t next1 = out1;
  setChannelBit(channel, on, &next0, &next1);
  if (!pcf9535WriteOutputs(i2cPcfAddr(), next0, next1)) {
    Serial.print("LIVE relay write fail ");
    if (channel < 10) {
      Serial.print('0');
    }
    Serial.println(channel);
    return false;
  }
  // Latch only after I2C write ACK (nit 3f19b35).
  out0 = next0;
  out1 = next1;
  return true;
}

void mqttRelaysBeginLive() {
  liveArmed = false;
#if ENABLE_RELAYS
  if (!i2cHavePcf()) {
    Serial.println("I2C not_found; relays 00-15 stay DRY-RUN");
    return;
  }
  const uint8_t addr = i2cPcfAddr();
  // Released latches first (0x00,0x00), then all pins as outputs (config 0x00,0x00).
  if (!pcf9535WriteOutputs(addr, kOutputAllReleased, kOutputAllReleased)) {
    Serial.println("LIVE bring-up output fail; relays stay DRY-RUN");
    return;
  }
  if (!pcf9535WriteConfig(addr, kConfigAllOut, kConfigAllOut)) {
    Serial.println("LIVE bring-up config fail; relays stay DRY-RUN");
    return;
  }
  out0 = kOutputAllReleased;
  out1 = kOutputAllReleased;
  liveArmed = true;
  Serial.println("LIVE relays 00-15 armed");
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
    // One write for full shadow (cosmetic: avoid 16 one-channel writes).
    uint8_t next0 = kOutputAllReleased;
    uint8_t next1 = kOutputAllReleased;
    for (uint8_t ch = 0; ch < kRelayCount; ch++) {
      setChannelBit(ch, shadowOn[ch], &next0, &next1);
    }
    if (pcf9535WriteOutputs(i2cPcfAddr(), next0, next1)) {
      out0 = next0;
      out1 = next1;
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
    if (liveArmed) {
      if (!applyLive(cmd.channel, cmd.on)) {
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
