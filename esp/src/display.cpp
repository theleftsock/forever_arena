// Renders the arena on the 240x240 ST7789.
// The ESP8266 does not have RAM for a full 240x240 frame buffer (115 KB), so each frame is drawn
// in horizontal strips: the whole scene is drawn into a 240 x STRIP_H sprite with a y offset,
// pushed to the screen, then the next strip. This avoids flicker without a full buffer.
#include "display.h"
#include <TFT_eSPI.h>
#include "config.h"
#include "game.h"
#include "sprites.h"

static TFT_eSPI tft;
static TFT_eSprite strip(&tft);
static int stripH = 24;

// Screen geometry: status text in the top 18 px, arena circle below.
static const int SCX = 120, SCY = 129, SR = 109;
static const float K = SR / ARENA_R;   // world px -> screen px

static constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}
static const uint16_t C_WHITE = 0xFFFF, C_BLACK = 0x0000;
static const uint16_t C_SIDE[2] = { rgb(42, 157, 75), rgb(192, 57, 43) };
static const uint16_t C_FX[4]   = { rgb(31, 111, 224), rgb(230, 184, 0), rgb(230, 184, 0), rgb(136, 136, 136) };
static const uint16_t C_GRAY = rgb(136, 136, 136), C_LIGHT = rgb(200, 200, 200), C_BARBG = rgb(221, 221, 221);
static const uint16_t C_HP_OK = rgb(46, 204, 113), C_HP_MID = rgb(241, 196, 15), C_HP_LOW = rgb(231, 76, 60);

static uint16_t paletteColor(char ch, uint8_t side) {
  switch (ch) {
    case 'K': return C_BLACK;
    case 'S': return rgb(241, 194, 125);   // skin
    case 'G': return rgb(140, 150, 160);   // steel
    case 'B': return rgb(122, 74, 33);     // wood / leather
    case 'Y': return rgb(230, 184, 0);     // gold / magic
    case 'W': return C_WHITE;              // cloth
    case 'H': return rgb(59, 42, 26);      // hair
    case 'O': return rgb(243, 156, 18);    // fire / orange
    case 'R': return rgb(231, 76, 60);     // fire / red eyes
    case 'T': return C_SIDE[side];
  }
  return C_WHITE;
}

static inline int sx(float x) { return SCX + (int)lroundf((x - ARENA_X) * K); }
static inline int sy(float y) { return SCY + (int)lroundf((y - ARENA_Y) * K); }

void displayBacklight(uint8_t pct) {
  pinMode(PIN_BACKLIGHT, OUTPUT);
  analogWriteRange(100);
  analogWrite(PIN_BACKLIGHT, BACKLIGHT_ACTIVE_LOW ? 100 - pct : pct);
}

TFT_eSPI& displayTft() { return tft; }
void displayReleaseStrip() { strip.deleteSprite(); }
void displayAcquireStrip() {
  if (strip.created()) return;
  stripH = 24;
  if (!strip.createSprite(240, stripH)) { stripH = 8; strip.createSprite(240, stripH); }
}

void displayBegin() {
  tft.init();
  tft.setRotation(0);
  tft.fillScreen(C_WHITE);
  displayBacklight(100);
  strip.setColorDepth(16);
  if (!strip.createSprite(240, stripH)) { stripH = 8; strip.createSprite(240, stripH); }
}

void displayMessage(const char* title, const char* l1, const char* l2, const char* l3, const char* l4) {
  tft.fillScreen(C_WHITE);
  tft.drawCircle(SCX, SCY, SR, C_BLACK);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(C_BLACK, C_WHITE);
  tft.setTextFont(1);
  tft.setTextSize(2);
  tft.drawString(title, 120, 80);
  tft.setTextSize(1);
  const char* lines[4] = { l1, l2, l3, l4 };
  for (int i = 0; i < 4; i++) if (lines[i]) tft.drawString(lines[i], 120, 112 + i * 16);
}

