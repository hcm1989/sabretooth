#include "box_io.h"

#include "mqtt_contract.h"
#include "mqtt_status.h"
#include "pins.h"

#include <DHT.h>
#include <FastLED.h>

#ifndef ENABLE_BOX_IO
#define ENABLE_BOX_IO 0
#endif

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
  fill_solid(asteroidLeds, kAsteroidLedCount, on ? kStripOnColor : CRGB::Black);
  FastLED.show();
  asteroidOn = on;
}

static void driveOutdoor(bool on) {
  fill_solid(outdoorLeds, kOutdoorLedCount, on ? kStripOnColor : CRGB::Black);
  FastLED.show();
  outdoorOn = on;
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
      "BOX_IO armed (FastLED fill/off; fans ON/OFF boot OFF; DHT defer ~2s)");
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

void boxIoPoll() {
#if ENABLE_BOX_IO
  if (!armed) {
    return;
  }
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
