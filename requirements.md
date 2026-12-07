# Forever Arena — Requirements

## 1. Overview
A browser-based auto-battler. Two teams of two sprites fight inside a circular arena. Units are controlled by AI (artificial intelligence) behaviors determined by their class. The arena runs forever in king-of-the-hill format: the winning team stays and faces a newly generated random challenger team.

## 2. Tech Stack
Two targets share the same rules and data: a browser version and ESP8266 firmware (§14).

Browser:
- HTML5 (HyperText Markup Language) + Canvas 2D API for rendering.
- Plain JavaScript (ES2020), no framework, no build step.
- Classic `<script>` tags (not ES modules) so the pages run from `file://` with a double-click.
- Browser `localStorage` for leaderboard / loser board persistence; permanently in `data/boards.json` when served by `tools/server/serve.js`.
- No external dependencies.

## 3. Arena
- R-1: White background.
- R-2: Arena is a circle drawn with a black line, centered in the canvas.
- R-3: Units cannot leave the circle; positions are clamped to `arenaRadius - unitRadius`.
- R-4: Units cannot overlap; overlapping units are pushed apart each frame.

## 4. Teams & Rounds
- R-5: Exactly 2 teams per round, 2 units each, except a monster, which fights solo (§8.2). Side 0 = Champion (green), side 1 = Challenger (red).
- R-6: Teams spawn on opposite sides; melee/tank units in front, ranged/healer behind.
- R-7: A team loses when all its units have 0 HP (hit points).
- R-8: Winning team stays as Champion. After a short intermission the losing team is replaced by a new random challenger: a solo monster with chance `MONSTER_CHANCE` (20%), otherwise a team of two. A winning monster stays as Champion like any team. All units start each round at full HP.
- R-9: Sudden death after 45 s: damage multiplier grows +4%/s, healing is halved.
- R-10: Time limit 120 s: team with higher average HP % wins (average, so a solo monster compares fairly with a team of two).
- R-11: "New Teams" button generates two fresh random teams (boards are kept).

## 5. Random Generation
- R-12: Team name = "The {adjective} {noun}". Character name = random syllable pair.
- R-13: Each character gets a random class (uniform over the 10 hero classes: Warrior, Tank, Archer, Mage, Healer, Robot, Skeleton, Skeleton Mage, Summoner, Necromancer; monsters and summoned spheres are never rolled for teams). Class, monster and item numbers: `browser/data.js` and the README tables.
- R-14: Each character gets **24 attribute points** randomly distributed (one at a time, uniform) across: `speed`, `phys`, `mag`, `acc`.
- R-15: Each character gets 1 random armor, 1 random item and 1 random weapon from items allowed for its class (see §9).

## 6. Stats

### 6.1 Attributes (from the 24 points)
| Attribute | Per point | Effect |
|---|---|---|
| `speed` | +4 px/s | Movement speed |
| `phys` | +1.5 | Physical damage power |
| `mag` | +1.5 | Magic damage power and heal power |
| `acc` | +4% | Hit chance (base 50%, clamped 5–98%) |

### 6.2 Derived stats
Final stat = class base + attribute points × per-point value + item modifiers.

| Stat | Applies to | Meaning |
|---|---|---|
| `maxHp` | all | Maximum hit points. Unit dies at 0. |
| `armor` | all | Subtracts `armor × 0.5` from each physical damage component. |
| `res` | all | Resistance. Subtracts `res × 0.5` from each magic damage component. |
| `speed` | all | Movement in px/s. |
| `phys` | all | Physical power. Multiplied by class `scaling.phys` per attack. |
| `mag` | all | Magic power. Multiplied by class `scaling.mag` per attack; also boosts heals. |
| `hit` | all | Chance an attack or heal lands. Base 50% + 4%/acc point + item bonuses, clamped 5–98%. |
| `range` | all | Max attack distance, center to center, px. Melee = 30. |
| `attackCd` | all | Seconds between attacks (cooldown). Min 0.3. |
| `healBase` | healer | Flat HP restored per heal before `mag` bonus. |
| `healScale` | healer | HP added per point of `mag` on each heal. |
| `healRange` | healer | Max distance to heal target, px. |
| `healCd` | healer | Seconds between heals; separate from `attackCd`. |
| `preferredDist` | archer, mage | Distance kept from target. Backs away when target is closer than 75% of this. |
| `kiteSpeedMult` | archer, mage | Speed multiplier while backing away (0.6) so melee can catch kiters. |
| `tauntRadius` | tank | Enemies within this many px must target the tank. |

