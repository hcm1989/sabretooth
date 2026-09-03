#pragma once

#include <MQTT.h>
#include <WiFi.h>

void mqttStatusBegin(WiFiClient& net);
bool mqttStatusEnsureConnected();
void mqttStatusLoop();
void mqttStatusGracefulOffline();
