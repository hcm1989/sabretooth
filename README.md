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

## v0.3 (this branch)

- **Default env** `freenove_esp32_s3_wroom`: `ENABLE_RELAYS=0` (full dry-run regression).
- **Live env** `freenove_esp32_s3_wroom_live00`: `ENABLE_RELAYS=1` — **relay 00 / P0.0 only** after I2C scan ACK on `0x20`–`0x27`. Channels `01`–`15` stay `DRY-RUN`.
- Active-LOW: ON drives P0.0 LOW. Bring-up: output latches `0xFF,0xFF` then config `0xFE,0xFF`.
- No scan ACK ⇒ even with flag 1, relay 00 stays dry (`I2C not_found; relay 00 stays DRY-RUN`).
- Pins: SDA=`GPIO8` SCL=`GPIO9`.

### Flash (Helder only)

```bash
pio run -e freenove_esp32_s3_wroom_live00 -t upload
```

Ready-when: scan ACK → `LIVE relay 00 armed`; `relay/00/set ON` clicks; `01`/`15` dry only; status LWT still works.

### Out of scope

Live coils on 01–15, fans, LED, OTA, new MQTT topics, Mystique, Apocalypse.
