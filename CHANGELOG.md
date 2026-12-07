# Changelog

Format: [Keep a Changelog](https://keepachangelog.com/en/1.1.0/). Firmware versions follow `FW_VERSION` in `esp/src/config.h`; the browser version is unversioned and listed by date.

## [Unreleased]

### Added
- Browser Boards view (`arena.html#boards`, arena's Boards button): full leaderboard and loser board. Click a leaderboard team to see each character's card as on the arena page: class, items, attribute points and stats.
- Leaderboard entries save each character (name, class, sprite design, attribute points, items, and stats as they were) in browser storage and `data/boards.json`. Teams recorded earlier have no character stats; they get them on their next win.
- Browser settings: leaderboard size (default 50) and loser board size (default 100), 1–1000 each.
- Permanent board storage: `node tools/server/serve.js` serves the browser game at http://localhost:8080/ and keeps the leaderboard, loser board and round count in `data/boards.json` (git-ignored), written after every round and loaded at start. Settings show where boards are saved and offer Download / Load boards.json, which also works when the files are opened directly.

### Changed
- Browser arena page: 3 columns (arena | teams and log | leaderboard); the loser board moved to the Boards view. The arena is larger and drawn at its on-screen resolution, so sprites, text and effects scale up sharply with every size ratio unchanged.
- Browser loser board keeps 100 teams (was 25).

### Fixed
- Boards file with several arena windows open (for example Chrome and Firefox): a window with older boards no longer writes them back over a Clear or Reset made in another window. `data/boards.json` has a revision number; windows check it every 3 seconds and take newer boards, and the server refuses a round result from a window that hasn't seen the latest revision.
- Browser: monsters ignore summoned spheres and never target or chase them (spheres can still hit monsters). Monsters now win 64–71% against fresh teams (was 54–69%).

## [0.4.5] - 2026-12-02 (firmware)

Release image: `esp/release/forever-arena-v0.4.5.bin` (MD5 `c97d1924a78c79c34b0bcd8058016cd3`, 451,888 bytes). Boards are saved every 5 minutes, as in 0.4.3 (0.4.4 saved every 20 and was withdrawn).

### Changed
- Device leaderboard screens: each team shows its members and classes on a second line in gray ("Eloek Mage, Thidor Tank", cut with ".." if too long).
- Two leaderboard pages after the title: ranks 1–10, then ranks 11–20, 10 s each, marked 1/2 and 2/2. The second page is skipped with 10 or fewer teams. The controls page says which page is up.

## [0.4.3] - 2026-12-02 (firmware)

Release image: `esp/release/forever-arena-v0.4.3.bin` (MD5 `fdd40b9bc2da2d3c4cab0d9b9bda01b7`, 451,504 bytes).

### Changed
- Device screen: the version label moved up and left, next to the arena circle, and is 20% larger (the built-in font scaled 1.2×).

## [0.4.2] - 2026-12-02 (firmware)

Release image: `esp/release/forever-arena-v0.4.2.bin` (MD5 `3fef176281216a49478ff7f2ab574823`, 451,264 bytes).

### Changed
- The device's web page (`/`) is now a controls page: firmware version, round, champion, Pause, speed, New Teams, Clear Boards (no confirmation), and links to Images, Wi-Fi and Firmware update. The live arena drawing, team cards, boards and log are gone from it; the game is on the device screen. New `/api/status` endpoint for it; `/api/state` stays for tools.

## [0.4.1] - 2026-12-02 (firmware)

Release image: `esp/release/forever-arena-v0.4.1.bin` (MD5 `bb2ad27dda50d3c205f06ff0cbf1d161`, 453,152 bytes).

### Added
- Firmware version shown small and gray in the bottom-right corner of the device screen.
- The boards file records the firmware version that wrote it (`V|0.4.1`). On the first boot of a different version the round count starts over at 1; the leaderboard and loser board are kept.

## [0.4.0] - 2026-12-02 (firmware and browser)

Release image: `esp/release/forever-arena-v0.4.0.bin` (MD5 `03c365ef7b86bc82af30528b0078e23b`, 453,008 bytes).

The firmware now runs the same game as the browser: everything below except the browser-only pages and settings.

### Added
- Hero classes, each with its own sprite and items:
  - Robot (melee): HP 170, armor 12, res 1, speed 50, phys 11. Heavy plating, weak to magic, slow.
  - Skeleton (melee): HP 120, armor 8, res 2, speed 70, phys 12, attacks every 0.8 s. Fast and fragile.
  - Skeleton Mage (ranged magic): HP 85, armor 4, res 8, mag 12, range 190. Long-range glass cannon.
  - Necromancer (ranged magic): HP 95, armor 2, res 7, mag 9, range 160. Heals 35% of the damage it deals.
  - Summoner (uses the mage sprites): HP 95, armor 2, res 6, mag 6, range 170. Keeps its distance and every 4 s summons a sphere (up to 2 at once); at the cap it fires a weak orb.
- Summoned spheres: small yellow creatures with two legs (feet in team color), drawn at 0.5× hero size. They rush the nearest enemy and hit for magic damage, scale with the Summoner's magic, last 10 s and vanish when the Summoner dies. They don't count toward winning and aren't healed.
- Giant Skull monster (melee, physical and magic damage): HP 300, armor 8, res 8, phys 16, mag 8. Advantage: life drain, heals 40% of the damage it deals.
- Life drain (`drain` stat): the attacker heals that share of the damage it actually deals, shown as a heal number.
- Warded Shield (armor; Warrior, Tank, Robot): res +6, armor +2, speed −6, and 30% less damage from summoned creatures.
- Browser title screen break: after every round whose number is a multiple of the setting (default 200), the home page shows over the arena with a countdown and Pause, then a full-window leaderboard (top 15) for the same countdown, then the next battle. Enter the Arena skips ahead. The home page on its own counts down into the arena the same way (`arena.html#leaders`).
- Browser settings view (`arena.html#settings`, from the arena's Settings button or the home page): title screen every N rounds (0 = off), countdown length (default 10 s, 1–300), Clear Leaderboard, Clear Loser Board, Reset Round Counter. It is part of the arena page so it works when the files are opened directly in Firefox, which gives each local file its own storage. `settings.html` redirects there.
- Sprite gallery: the new classes, the Giant Skull and the summoned sphere.
- Team names: adjectives Steel, Stone, White, Black, Tamed; nouns Monkeys, Pirates, Torches, Cats, Dogs, Storms, Gorillas.
- Firmware: title and leaderboard break on the device screen. After every 200th round the screen shows the title (Forever Arena with five random sprites) for 10 s, then the top 12 of the leaderboard for 10 s, then the next battle. Pause in the web UI holds the countdown; the web UI shows which screen is up.
- Firmware: web UI knows the new classes and the Giant Skull; summoned spheres show as small yellow dots ringed in the team color.
- `tools/sprites/gen_sprites_h.js` handles classes that share another class's designs (the Summoner uses the Mage's).

### Changed
- Monster damage raised ~14%: Dragon mag 21 → 24, Minotaur phys 22 → 25, Golem phys 19 → 22, Slime phys 12 → 15.4 / mag 11 → 13.
- Slime absorbs summoned spheres: it runs straight over them without being pushed or slowed and destroys any it touches; a sphere that hits it does no damage (shown as "absorbed").
- Damage, heal and miss numbers last 3 s, rise slower, and share one stack of up to 3 rows per character.
- Browser defaults: speed 8x, title and leaderboard break every 200 rounds, countdown 10 s. Saved settings are kept; change them in the settings view.
- Home page: title font Grenze Gotisch (was Jacquarda Bastarda 9); the five sprites under the title are picked at random from every hero design, monster and the summoned sphere; tagline removed.
- The Clear Boards button moved from the arena page to the settings view.

- Firmware: boards file entries keep up to 55 characters of roster text (was 47) so two long class names fit.

### Balance
Firmware native simulation matches the browser: each monster wins 54–69% against 400 fresh teams (browser 56–67%). 10,000-round browser arena simulation: hero pairs win 4–68% depending on the pairing (Summoner with a ranged partner is strongest, Summoner with a Healer or Tank weakest); monsters win 43–63%.

## [0.3.0] - 2026-11-28 (firmware and browser)

Release image: `esp/release/forever-arena-v0.3.0.bin` (MD5 `81984293051eb88c329cd02801299952`, 446,608 bytes).

### Added
- Browser home page (`browser/index.html`): pixel blackletter title, animated class sprites, links to the arena and the sprite gallery.
- Sprite gallery (`browser/sprites.html`): every class sprite plus 3 alternate designs each (`browser/sprite-variants.js`), drawn with the game's own drawing steps and enlarged; zoom, HP bar, and unit-circle guide controls; actual browser and ESP sizes; circle-fit check.
- Each new character gets a random sprite design (in-game A or alternates B–D) that stays with them.
- Monsters: Dragon (high magic damage), Minotaur (high physical damage), Golem (high magic resistance), Slime (high physical resistance). A new challenger is a solo monster 20% of the time; no items; each wins ~45–55% against a random team. Sprites in `sprites.js`; palette colors `O` (orange) and `R` (red).
- Monsters are 1.8× hero size (`MONSTER_SIZE`): bigger sprite, collision radius and HP bar; attack ranges account for the larger body.
- Balance sims (`tools/sim/balance_sim.js`, `tools/native/run.sh`) report each monster's win rate against fresh random teams.
- Firmware: all of the above game changes (random sprite designs, monsters at 1.8× size, 24 points, blue swing ring, average-HP time limit). Sprites stored in flash; `esp/src/sprites.h` is generated by `tools/sprites/gen_sprites_h.js` from the browser sprite files. Web UI shows monsters (bigger circles, "monster: no items").
- Home button on the arena page.
- `CHANGELOG.md`, MIT `LICENSE`, repository `README.md`.
- `tools/setup.sh`, `tools/SETUP.md`, `tools/requirements.txt`: rebuild the Python venv (virtual environment) and PlatformIO toolchain inside the repository.
- `geektv/README.md`: where to download the stock GeekMagic firmware and its MD5 (message digest 5) checksum.
- `README.md`: features, how the game works (rounds, damage, attributes, classes, monsters, every item), install steps including the stock **GIFTV** hotspot and checksum check, update steps for an installed Forever Arena.
- `tools/sprites/gen_sprites_h.js`: generates the firmware's `esp/src/sprites.h` from the browser sprite files.

### Changed
- Time-limit winner decided by average HP % instead of summed HP %.
- Random attribute points per character 16 → 24.
- Melee swing ring drawn in the physical damage color (blue) instead of black.
- Game page moved from `browser/index.html` to `browser/arena.html`.
- Stock GeekMagic firmware is no longer stored in the repository (`geektv/` is git-ignored except its README).

## [0.2.0] - 2026-11-28 (firmware)

Release image: `esp/release/forever-arena-v0.2.0.bin` (MD5 `816fce063457681676a0285de2cab26f`, 441,872 bytes).

### Added
- Upload `.gif` and `.jpg` images at `/images` and show them on the screen; animated GIFs loop. Files stored in `/img/` on LittleFS.
- `/api/info`: free heap, largest free block, fragmentation, uptime.

### Changed
- Default game speed 8x (browser and firmware).
- `/` serves the arena page in hotspot mode instead of redirecting to `/wifi`.
- Boards saved to flash at most once per 5 minutes; uploads keep 64 KB free (flash wear).
- JPG decoding uses TJpgDec directly (smaller image and RAM use).

### Fixed
- GIF frame timing safe across `millis()` wrap-around.

## [0.1.0] - 2026-11-28 (firmware)

### Added
- SmallTV Ultra (ESP8266) firmware: game simulation ported from the browser version, arena drawn on the 240×240 ST7789 screen.
- Wi-Fi: setup hotspot `ForeverArena-XXXX` with captive portal, `/wifi` network picker, mDNS (multicast DNS) `forever-arena.local`.
- Web UI (user interface): live arena view, teams, leaderboard, loser board, log, controls.
- `/update` over-the-air firmware upload; installs from the stock firmware's update page.
- Safe mode after repeated boot crashes.

## Browser game - 2026-11-28

### Added
- Circular arena, 2 teams of 2, king-of-the-hill: winners stay, a new random team challenges them.
- Classes Warrior, Tank, Archer, Mage, Healer; physical (blue) and magic/heal (yellow) damage.
- 16 random attribute points (speed, physical, magic, accuracy); hit chance 50% + 4% per accuracy point, including magic and heals.
- 3 item slots (armor, item, weapon), 25 items.
- 12×12 pixel sprites per class, 20% narrower than tall.
- Leaderboard and loser board saved in local storage; 4-column layout.
- Sudden death at 45 s, 120 s time limit, speed 1x/2x/4x/8x.
