# Sabretooth

QE CyberHome ESP32-S3 firmware. Do not call it Home Muscle.

- Owner: Daniel specifies/designs/reviews. Helder flashes. No bot flash or OTA.
- v0.1 only: MQTT status + LWT hello. No PCF9535, relays, fans, LED.
- Cite contract: hcm1989/asteroid-m commit `3141b0b`.
- Frozen leaf: `qe/asteroid-m/sabretooth/status` payloads `online` | `offline`, retain, QoS 1, birth online, LWT offline.
- Prefix only: `qe/asteroid-m/`. Do not extend `home/muscle/`.
