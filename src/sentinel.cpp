#include "sentinel.h"

#include "mqtt_contract.h"
#include "mqtt_status.h"
#include "pins.h"

#include <Wire.h>

#ifndef ENABLE_SENTINEL
#define ENABLE_SENTINEL 0
#endif

// Silk remap nit 2026-09-21; freeze asteroid-m@44702c4 unchanged.
// Chip A @ 0x20 (16 bits): P0 low byte, P1 high byte.
// Chip B @ 0x21 (low 8 only; high byte unused — do not publish).
// P00–P07 unchanged; P10–P25 remapped to silk.
static const uint8_t kAddrA = 0x20;
static const uint8_t kAddrB = 0x21;
static const uint32_t kPollMs = 1000;
static const uint8_t kLeafCount = 24;

enum LeafKind : uint8_t { kOnOff = 0, kDoor = 1 };

struct Leaf {
  const char* topic;
  const char* name;
  uint8_t chip;  // 0=A, 1=B
  uint8_t bit;   // 0..15 for A, 0..7 for B
  LeafKind kind;
};

static const Leaf kLeaves[kLeafCount] = {
    // P00–P07 unchanged (proven)
    {kSentinelD1, "d1", 0, 0, kOnOff},
    {kSentinelD2, "d2", 0, 1, kOnOff},
    {kSentinelD3, "d3", 0, 2, kOnOff},
    {kSentinelD4, "d4", 0, 3, kOnOff},
    {kSentinelKb, "kb", 0, 4, kOnOff},
    {kSentinelD5, "d5", 0, 5, kOnOff},
    {kSentinelD6, "d6", 0, 6, kOnOff},
    {kSentinelD7, "d7", 0, 7, kOnOff},
    // Chip A P1 silk remap
    {kSentinelK6, "k6", 0, 8, kOnOff},
    {kSentinelK5, "k5", 0, 9, kOnOff},
    {kSentinelK4, "k4", 0, 10, kOnOff},
    {kSentinelK3, "k3", 0, 11, kOnOff},
    {kSentinelK2, "k2", 0, 12, kOnOff},
    {kSentinelK1, "k1", 0, 13, kOnOff},
    {kSentinelD9, "d9", 0, 14, kOnOff},
    {kSentinelD8, "d8", 0, 15, kOnOff},
    // Chip B P0 silk remap
    {kSentinelK7, "k7", 1, 0, kOnOff},
    {kSentinelK8, "k8", 1, 1, kOnOff},
    {kSentinelK9, "k9", 1, 2, kOnOff},
    {kSentinelAuto, "auto", 1, 3, kOnOff},
    {kSentinelManual, "manual", 1, 4, kOnOff},
    {kSentinelCmd230v, "cmd-230v", 1, 5, kOnOff},
    {kSentinelDoor, "door", 1, 6, kDoor},
    {kSentinelId1, "id1", 1, 7, kOnOff},
};

static bool armed = false;
static bool haveA = false;
static bool haveB = false;
static bool loggedMissingA = false;
static bool loggedMissingB = false;
static uint32_t lastPollMs = 0;
static bool lastAsserted[kLeafCount];
static bool havePublished[kLeafCount];

static bool probeAddr(uint8_t addr) {
  Wire1.beginTransmission(addr);
  return Wire1.endTransmission() == 0;
}

// Read-only: no config/output write. PCF8575 returns 2 bytes on requestFrom.
// requestFrom-only (no empty beginTransmission probe); probeAddr handles ACK.
static bool readChip(uint8_t addr, uint16_t* out) {
  const size_t n = Wire1.requestFrom(addr, static_cast<uint8_t>(2));
  if (n != 2) {
    return false;
  }
  const uint8_t lo = Wire1.read();
  const uint8_t hi = Wire1.read();
  *out = static_cast<uint16_t>(lo) | (static_cast<uint16_t>(hi) << 8);
  return true;
}

static const char* payloadFor(const Leaf& leaf, bool asserted) {
  if (leaf.kind == kDoor) {
    // Bench invert 2026-09-21: asserted (active-LOW) → OPEN; released → CLOSED.
    return asserted ? kPayloadOpen : kPayloadClosed;
  }
  return asserted ? kPayloadOn : kPayloadOff;
}

static bool bitAsserted(uint16_t raw, uint8_t bit) {
  // Active-LOW: bit clear (0) = asserted → ON; door asserted → OPEN (bench invert).
  return (raw & (static_cast<uint16_t>(1) << bit)) == 0;
}

