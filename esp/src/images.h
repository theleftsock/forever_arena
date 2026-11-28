#pragma once
// Uploaded .gif / .jpg files: stored in LittleFS, shown full screen instead of the arena.
#include <Arduino.h>

#define IMG_DIR "/img"

bool imageAllowedName(const String& path);   // starts with '/', no "..", .gif/.jpg/.jpeg
bool imageIsGif(const String& path);
// Show a file on screen; the arena pauses until imageStop(). Returns false with err set on failure.
bool imageShow(const String& path, String& err);
void imageStop();                 // back to the arena
bool imageActive();
const String& imageCurrent();
void imageLoop();                 // advances GIF frames; call every loop()
