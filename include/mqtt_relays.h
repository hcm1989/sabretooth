#pragma once

#include <Arduino.h>

// Call after i2cScanOnce when ENABLE_RELAYS=1 to arm P0.0 only.
void mqttRelaysBeginLive();
void mqttRelaysOnConnected();
void mqttRelaysHandleMessage(String& topic, String& payload);
void mqttRelaysPoll();
