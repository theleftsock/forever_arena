# Changelog

Format: [Keep a Changelog](https://keepachangelog.com/en/1.1.0/). Firmware versions follow `FW_VERSION` in `esp/src/config.h`; the browser version is unversioned and listed by date.

## [Unreleased]

### Added (leaderboard screen)
- Browser: after the title screen's countdown, a full-window leaderboard screen (top 15) shows for the same countdown, with Pause and Enter the Arena, then the arena starts. The home page goes to it too (`arena.html#leaders`). Enter the Arena on the title screen skips both.
- Browser: countdown length is a setting (default 15 s, 1–300).

### Changed (title screen)
- Browser: the title screen shows after rounds that are multiples of the setting (the round number on screen), instead of counting battles since the page loaded.

### Added (new classes)
- Browser: four hero classes, each with a sprite (no alternate designs yet) and items:
  - Robot (melee): HP 170, armor 12, res 1, speed 50, phys 11. Heavy plating, weak to magic, slow.
  - Skeleton (melee): HP 120, armor 8, res 2, speed 70, phys 12, attack every 0.8 s. Fast and fragile.
  - Skeleton Mage (ranged magic): HP 85, armor 4, res 8, mag 12, range 190. Long-range glass cannon.
  - Necromancer (ranged magic): HP 95, armor 2, res 7, mag 9, range 160. Heals 35% of the damage it deals.
- Browser: Summoner hero (uses the mage sprites): HP 95, armor 2, res 6, mag 6, range 170. Keeps its distance and every 4 s summons a sphere (up to 2 at once) that rushes the nearest enemy and hits for physical damage; spheres last 10 s, scale with the Summoner's magic, and vanish when it dies. At the cap it fires a weak orb. Spheres don't count toward winning, aren't healed, and are drawn as team-colored balls.
- Browser: Slime absorbs summoned spheres: it runs straight over them without being pushed or slowed, destroying any it touches, and a sphere that hits it is destroyed and does no damage (shown as "absorbed"); and its physical damage is up 10% (14 → 15.4). Arena win rate 35% → 55%.
- Browser: Warded Shield (armor slot; Warrior, Tank, Robot): res +6, armor +2, speed −6, and 30% less damage from summoned creatures.
- Browser: Summoner spheres hit for magic damage (was physical), so resistance reduces it.
- Browser: Giant Skull monster (melee, physical and magic damage): HP 300, armor 8, res 8, phys 16, mag 8. Advantage: life drain, heals 40% of the damage it deals. Wins ~60% against a fresh random team.
- Browser: life drain (`drain` stat): the attacker heals that fraction of the damage it actually deals, shown as a heal number.

### Changed
- Browser: monster damage raised ~14% (Dragon mag 21→24, Minotaur phys 22→25, Golem phys 19→22, Slime phys 12→14 / mag 11→13); each now wins ~60% against a fresh random team.
- Browser: damage, heal and miss numbers last 3 s, rise slower, and share one stack of up to 3 rows per character without overlapping.
- Browser: default speed 4x (was 8x).
- Browser: home page tagline removed.
- Browser: home page title font is Grenze Gotisch (was Jacquarda Bastarda 9); the five sprites under it are picked at random on each load from every hero design, monster and the summoned sphere.
- Browser: summoned sphere is a small yellow creature with two legs (feet in team color), drawn at 0.5x, and shown on the sprite gallery.

### Added
- Browser: home page counts down 15 s to the arena, with a Pause button.
- Browser: team names add adjectives Steel, Stone, White, Black, Tamed and nouns Monkeys, Pirates, Torches, Cats, Dogs, Storms, Gorillas.
- Browser: every 50 battles (adjustable in settings) the title screen shows over the arena; its countdown (or Enter the Arena) returns to the game, and Pause holds it.
- Browser: settings view (`arena.html#settings`, opened from the home page and the arena's Settings button): title screen every N rounds (0 = off), Clear Leaderboard, Clear Loser Board, and Reset Round Counter. Saved in localStorage. It is part of the arena page so it works when the files are opened directly in Firefox, which gives each local file its own storage. The Clear Boards button moved off the arena page.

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
