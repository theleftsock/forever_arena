#pragma once
struct File { operator bool() const { return false; } int available(){return 0;} size_t readBytesUntil(char,char*,size_t){return 0;} void printf(const char*, ...){} void close(){} };
struct FS { File open(const char*, const char*){ return File(); } };
static FS LittleFS;
