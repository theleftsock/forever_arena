# tools

Development and test helpers. Run everything from the project root.

First-time setup after cloning: `sh tools/setup.sh` (details in `SETUP.md`).

| Path | What | Run |
|---|---|---|
| `.venv/` | Python venv with PlatformIO + Pillow | `tools/.venv/bin/pio ...` |
| `.platformio/` | PlatformIO toolchains/packages (set by `core_dir` in `esp/platformio.ini`) | used automatically |
| `server/serve.js` | Serves `browser/` at http://localhost:8080/ and keeps the boards in `data/boards.json` | `node tools/server/serve.js [port]` |
| `sim/balance_sim.js` | 2×1000 headless rounds of the **browser** game; prints round length and class win % | `node tools/sim/balance_sim.js` |
| `native/` | Compiles the **ESP** game logic natively and runs 1000 rounds | `sh tools/native/run.sh [seed]` |
| `imgtest/` | Runs the ESP GIF/JPG viewer against the real decoders with a fake screen; writes `*.png` results | `sh tools/imgtest/run.sh` |
| `sprites/gen_sprites_h.js` | Regenerates the firmware's `esp/src/sprites.h` from the browser sprite files | `node tools/sprites/gen_sprites_h.js > esp/src/sprites.h` |
| `sprites/preview.py` | Checks `browser/sprites.js` fits the 24 px circle and renders an enlarged preview | `tools/.venv/bin/python tools/sprites/preview.py out.png` |

Build the firmware: `cd esp && ../tools/.venv/bin/pio run`.

`.venv/` and `.platformio/` are git-ignored; delete them any time and rerun `sh tools/setup.sh`.