## 7. Damage
- R-16: Two damage types: **physical** (mitigated by `armor`) and **magic** (mitigated by `res`).
- R-17: Every attack (physical, magic, melee, ranged) and every heal does one hit roll against `hit`. Miss → gray "miss" text, cooldown still consumed.
- R-18: On hit, each class deals a physical and/or magic component: `power = stat × classScaling[type]`. Components with power < 1 are skipped.
- R-19: Component damage = `max(1, power − mitigation × 0.5) × random(0.85, 1.15) × suddenDeathMult`, rounded.
- R-20: Heal = `(healBase + mag × healScale) × random(0.9, 1.1) × healMult`, capped at `maxHp`. Heals roll against `hit` like attacks; a missed heal shows gray "miss" and still uses `healCd`. Dead units cannot be healed.

### 7.1 Colors
| Effect | Color |
|---|---|
| Physical damage | Blue `#1f6fe0` |
| Magic damage | Yellow `#e6b800` |
| Healing (number + beam) | Yellow `#e6b800`, shown with `+` |
| Miss | Gray |

Floating numbers have a black outline for contrast on white.

## 8. Classes
| Class | Glyph | Role | Damage scaling | Behavior |
|---|---|---|---|---|
| Warrior | W | Melee | phys 1.0, mag 0.25 | Attacks nearest enemy (or taunting tank). |
| Tank | T | Melee protector | phys 0.8, mag 0.2 | High HP/armor. Attacks the enemy closest to its most-injured ally. Taunt: enemies within `tauntRadius` must target the tank. |
| Archer | A | Ranged physical | phys 1.0 | Keeps `preferredDist`, kites when enemies close in, fires homing arrows. |
| Mage | M | Ranged magic | mag 1.32 | Same movement as archer, fires homing magic orbs. Low HP, high res. |
| Healer | H | Support | phys 0.3, mag 0.4 | Heals the most-injured ally (incl. self). When nobody is hurt, stands behind a non-healer ally; if none, fights. Weak melee self-defense. |

### 8.1 Class base stats
Values before attribute points and items.

| Class | maxHp | armor | res | speed | phys | mag | range | attackCd | Class-specific |
|---|---|---|---|---|---|---|---|---|---|
| Warrior | 140 | 6 | 3 | 58 | 10 | 2 | 30 | 1.0 | — |
| Tank | 180 | 10 | 8 | 50 | 6 | 2 | 30 | 1.2 | tauntRadius 110 |
| Archer | 105 | 3 | 2 | 66 | 12 | 0 | 200 | 1.2 | preferredDist 150, kiteSpeedMult 0.6 |
| Mage | 80 | 1 | 6 | 60 | 0 | 11 | 180 | 1.6 | preferredDist 140, kiteSpeedMult 0.6 |
| Healer | 100 | 3 | 5 | 62 | 3 | 4 | 30 | 1.4 | healBase 12, healScale 0.9, healRange 130, healCd 1.28 |

### 8.2 Monsters
- R-13a: Monsters (`monster: true` in `CLASSES`) fight alone as a one-member challenger team named "{name} the {Monster}". They get the normal random attribute points but no items. Sprites in `SPRITE_MONSTERS` (`sprites.js`). Monsters are `MONSTER_SIZE` (1.8×) bigger: sprite 34.6×43.2 px, collision radius 21.6 px, HP bar 57.6 px wide. Attack ranges are measured between the units' edges as if both were hero-sized (center distance minus each unit's extra radius), so melee contact works the same.
- R-13b: Each monster has one standout stat and roughly double a hero's HP, tuned so each wins about 45–55% against a random team of two (`tools/sim/balance_sim.js`).

