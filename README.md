# Sabretooth

QE CyberHome ESP32-S3 firmware. Do not call it Home Muscle.

- Owner: Daniel specifies/designs/reviews. Helder flashes. No bot flash or OTA.
- Cite: `asteroid-m@3141b0b` (status), `@4f5dee7` (relay set|state QoS 1).
- Prefix only: `qe/asteroid-m/`. Do not extend `home/muscle/`.

## Frozen leaves

| Topic | Dir | Payloads | Retain | QoS | Notes |
| --- | --- | --- | --- | --- | --- |
| `qe/asteroid-m/sabretooth/status` | pub | `online` \| `offline` | yes | 1 | birth / LWT |
| `qe/asteroid-m/sabretooth/relay/{00-15}/set` | sub | `ON` \| `OFF` | no | 1 | |
| `qe/asteroid-m/sabretooth/relay/{00-15}/state` | pub | `ON` \| `OFF` | yes | 1 | ack = `/state` |

## v0.4 (this branch)

- **Default env** `freenove_esp32_s3_wroom`: `ENABLE_RELAYS=0` (full dry-run regression).
- **Live env** `freenove_esp32_s3_wroom_live16`: `ENABLE_RELAYS=1` — relays **00–15** after I2C scan ACK on `0x20`–`0x27`.
- Polarity: MQTT `ON` = coil energized = active-LOW bit clear (same as proven live00). Do not double-invert in HA.
- Bring-up: output latches `0xFF,0xFF` then config `0x00,0x00` (all outputs). Latch `out0`/`out1` only after I2C write ACK.
- No scan ACK ⇒ even with flag 1, all channels stay dry.
- Pins: SDA=`GPIO8` SCL=`GPIO9`. PCF9535 only (not PCF857x).

### Flash (Helder only)

```bash
pio run -e freenove_esp32_s3_wroom_live16 -t upload
```

Ready-when: scan ACK → `LIVE relays 00-15 armed`; prove HA/MQTT On/Off matches click on `00` first, then `01`, air only; stop if mapping wrong; no 230 V until then. Status LWT still works.

### Out of scope

Fans, LED, OTA, new MQTT topics, Mystique, Apocalypse, system-version promote.

