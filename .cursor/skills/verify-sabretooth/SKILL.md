---
name: verify-sabretooth
description: Host-side checks for Sabretooth ESP32-S3 firmware (boot version, MQTT contract files). Use before claiming a firmware slice is ready. Does not flash, open a serial port, or talk to a broker.
---

# Verify Sabretooth

Sabretooth is ESP32-S3 firmware. The user-visible surfaces are the serial boot banner and retained MQTT leaves under `qe/asteroid-m/sabretooth/`. Helder flashes hardware. This skill does not.

The host checker is a stand-in for the serial banner. It reads `platformio.ini` and `src/main.cpp`. It does not boot a board. Serial text, GPIO, and MQTT traffic stay unverified until Helder flashes `freenove_esp32_s3_wroom_live16` and reads them himself.

## Launch

There is no process to start. From the repo root:

```bash
python3 tools/check_fw_version.py
```

Ready means that command prints `fw_version <value> via SABRETOOTH_FW_VERSION` and exits 0. `<value>` is the single `fw_version` line in `platformio.ini`.

Do not run `pio run -t upload`, `esptool`, or `pio device monitor`. Do not open `/dev/tty*`. Do not publish or subscribe on a broker.

Teardown is not required. The checker does not leave a process.

## Doctor

Run this before a drive. All three commands are read-only.

```bash
git status --short --include/secrets.h platformio.ini src/main.cpp
git check-ignore -q include/secrets.h; echo secrets_ignored:$?
python3 tools/check_fw_version.py
```

Worth driving when `include/secrets.h` is ignored or absent, the checker exits 0, and the worktree is the branch under review. A missing PlatformIO toolchain does not fail the doctor. This skill does not compile or flash.

`python3 tools/check_fw_version.py --rev <sha>` answers a different question. It checks a past commit for banner drift. Exit 1 on `dcfd5beb24195893ce1d412f20ad4b198195e576` is the expected result for that sha, not a broken tree.

## Drive

The harness is `python3 tools/check_fw_version.py`.

Drive the boot-banner feature in `features/boot-banner.md`. That is the only feature this skill can execute. The other feature files name bench steps Helder runs after a flash. An agent run stops at the unmet precondition and records the failure. It does not flash to satisfy the precondition.

## Evidence

Write the transcript to `/tmp/sabretooth-verify-evidence/boot-banner.txt`.

```bash
mkdir -p /tmp/sabretooth-verify-evidence
python3 tools/check_fw_version.py > /tmp/sabretooth-verify-evidence/boot-banner.txt
echo exit:$? >> /tmp/sabretooth-verify-evidence/boot-banner.txt
```

The proof is the command, the printed `fw_version` line, and exit 0. That shows the banner string is the build flag. It does not show a serial capture.

## Cleanup

The checker starts nothing. Do not kill processes by name. Leave `/tmp/sabretooth-verify-evidence/` in place.

## Helpers

`tools/check_fw_version.py` is the checker. Run it as `python3 tools/check_fw_version.py` from the repo root. Optional past-commit form: `python3 tools/check_fw_version.py --rev <full-sha>`.