void displayProgress(const char* title, int pct) {
  static int lastPct = -1;
  if (pct == lastPct) return;
  if (pct < lastPct || lastPct < 0) {
    tft.fillScreen(C_WHITE);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(C_BLACK, C_WHITE);
    tft.setTextFont(1); tft.setTextSize(2);
    tft.drawString(title, 120, 100);
    tft.drawRect(30, 125, 180, 14, C_BLACK);
  }
  lastPct = pct;
  tft.fillRect(32, 127, 176 * pct / 100, 10, C_FX[0]);
  char buf[8]; snprintf(buf, sizeof buf, "%d%%", pct);
  tft.setTextSize(1);
  tft.drawString(buf, 120, 155);
}

// ---------- scene drawing into the current strip (y offset oy) ----------
static int oy;
static inline bool rowsHit(int y0, int y1) { return y1 >= oy && y0 < oy + stripH; }

static void textOutlined(const char* s, int x, int y, uint16_t c) {
  strip.setTextColor(C_BLACK);
  strip.drawString(s, x - 1, y - oy); strip.drawString(s, x + 1, y - oy);
  strip.drawString(s, x, y - 1 - oy); strip.drawString(s, x, y + 1 - oy);
  strip.setTextColor(c);
  strip.drawString(s, x, y - oy);
}

static const char* shortName(const char* teamName) {
  return strncmp(teamName, "The ", 4) == 0 ? teamName + 4 : teamName;
}

static void drawStatus(bool paused, int speed) {
  if (!rowsHit(0, 18)) return;
  char buf[32];
  strip.setTextFont(1); strip.setTextSize(1);
  strip.setTextDatum(TL_DATUM);
  snprintf(buf, sizeof buf, "%s %uW", shortName(teams[0].name), teams[0].wins);
  strip.setTextColor(C_SIDE[0]); strip.drawString(buf, 2, 1 - oy);
  strip.setTextDatum(TR_DATUM);
  strip.setTextColor(C_SIDE[1]); strip.drawString(shortName(teams[1].name), 238, 1 - oy);

  strip.setTextDatum(TL_DATUM);
  snprintf(buf, sizeof buf, "R%lu %.0fs", (unsigned long)roundNo, elapsed);
  strip.setTextColor(C_BLACK); strip.drawString(buf, 2, 10 - oy);
  strip.setTextDatum(TR_DATUM);
  if (paused) { strip.setTextColor(C_BLACK); strip.drawString("PAUSED", 238, 10 - oy); }
  else if (winner < 0 && elapsed > SUDDEN_DEATH_AT) {
    snprintf(buf, sizeof buf, "SUDDEN x%.1f", dmgMult());
    strip.setTextColor(C_SIDE[1]); strip.drawString(buf, 238, 10 - oy);
  } else if (speed > 1) {
    snprintf(buf, sizeof buf, "x%d", speed);
    strip.setTextColor(C_BLACK); strip.drawString(buf, 238, 10 - oy);
  }
}

