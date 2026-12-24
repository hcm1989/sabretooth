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
| `.../led/asteroid-m/mode/set\|state` | both | `solid` \| `christmas` | state yes | 1 | v0.15 additive LED mode; default `solid` |
| `.../led/outdoor/mode/set\|state` | both | `solid` \| `christmas` | state yes | 1 | v0.15 additive LED mode; default `solid` |
| `.../fan/in/set\|state` | both | `ON` \| `OFF` | state yes | 1 | GPIO40; boot OFF |
| `.../fan/out/set\|state` | both | `ON` \| `OFF` | state yes | 1 | GPIO41; boot OFF |
| `.../dht/temperature` | pub | °C | yes | 1 | ~10 s; first defer ~2 s |
| `.../dht/humidity` | pub | %RH | yes | 1 | |
| `.../sentinel/{leaf}` | pub | `ON`\|`OFF` or door `OPEN`\|`CLOSED` | yes | 1 | see v0.13; no `/set` |

## v0.15 Cyber-Holiday LED mode

Paper: v1.113 Sabretooth Christmas LED effect (Cyber-Holiday) r1 (Helder ACCEPT with Q1–Q5 defaults; Teca review ACCEPT WITH NITS). Firmware `0.15.0`. `v0.15` heat/fans remain parked and untouched.

- **Additive leaves only:** `qe/asteroid-m/sabretooth/led/{asteroid-m,outdoor}/mode/set|state` (`solid` | `christmas`, exact lowercase, QoS 1, retain `mode/state` only, boot default `solid`, preserved across MQTT reconnects). All existing leaves (`led/.../set|state` `ON`|`OFF`, relays, switchboard GPIO42, fans, DHT, Sentinel) remain 100% frozen.
- **Non-blocking Cyber-Holiday effect:** pure integer FastLED animation (`30 ms` frame pacing, ~33.3 FPS, zero `delay()`, zero heap/String, `750 ms` fade-in): crimson/emerald-cyan aurora wave, warm-gold and ice-white comet pulses with exponential trails, and crystalline starlight micro-shimmer. Asteroid M (×41) echoes Outdoor (×131) on one shared frame clock. `FastLED.setBrightness(128)` unchanged; modelled peak `6,935 mW` vs `18,902 mW` solid white.
- **Deferred publish:** `mode/state` is published from `boxIoPoll()` (before the DHT early-return check), never inside the MQTT message callback, and seeded on boot/reconnect outside the connect burst.
- **ACL follow-up required:** under ACL `2ecd121c`, single-level `+` in `led/+/set|state` does not match `led/.../mode/set|state`. A separate 6-line Mosquitto ACL follow-up slice (applied by Helder) is needed before HA can publish `mode/set`.
- **Flash (Helder only):** build a private uncommitted `0.14.0` rollback `.bin` first; flashing reboots the board and writes all relays OFF (v0.14 churn paper r7 §5.1). Plan the K2 Sentinel hand-switch restore before flashing `pio run -e freenove_esp32_s3_wroom_live16 -t upload`.

## v0.14 Wi-Fi churn fix

Paper: Sabretooth v0.14 Wi-Fi churn fix r3 (Helder ACCEPT; DHT QoS 0 = NO). Firmware `0.14.0`. No topic, payload, retain, QoS, LWT, relay or `ENABLE_*` change.

