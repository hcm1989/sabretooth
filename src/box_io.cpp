#include "box_io.h"

#include "led_christmas.h"
#include "mqtt_contract.h"
#include "mqtt_status.h"
#include "pins.h"

#include <DHT.h>
#include <FastLED.h>

#ifndef ENABLE_BOX_IO
#define ENABLE_BOX_IO 0
#endif

static_assert(kAsteroidLedCount == kFxAsteroidLeds &&
                  kOutdoorLedCount == kFxOutdoorLeds,
              "LED strip lengths must match led_christmas.h");

// Switchboard draft active-HIGH (Helder 1s blink pending).
static const bool kSwitchboardActiveHigh = true;
static const uint32_t kDhtPollMs = 10000;
static const uint32_t kDhtFirstDeferMs = 2000;
static const CRGB kStripOnColor = CRGB::White;

#if ENABLE_BOX_IO
static DHT dht(PIN_DHT11, DHT11);
static CRGB asteroidLeds[kAsteroidLedCount];
static CRGB outdoorLeds[kOutdoorLedCount];
#endif

static bool asteroidOn = false;
static bool outdoorOn = false;
static bool switchboardOn = false;
static bool fanInOn = false;
static bool fanOutOn = false;
static uint32_t boxIoBeganMs = 0;
static uint32_t lastDhtMs = 0;
static bool armed = false;

// v0.15 LED modes. Written only by boxIoHandleMessage/boxIoOnConnected (loop task),
// flushed and rendered by boxIoPoll() before the DHT early-return check.
static LedMode asteroidMode = kModeSolid;
static LedMode outdoorMode = kModeSolid;
static bool asteroidModeDirty = false;
static bool outdoorModeDirty = false;
static uint32_t fxEpochMs = 0;
static uint32_t fxLastFrame = 0xFFFFFFFFu;
static uint8_t fxFadeA = 0;
static uint8_t fxFadeO = 0;
static bool fxWasActive = false;

static bool parseMode(const String& payload, LedMode* mode) {
  if (payload == kPayloadModeSolid) {
    *mode = kModeSolid;
    return true;
  }
  if (payload == kPayloadModeChristmas) {
    *mode = kModeChristmas;
    return true;
  }
  return false;
}

static void logModeIgnored(const String& topic, const String& payload) {
  Serial.print("led mode ignored ");
  Serial.print(topic);
  Serial.print(' ');
  char buf[17];
  const size_t n = payload.length() < 16 ? payload.length() : 16;
  for (size_t i = 0; i < n; i++) {
    const char c = payload[i];
    buf[i] = (c >= 0x20 && c < 0x7F) ? c : '?';
  }
  buf[n] = '\0';
  Serial.print(buf);
  if (payload.length() > 16) {
    Serial.print("...");
  }
  Serial.println();
}

static const char* modeName(LedMode m) {
  return m == kModeChristmas ? kPayloadModeChristmas : kPayloadModeSolid;
}

