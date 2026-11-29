# Forever Arena

A king-of-the-hill auto-battler. Two teams of two pixel-art fighters battle inside a circular arena. The winners stay as champions and a new random challenger (sometimes a lone monster) steps in, forever. A leaderboard tracks the best champions and a loser board records every fallen team.

Runs in any browser, and as custom firmware on the [**GeekMagic SmallTV Ultra**](https://geekmagic.cc) (ESP8266 with a 240×240 screen; [official firmware repository](https://github.com/GeekMagicClock/smalltv-ultra)), installed over Wi-Fi with no hardware flashing.

## Features

- **5 hero classes**, each with its own AI (artificial intelligence) behavior: Warrior, Tank, Archer, Mage, Healer.
- **4 monsters** that fight alone, 1.8× hero size, each with one big advantage: Dragon, Minotaur, Golem, Slime.
- **Random characters:** class, one of 4 sprite designs, 24 attribute points and 3 items from a 25-item table.
- **Physical and magic damage** (blue / yellow numbers), armor and resistance, hit chance, heals, taunts, kiting.
- **Rounds:** sudden death after 45 s, time limit at 120 s.
- **Leaderboard and loser board**, saved between sessions.
- **Browser pages:** home page, arena, and a sprite gallery showing every design enlarged.
- **SmallTV Ultra firmware:** the same game on the device screen, a web UI (live view, stats, boards, controls), GIF/JPG upload and display, Wi-Fi setup hotspot, and over-the-air firmware updates.

## How the game works

### Rounds
1. The champion (green) and challenger (red) spawn on opposite sides: melee units in front, ranged units and healers behind.
2. Units act on their own. A side loses when all its units reach 0 HP (hit points).
3. After 45 s **sudden death** starts: damage grows +4% per second and healing is halved.
4. At 120 s the side with the higher average HP % wins.
5. The winner stays as champion. The next challenger is a solo monster 20% of the time, otherwise a new random team of two.

### Damage
- Every attack and every heal rolls to hit first: 50% base + 4% per accuracy point (capped at 98%). A miss shows gray "miss".
- An attack deals a physical part, a magic part, or both, depending on class. Each part: `max(1, power − mitigation × 0.5) × random 0.85–1.15 × sudden-death multiplier`. Armor mitigates physical damage, resistance mitigates magic.
- Physical damage numbers are blue, magic damage and heals are yellow. Melee swings flash a blue ring; arrows are blue, magic orbs yellow.

### Attributes
Each character gets **24 points**, dealt one at a time at random across four attributes:

| Attribute | Per point |
|---|---|
| Speed (SPD) | +4 px/s movement |
| Physical (PHY) | +1.5 physical power |
| Magic (MAG) | +1.5 magic power and healing |
| Accuracy (ACC) | +4% hit chance |

### Classes
Base stats before attribute points and items. Range and speed are in arena pixels (the arena is 592 px across); cooldown (CD) is seconds between attacks.

| Class | Role | Behavior | HP | Armor | Res | Speed | Phys | Mag | Range | CD |
|---|---|---|---|---|---|---|---|---|---|---|
| Warrior | Melee | Attacks the nearest enemy (or a taunting tank). Physical damage plus a little magic. | 140 | 6 | 3 | 58 | 10 | 2 | 30 | 1.0 |
| Tank | Protector | Attacks whoever threatens its most-injured ally. Enemies within 110 px must target it (taunt, dashed ring). | 180 | 10 | 8 | 50 | 6 | 2 | 30 | 1.2 |
| Archer | Ranged physical | Keeps 150 px away, backs off when enemies close in, fires homing arrows. | 105 | 3 | 2 | 66 | 12 | 0 | 200 | 1.2 |
| Mage | Ranged magic | Keeps 140 px away, fires homing magic orbs. Fragile. | 80 | 1 | 6 | 60 | 0 | 11 | 180 | 1.6 |
| Healer | Support | Heals the most-injured ally (including itself) every 1.28 s; otherwise stands behind its partner. Weak melee. | 100 | 3 | 5 | 62 | 3 | 4 | 30 | 1.4 |

Every character gets one of four sprite designs for its class at random and keeps it while it stays champion. All designs are on the sprite gallery page (`browser/sprites.html`).

### Monsters
Monsters fight alone as a one-member challenger named "{name} the {Monster}". They get the 24 random attribute points but no items, and are 1.8× hero size. Each is tuned to win about half its fights against a random team of two.

| Monster | Advantage | Behavior | HP | Armor | Res | Speed | Phys | Mag | Range | CD |
|---|---|---|---|---|---|---|---|---|---|---|
| Dragon | High magic damage | Ranged, magic orbs | 260 | 6 | 8 | 55 | 0 | 21 | 170 | 1.4 |
| Minotaur | High physical damage | Melee | 335 | 8 | 4 | 62 | 22 | 0 | 32 | 1.1 |
| Golem | High magic resistance | Melee | 420 | 10 | 24 | 50 | 19 | 0 | 30 | 1.2 |
| Slime | High physical resistance | Melee, physical and magic damage | 380 | 24 | 6 | 54 | 12 | 11 | 30 | 1.1 |

A monster that wins stays champion like any team, so a monster can face another monster.

### Items
Each hero gets one random armor, one item and one weapon allowed for its class. Effects add to the base stats; Hit is hit chance.

**Weapons**

| Weapon | Classes | Effect |
|---|---|---|
| Longsword | Warrior, Tank | Phys +4 |
| Greataxe | Warrior | Phys +7, CD +0.2 s |
| Runeblade | Warrior | Phys +2, Mag +4 |
| Mace | Tank, Healer | Phys +3, Armor +1 |
| Longbow | Archer | Phys +3, Range +30 |
| Crossbow | Archer | Phys +6, CD +0.3 s, Hit +5% |
| Staff | Mage, Healer | Mag +4 |
| Wand | Mage | Mag +2, CD −0.3 s |
| Holy Symbol | Healer | Heal +6 |

**Armor**

| Armor | Classes | Effect |
|---|---|---|
| Iron Shield | Warrior, Tank | Armor +5, Speed −8 |
| Tower Shield | Tank | Armor +8, HP +30, Speed −14 |
| Chainmail | Warrior, Tank | Armor +4, Res +1, Speed −4 |
| Leather Armor | Warrior, Archer, Healer | Armor +2, Speed +5 |
| Robe | Mage, Healer | Res +3, Mag +1 |
| Blessed Robe | Healer | Res +2, Heal range +30, Heal CD −0.2 s |
| Elven Cloak | Archer, Mage | Hit +6%, Speed +6 |

**Items**

| Item | Classes | Effect |
|---|---|---|
| Swift Boots | All | Speed +10 |
| Vital Amulet | All | HP +25 |
| Warding Charm | All | Res +3, Armor +1 |
| Ring of Power | Warrior, Tank, Archer | Phys +3 |
| Arcane Orb | Mage, Healer, Warrior | Mag +3 |
| Eagle Eye | Archer, Mage, Warrior | Hit +8% |
| Quickdraw Quiver | Archer | CD −0.15 s |
| Prayer Beads | Healer | Heal +4, Heal CD −0.1 s |
| War Horn | Tank | Taunt radius +40, HP +10 |

### Boards
- **Leaderboard:** a team is added when it wins and its win count updates with each further win. Top 15 shown (browser keeps 50, device 20); the reigning champion is marked ★.
- **Loser board:** every losing team, with its wins, who beat it and the round. Browser keeps 25, device 20.

Full rules and numbers: [`requirements.md`](requirements.md). Changes by version: [`CHANGELOG.md`](CHANGELOG.md).

## Repository layout

| Path | Contents |
|---|---|
| `requirements.md` | Full specification: rules, stats, classes, monsters, items, UI, firmware. |
| `CHANGELOG.md` | Changes by version. |
| `browser/` | Browser version: HTML + JavaScript, no build step. |
| `esp/` | SmallTV Ultra firmware (PlatformIO, Arduino framework). |
| `esp/release/` | Prebuilt firmware images ready to upload. |
| `geektv/` | Where to put GeekMagic's stock firmware for restoring the device (not included; see `geektv/README.md`). |
| `tools/` | Setup script, simulations, test harnesses and the sprite generator. See `tools/SETUP.md` and `tools/README.md`. |

## Play in a browser

Open `browser/index.html` (home page; the game is `browser/arena.html`, the sprite gallery `browser/sprites.html`). Nothing to install. Boards are stored in the browser's local storage.

## Install on a SmallTV Ultra

### First install, from the stock firmware
1. Connect to the device: join the stock hotspot **GIFTV** (address `192.168.4.1`), or, if it's on your home Wi-Fi, use the IP shown on its screen.
2. Open `http://<device-ip>/update` (e.g. `http://192.168.4.1/update`).
3. Under **Firmware**, choose the newest file in `esp/release/`, click **Update**, and wait about a minute. Do not use the FileSystem option.
4. The device reboots and shows **Forever Arena** with its version, then its hotspot name **ForeverArena-XXXX**. Join that network and open `http://192.168.4.1`.

Optional: check the file before uploading. `md5 esp/release/forever-arena-v0.3.0.bin` (macOS) or `md5sum …` (Linux) should match the MD5 listed for that version in [`CHANGELOG.md`](CHANGELOG.md).

The stock firmware's hotspot may turn off a few minutes after power-up; power-cycle the device and upload right away.

### Update an installed Forever Arena
Join the device's network, open `http://<device-ip>/update`, and upload the newer `.bin` from `esp/release/`. The boards and uploaded images are kept. The running version is shown under the arena on the web page.

### Connect
- **Hotspot (default):** with no saved network the device opens an open hotspot **ForeverArena-XXXX** (name on screen). Join it and browse to `http://192.168.4.1`. It stays on as long as the device is powered.
- **Home Wi-Fi (optional):** choose your network at `http://192.168.4.1/wifi`. The device reboots, joins, and shows its new address on screen; `http://forever-arena.local` also works. If the network is unavailable for 60 s it reopens the hotspot.

### Web interface
| Page | What it does |
|---|---|
| `/` | Live arena view, both teams (or the monster) with stats and items, leaderboard, loser board, log; pause, speed, new teams, clear boards |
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
- Sprites: edit `browser/sprites.js` / `browser/sprite-variants.js`, then regenerate the firmware copy with `node tools/sprites/gen_sprites_h.js > esp/src/sprites.h`.
- `node tools/sim/balance_sim.js` runs 1,000 headless browser rounds and prints class win rates, then each monster's win rate against 400 fresh teams.
- `sh tools/native/run.sh` does the same with the firmware's game logic compiled natively; `sh tools/imgtest/run.sh` tests the GIF/JPG viewer.
- Each release `.bin` gets a new `FW_VERSION` (`esp/src/config.h`) and a `CHANGELOG.md` entry.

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
