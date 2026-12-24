# AGENTS.md

Sabretooth ESP32-S3. Not Mystique / Magneto / Apocalypse. Do not call it Home Muscle.

- Daniel reviews. Helder flashes. No bot flash or OTA.
- Cite `3141b0b` status, `4f5dee7` relays, `c406192` fan ON/OFF, `a9bf6e1` table, `44702c4` Sentinel.
- Prefix `qe/asteroid-m/` only.

## v0.13 Sentinel gate

- `ENABLE_SENTINEL=1` only in `freenove_esp32_s3_wroom_live16` (dry = 0).
- Wire1 SDA=16 SCL=17; PCF8575 @ 0x20 + 0x21; read-only; pub-only; no `/set`.
- Door `OPEN`/`CLOSED`; others `ON`/`OFF`; QoS 1 retain; poll ~1 s.
- Silk remap nit remaps P10–P25 only; freeze `44702c4` unchanged.
- Prove: boot safe → both ACK → P00–P07 match → walk P10–P25 vs silk ≤1 s → spot-check relays/LEDs/fans/DHT.
- No HA / Mystique / Apocalypse / bot flash this slice.

## v0.9.1 gate

- `ENABLE_RELAYS=1` + `ENABLE_BOX_IO=1` only in `freenove_esp32_s3_wroom_live16`.
- Fans: IN=40 OUT=41; ON/OFF only; boot OFF; 5 V drain.
- FastLED fill/off asteroid-m×41 + outdoor×131; switchboard digital GPIO42.
- live16 relays + DHT kept. No effects / HA / Mystique / Apocalypse / version promote.

## v0.15 LED mode gate

- Supersedes the v0.9.1 "No effects" line for the two FastLED strips (`asteroid-m` ×41, `outdoor` ×131) only; Switchboard GPIO42 remains untouched.
- Additive leaves `led/{asteroid-m,outdoor}/mode/set|state` (`solid` | `christmas`, QoS 1, retain `mode/state` only, boot default `solid`); all existing leaves frozen.
- `v0.15` heat/fans remain parked. ACL follow-up is a separate slice. No bot flash or OTA.