static bool parseOnOff(const String& payload, bool* on) {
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

static void driveSwitchboard(bool on) {
  const bool level = kSwitchboardActiveHigh ? on : !on;
  digitalWrite(PIN_LED_SWITCHBOARD, level ? HIGH : LOW);
  switchboardOn = on;
}

static void publishSwitchboard() {
  mqttPublish(kLedSwitchboardState, switchboardOn ? kPayloadOn : kPayloadOff,
              kBoxIoStateRetain, kBoxIoQos);
}

#if ENABLE_BOX_IO
static void driveAsteroid(bool on) {
  if (!(on && asteroidMode == kModeChristmas)) {
    fill_solid(asteroidLeds, kAsteroidLedCount, on ? kStripOnColor : CRGB::Black);
    FastLED.show();
  }
  if (!asteroidOn && on) {
    fxFadeA = 0;
  }
  asteroidOn = on;
  if (!asteroidOn && !(outdoorOn && outdoorMode == kModeChristmas)) {
    fxWasActive = false;
  }
}

static void driveOutdoor(bool on) {
  if (!(on && outdoorMode == kModeChristmas)) {
    fill_solid(outdoorLeds, kOutdoorLedCount, on ? kStripOnColor : CRGB::Black);
    FastLED.show();
  }
  if (!outdoorOn && on) {
    fxFadeO = 0;
  }
  outdoorOn = on;
  if (!outdoorOn && !(asteroidOn && asteroidMode == kModeChristmas)) {
    fxWasActive = false;
  }
}
#else
static void driveAsteroid(bool on) { asteroidOn = on; }
static void driveOutdoor(bool on) { outdoorOn = on; }
#endif

static void publishAsteroid() {
  mqttPublish(kLedAsteroidMState, asteroidOn ? kPayloadOn : kPayloadOff,
              kBoxIoStateRetain, kBoxIoQos);
}

static void publishOutdoor() {
  mqttPublish(kLedOutdoorState, outdoorOn ? kPayloadOn : kPayloadOff,
              kBoxIoStateRetain, kBoxIoQos);
}

static void driveFan(uint8_t idx, bool on) {
  const int pin = (idx == 0) ? PIN_FAN_IN : PIN_FAN_OUT;
  digitalWrite(pin, on ? HIGH : LOW);
  if (idx == 0) {
    fanInOn = on;
  } else {
    fanOutOn = on;
  }
}

static void publishFan(uint8_t idx) {
  const bool on = (idx == 0) ? fanInOn : fanOutOn;
  mqttPublish(idx == 0 ? kFanInState : kFanOutState,
              on ? kPayloadOn : kPayloadOff, kBoxIoStateRetain, kBoxIoQos);
}

void boxIoBegin() {
  armed = false;
#if ENABLE_BOX_IO
  asteroidMode = kModeSolid;
  outdoorMode = kModeSolid;
  asteroidModeDirty = false;
  outdoorModeDirty = false;
  fxEpochMs = 0;
  fxLastFrame = 0xFFFFFFFFu;
  fxFadeA = 0;
  fxFadeO = 0;
  fxWasActive = false;
  ledFxReset();
  pinMode(PIN_LED_SWITCHBOARD, OUTPUT);
  driveSwitchboard(false);

  FastLED.addLeds<WS2812B, PIN_LED_ASTEROID_M, GRB>(asteroidLeds,
                                                    kAsteroidLedCount);
  FastLED.addLeds<WS2812B, PIN_LED_OUTDOOR, GRB>(outdoorLeds, kOutdoorLedCount);
  FastLED.setBrightness(128);
  driveAsteroid(false);
  driveOutdoor(false);

  pinMode(PIN_FAN_IN, OUTPUT);
  pinMode(PIN_FAN_OUT, OUTPUT);
  driveFan(0, false);
  driveFan(1, false);

  dht.begin();
  boxIoBeganMs = millis() == 0 ? 1 : millis();
  lastDhtMs = 0;
  armed = true;
  Serial.println(
      "BOX_IO armed (FastLED fill/off + Cyber-Holiday mode; fans ON/OFF boot OFF; DHT defer ~2s)");
#else
  Serial.println("ENABLE_BOX_IO=0; box IO idle");
#endif
}

void boxIoOnConnected() {
#if ENABLE_BOX_IO
  if (!armed) {
    return;
  }
  if (!mqttSubscribe(kLedSetFilter, kBoxIoQos)) {
    Serial.println("led sub failed");
  } else {
    Serial.println("led sub");
  }
  if (!mqttSubscribe(kFanSetFilter, kBoxIoQos)) {
    Serial.println("fan sub failed");
  } else {
    Serial.println("fan sub");
  }
  publishAsteroid();
  publishSwitchboard();
  publishOutdoor();
  publishFan(0);
  publishFan(1);
  if (!mqttSubscribe(kLedAsteroidMModeSet, kBoxIoQos)) {
    Serial.println("led mode sub failed asteroid-m");
  }
  if (!mqttSubscribe(kLedOutdoorModeSet, kBoxIoQos)) {
    Serial.println("led mode sub failed outdoor");
  }
  // Seed retained mode/state outside the reconnect burst via boxIoPoll().
  asteroidModeDirty = true;
  outdoorModeDirty = true;
#endif
}

void boxIoHandleMessage(String& topic, String& payload) {
#if ENABLE_BOX_IO
  if (!armed) {
    return;
  }
  bool on = false;
  if (topic == kLedAsteroidMSet && parseOnOff(payload, &on)) {
    driveAsteroid(on);
    publishAsteroid();
    Serial.print("LED asteroid-m ");
    Serial.println(on ? kPayloadOn : kPayloadOff);
    return;
  }
  if (topic == kLedSwitchboardSet && parseOnOff(payload, &on)) {
    driveSwitchboard(on);
    publishSwitchboard();
    Serial.print("LED switchboard ");
    Serial.println(on ? kPayloadOn : kPayloadOff);
    return;
  }
  if (topic == kLedOutdoorSet && parseOnOff(payload, &on)) {
    driveOutdoor(on);
    publishOutdoor();
    Serial.print("LED outdoor ");
    Serial.println(on ? kPayloadOn : kPayloadOff);
    return;
  }
  if (topic == kLedAsteroidMModeSet || topic == kLedOutdoorModeSet) {
    LedMode m = kModeSolid;
    if (!parseMode(payload, &m)) {
      logModeIgnored(topic, payload);
      return;
    }
    if (topic == kLedAsteroidMModeSet) {
      if (m != asteroidMode && m == kModeChristmas) {
        fxFadeA = 0;
      }
      asteroidMode = m;
      asteroidModeDirty = true;
    } else {
      if (m != outdoorMode && m == kModeChristmas) {
        fxFadeO = 0;
      }
      outdoorMode = m;
      outdoorModeDirty = true;
    }
    Serial.print("LED mode ");
    Serial.print(topic == kLedAsteroidMModeSet ? "asteroid-m " : "outdoor ");
    Serial.println(modeName(m));
    return;
  }
  if (topic == kFanInSet && parseOnOff(payload, &on)) {
    driveFan(0, on);
    publishFan(0);
    Serial.print("fan in ");
    Serial.println(on ? kPayloadOn : kPayloadOff);
    return;
  }
  if (topic == kFanOutSet && parseOnOff(payload, &on)) {
    driveFan(1, on);
    publishFan(1);
    Serial.print("fan out ");
    Serial.println(on ? kPayloadOn : kPayloadOff);
    return;
  }
#else
  (void)topic;
  (void)payload;
#endif
}

#if ENABLE_BOX_IO
static void ledModeFlush() {
  if (!mqttConnectedNow()) {
    return;  // keep dirty; publish after reconnect
  }
  if (asteroidModeDirty) {
    asteroidModeDirty = false;
    if (!mqttPublish(kLedAsteroidMModeState, modeName(asteroidMode),
                     kBoxIoStateRetain, kBoxIoQos) &&
        !mqttConnectedNow()) {
      asteroidModeDirty = true;
    }
  }
  if (outdoorModeDirty) {
    outdoorModeDirty = false;
    if (!mqttPublish(kLedOutdoorModeState, modeName(outdoorMode),
                     kBoxIoStateRetain, kBoxIoQos) &&
        !mqttConnectedNow()) {
      outdoorModeDirty = true;
    }
  }
}

static void ledChristmasPoll() {
  const bool actA = asteroidOn && asteroidMode == kModeChristmas;
  const bool actO = outdoorOn && outdoorMode == kModeChristmas;
  if (!actA && !actO) {
    if (fxWasActive) {
      fxWasActive = false;
      if (!asteroidOn || asteroidMode == kModeSolid) {
        fill_solid(asteroidLeds, kAsteroidLedCount,
                   asteroidOn ? kStripOnColor : CRGB::Black);
      }
      if (!outdoorOn || outdoorMode == kModeSolid) {
        fill_solid(outdoorLeds, kOutdoorLedCount,
                   outdoorOn ? kStripOnColor : CRGB::Black);
      }
      FastLED.show();
    }
    return;
  }
  const uint32_t now = millis();
  if (!fxWasActive) {
    fxWasActive = true;
    fxEpochMs = now;
    fxLastFrame = 0xFFFFFFFFu;
    ledFxReset();
  }
  const uint32_t frame = static_cast<uint32_t>(now - fxEpochMs) / kFxFrameMs;
  if (frame == fxLastFrame) {
    return;
  }
  fxLastFrame = frame;
  ledFxRender(asteroidLeds, kAsteroidLedCount, outdoorLeds, kOutdoorLedCount,
              actA, actO, frame, 255);
  if (actA) {
    if (fxFadeA < kFxFadeInFrames) {
      fxFadeA++;
    }
    if (fxFadeA < kFxFadeInFrames) {
      const uint8_t k = static_cast<uint8_t>((fxFadeA * 255u) / kFxFadeInFrames);
      for (int i = 0; i < kAsteroidLedCount; i++) {
        asteroidLeds[i].nscale8(k);
      }
    }
  } else {
    fill_solid(asteroidLeds, kAsteroidLedCount,
               asteroidOn ? kStripOnColor : CRGB::Black);
    fxFadeA = 0;
  }
  if (actO) {
    if (fxFadeO < kFxFadeInFrames) {
      fxFadeO++;
    }
    if (fxFadeO < kFxFadeInFrames) {
      const uint8_t k = static_cast<uint8_t>((fxFadeO * 255u) / kFxFadeInFrames);
      for (int i = 0; i < kOutdoorLedCount; i++) {
        outdoorLeds[i].nscale8(k);
      }
    }
  } else {
    fill_solid(outdoorLeds, kOutdoorLedCount,
               outdoorOn ? kStripOnColor : CRGB::Black);
    fxFadeO = 0;
  }
  FastLED.show();
}
#endif

void boxIoPoll() {
#if ENABLE_BOX_IO
  if (!armed) {
    return;
  }
  // Run deferred mode/state flush and 30 ms Cyber-Holiday animation BEFORE
  // the 2 s / 10 s DHT early-return check.
  ledModeFlush();
  ledChristmasPoll();
  const uint32_t now = millis();
  if (lastDhtMs == 0) {
    if (now - boxIoBeganMs < kDhtFirstDeferMs) {
      return;
    }
  } else if (now - lastDhtMs < kDhtPollMs) {
    return;
  }
  lastDhtMs = now == 0 ? 1 : now;

  const float t = dht.readTemperature();
  const float h = dht.readHumidity();
  if (isnan(t) || isnan(h)) {
    Serial.println("DHT read fail");
    return;
  }
  char tBuf[16];
  char hBuf[16];
  dtostrf(t, 0, 1, tBuf);
  dtostrf(h, 0, 1, hBuf);
  mqttPublish(kDhtTemperatureTopic, tBuf, kBoxIoStateRetain, kBoxIoQos);
  mqttPublish(kDhtHumidityTopic, hBuf, kBoxIoStateRetain, kBoxIoQos);
  Serial.print("DHT T=");
  Serial.print(tBuf);
  Serial.print("C H=");
  Serial.print(hBuf);
  Serial.println("%");
#endif
}
