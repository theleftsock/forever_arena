#pragma once
#include <Arduino.h>

void displayBegin();
void displayBacklight(uint8_t pct);        // 0..100
// Full-screen text page: title in large font, up to 4 detail lines.
void displayMessage(const char* title, const char* l1 = nullptr, const char* l2 = nullptr,
                    const char* l3 = nullptr, const char* l4 = nullptr);
void displayProgress(const char* title, int pct);
// Draw one arena frame. footer is shown under the winner banner (e.g. the web UI address).
void displayFrame(const char* footer, bool paused, int speed);
// Title / leaderboard break screens. full = redraw everything; otherwise only the countdown line.
void displayTitle(int secsLeft, bool paused, bool full);
constexpr int LEADERS_PER_PAGE = 10;
void displayLeaders(int page, int secsLeft, bool paused, bool full);   // page 0 = ranks 1-10, 1 = 11-20

// Raw access for the image viewer, plus freeing / re-creating the 11.5 KB strip buffer
// so GIF decoding has enough heap while an image is shown.
class TFT_eSPI;
TFT_eSPI& displayTft();
void displayReleaseStrip();
void displayAcquireStrip();