// Sprites are 12x12 cells at 1 px per cell; monsters are scaled by u.size (MONSTER_SIZE) with
// nearest-neighbor sampling, so a monster is ~22x22 px.
static void drawUnit(const Unit& u) {
  if (u.minion && !u.alive()) return;   // spent spheres leave no mark
  int x = sx(u.x), y = sy(u.y);
  int n = (int)lroundf(12 * u.size), h0 = n / 2;   // drawn size in screen px
  if (!rowsHit(y - h0 - 4, y + h0 + 3)) return;

  if (!u.alive()) {
    int d = (int)lroundf(3 * u.size);
    strip.drawLine(x - d, y - d - oy, x + d, y + d - oy, C_GRAY);
    strip.drawLine(x + d, y - d - oy, x - d, y + d - oy, C_GRAY);
    return;
  }
  if (u.swing > 0) strip.drawCircle(x, y - oy, (int)lroundf(9 * u.size), C_FX[FX_PHYS]);

  const char (*rows)[13] = SPRITE_DATA[SPRITE_FIRST[u.cls] + (u.minion ? 0 : teams[u.side].m[u.member].sprite)];
  for (int r = 0; r < n; r++) {
    int py = y - h0 + r;
    if (py < oy || py >= oy + stripH) continue;
    int cr = r * 12 / n;
    for (int c = 0; c < n; c++) {
      int cc = c * 12 / n;
      char ch = (char)pgm_read_byte(&rows[cr][u.facing < 0 ? 11 - cc : cc]);
      if (ch != '.') strip.drawPixel(x - h0 + c, py - oy, paletteColor(ch, u.side));
    }
  }
  // HP bar
  float pct = hpPct(u);
  int bx = x - h0, by = y - h0 - 4;
  strip.fillRect(bx, by - oy, n, 2, C_BARBG);
  strip.fillRect(bx, by - oy, (int)ceilf(n * pct), 2, pct > 0.5f ? C_HP_OK : pct > 0.25f ? C_HP_MID : C_HP_LOW);
}

static void drawScene(const char* footer, bool paused, int speed) {
  strip.fillSprite(C_WHITE);
  drawStatus(paused, speed);

  // arena
  if (rowsHit(SCY - SR, SCY + SR)) {
    strip.drawCircle(SCX, SCY - oy, SR, C_BLACK);
    strip.drawCircle(SCX, SCY - oy, SR - 1, C_BLACK);
  }

  // tank taunt rings (dotted)
  for (int i = 0; i < nUnits; i++) {
    const Unit& u = units[i];
    if (!u.alive() || u.st[ST_TAUNT] <= 0) continue;
    int r = (int)(u.st[ST_TAUNT] * K), x = sx(u.x), y = sy(u.y);
    if (!rowsHit(y - r, y + r)) continue;
    for (int a = 0; a < 360; a += 8) {
      float rad = a * DEG_TO_RAD;
      strip.drawPixel(x + (int)(cosf(rad) * r), y + (int)(sinf(rad) * r) - oy, C_LIGHT);
    }
  }

  // heal beams
  for (const auto& b : beams) {
    if (!b.active) continue;
    int x0 = sx(units[b.a].x), y0 = sy(units[b.a].y), x1 = sx(units[b.b].x), y1 = sy(units[b.b].y);
    if (!rowsHit(min(y0, y1) - 1, max(y0, y1) + 1)) continue;
    strip.drawLine(x0, y0 - oy, x1, y1 - oy, C_FX[FX_HEAL]);
    strip.drawLine(x0, y0 + 1 - oy, x1, y1 + 1 - oy, C_FX[FX_HEAL]);
  }

  for (int i = 0; i < nUnits; i++) if (!units[i].alive()) drawUnit(units[i]);
  for (int i = 0; i < nUnits; i++) if (units[i].alive()) drawUnit(units[i]);

  // projectiles
  for (const auto& p : projs) {
    if (!p.active) continue;
    int x = sx(p.x), y = sy(p.y);
    if (!rowsHit(y - 4, y + 4)) continue;
    if (p.kind == P_ORB) {
      strip.fillCircle(x, y - oy, 2, C_BLACK);
      strip.fillCircle(x, y - oy, 1, C_FX[FX_MAG]);
    } else {
      float c = cosf(p.angle), s = sinf(p.angle);
      strip.drawLine(x - (int)(c * 4), y - (int)(s * 4) - oy, x + (int)(c * 3), y + (int)(s * 3) - oy, C_FX[FX_PHYS]);
    }
  }

  // floating numbers
  strip.setTextFont(1); strip.setTextSize(1); strip.setTextDatum(BC_DATUM);
  for (const auto& f : floaters) {
    if (!f.active) continue;
    int x = sx(f.x), y = sy(f.y) - 4;
    if (!rowsHit(y - 9, y + 1)) continue;
    textOutlined(f.text, x, y, C_FX[f.color]);
  }

  // winner banner
  if (winner >= 0 && rowsHit(SCY - 24, SCY + 24)) {
    strip.fillRect(0, SCY - 24 - oy, 240, 48, C_WHITE);
    strip.setTextDatum(MC_DATUM);
    strip.setTextSize(2);
    strip.setTextColor(C_SIDE[winner]);
    strip.drawString(shortName(teams[winner].name), 120, SCY - 12 - oy);
    strip.setTextSize(1);
    strip.setTextColor(C_BLACK);
    strip.drawString("win! New challenger...", 120, SCY + 6 - oy);
    if (footer) strip.drawString(footer, 120, SCY + 17 - oy);
  }
}

