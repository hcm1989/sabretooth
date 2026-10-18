#!/usr/bin/env python3
"""Compare the boot banner with SABRETOOTH_FW_VERSION.

Default mode checks the working tree. The banner must print the macro, and
platformio.ini must define that macro from one fw_version value.

--rev SHA checks that commit out of git. A numeric banner must equal the
build flag. dcfd5beb fails that check. The banner there is v0.4 and the
flag is 0.4.1.
"""

import argparse
import re
import subprocess
import sys

INI = "platformio.ini"
MAIN = "src/main.cpp"
FLAG_LITERAL = re.compile(r'SABRETOOTH_FW_VERSION=\\"([0-9]+(?:\.[0-9]+)*)\\"')
FLAG_INTERP = '-DSABRETOOTH_FW_VERSION=\\"${sabretooth.fw_version}\\"'
FW_KEY = re.compile(r"(?m)^fw_version\s*=\s*([0-9]+(?:\.[0-9]+)*)\s*$")
BANNER = re.compile(r"sabretooth v([0-9]+(?:\.[0-9]+)*)")


def norm(version):
    parts = [int(p) for p in version.split(".")]
    while len(parts) < 3:
        parts.append(0)
    return tuple(parts[:3])


def load(path, rev):
    if rev:
        return subprocess.check_output(
            ["git", "show", f"{rev}:{path}"], text=True
        )
    with open(path, encoding="utf-8") as handle:
        return handle.read()


def fail(message):
    print(f"check_fw_version: {message}", file=sys.stderr)
    return 1


def check_historical(ini, main):
    flags = FLAG_LITERAL.findall(ini)
    if not flags:
        return fail("no SABRETOOTH_FW_VERSION literal in platformio.ini")
    distinct = {norm(v) for v in flags}
    if len(distinct) != 1:
        return fail(f"build flags disagree: {flags}")
    banners = BANNER.findall(main)
    if not banners:
        if "SABRETOOTH_FW_VERSION" in main:
            print("check_fw_version: banner uses SABRETOOTH_FW_VERSION")
            return 0
        return fail("boot banner has no version")
    banner_set = {norm(v) for v in banners}
    if banner_set != distinct:
        fw = ".".join(str(p) for p in next(iter(distinct)))
        shown = ", ".join(banners)
        return fail(f"banner {shown} != SABRETOOTH_FW_VERSION {fw}")
    print("check_fw_version: banner matches SABRETOOTH_FW_VERSION")
    return 0


def check_tree(ini, main):
    keys = FW_KEY.findall(ini)
    if len(keys) != 1:
        return fail(f"want one fw_version line, found {keys}")
    if FLAG_LITERAL.findall(ini):
        return fail("platformio.ini still hardcodes SABRETOOTH_FW_VERSION")
    if ini.count(FLAG_INTERP) != 2:
        return fail("both envs must interpolate ${sabretooth.fw_version}")
    if re.search(r"Sabretooth v[0-9]", ini):
        return fail("platformio.ini comment repeats a version literal")
    if "SABRETOOTH_FW_VERSION" not in main:
        return fail("src/main.cpp does not print SABRETOOTH_FW_VERSION")
    banners = BANNER.findall(main)
    if banners:
        return fail(f"src/main.cpp still has a banner literal: {banners}")
    print(f"check_fw_version: fw_version {keys[0]} via SABRETOOTH_FW_VERSION")
    return 0


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--rev",
        help="git commit to check (equality). Omit to check the working tree.",
    )
    args = parser.parse_args()
    try:
        ini = load(INI, args.rev)
        src = load(MAIN, args.rev)
    except subprocess.CalledProcessError as exc:
        return fail(f"git show failed: {exc}")
    if args.rev:
        print(f"check_fw_version: rev {args.rev}", flush=True)
        return check_historical(ini, src)
    return check_tree(ini, src)


if __name__ == "__main__":
    sys.exit(main())
