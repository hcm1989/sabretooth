#pragma once

// Frozen v0.1 status leaf. Cite hcm1989/asteroid-m@3141b0b.
// Frozen v0.2 dry-run relay leaves. Cite asteroid-m@4f5dee7 (QoS 1; parent fdad781).
// Prefix only: qe/asteroid-m/. Do not extend home/muscle/.
// Box IO: asteroid-m@c406192 fan ON|OFF (parent d54092c; table @a9bf6e1).
// PCF9535 I2C: SDA=GPIO8 SCL=GPIO9.
// Sentinel: asteroid-m@44702c4 pub-only PCF8575 inputs (Wire1 GPIO16/17).

static const char kStatusTopic[] = "qe/asteroid-m/sabretooth/status";
static const char kPayloadOnline[] = "online";
static const char kPayloadOffline[] = "offline";
static const int kStatusQos = 1;
static const bool kStatusRetain = true;
static const char kMqttClientId[] = "sabretooth";
static const int kMqttKeepAliveSec = 30;

static const char kRelayTopicPrefix[] = "qe/asteroid-m/sabretooth/relay/";
static const char kRelaySetFilter[] = "qe/asteroid-m/sabretooth/relay/+/set";
static const char kRelaySetSuffix[] = "/set";
static const char kRelayStateSuffix[] = "/state";
static const char kPayloadOn[] = "ON";
static const char kPayloadOff[] = "OFF";
static const int kRelayCount = 16;
static const int kRelayQos = 1;
static const bool kRelayStateRetain = true;

// v0.9 box IO — fan payloads ON|OFF @c406192.
static const char kLedSetFilter[] = "qe/asteroid-m/sabretooth/led/+/set";
static const char kFanSetFilter[] = "qe/asteroid-m/sabretooth/fan/+/set";
static const char kLedAsteroidMSet[] = "qe/asteroid-m/sabretooth/led/asteroid-m/set";
static const char kLedAsteroidMState[] = "qe/asteroid-m/sabretooth/led/asteroid-m/state";
static const char kLedSwitchboardSet[] = "qe/asteroid-m/sabretooth/led/switchboard/set";
static const char kLedSwitchboardState[] = "qe/asteroid-m/sabretooth/led/switchboard/state";
static const char kLedOutdoorSet[] = "qe/asteroid-m/sabretooth/led/outdoor/set";
static const char kLedOutdoorState[] = "qe/asteroid-m/sabretooth/led/outdoor/state";
static const char kFanInSet[] = "qe/asteroid-m/sabretooth/fan/in/set";
static const char kFanInState[] = "qe/asteroid-m/sabretooth/fan/in/state";
static const char kFanOutSet[] = "qe/asteroid-m/sabretooth/fan/out/set";
static const char kFanOutState[] = "qe/asteroid-m/sabretooth/fan/out/state";
static const char kDhtTemperatureTopic[] = "qe/asteroid-m/sabretooth/dht/temperature";
static const char kDhtHumidityTopic[] = "qe/asteroid-m/sabretooth/dht/humidity";
static const int kBoxIoQos = 1;
static const bool kBoxIoStateRetain = true;

// v0.13 Sentinel — pub-only; freeze asteroid-m@44702c4.
// Prefix: qe/asteroid-m/sabretooth/sentinel/{leaf}. No /set topics.
static const char kSentinelTopicPrefix[] = "qe/asteroid-m/sabretooth/sentinel/";
static const char kPayloadOpen[] = "OPEN";
static const char kPayloadClosed[] = "CLOSED";
static const int kSentinelQos = 1;
static const bool kSentinelRetain = true;

static const char kSentinelD1[] = "qe/asteroid-m/sabretooth/sentinel/d1";
static const char kSentinelD2[] = "qe/asteroid-m/sabretooth/sentinel/d2";
static const char kSentinelD3[] = "qe/asteroid-m/sabretooth/sentinel/d3";
static const char kSentinelD4[] = "qe/asteroid-m/sabretooth/sentinel/d4";
static const char kSentinelD5[] = "qe/asteroid-m/sabretooth/sentinel/d5";
static const char kSentinelD6[] = "qe/asteroid-m/sabretooth/sentinel/d6";
static const char kSentinelD7[] = "qe/asteroid-m/sabretooth/sentinel/d7";
static const char kSentinelD8[] = "qe/asteroid-m/sabretooth/sentinel/d8";
static const char kSentinelD9[] = "qe/asteroid-m/sabretooth/sentinel/d9";
static const char kSentinelKb[] = "qe/asteroid-m/sabretooth/sentinel/kb";
static const char kSentinelK1[] = "qe/asteroid-m/sabretooth/sentinel/k1";
static const char kSentinelK2[] = "qe/asteroid-m/sabretooth/sentinel/k2";
static const char kSentinelK3[] = "qe/asteroid-m/sabretooth/sentinel/k3";
static const char kSentinelK4[] = "qe/asteroid-m/sabretooth/sentinel/k4";
static const char kSentinelK5[] = "qe/asteroid-m/sabretooth/sentinel/k5";
static const char kSentinelK6[] = "qe/asteroid-m/sabretooth/sentinel/k6";
static const char kSentinelK7[] = "qe/asteroid-m/sabretooth/sentinel/k7";
static const char kSentinelK8[] = "qe/asteroid-m/sabretooth/sentinel/k8";
static const char kSentinelK9[] = "qe/asteroid-m/sabretooth/sentinel/k9";
static const char kSentinelId1[] = "qe/asteroid-m/sabretooth/sentinel/id1";
static const char kSentinelDoor[] = "qe/asteroid-m/sabretooth/sentinel/door";
static const char kSentinelCmd230v[] = "qe/asteroid-m/sabretooth/sentinel/cmd-230v";
static const char kSentinelManual[] = "qe/asteroid-m/sabretooth/sentinel/manual";
static const char kSentinelAuto[] = "qe/asteroid-m/sabretooth/sentinel/auto";

// v0.15 Cyber-Holiday LED mode (v1.113 paper r1; additive leaves; QoS 1, retain mode/state only).
static const char kLedAsteroidMModeSet[] = "qe/asteroid-m/sabretooth/led/asteroid-m/mode/set";
static const char kLedAsteroidMModeState[] = "qe/asteroid-m/sabretooth/led/asteroid-m/mode/state";
static const char kLedOutdoorModeSet[] = "qe/asteroid-m/sabretooth/led/outdoor/mode/set";
static const char kLedOutdoorModeState[] = "qe/asteroid-m/sabretooth/led/outdoor/mode/state";
static const char kPayloadModeSolid[] = "solid";
static const char kPayloadModeChristmas[] = "christmas";
