#pragma once

// Copy this file to include/secrets.h (gitignored). Helder fills at flash time.
// Existing Home Assistant MQTT on Magneto. No new broker.

#define WIFI_SSID "YOUR_SSID"
#define WIFI_PASSWORD "YOUR_PASSWORD"
#define MQTT_HOST "MAGNETO_HA_IP"
#define MQTT_PORT 1883
// v1.23: own Mosquitto login (create it with mosquitto_passwd / add-on logins).
// Empty MQTT_USER = anonymous (legacy; refused once allow_anonymous false).
#define MQTT_USER "sabretooth"
#define MQTT_PASSWORD "CHANGE_ME"
