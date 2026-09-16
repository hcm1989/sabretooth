#pragma once

#include <Arduino.h>

// Call after i2cScanOnce when ENABLE_RELAYS=1 to arm relays 00–15.
void mqttRelaysBeginLive();
void mqttRelaysOnConnected();
void mqttRelaysHandleMessage(String& topic, String& payload);
void mqttRelaysPoll();
