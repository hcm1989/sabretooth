# Sabretooth

QE CyberHome ESP32-S3 firmware. Do not call it Home Muscle.

- Owner: Daniel specifies/designs/reviews. Helder flashes. No bot flash or OTA.
- Cite contract: hcm1989/asteroid-m `contracts/mqtt.md` (status `@3141b0b`, v0.2 dry-run `@fdad781`).
- Prefix only: `qe/asteroid-m/`. Do not extend `home/muscle/`.

## Frozen leaves

| Topic | Dir | Payloads | Retain | QoS | Notes |
| --- | --- | --- | --- | --- | --- |
| `qe/asteroid-m/sabretooth/status` | pub | `online` \| `offline` | yes | 1 | birth `online`, LWT `offline` |
| `qe/asteroid-m/sabretooth/relay/{00-15}/set` | sub | `ON` \| `OFF` | no | 1 | exact two-digit channel |
| `qe/asteroid-m/sabretooth/relay/{00-15}/state` | pub | `ON` \| `OFF` | yes | 1 | echo of accepted `set` |

## v0.2 firmware (this branch)

PlatformIO env `freenove_esp32_s3_wroom` (Freenove ESP32-S3 WROOM). WiFi + MQTT. `ENABLE_RELAYS` defaults to `0`: subscribe `set`, log the command, publish matching `state`. No I2C, no PCF9535 register writes, no GPIO8/GPIO9 (SDA/SCL), no GPIO2/GPIO48, no OTA.

Broker is the existing Home Assistant MQTT on Magneto. Host/user/password are not in Git.

Later I/O (not this slice): PCF9535 only, not PCF857x. SDA=`GPIO8`, SCL=`GPIO9` — do not use these pins while `ENABLE_RELAYS=0`. Coils are active-LOW.

### Flash (Helder only)

1. Copy `include/secrets.example.h` to `include/secrets.h` and fill Wi-Fi + Magneto HA MQTT.
2. `pio run -e freenove_esp32_s3_wroom -t upload`
3. Serial `115200`: look for `mqtt connected` and `ENABLE_RELAYS=0`.
4. Ready-when:
   - HA sees `online` on the status leaf; unplug USB and HA sees `offline` via LWT.
   - Publish `ON` to `.../relay/00/set` QoS 1 → serial `relay set 00 ON` → retained `ON` on `.../relay/00/state`.
   - Same for `OFF` and channel `15`. Junk payload or `relay/16/set` is logged and does not publish `state`.

Bots do not flash.

### Out of scope

Live coils, PCF9535 I2C writes, fans, LED, OTA, extra topics, `home/muscle/`, Mystique, cluster, Apocalypse.
