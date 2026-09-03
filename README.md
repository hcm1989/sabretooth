# Sabretooth

QE CyberHome ESP32-S3 firmware. Do not call it Home Muscle.

- Owner: Daniel specifies/designs/reviews. Helder flashes. No bot flash or OTA.
- v0.1 only: MQTT status + LWT hello. No PCF9535, relays, fans, LED.
- Cite contract: hcm1989/asteroid-m commit `3141b0b`.
- Frozen leaf: `qe/asteroid-m/sabretooth/status` payloads `online` | `offline`, retain, QoS 1, birth online, LWT offline.
- Prefix only: `qe/asteroid-m/`. Do not extend `home/muscle/`.

## v0.1 firmware (this branch)

PlatformIO env `freenove_esp32_s3_wroom` (Freenove ESP32-S3 WROOM). WiFi + MQTT client only. Subscribe: nothing. No I2C, no GPIO2/GPIO48, no OTA.

Broker is the existing Home Assistant MQTT on Magneto. Host/user/password are not in Git.

### Flash (Helder only)

1. Copy `include/secrets.example.h` to `include/secrets.h` and fill Wi-Fi + Magneto HA MQTT.
2. `pio run -e freenove_esp32_s3_wroom -t upload`
3. Serial `115200`: look for `mqtt connected`.
4. Ready-when: HA sees `online` on the frozen leaf; unplug USB and HA sees `offline` via LWT.

Bots do not flash.

### Out of scope

PCF9535, relays, fans, LED, extra topics, `home/muscle/`, Mystique, cluster, Apocalypse, v0.2.
