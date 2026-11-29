#pragma once
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <cstdarg>
#include <algorithm>
using std::min; using std::max;
inline long random(long a, long b){ return a + (long)(drand48()*(b-a)); }
inline long random(long b){ return random(0,b); }
template<class T> T constrain(T x, T a, T b){ return x<a?a:(x>b?b:x); }
inline uint32_t millis(){ static uint32_t t=0; return t+=20; }
#define PROGMEM
#define pgm_read_byte(p) (*(const uint8_t*)(p))
