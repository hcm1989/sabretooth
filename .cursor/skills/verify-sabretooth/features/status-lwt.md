# Status and LWT

The board publishes retained `online` on connect and the broker publishes retained `offline` as the will when the session drops. The topic is `qe/asteroid-m/sabretooth/status`. QoS 1.

## Sub-features

- `birth-online`. Connect publishes `online`.
- `lwt-offline`. An unplugged board becomes `offline` without a graceful publish.

## How to get to it (user POV)

Helder flashes `freenove_esp32_s3_wroom_live16`, watches serial for `mqtt connected`, and subscribes to `qe/asteroid-m/sabretooth/status`.

## Driving it with Helder's bench

Preconditions: Helder has flashed the build under test, the board is on the bench network, and a broker session exists that Helder opened. An agent run does not have this precondition.

- Action: read retained status after connect. The bench subscriber prints `online`.
- Action: unplug USB. The bench subscriber prints `offline`.

If the precondition is unmet, stop. Report failure, reason `live16 flash and broker session are not available to agents`.

## Gotchas

- Agents do not flash, do not open a serial port, and do not subscribe on the broker.
- Do not invent a topic outside `qe/asteroid-m/`.
- Passing `tools/check_fw_version.py` does not prove this feature.
