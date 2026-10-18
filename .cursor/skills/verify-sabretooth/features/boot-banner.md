# Boot banner

The serial line `sabretooth v<version> Sentinel + live16` prints the PlatformIO build flag `SABRETOOTH_FW_VERSION`. The number is `fw_version` in `platformio.ini`.

## Sub-features

- `banner-matches-flag`. The working tree has one `fw_version`, both envs interpolate it, and `src/main.cpp` prints the macro.
- `past-drift-fails`. Commit `dcfd5beb24195893ce1d412f20ad4b198195e576` still fails the equality check (banner `v0.4`, flag `0.4.1`).

## How to get to it (user POV)

Helder opens the serial monitor after a flash and reads the first banner line. An agent cannot open that port. The host stand-in reads the source that produces the line.

## Driving it with the host checker

Preconditions: repo root, `python3` available, no board required.

- Action: confirm the working tree has a single firmware version. Command: `python3 tools/check_fw_version.py`. Result: stdout contains `via SABRETOOTH_FW_VERSION`, the number matches the `fw_version` line in `platformio.ini`, and the exit code is 0.
- Action: confirm the known bad commit still fails. Command: `python3 tools/check_fw_version.py --rev dcfd5beb24195893ce1d412f20ad4b198195e576`. Result: exit code 1 and stderr contains `banner 0.4 != SABRETOOTH_FW_VERSION 0.4.1`.
- Action: save the working-tree proof. Command: `mkdir -p /tmp/sabretooth-verify-evidence && python3 tools/check_fw_version.py > /tmp/sabretooth-verify-evidence/boot-banner.txt && echo exit:$? >> /tmp/sabretooth-verify-evidence/boot-banner.txt`. Result: the file remains after the command exits.

## Gotchas

- Exit 1 on `dcfd5beb` is the proof that the checker sees the old mistake. It is not a failure of this branch.
- A green host check does not mean the board printed the line. Serial stays unverified without a flash.
- Do not satisfy this feature by editing a second version literal into `src/main.cpp` so it matches. The checker rejects that literal.
