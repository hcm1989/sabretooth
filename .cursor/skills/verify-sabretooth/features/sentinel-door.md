# Sentinel door

Door input P24 publishes retained `OPEN` or `CLOSED` on `qe/asteroid-m/sabretooth/sentinel/door`. Asserted (active-LOW) is `OPEN`. There is no door `/set` topic. Other sentinel leaves publish `ON` or `OFF`.

## Sub-features

- `door-open`. Physical open publishes `OPEN`.
- `door-closed`. Physical closed publishes `CLOSED`.
- `no-set`. Nothing subscribes to a sentinel set topic.

## How to get to it (user POV)

Helder flashes live16, confirms serial `0x20` and `0x21` ACK, and moves the door while watching the retained door leaf.

## Driving it with Helder's bench

Preconditions: Helder has flashed live16 and both PCF8575 chips ACK on the bench.

- Action: open the door. Result: retained payload `OPEN` within about 1 s.
- Action: close the door. Result: retained payload `CLOSED`.

If the precondition is unmet, stop. Report failure, reason `live16 flash and the door switch are not available to agents`.

## Gotchas

- Agents do not flash and do not open a serial port to watch the ACK line.
- The silk map for P10-P25 is the table in `src/sentinel.cpp`. Do not retype it into a second table and call this feature passed.
- Passing the version checker does not prove door polarity.
