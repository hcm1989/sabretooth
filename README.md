# Sabretooth

QE CyberHome ESP32-S3 firmware. Do not call it Home Muscle.

- Owner: Daniel specifies/designs/reviews. Helder flashes. No bot flash or OTA.
- Cite contract: hcm1989/asteroid-m `contracts/mqtt.md` (status `@3141b0b`, v0.2 dry-run `@4f5dee7`).
- Prefix only: `qe/asteroid-m/`. Do not extend `home/muscle/`.

## Frozen leaves

| Topic | Dir | Payloads | Retain | QoS | Notes |
| --- | --- | --- | --- | --- | --- |
| `qe/asteroid-m/sabretooth/status` | pub | `online` \| `offline` | yes | 1 | birth `online`, LWT `offline` |
| `qe/asteroid-m/sabretooth/relay/{00-15}/set` | sub | `ON` \| `OFF` | no | 1 | exact two-digit channel |
| `qe/asteroid-m/sabretooth/relay/{00-15}/state` | pub | `ON` \| `OFF` | yes | 1 | echo of accepted `set` |

## v0.2 firmware (this branch)

PlatformIO env `freenove_esp32_s3_wroom` (Freenove ESP32-S3 WROOM). WiFi + MQTT. `ENABLE_RELAYS` defaults to `0`: I2C **scan + config read only**, subscribe `set`, update RAM shadow, log `DRY-RUN relay NN`, publish matching `state`, republish all 16 shadow states on MQTT connect. No PCF9535 **config/output writes**, no GPIO2/GPIO48, no OTA.

Broker is the existing Home Assistant MQTT on Magneto. Host/user/password are not in Git.

I2C: SDA=`GPIO8`, SCL=`GPIO9` (Helder silkscreen). Scan `0x20`–`0x27`. Read cmd `0x06` only. Do not write cmd `0x02`/`0x03`/`0x06`/`0x07` while `ENABLE_RELAYS=0`. Coils are active-LOW (unused on the wire in this slice).

### Flash (Helder only)

1. Copy `include/secrets.example.h` to `include/secrets.h` and fill Wi-Fi + Magneto HA MQTT.
2. `pio run -e freenove_esp32_s3_wroom -t upload`
3. Serial `115200`: look for `ENABLE_RELAYS=0`, `i2c …`, `mqtt connected`, `relay shadow republished`.
4. Ready-when:
   - HA sees `online` on the status leaf; unplug USB and HA sees `offline` via LWT.
   - Publish `ON` to `.../relay/00/set` QoS 1 → serial `DRY-RUN relay 00 ON` → retained `ON` on `.../relay/00/state`.
   - Same for `OFF` and channel `15`. Junk payload or `relay/16/set` is logged and does not publish `state`.
   - Reconnect republishes retained shadow states (power-on all `OFF` until sets arrive).

Bots do not flash.

### Out of scope

Live coils, PCF9535 config/output writes, fans, LED, OTA, extra topics, `home/muscle/`, Mystique, cluster, Apocalypse.
