#pragma once

// Frozen v0.1 status leaf. Cite hcm1989/asteroid-m@3141b0b.
// Frozen v0.2 dry-run relay leaves. Cite asteroid-m@4f5dee7 (QoS 1; parent fdad781).
// Prefix only: qe/asteroid-m/. Do not extend home/muscle/.
// Do not add topics beyond these frozen leaves.
// Future PCF9535 I2C (unused while ENABLE_RELAYS=0): SDA=GPIO8 SCL=GPIO9.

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

// v0.9 box IO. Cite asteroid-m@d54092c (topics 2f6dc27).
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