- `WiFi.setSleep(false)` right after `WiFi.mode(WIFI_STA)` (modem sleep delayed PUBACK/PINGRESP past the 1 s default timeout).
- `mqtt.setTimeout(5000)` in `connectMqtt()` (lwIP's first retransmission is at 3 s).
- Serial only: banner prints `SABRETOOTH_FW_VERSION`; `reset reason=NAME(n)` at boot, repeated as `mqtt connected boot_reset=NAME(n) up=Ns`; `mqtt lost`, `mqtt connect failed` and `mqtt burst failed` lines carry named `err=`/`rc=`, `wifi=` (`WiFi.status()`), `rssi=` and `up=`; `wifi lost status=… rssi=… up=…` on a Wi-Fi drop. The password is never printed.

**Flash (Helder only)** after the paper's gates: `pio run -e freenove_esp32_s3_wroom_live16 -t upload`, then `pio device monitor -b 115200`. A reboot writes all relays off at boot (unchanged); see the paper §5 before flashing.

## v1.23 MQTT auth (own Mosquitto user)

Sabretooth logs in to Mosquitto with its own username + password instead of anonymous. No topic, payload, retain, QoS, LWT, relay or `ENABLE_*` change; firmware version string unchanged (`0.13.0`). Paper: v1.23 safety housekeeping §7 step 1 (users first, ACL later).

**Credentials** live only in the gitignored `include/secrets.h` (never commit it):

1. On the broker, create the user (plain Mosquitto: `sudo mosquitto_passwd /etc/mosquitto/passwd sabretooth` then restart; HA add-on: add `sabretooth` under `logins` and restart).
2. `cp include/secrets.example.h include/secrets.h` (if not there yet) and set `MQTT_USER "sabretooth"` and `MQTT_PASSWORD "<password>"` next to WiFi / `MQTT_HOST`.
3. There is no anonymous fallback: a missing `MQTT_USER`/`MQTT_PASSWORD` fails the build with `#error`, an empty one with `static_assert`.

**Flash (Helder only):** `pio run -e freenove_esp32_s3_wroom_live16 -t upload`, then `pio device monitor -b 115200`.

**Verify:**

- Serial: `mqtt auth: user=sabretooth`, then `mqtt connected`.
- Broker log (`journalctl -u mosquitto` or the add-on log): `New client connected ... as sabretooth (... u'sabretooth')`.
- `mosquitto_sub -h 192.168.68.109 -u <user> -P '…' -t 'qe/asteroid-m/sabretooth/#' -v`: `status online` and the relay / sentinel / LED / fan / DHT leaves exactly as before.
- Negative: a wrong password build is refused; serial repeats `mqtt connect failed rc=5 err=… user=sabretooth` (rc 4 = bad user/pass on some brokers) every 3 s with `mqtt retry`, and nothing else changes. Reflash the right password.

## v0.13 Sentinel

Pub-only PCF8575 ×2 inputs. Freeze: `asteroid-m@44702c4` unchanged (same 24 MQTT leaves/payloads; no new topics).

Silk remap nit 2026-09-21: P10–P25 remapped to board silk; P00–P07 unchanged.

- **Bus:** Wire1 SDA=GPIO16 SCL=GPIO17 (relay bus stays Wire GPIO8/9).
- **Chips:** 0x20 (16 bits) + 0x21 (low 8 only; high byte unused — no MQTT).
- **Leaves:** `d1`–`d9`, `kb`, `k1`–`k9`, `id1`, `door`, `cmd-230v`, `manual`, `auto`.
- **Polarity:** active-LOW asserted → `ON`; door asserted → `OPEN` (bench invert 2026-09-21).
- **QoS 1, retain yes.** Poll ~1 s. Read-only (no PCF8575 writes). Soft-fail if chip missing.
- **Flags:** dry `ENABLE_SENTINEL=0`; live16 `ENABLE_SENTINEL=1`.
- **No HA this slice.** Helder flashes after merge.

### Bit → leaf map (silk remap nit)

| Pin | Bit | Leaf |
| --- | --- | --- |
| P00 | A0 | d1 |
| P01 | A1 | d2 |
| P02 | A2 | d3 |
| P03 | A3 | d4 |
| P04 | A4 | kb |
| P05 | A5 | d5 |
| P06 | A6 | d6 |
| P07 | A7 | d7 |
| P10 | A8 | k6 |
| P11 | A9 | k5 |
| P12 | A10 | k4 |
| P13 | A11 | k3 |
| P14 | A12 | k2 |
| P15 | A13 | k1 |
| P16 | A14 | d9 |
| P17 | A15 | d8 |
| P18 | B0 | k7 |
| P19 | B1 | k8 |
| P20 | B2 | k9 |
| P21 | B3 | auto |
| P22 | B4 | manual |
| P23 | B5 | cmd-230v |
| P24 | B6 | door |
| P25 | B7 | id1 |

### Prove order

1. Boot safe (relays released, strips/fans OFF, status online).
2. Both 8575 ACK on Serial (`0x20` / `0x21`).
3. P00–P07 still match proven map.
4. Walk P10–P25 vs silk ≤1 s (retained).
5. Spot-check relays / LEDs / fans / DHT unchanged.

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