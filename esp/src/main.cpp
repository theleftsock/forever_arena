// Forever Arena for the GeekMagic SmallTV Ultra (ESP8266).
// Boot order matters: Wi-Fi + web server + OTA come up before the game, so a game bug can never
// lock you out of uploading a fixed firmware. Repeated crashes trigger safe mode (no game).
#include <Arduino.h>
#include <LittleFS.h>
#include "app.h"
#include "config.h"
#include "display.h"
#include "game.h"
#include "images.h"
#include "net.h"

bool appPaused = false;
int appSpeed = 8;   // default 8x
bool appSafeMode = false;
bool appUpdating = false;

struct RtcBoot { uint32_t magic; uint32_t count; };
static RtcBoot rtcBoot;
static bool bootMarkedOk = false;

// Count resets that happen shortly after boot. RTC memory survives resets but not power loss.
static void checkSafeMode() {
  ESP.rtcUserMemoryRead(0, (uint32_t*)&rtcBoot, sizeof rtcBoot);
  if (rtcBoot.magic != 0xFA11A2E0) rtcBoot = { 0xFA11A2E0, 0 };
  rtcBoot.count++;
  ESP.rtcUserMemoryWrite(0, (uint32_t*)&rtcBoot, sizeof rtcBoot);
  appSafeMode = rtcBoot.count > SAFE_MODE_RESETS;
}

static void markBootOk() {
  rtcBoot.count = 0;
  ESP.rtcUserMemoryWrite(0, (uint32_t*)&rtcBoot, sizeof rtcBoot);
  bootMarkedOk = true;
}

void setup() {
  Serial.begin(115200);
  checkSafeMode();
  randomSeed(RANDOM_REG32);
  displayBegin();
  if (!LittleFS.begin()) { LittleFS.format(); LittleFS.begin(); }

  netBegin();
  delay(3000);   // leave the address on screen for a moment

  if (appSafeMode) {
    displayMessage("SAFE MODE", "Game stopped after", "repeated resets.", "Upload firmware at", netAddress());
    return;
  }
  gameBegin();
}

void loop() {
  static uint32_t last = millis();
  netLoop();
  if (!bootMarkedOk && millis() > SAFE_MODE_WINDOW_MS) markBootOk();
  if (appSafeMode || appUpdating) { last = millis(); delay(2); return; }
  if (imageActive()) { imageLoop(); last = millis(); return; }   // arena paused while an image is shown

  uint32_t now = millis();
  if (now - last < 33) return;   // ~30 fps cap
  float dt = min(0.05f, (now - last) / 1000.0f);
  last = now;
  // Title / leaderboard break (between rounds, every titleEvery rounds): BREAK_SECONDS of real time
  // each; Pause holds the countdown. Only the countdown line is redrawn while a screen is up.
  static uint8_t shown = BRK_NONE;
  static float breakLeft = 0;
  static int lastSecs = -1;
  static bool lastPaused = false;
  if (breakScreen != BRK_NONE) {
    bool full = breakScreen != shown;
    if (full) { shown = breakScreen; breakLeft = BREAK_SECONDS; }
    if (!appPaused) breakLeft -= dt;
    int secs = max(0, (int)ceilf(breakLeft));
    if (full || secs != lastSecs || appPaused != lastPaused) {
      if (breakScreen == BRK_TITLE) displayTitle(secs, appPaused, full);
      else displayLeaders(breakScreen == BRK_LEADERS2 ? 1 : 0, secs, appPaused, full);
      lastSecs = secs; lastPaused = appPaused;
    }
    if (breakLeft <= 0)   // title -> ranks 1-10 -> ranks 11-20 (only with more than 10 teams) -> arena
      breakScreen = breakScreen == BRK_TITLE ? BRK_LEADERS
                  : breakScreen == BRK_LEADERS && nLeaders > LEADERS_PER_PAGE ? BRK_LEADERS2 : BRK_NONE;
    if (breakScreen == BRK_NONE) shown = BRK_NONE;
    return;
  }
  if (!appPaused) for (int i = 0; i < appSpeed; i++) gameUpdate(dt);
  displayFrame(netAddress(), appPaused, appSpeed);
}
