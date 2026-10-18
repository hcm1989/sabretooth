# Relay ON/OFF

MQTT `ON` energizes a coil and `OFF` releases it. Topics are `qe/asteroid-m/sabretooth/relay/00` through `15`, with `/set` subscribed and `/state` retained. Idle latches are released.

## Sub-features

- `boot-released`. Coils are released before any set.
- `on-clicks`. `ON` to `00`, then `01`, clicks on air.
- `off-opens`. `OFF` releases the same coil.

## How to get to it (user POV)

Helder publishes `ON` and `OFF` to a relay set topic after flashing live16 and listens for the click.

## Driving it with Helder's bench

Preconditions: Helder has flashed live16, relays are on air, and no 230 V load is connected.

- Action: boot and confirm coils released.
- Action: publish `ON` to relay `00` set. Result: click, retained state `ON`.
- Action: publish `OFF` to relay `00` set. Result: release, retained state `OFF`.
- Action: repeat for relay `01`.

If the precondition is unmet, stop. Report failure, reason `live16 flash is not available to agents`.

## Gotchas

- Agents do not publish to the broker and do not flash.
- A write that does not ACK must not publish a new state. The host checker does not exercise that path.
- Do not add relay topics beyond `00`-`15`.
