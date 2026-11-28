#pragma once
// Wi-Fi (saved network or setup hotspot), web UI, and over-the-air firmware update.
void netBegin();
void netLoop();
// Short text telling the user where to reach the web UI, e.g. "http://192.168.1.20"
// or "WiFi: ForeverArena-1A2B" while in setup-hotspot mode.
const char* netAddress();
