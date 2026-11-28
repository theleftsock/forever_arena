#pragma once

#define FW_VERSION      "0.2.0"
#define HOSTNAME        "forever-arena"        // http://forever-arena.local
#define AP_SSID_PREFIX  "ForeverArena-"        // setup hotspot name, + last 4 hex of chip id
#define AP_IP_STR       "192.168.4.1"

// Backlight: GPIO5, active LOW on the SmallTV Ultra.
#define PIN_BACKLIGHT        5
#define BACKLIGHT_ACTIVE_LOW 1

// Seconds to wait for saved Wi-Fi before opening the setup hotspot.
#define WIFI_CONNECT_TIMEOUT_S 15
// Seconds without Wi-Fi (after having been connected) before the setup hotspot is reopened.
#define WIFI_LOST_AP_S 60

// Safe mode: if the device resets this many times in a row within SAFE_MODE_WINDOW_MS of boot,
// the game is not started; only Wi-Fi, the web UI and the firmware update page run.
#define SAFE_MODE_RESETS     3
#define SAFE_MODE_WINDOW_MS  15000
