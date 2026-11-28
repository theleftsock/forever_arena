# Changelog

Format: [Keep a Changelog](https://keepachangelog.com/en/1.1.0/). Firmware versions follow `FW_VERSION` in `esp/src/config.h`; the browser version is unversioned and listed by date.

## [Unreleased]

Next firmware: 0.3.0 (`FW_VERSION` bumped; no release `.bin` built yet). Every rebuilt release `.bin` gets a new version number.

### Added
- Browser home page (`browser/index.html`): pixel blackletter title, animated class sprites, links to the arena and the sprite gallery.
- Sprite gallery (`browser/sprites.html`): every class sprite plus 3 alternate designs each (`browser/sprite-variants.js`), drawn with the game's own drawing steps and enlarged; zoom, HP bar, and unit-circle guide controls; actual browser and ESP sizes; circle-fit check.
- `CHANGELOG.md`, MIT `LICENSE`, repository `README.md`.
- `tools/setup.sh`, `tools/SETUP.md`, `tools/requirements.txt`: rebuild the Python venv (virtual environment) and PlatformIO toolchain inside the repository.
- `geektv/README.md`: where to download the stock GeekMagic firmware and its MD5 (message digest 5) checksum.

### Changed
- Game page moved from `browser/index.html` to `browser/arena.html`.
- Stock GeekMagic firmware is no longer stored in the repository (`geektv/` is git-ignored except its README).

## [0.2.0] - 2026-11-28 (firmware)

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