| Monster | Advantage | Behavior | maxHp | armor | res | speed | phys | mag | range | attackCd | Scaling |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Dragon | High magic damage | Ranged (orb), preferredDist 120 | 260 | 6 | 8 | 55 | 0 | 21 | 170 | 1.4 | mag 1.3 |
| Minotaur | High physical damage | Melee | 335 | 8 | 4 | 62 | 22 | 0 | 32 | 1.1 | phys 1.1 |
| Golem | High magic resistance | Melee | 420 | 10 | 24 | 50 | 19 | 0 | 30 | 1.2 | phys 1.0 |
| Slime | High physical resistance | Melee | 380 | 24 | 6 | 54 | 12 | 11 | 30 | 1.1 | phys 0.7, mag 0.6 |

## 9. Equipment
- R-21: Exactly 3 slots: `armor`, `item`, `weapon`. One random item per slot, chosen from items allowed for the character's class.
- R-22: Each item has a name, slot, allowed classes, and additive stat modifiers (may be negative). `hit` modifiers are fractions (0.05 = +5% hit chance).
- R-23: Items are defined in a data table (`data.js`), separate from logic.
- R-23a: Every class has at least one item available in every slot.

### 9.1 Weapons
| Item | Classes | Modifiers |
|---|---|---|
| Longsword | Warrior, Tank | phys +4 |
| Greataxe | Warrior | phys +7, attackCd +0.2 |
| Runeblade | Warrior | phys +2, mag +4 |
| Mace | Tank, Healer | phys +3, armor +1 |
| Longbow | Archer | phys +3, range +30 |
| Crossbow | Archer | phys +6, attackCd +0.3, hit +5% |
| Staff | Mage, Healer | mag +4 |
| Wand | Mage | mag +2, attackCd −0.3 |
| Holy Symbol | Healer | healBase +6 |

### 9.2 Armor
| Item | Classes | Modifiers |
|---|---|---|
| Iron Shield | Warrior, Tank | armor +5, speed −8 |
| Tower Shield | Tank | armor +8, maxHp +30, speed −14 |
| Chainmail | Warrior, Tank | armor +4, res +1, speed −4 |
| Leather Armor | Warrior, Archer, Healer | armor +2, speed +5 |
| Robe | Mage, Healer | res +3, mag +1 |
| Blessed Robe | Healer | res +2, healRange +30, healCd −0.2 |
| Elven Cloak | Archer, Mage | hit +6%, speed +6 |

### 9.3 Items
| Item | Classes | Modifiers |
|---|---|---|
| Swift Boots | All | speed +10 |
| Vital Amulet | All | maxHp +25 |
| Warding Charm | All | res +3, armor +1 |
| Ring of Power | Warrior, Tank, Archer | phys +3 |
| Arcane Orb | Mage, Healer, Warrior | mag +3 |
| Eagle Eye | Archer, Mage, Warrior | hit +8% |
| Quickdraw Quiver | Archer | attackCd −0.15 |
| Prayer Beads | Healer | healBase +4, healCd −0.1 |
| War Horn | Tank | tauntRadius +40, maxHp +10 |

