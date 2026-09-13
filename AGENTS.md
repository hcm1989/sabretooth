# AGENTS.md

QE CyberHome ESP32-S3 firmware for Sabretooth. Not Mystique, Magneto, or Apocalypse. Do not call it Home Muscle.

- Owner: Daniel specifies/designs/reviews. Helder flashes. No bot flash or OTA.
- Prefix only: `qe/asteroid-m/`. Do not extend `home/muscle/`.
- Cite: asteroid-m status `@3141b0b`; v0.2 dry-run `contracts/mqtt.md` `@fdad781`.

## Frozen leaves

| Topic | Payloads | Retain | QoS |
| --- | --- | --- | --- |
| `qe/asteroid-m/sabretooth/status` | `online` \| `offline` | yes | 1 |
| `qe/asteroid-m/sabretooth/relay/{00-15}/set` | `ON` \| `OFF` | no | 1 |
| `qe/asteroid-m/sabretooth/relay/{00-15}/state` | `ON` \| `OFF` | yes | 1 |

Status birth `online`, LWT `offline`. Channel IDs are exactly `00`–`15`.

## ENABLE_RELAYS

Defaults to `0` in `platformio.ini`. Dry-run: subscribe `set`, log, publish matching `state`. Do not talk to PCF9535 / I2C. Do not use SDA/SCL. `ENABLE_RELAYS=1` (live coils) is not implemented and must not compile.

## PCF9535 (later, not this slice)

- PCF9535 only, not PCF857x.
- I2C pins: SDA=`GPIO8`, SCL=`GPIO9`. Do not `Wire.begin`, `pinMode`, or otherwise use these pins while `ENABLE_RELAYS=0`.
- Coils are active-LOW: logical MQTT `ON` would drive the expander pin LOW to energize the coil; `OFF` would drive it HIGH.
- v0.2 dry-run publishes logical `ON`/`OFF` on `/state`. Do not invert MQTT payloads. Do not write config/output registers.

## Hard stops

- Do not add fans, LED, OTA, extra MQTT topics, or `home/muscle/`.
- Do not invent Mystique / Magneto / Apocalypse firmware here.
- Secrets stay out of Git (`include/secrets.h`).
- Bots do not flash.