static void publishLeaf(uint8_t idx, bool asserted, bool force) {
  if (!force && havePublished[idx] && lastAsserted[idx] == asserted) {
    return;
  }
  const Leaf& leaf = kLeaves[idx];
  const char* payload = payloadFor(leaf, asserted);
  if (!mqttPublish(leaf.topic, payload, kSentinelRetain, kSentinelQos)) {
    return;
  }
  if (!havePublished[idx] || lastAsserted[idx] != asserted) {
    Serial.print("sentinel ");
    Serial.print(leaf.name);
    Serial.print(' ');
    Serial.println(payload);
  }
  lastAsserted[idx] = asserted;
  havePublished[idx] = true;
}

static void publishFromRaw(uint16_t rawA, bool okA, uint16_t rawB, bool okB,
                           bool force) {
  for (uint8_t i = 0; i < kLeafCount; i++) {
    const Leaf& leaf = kLeaves[i];
    if (leaf.chip == 0) {
      if (!okA) {
        continue;
      }
      publishLeaf(i, bitAsserted(rawA, leaf.bit), force);
    } else {
      if (!okB) {
        continue;
      }
      publishLeaf(i, bitAsserted(rawB, leaf.bit), force);
    }
  }
}

void sentinelBegin() {
  armed = false;
  haveA = false;
  haveB = false;
  loggedMissingA = false;
  loggedMissingB = false;
  lastPollMs = 0;
  for (uint8_t i = 0; i < kLeafCount; i++) {
    lastAsserted[i] = false;
    havePublished[i] = false;
  }

#if ENABLE_SENTINEL
  Wire1.begin(PIN_SENTINEL_SDA, PIN_SENTINEL_SCL, kSentinelI2cHz);
  Serial.print("sentinel Wire1 SDA=");
  Serial.print(PIN_SENTINEL_SDA);
  Serial.print(" SCL=");
  Serial.println(PIN_SENTINEL_SCL);

  haveA = probeAddr(kAddrA);
  haveB = probeAddr(kAddrB);
  Serial.print("sentinel 0x20 ");
  Serial.println(haveA ? "ACK" : "fail");
  Serial.print("sentinel 0x21 ");
  Serial.println(haveB ? "ACK" : "fail");

  if (!haveA) {
    loggedMissingA = true;
  }
  if (!haveB) {
    loggedMissingB = true;
  }

  if (!haveA && !haveB) {
    Serial.println("sentinel both missing — soft-fail idle");
    return;
  }

  armed = true;
  Serial.println("sentinel armed (read-only; no PCF8575 writes)");
#else
  Serial.println("ENABLE_SENTINEL=0; sentinel idle");
#endif
}

void sentinelOnConnected() {
#if ENABLE_SENTINEL
  if (!armed) {
    return;
  }
  uint16_t rawA = 0xFFFF;
  uint16_t rawB = 0xFFFF;
  bool okA = haveA && readChip(kAddrA, &rawA);
  bool okB = haveB && readChip(kAddrB, &rawB);
  if (haveA && !okA && !loggedMissingA) {
    Serial.println("sentinel 0x20 read fail");
    loggedMissingA = true;
  }
  if (haveB && !okB && !loggedMissingB) {
    Serial.println("sentinel 0x21 read fail");
    loggedMissingB = true;
  }
  publishFromRaw(rawA, okA, rawB, okB, true);
  Serial.println("sentinel snapshot published");
#endif
}

void sentinelPoll() {
#if ENABLE_SENTINEL
  if (!armed) {
    return;
  }
  const uint32_t now = millis();
  if (lastPollMs != 0 && now - lastPollMs < kPollMs) {
    return;
  }
  lastPollMs = now == 0 ? 1 : now;

  uint16_t rawA = 0xFFFF;
  uint16_t rawB = 0xFFFF;
  bool okA = false;
  bool okB = false;

  if (haveA) {
    okA = readChip(kAddrA, &rawA);
    if (!okA) {
      if (!loggedMissingA) {
        Serial.println("sentinel 0x20 read fail");
        loggedMissingA = true;
      }
    } else {
      loggedMissingA = false;
    }
  }
  if (haveB) {
    okB = readChip(kAddrB, &rawB);
    if (!okB) {
      if (!loggedMissingB) {
        Serial.println("sentinel 0x21 read fail");
        loggedMissingB = true;
      }
    } else {
      loggedMissingB = false;
    }
  }

  // Publish on change; full retained snapshot already done on connect.
  publishFromRaw(rawA, okA, rawB, okB, false);
#endif
}