# AGENTS.md

QE CyberHome ESP32-S3 firmware for Sabretooth. Not Mystique, Magneto, or Apocalypse. Do not call it Home Muscle.

- Owner: Daniel specifies/designs/reviews. Helder flashes. No bot flash or OTA.
- Prefix only: `qe/asteroid-m/`. Do not extend `home/muscle/`.
- Cite: asteroid-m status `@3141b0b`; v0.2 dry-run `@4f5dee7` (parent `fdad781`).

## Frozen leaves

| Topic | Payloads | Retain | QoS |
| --- | --- | --- | --- |
| `qe/asteroid-m/sabretooth/status` | `online` \| `offline` | yes | 1 |
| `qe/asteroid-m/sabretooth/relay/{00-15}/set` | `ON` \| `OFF` | no | 1 |
| `qe/asteroid-m/sabretooth/relay/{00-15}/state` | `ON` \| `OFF` | yes | 1 |

Status birth `online`, LWT `offline`. Channel IDs are exactly `00`–`15`.

## ENABLE_RELAYS

Defaults to `0` in `platformio.ini`. Dry-run: I2C scan + config read; subscribe `set`; RAM shadow; log `DRY-RUN relay NN`; publish `/state`; republish shadow on connect. Do **not** write PCF9535 config/output registers. `ENABLE_RELAYS=1` must not compile.

## PCF9535 (this slice = scan only)

- PCF9535 / PCA9535 map only, not PCF857x.
- I2C pins: SDA=`GPIO8`, SCL=`GPIO9`. `Wire.begin` + scan `0x20`–`0x27` + read cmd `0x06` allowed at 0.
- Forbidden at 0: writes to cmd `0x02`/`0x03`/`0x06`/`0x07`.
- Coils are active-LOW (unused on the wire here). MQTT `/state` is logical `ON`/`OFF`.

## Hard stops

- Do not add fans, LED, OTA, extra MQTT topics, or `home/muscle/`.
- Do not invent Mystique / Magneto / Apocalypse firmware here.
- Secrets stay out of Git (`include/secrets.h`).
- Bots do not flash.