## 10. Leaderboard & Loser Board
- R-24: **Leaderboard**: a team is added when it wins a round; its win count updates on each further win. Sorted by wins, top 15 shown on the arena page, top N stored (setting, default 50). The reigning champion is highlighted with ★.
- R-25: **Loser Board**: every losing team is added with its win count at time of loss, who beat it, and the round number. Most recent first, last N stored (setting, default 100). Shown only in the Boards view (R-27a).
- R-26: A champion that loses keeps its leaderboard entry and is also added to the loser board.
- R-27: Boards and round counter persist in `localStorage`; Clear Leaderboard / Clear Loser Board reset them. Storage failures are ignored.
- R-27a: Boards view (`arena.html#boards`, arena's Boards button and the link under the leaderboard): the full stored leaderboard and loser board side by side, over the arena, which keeps running. Clicking a leaderboard team opens or closes its character cards (same as the arena's team panel).
- R-27c: Each leaderboard entry stores `members`: per character `name`, `cls`, `classLabel`, `sprite`, `attrs`, `items` (ids), `gear` ("slot: name"), and `stats` (maxHp, armor, res, speed, phys, mag, hit, range, attackCd) as built when the team first won, so later balance changes don't alter the record. Entries saved before this have no `members` until the team wins again.
- R-27b: Permanent storage: served by `node tools/server/serve.js` (http://localhost:8080/), the boards and round count are also written to `data/boards.json` (git-ignored) after every change and loaded from it at start, where the file wins over browser storage. The file carries a revision number `rev`; each window polls it every 3 s and adopts newer boards. A PUT whose `baseRev` isn't the current revision is refused (409, reply is the current file) unless it is forced; Clear Leaderboard, Clear Loser Board, Reset Round Counter, board sizes and Load boards.json are forced. Opened as a local file, settings offer Download boards.json and Load boards.json instead.

## 11. UI
- R-28: Units drawn as simple 12×12 pixel-art sprites per class (`sprites.js`), 2 px per cell, drawn 80% width = 19.2×24 px (same height as the 12 px radius unit circle, 20% narrower; `SPRITE_WIDTH_SCALE`). Every filled cell center is within 11.5 px of the sprite center. Team color fills cloth/armor cells ('T'). Each character is assigned a random design for its class when generated (`SPRITES` = design A, plus `SPRITE_VARIANTS` B–D in `sprite-variants.js`) and keeps it. Sprites face their current target (mirrored horizontally). HP bar above, name below. Tanks show a faint dashed taunt ring. Melee swings show a ring in the physical color (blue); arrows are also blue.
- R-29: Dead units drawn as a faded gray X.
- R-30: Arrows drawn blue, magic orbs yellow.
- R-30a: 3-column grid layout: arena canvas | teams + log | leaderboard. Columns scale with window width (arena ≈ 3 : 1.15 : 0.85); the canvas draws the 640×640 world at its on-screen pixel size, so every size ratio stays the same, capped to viewport height. Collapses to 2 columns under 1200 px and 1 column under 720 px.
- R-31: Side panel: controls, color legend, both teams' members with items, attribute points and derived stats, combat log.
- R-32: Controls: New Teams, Pause/Resume, speed 1x/2x/4x/8x (default 8x), Settings (opens the settings view, `arena.html#settings`).
- R-32a: After every round whose number is a multiple of N (setting, default 200, 0 = off) the arena shows the title screen (`index.html`) over the game, which waits. When the title screen's countdown (R-32c) ends, the leaderboard screen (top 15, with the same countdown, Pause and Enter the Arena) shows, then the next battle starts. Enter the Arena on the title screen skips both.
- R-32c: The home page counts down (countdown setting; Firefox opened from files can't read it and uses 10 s) with a Pause/Resume button, then opens the arena with the leaderboard screen first (`arena.html#leaders`). Inside the arena's title break it hands back to the arena, which shows the leaderboard screen.
- R-32b: Settings view inside the arena page (`arena.html#settings`, linked from the home page and the arena's Settings button; `settings.html` redirects there): title screen every N rounds, countdown seconds (default 10, 1–300; used by the title and leaderboard screens), leaderboard size (default 50) and loser board size (default 100), 1–1000 each (lowering drops the extra entries at once), Clear Leaderboard, Clear Loser Board, Reset Round Counter (next battle is round 1). Saved in localStorage. It is part of the arena page, not a separate file, because Firefox gives each local file its own storage.
- R-33: Canvas shows round number, timer, sudden-death indicator and winner banner.

## 12. Future Work
- Team builder UI: pick class, 3 items and point spread manually.
- Consumable items (potions) and items with triggered effects.
- Per-character stats (kills, damage dealt) on the boards.
- Status effects (stun, poison, shield), area-of-effect spells.
- Sprite animation.
- Load class/item tables from a JSON file on the device so balance changes don't need a firmware rebuild.
- Seeded RNG (random number generator) for replayable battles.

## 13. File Structure
```
README.md            how to run / install / update
requirements.md      this file
browser/
  index.html         home page: title, links to arena and sprite gallery
  arena.html         game page, canvas, side panels, controls
  sprites.html       sprite gallery: in-game sprites and alternates, enlarged
  sprite-variants.js alternate class sprite designs (B–D) and monster sprites (gallery only)
  data.js            attributes, CLASSES, ITEMS, name tables
  sprites.js         12x12 pixel maps per class + palette
  game.js            generation, simulation, AI behaviors, boards, rendering, loop
esp/
  platformio.ini     board, flash layout, display pin configuration
  src/config.h       version, hostname, hotspot name, timeouts, backlight pin
  src/data.*         C++ copy of browser/data.js tables
  src/sprites.h      generated from browser/sprites.js + sprite-variants.js (tools/sprites/gen_sprites_h.js)
  src/game.*         C++ port of the simulation + board persistence
  src/display.*      240x240 strip renderer, boot / progress screens
  src/net.*          Wi-Fi, setup hotspot, web UI, JSON API, image upload, firmware upload
  src/images.*       .gif / .jpg viewer (AnimatedGIF, tjpgd)
  src/main.cpp       boot order, safe mode, main loop
  release/           prebuilt firmware images
geektv/              README with download link for the stock firmware (files git-ignored)
tools/               venv, PlatformIO toolchain (core_dir), sims and test harnesses
```

## 14. ESP8266 Firmware (GeekMagic SmallTV Ultra)

### 14.1 Hardware
- ESP8266 (ESP-12), 4 MB flash, 240×240 ST7789 display.
- Display: hardware SPI (SCLK GPIO14, MOSI GPIO13), DC GPIO0, RST GPIO2, no CS, SPI mode 3, color inversion on. Backlight GPIO5, active low.
- Stock firmware V9.0.50 analysis: ESP8266 Arduino core, image header DIO / 4 MB / 40 MHz, LittleFS starting at 1 MB (`eagle.flash.4m3m.ld`), standard Arduino `Updater` at `POST /update` (field `firmware`, accepts `.bin`/`.bin.gz`), no image signing, no model check.

### 14.2 Install and update (no hardware flashing)
- E-1: Firmware image header and flash layout match the stock firmware (DIO, 4 MB, LittleFS at 1 MB) so it installs through the stock `/update` page.
- E-2: Image must stay under the OTA free space: ~530 KB when updating from stock, ~580 KB when updating from Forever Arena v0.2.0 (1 MB sketch area minus running image). v0.2.0 is 440 KB.
- E-3: Forever Arena serves its own `GET/POST /update` page (field `firmware`). Upload progress shown on the device screen; device reboots on success; error text returned on failure.
- E-4: Game and rendering pause during an upload.
- E-5: The stock firmware `.bin` can be uploaded the same way to restore the device.

### 14.3 Wi-Fi
- E-6: On boot, join the network saved in the ESP8266 SDK config sector. Show "Joining <ssid>" then the web address on screen.
- E-7: If no saved network or not connected within 15 s: open open-security hotspot `ForeverArena-XXXX` (last 4 hex digits of chip ID) at 192.168.4.1, with a captive-portal DNS (Domain Name System) server redirecting all requests to the Wi-Fi page. Screen shows hotspot name and address.
- E-8: Wi-Fi page (`/wifi`): scanned network list + manual SSID (Service Set Identifier) field + password; saving stores credentials and reboots.
- E-9: If the connection drops for 60 s, reopen the hotspot while continuing to retry the saved network; close the hotspot once reconnected.
- E-10: mDNS (multicast DNS) name `forever-arena.local`.

### 14.4 Reliability
- E-11: Boot order: display → Wi-Fi → web server / update page → game. A game failure can't block updates.
- E-12: Safe mode: reset counter in RTC (real-time clock) memory; cleared 15 s after boot. More than 3 consecutive early resets → game not started; screen shows SAFE MODE and the update address; web UI and update page still run.

### 14.5 Game on the device
- E-13: Same rules, data and balance as the browser version; simulation runs in the same 640×640 world, scaled to the screen.
- E-14: Screen layout: top 18 px status (champion name + wins in green, challenger name in red, round, timer, PAUSED / speed / sudden-death indicator); arena circle centered at (120, 129), radius 109 px, 2 px black line on white.
- E-15: Sprites drawn 1 px per cell (12×12 px, not narrowed), facing their target, using each character's random design. Monsters scaled by `MONSTER_SIZE` with nearest-neighbor sampling (~22×22 px). HP bar 2 px tall, sprite-wide, above. Melee swing ring in the physical color. No names (screen too small). Floating numbers in 6×8 font with black outline. Heal beams, arrows (blue) and orbs (yellow) as in the browser.
- E-15a: `esp/src/sprites.h` is generated from the browser sprite files: `node tools/sprites/gen_sprites_h.js > esp/src/sprites.h`. Sprite maps are stored in flash (`PROGMEM`).
- E-16: Rendering uses a 240×24 strip buffer (11.5 KB) redrawn top to bottom each frame (no full frame buffer; ESP8266 RAM is ~80 KB). Frame cap ~30 fps.
- E-17: Winner banner shows the winning team and the web address.
- E-18: Leaderboard (top 20) and loser board (last 20) persist in LittleFS (`/fa_boards.txt`, ~3 KB), written at most once every 5 minutes to limit flash wear (up to 5 minutes of board changes lost on power loss). All game state is fixed-size; nothing grows with uptime.

### 14.6 Web UI
- E-19: `/` (also in hotspot mode): controls page. Shows firmware version, round, champion and wins, paused / break / image state (polls `/api/status` every 2 s). Buttons: Pause/Resume, speed 1/2/4/8x (8x default), New Teams, Clear Boards. Links to `/images`, `/wifi`, `/update`. No live arena drawing; `/api/state` (full JSON) stays for tools.
- E-19b: The firmware version is drawn in gray at the bottom right of the arena screen, just outside the circle, at 1.2× the built-in font size. The boards file stores the version that wrote it; on the first boot of a different version the round count resets to 0 (next battle is round 1) and the boards are kept.
- E-19a: Title and leaderboard break on the device screen: after every round whose number is a multiple of 200 (`TITLE_EVERY_DEFAULT`), the screen shows the title ("Forever Arena" with five random sprites) for 10 s (`BREAK_SECONDS`), then leaderboard ranks 1–10 and ranks 11–20 (the second page only with more than 10 teams) for 10 s each, then the next battle starts. Each entry: rank, team name, wins, and a second gray line with members and classes. The countdown is real time; Pause holds it. `/api/status` reports it as `brk` (1 title, 2 leaderboard 1–10, 3 leaderboard 11–20) and the web page says which screen is up.
- E-20: `GET /api/state` (JSON game state), `GET /api/cmd?c=pause|speed&v=N|new|clear|reboot`, `GET /api/info` (version, free OTA space, free heap, largest free block, heap fragmentation %, uptime).
- E-21: No authentication (same as stock firmware); intended for a home network.
- E-21a: Arena page shows when the screen is displaying an image, with a "Show arena" button.

### 14.7 Images
- E-22: `/images` page: upload one or more `.gif` / `.jpg` / `.jpeg` files (sequential uploads with progress bar), thumbnail list with size, storage used/free, Show on device, Delete, Show arena.
- E-23: `POST /upload` (multipart field `file`) stores into LittleFS `/img/`. File names reduced to letters, digits, `.`, `-`, `_` and truncated so the full path stays within 31 characters. Rejected if the extension is not allowed or free space < upload size + 64 KB (64 KB kept free so the boards file always has spare blocks to wear-level across). Re-uploading the same name replaces the file.
- E-24: `GET /api/files` lists images anywhere in LittleFS up to 2 folders deep (includes images left by the stock firmware), plus total / used bytes and the image on screen. `GET /api/show?f=<path>` shows an image (`f` empty = back to arena). `GET /api/delete?f=<path>`. Images are served at their path (e.g. `/img/cat.gif`) for thumbnails.
- E-25: Paths must start with `/`, contain no `..`, and end in an allowed extension.
- E-26: While an image is shown the arena simulation and rendering pause; the strip buffer is freed so the decoders have heap. Showing the arena again re-creates it.
- E-27: JPG: baseline JPEG via tjpgd (3.5 KB workspace allocated only while decoding). Scaled down by 1/2, 1/4 or 1/8 until it fits 240×240, centered on black; anything still larger is cropped. Progressive JPEGs rejected with a clear error.
- E-28: GIF: AnimatedGIF decoder (~24 KB, allocated only while a GIF is shown), centered if smaller than 240×240, cropped if larger, loops forever, honors frame delays (min 20 ms), transparency and "restore to background" disposal.
- E-29: `/api/state` is streamed in ~700-byte chunks so web polling still fits in memory while a GIF plays.
- E-30: Starting a firmware upload closes the image viewer first.
