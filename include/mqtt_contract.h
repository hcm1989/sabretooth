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
