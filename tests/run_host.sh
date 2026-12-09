#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Changed for Star Distroyer by Joakim (joakimskurk), 2026-11; README.md lists the changes.
# Run firmware/src/stardistroyer.c on this computer (tests/host.c): build/host/dinghy.wav and the screens as PNG.
#   tests/run_host.sh [script]               your own script (tests/host.c says what a line can do)
#   BOARD=smk37 tests/run_host.sh [script]   the SMK-37 build (velocity, pads, faders, wheels, outer keys)
set -e
cd "$(dirname "$0")/.."
mkdir -p build/host
N=stardistroyer; D=
if [ "${BOARD:-fm1}" = smk37 ]; then N=stardistroyer-smk37; D=-DBOARD_SMK37=1; fi
D="$D ${HOST_DEFS:-}"                            # (e.g. HOST_DEFS=-DSD_HELP_MS=0: no page's first line)
cc -O2 -Wall -Wno-unused-function -DDINGHY_HOST $D -DAPP_VER="\"${APP_VER:-dev}\"" -Ifirmware/hal -Ifirmware/src -Ifirmware/gen -o build/host/$N firmware/src/stardistroyer.c
build/host/$N build/host/$N ${1:+"$1"}
python3 - "$N" <<'PY'
import sys
from pathlib import Path
from PIL import Image
for p in sorted(Path("build/host").glob(sys.argv[1] + "-*.ppm")):
    Image.open(p).resize((480, 480), Image.NEAREST).save(p.with_suffix(".png"))
    p.unlink()
    print("screen ->", p.with_suffix(".png"))
PY