// ---------- title and leaderboard break screens (drawn straight to the screen) ----------
// A 12x12 sprite at `scale` px per cell, centered on (x, y).
static void tftSprite(int idx, int x, int y, int scale, uint8_t side, int8_t facing) {
  const char (*rows)[13] = SPRITE_DATA[idx];
  int x0 = x - 6 * scale, y0 = y - 6 * scale;
  for (int r = 0; r < 12; r++) for (int c = 0; c < 12; c++) {
    char ch = (char)pgm_read_byte(&rows[r][facing < 0 ? 11 - c : c]);
    if (ch != '.') tft.fillRect(x0 + c * scale, y0 + r * scale, scale, scale, paletteColor(ch, side));
  }
}

static void countdownLine(int secsLeft, bool paused, int y) {
  char buf[32];
  if (paused) snprintf(buf, sizeof buf, "Paused at %d", secsLeft);
  else snprintf(buf, sizeof buf, "Arena starts in %d", secsLeft);
  tft.fillRect(0, y - 8, 240, 16, C_WHITE);
  tft.setTextDatum(MC_DATUM); tft.setTextFont(1); tft.setTextSize(1);
  tft.setTextColor(C_BLACK, C_WHITE);
  tft.drawString(buf, 120, y);
}

void displayTitle(int secsLeft, bool paused, bool full) {
  if (full) {
    tft.fillScreen(C_WHITE);
    tft.drawCircle(SCX, 120, 116, C_BLACK); tft.drawCircle(SCX, 120, 115, C_BLACK);
    tft.setTextDatum(MC_DATUM); tft.setTextFont(1); tft.setTextSize(4);
    const char* words[2] = { "Forever", "Arena" };
    for (int i = 0; i < 2; i++) {                     // red drop shadow, then black
      tft.setTextColor(C_SIDE[1]); tft.drawString(words[i], 122, 62 + i * 38);
      tft.setTextColor(C_BLACK);   tft.drawString(words[i], 120, 60 + i * 38);
    }
    // five different random designs: three green facing right, two red facing left
    int pick[5];
    for (int i = 0; i < 5; i++) {
      bool dup;
      do { pick[i] = random(SPRITE_TOTAL); dup = false; for (int k = 0; k < i; k++) dup |= pick[k] == pick[i]; } while (dup);
      tftSprite(pick[i], 40 + i * 40, 152, 2, i < 3 ? 0 : 1, i < 3 ? 1 : -1);
    }
  }
  countdownLine(secsLeft, paused, 190);
}

