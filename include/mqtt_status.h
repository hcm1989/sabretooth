#pragma once

#include <MQTT.h>
#include <WiFi.h>

void mqttStatusBegin(WiFiClient& net);
bool mqttStatusEnsureConnected();
void mqttStatusLoop();
bool mqttPublish(const char* topic, const char* payload, bool retain, int qos);
bool mqttSubscribe(const char* topic, int qos);
bool mqttConnectedNow();
