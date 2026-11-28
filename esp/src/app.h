#pragma once
// State shared between main loop, display and web UI.
extern bool appPaused;
extern int appSpeed;          // sim steps per frame: 1, 2, 4, 8
extern bool appSafeMode;      // game disabled after repeated crashes; web + OTA only
extern bool appUpdating;      // firmware upload in progress; game and display paused
