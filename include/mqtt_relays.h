#pragma once

#include <Arduino.h>

void mqttRelaysOnConnected();
void mqttRelaysHandleMessage(String& topic, String& payload);
void mqttRelaysPoll();
