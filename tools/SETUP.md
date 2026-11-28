# Development environment setup

The build environment is not committed (it is ~500 MB and machine-specific). Recreate it after cloning.

## Prerequisites

| Tool | Used for | Tested with | Install (macOS) |
|---|---|---|---|
| Python 3.9+ | venv for PlatformIO and Pillow | 3.12.1 | python.org or `brew install python` |
| C/C++ compiler + zlib | `tools/native`, `tools/imgtest` | Apple clang 21 | `xcode-select --install` |
| Node.js | `tools/sim/balance_sim.js` | 24.16 | nodejs.org or `brew install node` |

Only Python is needed to build the firmware. The browser game needs nothing (open `browser/index.html`).

## Quick setup

From the project root:

```sh
sh tools/setup.sh
```

## Manual setup

```sh
# 1. Python venv with pinned packages (tools/requirements.txt)
python3 -m venv tools/.venv
tools/.venv/bin/pip install -r tools/requirements.txt

# 2. Toolchain + libraries + first build.
#    esp/platformio.ini sets core_dir = ../tools/.platformio, so the ESP8266 toolchain (~500 MB)
#    downloads into tools/.platformio, not ~/.platformio. Libraries go to esp/.pio/libdeps.
cd esp && ../tools/.venv/bin/pio run && cd ..
```

The firmware is at `esp/.pio/build/smalltv_ultra/firmware.bin`. To publish a version, copy it to `esp/release/forever-arena-v<version>.bin` (version is `FW_VERSION` in `esp/src/config.h`).

## What gets created (all git-ignored)

| Path | Contents | Recreated by |
|---|---|---|
| `tools/.venv/` | Python venv | step 1 |
| `tools/.platformio/` | ESP8266 toolchain, framework, PlatformIO packages | step 2 |
| `esp/.pio/` | Build output and downloaded libraries (TFT_eSPI, AnimatedGIF, TJpg_Decoder) | step 2 |
| `tools/native/sim`, `tools/imgtest/imgtest`, `*.o`, `*.png` | Test binaries and output images | running the tools |

Library and platform versions are pinned in `esp/platformio.ini`, so a fresh setup builds the same firmware.

## Verify

```sh
node tools/sim/balance_sim.js     # browser balance: class win % should be roughly 40–60
sh tools/native/run.sh            # ESP game logic: same kind of output
sh tools/imgtest/run.sh           # needs step 2 (uses esp/.pio/libdeps); bars.jpg and anim.gif OK
```

## Reset

Delete `tools/.venv`, `tools/.platformio` and `esp/.pio`, then run setup again.
