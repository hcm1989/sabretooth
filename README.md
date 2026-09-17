# Sabretooth

QE CyberHome ESP32-S3 firmware. Do not call it Home Muscle.

- Owner: Daniel specifies/designs/reviews. Helder flashes. No bot flash or OTA.
- Cite: `asteroid-m@3141b0b` (status), `@4f5dee7` (relays), `@c406192` (fan ON/OFF), `@a9bf6e1` (table fix).
- Prefix only: `qe/asteroid-m/`. Do not extend `home/muscle/`.

## Frozen leaves

| Topic | Dir | Payloads | Retain | QoS | Notes |
| --- | --- | --- | --- | --- | --- |
| `.../status` | pub | `online` \| `offline` | yes | 1 | birth / LWT |
| `.../relay/{00-15}/set` | sub | `ON` \| `OFF` | no | 1 | |
| `.../relay/{00-15}/state` | pub | `ON` \| `OFF` | yes | 1 | |
| `.../led/asteroid-m/set\|state` | both | `ON` \| `OFF` | state yes | 1 | FastLED ×41 fill white / clear |
| `.../led/switchboard/set\|state` | both | `ON` \| `OFF` | state yes | 1 | single digital |
| `.../led/outdoor/set\|state` | both | `ON` \| `OFF` | state yes | 1 | FastLED ×131 fill white / clear |
| `.../fan/in/set\|state` | both | `ON` \| `OFF` | state yes | 1 | GPIO40; boot OFF |
| `.../fan/out/set\|state` | both | `ON` \| `OFF` | state yes | 1 | GPIO41; boot OFF |
| `.../dht/temperature` | pub | °C | yes | 1 | ~10 s; first defer ~2 s |
| `.../dht/humidity` | pub | %RH | yes | 1 | |

## v0.9.1 (hardware correction)

- Fan **IN=GPIO40** **OUT=GPIO41**; IRF520 gate; **5 V** on drain; MQTT **ON/OFF** only; boot **OFF**; no PWM.
- Asteroid M GPIO2 FastLED ×41; outdoor GPIO39 FastLED ×131; fill/off only (white). Switchboard GPIO42 single digital.
- live16 relays unchanged. DHT GPIO1 kept.
- Default env both flags 0; live16 `ENABLE_RELAYS=1` `ENABLE_BOX_IO=1`.

### Flash (Helder only)

```bash
pio run -e freenove_esp32_s3_wroom_live16 -t upload
```

Ready-when: boot relays released + strips off + fans OFF; relays 00/01 OK; switchboard; strip fill/off; fans ON/OFF; DHT updates. No 230 V. No FastLED effects.

### Out of scope

FastLED effects, HA this slice, Mystique, Apocalypse, version promote, bot flash, 230 V fans.
