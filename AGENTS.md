# AGENTS.md

Sabretooth ESP32-S3. Not Mystique / Magneto / Apocalypse. Do not call it Home Muscle.

- Daniel reviews. Helder flashes. No bot flash or OTA.
- Cite `3141b0b` status and `4f5dee7` relay set|state.
- Prefix `qe/asteroid-m/` only.

## v0.3 gate

- `ENABLE_RELAYS=1` only in env `freenove_esp32_s3_wroom_live00`.
- Live writes require I2C scan ACK. Only P0.0 (MQTT `00`) is configured as output.
- `01`–`15` stay dry-run. No new MQTT topics.
- Active-LOW. OFF latch before config. No 857x drivers.
