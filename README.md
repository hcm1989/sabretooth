# Sabretooth

QE CyberHome ESP32-S3 firmware. Do not call it Home Muscle.

- Owner: Daniel specifies/designs/reviews. Helder flashes. No bot flash or OTA.
- Cite: `asteroid-m@3141b0b` (status), `@4f5dee7` (relay set|state QoS 1), `@d54092c` (box IO / topics `2f6dc27`).
- Prefix only: `qe/asteroid-m/`. Do not extend `home/muscle/`.

## Frozen leaves

| Topic | Dir | Payloads | Retain | QoS | Notes |
| --- | --- | --- | --- | --- | --- |
| `qe/asteroid-m/sabretooth/status` | pub | `online` \| `offline` | yes | 1 | birth / LWT |
| `qe/asteroid-m/sabretooth/relay/{00-15}/set` | sub | `ON` \| `OFF` | no | 1 | |
| `qe/asteroid-m/sabretooth/relay/{00-15}/state` | pub | `ON` \| `OFF` | yes | 1 | ack = `/state` |
| `qe/asteroid-m/sabretooth/led/{asteroid-m,switchboard,outdoor}/set` | sub | `ON` \| `OFF` | no | 1 | draft active-HIGH |
| `qe/asteroid-m/sabretooth/led/.../state` | pub | `ON` \| `OFF` | yes | 1 | |
| `qe/asteroid-m/sabretooth/fan/{in,out}/set` | sub | `0`–`100` | no | 1 | IRF520 gate PWM |
| `qe/asteroid-m/sabretooth/fan/.../state` | pub | `0`–`100` | yes | 1 | boot `0` |
| `qe/asteroid-m/sabretooth/dht/temperature` | pub | °C | yes | 1 | ~10 s |
| `qe/asteroid-m/sabretooth/dht/humidity` | pub | %RH | yes | 1 | ~10 s |

## v0.9 (this branch)

- **Default env** `freenove_esp32_s3_wroom`: `ENABLE_RELAYS=0` `ENABLE_BOX_IO=0`.
- **Live env** `freenove_esp32_s3_wroom_live16`: `ENABLE_RELAYS=1` `ENABLE_BOX_IO=1`.
- Relays unchanged: idle `0x00,0x00`; MQTT ON = HIGH = coil ON; scan-gated; write-ACK.
- Pins: SDA=8 SCL=9; DHT=`GPIO1`; LEDs=`GPIO2`/`42`/`39`; fans=`GPIO41`/`40` → IRF520 gate (12 V on drain).
- LED active level: **draft active-HIGH** until Helder 1 s blink confirm.
- Fans: LEDC ~25 kHz; boot 0 %; no full-on at boot.
- HA package: **out of scope this slice** (after prove).

### Flash (Helder only)

```bash
pio run -e freenove_esp32_s3_wroom_live16 -t upload
```

Ready-when: boot relays released + LEDs off + fans 0; relay `00`/`01` still click; each LED set ON/OFF; fans 0→50→0; DHT temp/humidity update ~10 s; status LWT clean. No 230 V on fans. Air / 12 V only.

### Out of scope

HA this slice, Mystique, Apocalypse, FastLED effects, system-version promote, bot flash, 230 V fans.
