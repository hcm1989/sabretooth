#pragma once

#include <Arduino.h>

// v0.9 box IO (hw correction). Gated by ENABLE_BOX_IO.
// Fans ON/OFF; FastLED fill/off asteroid-m + outdoor; switchboard digital.
void boxIoBegin();
void boxIoOnConnected();
void boxIoHandleMessage(String& topic, String& payload);
void boxIoPoll();
