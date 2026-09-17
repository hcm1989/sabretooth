#pragma once

#include <Arduino.h>

// v0.9 box IO. Gated by ENABLE_BOX_IO. Draft LED active-HIGH until Helder blink.
void boxIoBegin();
void boxIoOnConnected();
void boxIoHandleMessage(String& topic, String& payload);
void boxIoPoll();
