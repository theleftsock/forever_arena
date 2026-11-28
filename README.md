# Forever Arena

A king-of-the-hill auto-battler. Two teams of two pixel-art fighters battle inside a circular arena. The winners stay as champions; a newly generated random team challenges them, forever. A leaderboard tracks the best champions and a loser board records every fallen team.

Runs in any browser, and as custom firmware on the [**GeekMagic SmallTV Ultra**](https://geekmagic.cc) (ESP8266 with a 240×240 screen; [official firmware repository](https://github.com/GeekMagicClock/smalltv-ultra)), installed over Wi-Fi with no hardware flashing.

## Features

- **5 classes:** Warrior, Tank (taunts nearby enemies), Archer, Mage, Healer — each with its own AI behavior.
- **Random characters:** class, 16 attribute points (speed, physical, magic, accuracy) and 3 items (armor, item, weapon) from a 25-item table.
- **Physical and magic damage** (blue / yellow numbers), armor and resistance, hit chance, heals, sudden death after 45 s.
- **Leaderboard and loser board**, saved between sessions.
- **SmallTV Ultra firmware:** the arena on the device screen, a web UI (live view, stats, boards, controls), GIF/JPG upload and display, Wi-Fi setup hotspot, and over-the-air firmware updates.

## Repository layout

| Path | Contents |
|---|---|
| `requirements.md` | Full specification: rules, stats, classes, items, UI, firmware. |
| `browser/` | Browser version: HTML + JavaScript, no build step. |
| `esp/` | SmallTV Ultra firmware (PlatformIO, Arduino framework). |
| `esp/release/` | Prebuilt firmware images ready to upload. |
| `geektv/` | Where to put GeekMagic's stock firmware for restoring the device (not included; see `geektv/README.md`). |
| `tools/` | Setup script, simulations and test harnesses. See `tools/SETUP.md` and `tools/README.md`. |

## Play in a browser

Open `browser/index.html` (home page; the game is `browser/arena.html`, the sprite gallery `browser/sprites.html`). Nothing to install. Boards are stored in the browser's local storage.

## Install on a SmallTV Ultra

### First install, from the stock firmware
1. Connect to the device: join its hotspot (address `192.168.4.1`), or, if it's on your home Wi-Fi, use the IP shown on its screen.
2. Open `http://<device-ip>/update` (e.g. `http://192.168.4.1/update`).
3. Under **Firmware**, choose the newest file in `esp/release/`, click **Update**, and wait about a minute. Do not use the FileSystem option.

The stock firmware's hotspot may turn off a few minutes after power-up; power-cycle the device and upload right away.

### Connect
- **Hotspot (default):** with no saved network the device opens an open hotspot **ForeverArena-XXXX** (name on screen). Join it and browse to `http://192.168.4.1`. It stays on as long as the device is powered.
- **Home Wi-Fi (optional):** choose your network at `http://192.168.4.1/wifi`. The device reboots, joins, and shows its new address on screen; `http://forever-arena.local` also works. If the network is unavailable for 60 s it reopens the hotspot.

### Web interface
| Page | What it does |
|---|---|
| `/` | Live arena view, both teams with stats and items, leaderboard, loser board, log; pause, speed, new teams, clear boards |
| `/images` | Upload `.gif` / `.jpg` files, show one on the screen, delete, back to arena |
| `/wifi` | Join a Wi-Fi network |
| `/update` | Upload a new firmware `.bin` |

Images: best at 240×240. Larger JPGs are scaled down by ½, ¼ or ⅛; larger GIFs are cropped. Animated GIFs loop. Progressive JPGs are not supported.

### Recovery
- **Safe mode:** after more than 3 crashes in a row shortly after boot, the game is skipped and only Wi-Fi, the web UI and `/update` run, so a fixed build can be uploaded.
- **Back to stock:** download the stock firmware from [GeekMagicClock/smalltv-ultra](https://github.com/GeekMagicClock/smalltv-ultra) (developed against [V9.0.50](https://github.com/GeekMagicClock/smalltv-ultra/tree/main/Ultra-V9.0.50)) and upload its `.bin` at `/update`.
- **Blank screen or wrong colors:** Wi-Fi and updates still work. Adjust `TFT_RGB_ORDER` / `TFT_INVERSION_ON` in `esp/platformio.ini`, rebuild, upload.

## Build the firmware

The toolchain is not committed. After cloning:

```sh
sh tools/setup.sh                     # Python venv, PlatformIO toolchain, first build
cd esp && ../tools/.venv/bin/pio run  # later builds
```

Output: `esp/.pio/build/smalltv_ultra/firmware.bin`. Upload it at `http://<device-ip>/update`. Details and prerequisites: `tools/SETUP.md`.

## Development

- Change the browser version first (`browser/`), then port to the firmware (`esp/src/`). Game data lives in `browser/data.js` and `esp/src/data.cpp`; keep them in sync.
- `node tools/sim/balance_sim.js` runs 1,000 headless browser rounds and prints class win rates.
- `sh tools/native/run.sh` runs the firmware's game logic natively; `sh tools/imgtest/run.sh` tests the GIF/JPG viewer.

## Hardware notes

SmallTV Ultra: ESP8266 (ESP-12), 4 MB flash, ST7789 240×240 over SPI (SCLK 14, MOSI 13, DC 0, RST 2, no CS), backlight GPIO 5 active low. The firmware keeps the stock image header and flash layout (DIO, 4 MB, LittleFS at 1 MB) so it installs through the stock update page. Firmware images must stay under ~530 KB for that first install.

## License

Forever Arena is released under the [MIT License](LICENSE).

The prebuilt firmware in `esp/release/` also contains third-party code, downloaded at build time and not stored in this repository:

| Component | License |
|---|---|
| [ESP8266 Arduino core](https://github.com/esp8266/Arduino) | LGPL-2.1 (source and build files to relink are in this repository) |
| [TFT_eSPI](https://github.com/Bodmer/TFT_eSPI) | FreeBSD / MIT (see its `license.txt`) |
| [AnimatedGIF](https://github.com/bitbank2/AnimatedGIF) | Apache-2.0 |
| [TJpg_Decoder](https://github.com/Bodmer/TJpg_Decoder) / TJpgDec by ChaN | BSD-style (see its `license.txt`) |

GeekMagic and SmallTV are trademarks of their owner. This project is not affiliated with GeekMagic. Installing custom firmware is at your own risk.
