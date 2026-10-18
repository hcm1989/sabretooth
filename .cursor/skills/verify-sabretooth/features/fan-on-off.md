# Fan ON/OFF

Intake is GPIO40 and exhaust is GPIO41. Payloads are `ON` and `OFF` only. Both boot `OFF`. Topics are `qe/asteroid-m/sabretooth/fan/in` and `fan/out`, each with `/set` and retained `/state`.

## Sub-features

- `boot-off`. Both fans are off after boot.
- `in-on-off`. Intake follows `ON` then `OFF`.
- `out-on-off`. Exhaust follows `ON` then `OFF`.

## How to get to it (user POV)

Helder flashes live16 and publishes `ON` and `OFF` to each fan set topic. The fans are on 5 V. There is no PWM payload.

## Driving it with Helder's bench

Preconditions: Helder has flashed live16 and the fans are on the 5 V drain, not 230 V.

- Action: boot. Result: both fan states retained `OFF`.
- Action: publish `ON` then `OFF` to the intake set topic. Result: the fan runs, then stops, and the retained state matches.
- Action: repeat for exhaust.

If the precondition is unmet, stop. Report failure, reason `live16 flash is not available to agents`.

## Gotchas

- Agents do not publish fan commands and do not flash.
- Payloads are `ON` and `OFF`. A `0`-`100` payload is the old v0.9 contract and is not this feature.
- The host version checker does not drive the fans.
