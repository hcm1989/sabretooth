# AGENTS.md

Sabretooth ESP32-S3. Not Mystique / Magneto / Apocalypse. Do not call it Home Muscle.

- Daniel reviews. Helder flashes. No bot flash or OTA.
- Cite `3141b0b` status and `4f5dee7` relay set|state.
- Prefix `qe/asteroid-m/` only.

## v0.4 gate

- `ENABLE_RELAYS=1` only in env `freenove_esp32_s3_wroom_live16` (live00 removed).
- Live writes require I2C scan ACK (`0x20`–`0x27`). All 16 channels are outputs (`config 0x00,0x00`).
- Polarity correction: idle `0x00,0x00` released; MQTT ON = bit set (HIGH) = coil ON. Prove mosquitto_pub before HA non-invert.
- No new MQTT topics. PCF9535 only. Released latch (0x00,0x00) before config. Write-ACK before latching shadow outs.
