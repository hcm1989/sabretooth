#include "box_io.h"

#include "mqtt_contract.h"
#include "mqtt_status.h"
#include "pins.h"

#include <DHT.h>

#ifndef ENABLE_BOX_IO
#define ENABLE_BOX_IO 0
#endif

// Draft active-HIGH (Helder 1s blink pending). Logical ON → pin HIGH.
static const bool kLedActiveHigh = true;
static const uint32_t kDhtPollMs = 10000;
static const uint32_t kFanPwmHz = 25000;
static const uint8_t kFanPwmResBits = 8;
static const uint8_t kFanPwmChIn = 0;
static const uint8_t kFanPwmChOut = 1;

#if ENABLE_BOX_IO
static DHT dht(PIN_DHT11, DHT11);
#endif

static bool ledOn[3] = {false, false, false};
static uint8_t fanPct[2] = {0, 0};
static uint32_t lastDhtMs = 0;
static bool armed = false;

static int ledPin(uint8_t idx) {
  switch (idx) {
    case 0:
      return PIN_LED_ASTEROID_M;
    case 1:
      return PIN_LED_SWITCHBOARD;
    case 2:
      return PIN_LED_OUTDOOR;
    default:
      return -1;
  }
}

static const char* ledStateTopic(uint8_t idx) {
  switch (idx) {
    case 0:
      return kLedAsteroidMState;
    case 1:
      return kLedSwitchboardState;
    case 2:
      return kLedOutdoorState;
    default:
      return nullptr;
  }
}

static void driveLed(uint8_t idx, bool on) {
  const int pin = ledPin(idx);
  if (pin < 0) {
    return;
  }
  const bool level = kLedActiveHigh ? on : !on;
  digitalWrite(pin, level ? HIGH : LOW);
  ledOn[idx] = on;
}

static void publishLed(uint8_t idx) {
  const char* topic = ledStateTopic(idx);
  if (topic == nullptr) {
    return;
  }
  mqttPublish(topic, ledOn[idx] ? kPayloadOn : kPayloadOff, kBoxIoStateRetain,
              kBoxIoQos);
}

static void driveFan(uint8_t idx, uint8_t pct) {
  if (pct > 100) {
    pct = 100;
  }
  fanPct[idx] = pct;
  const uint32_t duty = (static_cast<uint32_t>(pct) * 255u) / 100u;
  ledcWrite(idx == 0 ? kFanPwmChIn : kFanPwmChOut, duty);
}

static void publishFan(uint8_t idx) {
  char buf[8];
  snprintf(buf, sizeof(buf), "%u", static_cast<unsigned>(fanPct[idx]));
  mqttPublish(idx == 0 ? kFanInState : kFanOutState, buf, kBoxIoStateRetain,
              kBoxIoQos);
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

static bool parsePercent(const String& payload, uint8_t* pct) {
  if (payload.length() == 0 || payload.length() > 3) {
    return false;
  }
  int v = 0;
  for (unsigned i = 0; i < payload.length(); i++) {
    const char c = payload.charAt(i);
    if (c < '0' || c > '9') {
      return false;
    }
    v = v * 10 + (c - '0');
  }
  if (v > 100) {
    return false;
  }
  *pct = static_cast<uint8_t>(v);
  return true;
}

void boxIoBegin() {
  armed = false;
#if ENABLE_BOX_IO
  pinMode(PIN_LED_ASTEROID_M, OUTPUT);
  pinMode(PIN_LED_SWITCHBOARD, OUTPUT);
  pinMode(PIN_LED_OUTDOOR, OUTPUT);
  driveLed(0, false);
  driveLed(1, false);
  driveLed(2, false);

  ledcSetup(kFanPwmChIn, kFanPwmHz, kFanPwmResBits);
  ledcSetup(kFanPwmChOut, kFanPwmHz, kFanPwmResBits);
  ledcAttachPin(PIN_FAN_IN, kFanPwmChIn);
  ledcAttachPin(PIN_FAN_OUT, kFanPwmChOut);
  driveFan(0, 0);
  driveFan(1, 0);

  dht.begin();
  lastDhtMs = 0;
  armed = true;
  Serial.println("BOX_IO armed (LEDs draft active-HIGH; fans 0; DHT ~10s)");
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
  for (uint8_t i = 0; i < 3; i++) {
    publishLed(i);
  }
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
  uint8_t pct = 0;
  if (topic == kLedAsteroidMSet && parseOnOff(payload, &on)) {
    driveLed(0, on);
    publishLed(0);
    Serial.print("LED asteroid-m ");
    Serial.println(on ? kPayloadOn : kPayloadOff);
    return;
  }
  if (topic == kLedSwitchboardSet && parseOnOff(payload, &on)) {
    driveLed(1, on);
    publishLed(1);
    Serial.print("LED switchboard ");
    Serial.println(on ? kPayloadOn : kPayloadOff);
    return;
  }
  if (topic == kLedOutdoorSet && parseOnOff(payload, &on)) {
    driveLed(2, on);
    publishLed(2);
    Serial.print("LED outdoor ");
    Serial.println(on ? kPayloadOn : kPayloadOff);
    return;
  }
  if (topic == kFanInSet && parsePercent(payload, &pct)) {
    driveFan(0, pct);
    publishFan(0);
    Serial.print("fan in ");
    Serial.println(pct);
    return;
  }
  if (topic == kFanOutSet && parsePercent(payload, &pct)) {
    driveFan(1, pct);
    publishFan(1);
    Serial.print("fan out ");
    Serial.println(pct);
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
  if (lastDhtMs != 0 && (now - lastDhtMs) < kDhtPollMs) {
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
