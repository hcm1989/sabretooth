# AGENTS.md

Sabretooth ESP32-S3. Not Mystique / Magneto / Apocalypse. Do not call it Home Muscle.

- Daniel reviews. Helder flashes. No bot flash or OTA.
- Cite `3141b0b` status, `4f5dee7` relays, `d54092c` box IO.
- Prefix `qe/asteroid-m/` only.

## v0.9 gate

- `ENABLE_RELAYS=1` + `ENABLE_BOX_IO=1` only in `freenove_esp32_s3_wroom_live16`.
- Default env both flags 0 (dry + no box IO drive).
- Relays: idle `0x00,0x00` released; MQTT ON = bit set (HIGH) = coil ON; scan gate; write-ACK.
- Box IO: LEDs draft active-HIGH; fans boot 0 %; DHT ~10 s; freeze `@d54092c`.
- No HA / Mystique / Apocalypse / FastLED / version promote in this slice.
