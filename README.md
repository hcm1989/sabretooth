# Sabretooth

QE CyberHome ESP32-S3 firmware. Do not call it Home Muscle.

- Owner: Daniel specifies/designs/reviews. Helder flashes. No bot flash or OTA.
- Cite: `asteroid-m@3141b0b` (status), `@4f5dee7` (relays), `@c406192` (fan ON/OFF), `@a9bf6e1` (table fix), `@44702c4` (Sentinel freeze).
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
| `.../sentinel/{leaf}` | pub | `ON`\|`OFF` or door `OPEN`\|`CLOSED` | yes | 1 | see v0.13; no `/set` |

## v0.13 Sentinel

Pub-only PCF8575 ×2 inputs. Freeze: `asteroid-m@44702c4`.

- **Bus:** Wire1 SDA=GPIO16 SCL=GPIO17 (relay bus stays Wire GPIO8/9).
- **Chips:** 0x20 (16 bits) + 0x21 (low 8 only; high byte unused — no MQTT).
- **Leaves:** `d1`–`d9`, `kb`, `k1`–`k9`, `id1`, `door`, `cmd-230v`, `manual`, `auto`.
- **Polarity:** active-LOW asserted → `ON`; door asserted → `CLOSED`.
- **QoS 1, retain yes.** Poll ~1 s. Read-only (no PCF8575 writes). Soft-fail if chip missing.
- **Flags:** dry `ENABLE_SENTINEL=0`; live16 `ENABLE_SENTINEL=1`.
- **No HA this slice.** Helder flashes after merge.

### Prove order

1. Boot safe (relays released, strips/fans OFF, status online).
2. Both 8575 ACK on Serial (`0x20` / `0x21`).
3. Toggle inputs → MQTT leaves match ≤1 s (retained).
4. Spot-check relays / LEDs / fans / DHT unchanged.

### Out of scope (v0.13)

HA yaml, Mystique, Magneto HA, Apocalypse, `/set` for sentinel, bot flash, PCF8575 writes.

## v0.9.1 (hardware correction)

- Fan **IN=GPIO40** **OUT=GPIO41**; IRF520 gate; **5 V** on drain; MQTT **ON/OFF** only; boot **OFF**; no PWM.
- Asteroid M GPIO2 FastLED ×41; outdoor GPIO39 FastLED ×131; fill/off only (white). Switchboard GPIO42 single digital.
- live16 relays unchanged. DHT GPIO1 kept.
- Default env both flags 0; live16 `ENABLE_RELAYS=1` `ENABLE_BOX_IO=1`.

### Flash (Helder only)

```bash
pio run -e freenove_esp32_s3_wroom_live16 -t upload
```

Ready-when: boot relays released + strips off + fans OFF; relays 00/01 OK; switchboard; strip fill/off; fans ON/OFF; DHT updates; Sentinel ACK + leaf toggles. No 230 V. No FastLED effects.

### Out of scope

FastLED effects, HA this slice, Mystique, Apocalypse, version promote, bot flash, 230 V fans.