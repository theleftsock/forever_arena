#!/bin/sh
# Recreate the local development environment (see tools/SETUP.md).
# Usage, from the project root:  sh tools/setup.sh
set -e
ROOT=$(cd "$(dirname "$0")/.." && pwd)
cd "$ROOT"

echo "==> Python venv: tools/.venv"
python3 -m venv tools/.venv
tools/.venv/bin/pip install --upgrade pip >/dev/null
tools/.venv/bin/pip install -r tools/requirements.txt

echo "==> PlatformIO toolchain + libraries (tools/.platformio, esp/.pio) and first firmware build"
(cd esp && ../tools/.venv/bin/pio run)

echo "==> Checks"
command -v node >/dev/null && node tools/sim/balance_sim.js | head -1 || echo "node not found: tools/sim/balance_sim.js unavailable"
command -v c++ >/dev/null && sh tools/native/run.sh 1 | head -1 || echo "c++ not found: tools/native and tools/imgtest unavailable"

echo "Done. Firmware: esp/.pio/build/smalltv_ultra/firmware.bin"
