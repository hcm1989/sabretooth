#pragma once

// Frozen v0.1 leaf. Cite hcm1989/asteroid-m@3141b0b.
// Do not add topics. Do not use home/muscle/.

static const char kStatusTopic[] = "qe/asteroid-m/sabretooth/status";
static const char kPayloadOnline[] = "online";
static const char kPayloadOffline[] = "offline";
static const int kStatusQos = 1;
static const bool kStatusRetain = true;
static const char kMqttClientId[] = "sabretooth";
static const int kMqttKeepAliveSec = 30;
