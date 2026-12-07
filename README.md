# Forever Arena

A king-of-the-hill auto-battler. Two teams of two pixel-art fighters battle inside a circular arena. The winners stay as champions and a new random challenger (sometimes a lone monster) steps in, forever. A leaderboard tracks the best champions and a loser board records every fallen team.

Runs in any browser, and as custom firmware on the [**GeekMagic SmallTV Ultra**](https://geekmagic.cc) (ESP8266 with a 240×240 screen; [official firmware repository](https://github.com/GeekMagicClock/smalltv-ultra)), installed over Wi-Fi with no hardware flashing.

## Features

- **10 hero classes**, each with its own AI (artificial intelligence) behavior: Warrior, Tank, Archer, Mage, Healer, Robot, Skeleton, Skeleton Mage, Necromancer, Summoner.
- **5 monsters** that fight alone, 1.8× hero size, each with one big advantage: Dragon, Minotaur, Golem, Slime, Giant Skull.
- **Summoned creatures:** the Summoner calls small yellow spheres that rush enemies.
- **Random characters:** class, one of up to 4 sprite designs, 24 attribute points and 3 items from a 26-item table.
- **Physical and magic damage** (blue / yellow numbers), armor and resistance, hit chance, heals, life drain, taunts, kiting.
- **Rounds:** sudden death after 45 s, time limit at 120 s.
- **Leaderboard and loser board**, saved between sessions.
- **Title and leaderboard screens:** every 200 rounds the arena pauses for the title screen, then the leaderboard, 10 s each with a countdown and Pause (adjustable in the browser).
- **Browser pages:** home page, arena (with a settings view), and a sprite gallery showing every design enlarged.
- **SmallTV Ultra firmware:** the game on the device screen, a web UI (live view, stats, boards, controls), GIF/JPG upload and display, Wi-Fi setup hotspot, and over-the-air firmware updates.

## How the game works

Numbers below are the browser version's.

### Rounds
1. The champion (green) and challenger (red) spawn on opposite sides: melee units in front, ranged units and healers behind.
2. Units act on their own. A side loses when all its members reach 0 HP (hit points). Summoned creatures don't count.
3. After 45 s **sudden death** starts: damage grows +4% per second and healing is halved.
4. At 120 s the side with the higher average HP % wins.
5. The winner stays as champion. The next challenger is a solo monster 20% of the time, otherwise a new random team of two.

### Damage
- Every attack and every heal rolls to hit first: 50% base + 4% per accuracy point (capped at 98%). A miss shows gray "miss".
- An attack deals a physical part, a magic part, or both, depending on class. Each part: `max(1, power − mitigation × 0.5) × random 0.85–1.15 × sudden-death multiplier`. Armor mitigates physical damage, resistance mitigates magic.
- **Life drain** (Necromancer, Giant Skull): the attacker heals a share of the damage it actually deals.
- Physical damage numbers are blue, magic damage and heals are yellow. Numbers last 3 s and stack up to 3 per character. Melee swings flash a blue ring; arrows are blue, magic orbs yellow.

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
| Robot | Melee | Heavy plating, almost no magic resistance, slow. | 170 | 12 | 1 | 50 | 11 | 0 | 30 | 1.1 |
| Skeleton | Melee | Fast, quick attacks, fragile. | 120 | 8 | 2 | 70 | 12 | 0 | 28 | 0.8 |
| Skeleton Mage | Ranged magic | Keeps 150 px away; longest magic range. | 85 | 4 | 8 | 62 | 0 | 12 | 190 | 1.6 |
| Necromancer | Ranged magic | Keeps 125 px away; heals 35% of the damage it deals. | 95 | 2 | 7 | 58 | 0 | 9 | 160 | 1.5 |
| Summoner | Summoner | Keeps 150 px away and summons a sphere every 4 s (up to 2 at once). At the cap it fires a weak magic orb. Uses the mage sprites. | 95 | 2 | 6 | 60 | 0 | 6 | 170 | 1.6 |

**Summoned spheres** rush the nearest enemy and hit for magic damage (4 + 0.3 × the Summoner's magic). They have 24 HP + the Summoner's magic, last 10 s, and vanish when their Summoner dies. They don't count toward winning and aren't healed.

Every character gets one of the sprite designs for its class at random (four each for the original five classes) and keeps it while it stays champion. All designs are on the sprite gallery page (`browser/sprites.html`).

### Monsters
Monsters fight alone as a one-member challenger named "{name} the {Monster}". They get the 24 random attribute points but no items, and are 1.8× hero size. In a 10,000-round simulation each wins about 40–65% of its fights.

| Monster | Advantage | Behavior | HP | Armor | Res | Speed | Phys | Mag | Range | CD |
|---|---|---|---|---|---|---|---|---|---|---|
| Dragon | High magic damage | Ranged, magic orbs | 260 | 6 | 8 | 55 | 0 | 24 | 170 | 1.4 |
| Minotaur | High physical damage | Melee | 335 | 8 | 4 | 62 | 25 | 0 | 32 | 1.1 |
| Golem | High magic resistance | Melee | 420 | 10 | 24 | 50 | 22 | 0 | 30 | 1.2 |
| Slime | High physical resistance; absorbs summoned spheres (runs over them, takes no damage from them) | Melee, physical and magic damage | 380 | 24 | 6 | 54 | 15.4 | 13 | 30 | 1.1 |
| Giant Skull | Life drain: heals 40% of the damage it deals | Melee, physical and magic damage | 300 | 8 | 8 | 60 | 16 | 8 | 30 | 1.1 |

A monster that wins stays champion like any team, so a monster can face another monster.

### Items
Each hero gets one random armor, one item and one weapon allowed for its class. Effects add to the base stats; Hit is hit chance.

**Weapons**

| Weapon | Classes | Effect |
|---|---|---|
| Longsword | Warrior, Tank, Robot, Skeleton | Phys +4 |
| Greataxe | Warrior | Phys +7, CD +0.2 s |
| Runeblade | Warrior | Phys +2, Mag +4 |
| Mace | Tank, Healer, Robot, Skeleton | Phys +3, Armor +1 |
| Longbow | Archer | Phys +3, Range +30 |
| Crossbow | Archer | Phys +6, CD +0.3 s, Hit +5% |
| Staff | Mage, Healer, Skeleton Mage, Necromancer, Summoner | Mag +4 |
| Wand | Mage, Skeleton Mage, Necromancer, Summoner | Mag +2, CD −0.3 s |
| Holy Symbol | Healer | Heal +6 |

**Armor**

| Armor | Classes | Effect |
|---|---|---|
| Iron Shield | Warrior, Tank, Robot | Armor +5, Speed −8 |
| Warded Shield | Warrior, Tank, Robot | Res +6, Armor +2, Speed −6, 30% less damage from summoned creatures |
| Tower Shield | Tank | Armor +8, HP +30, Speed −14 |
| Chainmail | Warrior, Tank, Robot, Skeleton | Armor +4, Res +1, Speed −4 |
| Leather Armor | Warrior, Archer, Healer, Skeleton | Armor +2, Speed +5 |
| Robe | Mage, Healer, Skeleton Mage, Necromancer, Summoner | Res +3, Mag +1 |
| Blessed Robe | Healer | Res +2, Heal range +30, Heal CD −0.2 s |
| Elven Cloak | Archer, Mage, Skeleton Mage, Summoner | Hit +6%, Speed +6 |

**Items**

| Item | Classes | Effect |
|---|---|---|
| Swift Boots | All | Speed +10 |
| Vital Amulet | All | HP +25 |
| Warding Charm | All | Res +3, Armor +1 |
| Ring of Power | Warrior, Tank, Archer, Robot, Skeleton | Phys +3 |
| Arcane Orb | Mage, Healer, Warrior, Skeleton Mage, Necromancer, Summoner | Mag +3 |
| Eagle Eye | Archer, Mage, Warrior, Skeleton Mage | Hit +8% |
| Quickdraw Quiver | Archer | CD −0.15 s |
| Prayer Beads | Healer | Heal +4, Heal CD −0.1 s |
| War Horn | Tank | Taunt radius +40, HP +10 |

### Boards
- **Leaderboard:** a team is added when it wins and its win count updates with each further win. Top 15 shown next to the arena (browser keeps the top 50 by default, device 20); the reigning champion is marked ★.
- **Loser board:** every losing team, with its wins, who beat it and the round. Browser keeps the last 100 by default, device 20.
- **Boards view (browser):** the arena's **Boards** button shows the full leaderboard and loser board. Click a leaderboard team to see each character's class, items, points and stats, saved with the team.

### Title and leaderboard screens
- **Browser:** after every round whose number is a multiple of the "title screen every N rounds" setting (default 200), the arena pauses and shows the home page with a countdown (default 10 s). Then a full-window leaderboard (top 15) shows for the same countdown, and the next battle starts. Both screens have Pause; Enter the Arena skips ahead. Opening the home page on its own counts down the same way into the arena.
- **SmallTV Ultra:** after every 200th round the screen shows the title with five random sprites, then leaderboard ranks 1–10, then ranks 11–20 (skipped with 10 or fewer teams), 10 s each. Each team shows its name, wins, and members with their classes. Pause on the controls page holds the countdown.

### Settings (browser)
Open with the arena's **Settings** button or the home page's **Settings** link (`arena.html#settings`):
- Title screen every N rounds (default 200; 0 turns it off) and the countdown length (default 10 s, 1–300).
- Leaderboard size (default 50) and loser board size (default 100).
- Clear Leaderboard, Clear Loser Board.
- Download boards.json, Load boards.json.
- Reset Round Counter (the next battle is round 1).

Settings and boards are saved in the browser's local storage. With the local server (below) the boards and round count are also saved permanently in `data/boards.json`. The settings and boards views are part of the arena page because Firefox gives each local file its own storage.

### Browser and firmware versions
Firmware 0.4.0 runs the same game as the browser: all classes, monsters, items and numbers above. The browser alone has the home page, sprite gallery, settings view and adjustable break timing; the device uses 200 rounds and 10 s. Anything listed under **Unreleased** in [`CHANGELOG.md`](CHANGELOG.md) is browser-only until the next firmware release.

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

Two ways to run it. Both play the same game; they differ in where the boards are saved.

### Option 1: open the files (boards saved in the browser)
1. Open `browser/index.html` in Chrome, Firefox or Safari (double-click it, or drag it into a browser window).
2. The home page counts down into the arena (`browser/arena.html`).

Boards and settings are kept in that browser's local storage. Clearing the browser's data erases them, and each browser has its own copy.

### Option 2: local server (boards saved permanently in `data/boards.json`)
Needs [Node.js](https://nodejs.org/) 16 or newer (`node --version` to check; on a Mac `brew install node`). No packages to install.

1. Open a terminal in the repository folder and start the server:
   ```sh
   cd forever_arena
   node tools/server/serve.js
   ```
   It prints `Forever Arena: http://localhost:8080/  (boards: data/boards.json)`.
2. Open http://localhost:8080/ in any browser.
3. Leave the terminal open while you play. Stop the server with Ctrl+C.

Another port: `node tools/server/serve.js 9000`, then open http://localhost:9000/.

The leaderboard, loser board and round count are written to `data/boards.json` after every round and loaded from it on start, so they survive clearing the browser and are shared by every browser on this computer. Several arena windows can be open at once, even in different browsers: each checks the file every 3 seconds and takes newer boards, and Clear, Reset Round Counter, board sizes and Load apply to all of them. Settings (Arena → Settings → Boards file) shows whether the file is being saved. The server only answers this computer (`127.0.0.1`), not the network. `data/` is git-ignored.

**Bring boards over from Option 1:** browser storage for a file and for `localhost` are separate, so boards don't carry over on their own. In the file version open Settings → Download boards.json; then on http://localhost:8080/ open Settings → Load boards.json and pick that file. It is saved to `data/boards.json` right away.

**Back up or move boards:** copy `data/boards.json`, or use Download boards.json. To start over, stop the server and delete `data/boards.json` (or use Clear Leaderboard / Clear Loser Board / Reset Round Counter in Settings).

The home page's title font loads from Google Fonts; offline it falls back to a plain serif.

## Install on a SmallTV Ultra

### First install, from the stock firmware
1. Connect to the device: join the stock hotspot **GIFTV** (address `192.168.4.1`), or, if it's on your home Wi-Fi, use the IP shown on its screen.
2. Open `http://<device-ip>/update` (e.g. `http://192.168.4.1/update`).
3. Under **Firmware**, choose the newest file in `esp/release/`, click **Update**, and wait about a minute. Do not use the FileSystem option.
4. The device reboots and shows **Forever Arena** with its version, then its hotspot name **ForeverArena-XXXX**. Join that network and open `http://192.168.4.1`.

Optional: check the file before uploading. `md5 esp/release/forever-arena-v0.4.5.bin` (macOS) or `md5sum …` (Linux) should match the MD5 listed for that version in [`CHANGELOG.md`](CHANGELOG.md).

The stock firmware's hotspot may turn off a few minutes after power-up; power-cycle the device and upload right away.

### Update an installed Forever Arena
Join the device's network, open `http://<device-ip>/update`, and upload the newer `.bin` from `esp/release/`. The boards and uploaded images are kept; the round count starts over at 1 on the first boot of a new version. The running version is shown on the web page (`/`) and at the bottom right of the device screen, next to the arena circle.

### Connect
- **Hotspot (default):** with no saved network the device opens an open hotspot **ForeverArena-XXXX** (name on screen). Join it and browse to `http://192.168.4.1`. It stays on as long as the device is powered.
- **Home Wi-Fi (optional):** choose your network at `http://192.168.4.1/wifi`. The device reboots, joins, and shows its new address on screen; `http://forever-arena.local` also works. If the network is unavailable for 60 s it reopens the hotspot.

### Web interface
| Page | What it does |
|---|---|
| `/` | Controls: firmware version, round, champion; pause, speed, new teams, clear boards; links to the other pages |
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
