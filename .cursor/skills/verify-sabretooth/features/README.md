# Sabretooth verification map

This directory is the maintained source for verifying Sabretooth. Read the index before driving, then use the matching feature file.

## Baseline preconditions

- The working tree is the branch under review, at the repo root.
- `python3` is on `PATH`.
- `include/secrets.h` is gitignored and is not required for the host checker.
- No board is attached for an agent run. Helder flashes. Agents do not.

## Driving conventions

- Start with `python3 tools/check_fw_version.py` unless the feature file says the bench precondition is unmet.
- Treat commands as literal.
- Do not flash, do not open a serial port, and do not contact a broker.
- A feature whose precondition is a flashed live16 board reports failure. Do not replace it with a different path and call it passed.

## Proof and skip reporting

- Capture the command, stdout, and exit code.
- Host proof for the boot banner is `/tmp/sabretooth-verify-evidence/boot-banner.txt`.
- Bench features stay unverified when the flash precondition is unmet. Record the unmet precondition. Do not mark them passed via the host checker.

## Feature entry contract

Each feature file starts with an H1 and one paragraph, then four H2 sections. `Sub-features`, `How to get to it (user POV)`, `Driving it with the host checker` or `Driving it with Helder's bench`, and `Gotchas`.

## Features

- [Boot banner](./boot-banner.md) is the host check that the serial banner string is `SABRETOOTH_FW_VERSION`.
- [Status and LWT](./status-lwt.md) is the retained `status` leaf. Bench only.
- [Relay ON/OFF](./relay-on-off.md) is coils 00-15. Bench only.
- [Sentinel door](./sentinel-door.md) is door `OPEN`/`CLOSED`. Bench only.
- [Fan ON/OFF](./fan-on-off.md) is the intake and exhaust fans. Bench only.