// page 0 = ranks 1-10, page 1 = ranks 11-20
void displayLeaders(int page, int secsLeft, bool paused, bool full) {
  if (full) {
    tft.fillScreen(C_WHITE);
    tft.setTextDatum(TC_DATUM); tft.setTextFont(1); tft.setTextSize(2);
    tft.setTextColor(C_SIDE[1]); tft.drawString("Leaderboard", 121, 7);
    tft.setTextColor(C_BLACK);   tft.drawString("Leaderboard", 120, 6);
    tft.setTextSize(1);
    if (nLeaders > LEADERS_PER_PAGE) {   // page number only when there is a second page
      tft.setTextDatum(TR_DATUM); tft.setTextColor(C_GRAY);
      tft.drawString(page ? "2/2" : "1/2", 236, 2);
    }
    uint32_t champId = teams[0].wins > 0 ? teams[0].id : 0;
    // two lines per team: rank, team name, wins; then its members and classes in gray
    int from = page * LEADERS_PER_PAGE, n = max(0, min(nLeaders - from, LEADERS_PER_PAGE));
    if (!n) { tft.setTextDatum(MC_DATUM); tft.setTextColor(C_BLACK); tft.drawString("No winners yet", 120, 110); }
    for (int j = 0; j < n; j++) {
      int i = from + j;
      int y = 28 + j * 19;   // last entry ends at y 216
      uint16_t col = leaders[i].id == champId ? rgb(184, 134, 11) : C_BLACK;
      char buf[64];
      tft.setTextColor(C_GRAY); tft.setTextDatum(TR_DATUM);
      snprintf(buf, sizeof buf, "%d", i + 1); tft.drawString(buf, 22, y);
      tft.setTextColor(col); tft.setTextDatum(TL_DATUM);
      snprintf(buf, sizeof buf, "%s%s", shortName(leaders[i].name), leaders[i].id == champId ? " *" : "");
      tft.drawString(buf, 28, y);
      tft.setTextDatum(TR_DATUM);
      snprintf(buf, sizeof buf, "%uW", leaders[i].wins); tft.drawString(buf, 232, y);
      // "Eloek (Mage), Thidor (Tank)" -> "Eloek Mage, Thidor Tank", cut to fit
      int k = 0;
      for (const char* p = leaders[i].roster; *p && k < (int)sizeof buf - 1; p++) {
        if (*p == '(' ) continue;
        if (*p == ')') continue;
        buf[k++] = *p;
      }
      buf[k] = 0;
      const int maxW = 232 - 28;
      if (tft.textWidth(buf) > maxW) {
        while (k > 0 && tft.textWidth(buf) + tft.textWidth("..") > maxW) buf[--k] = 0;
        strcat(buf, "..");
      }
      tft.setTextColor(C_GRAY); tft.setTextDatum(TL_DATUM);
      tft.drawString(buf, 28, y + 9);
    }
  }
  countdownLine(secsLeft, paused, 228);   // clears y 220-235
}

// Firmware version in gray, just outside the arena circle at the bottom right. The built-in font only
// comes in whole sizes, so the text is drawn once into a 1-bit sprite and scaled 1.2x (nearest pixel).
static TFT_eSprite verText(&tft);
static const int VER_X = 194, VER_Y = 218;   // top-left on screen; clear of the circle (r 109 at 120,129)
static const int VER_NUM = 6, VER_DEN = 5;   // scale 6/5 = 1.2
static void drawVersion() {
  if (!verText.created()) {
    verText.setColorDepth(1);
    if (!verText.createSprite(6 * (int)strlen("v" FW_VERSION), 8)) return;
    verText.fillSprite(0);
    verText.setTextFont(1); verText.setTextSize(1); verText.setTextDatum(TL_DATUM);
    verText.setTextColor(1);
    verText.drawString("v" FW_VERSION, 0, 0);
  }
  int w = verText.width() * VER_NUM / VER_DEN, h = verText.height() * VER_NUM / VER_DEN;
  if (!rowsHit(VER_Y, VER_Y + h)) return;
  for (int ty = 0; ty < h; ty++) {
    int py = VER_Y + ty;
    if (py < oy || py >= oy + stripH) continue;
    for (int tx = 0; tx < w; tx++)
      if (verText.readPixel(tx * VER_DEN / VER_NUM, ty * VER_DEN / VER_NUM)) strip.drawPixel(VER_X + tx, py - oy, C_GRAY);
  }
}

void displayFrame(const char* footer, bool paused, int speed) {
  if (!strip.created()) return;
  for (oy = 0; oy < 240; oy += stripH) {
    drawScene(footer, paused, speed);
    drawVersion();
    strip.pushSprite(0, oy);
    yield();
  }
}
