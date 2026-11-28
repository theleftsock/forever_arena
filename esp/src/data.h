#pragma once
// Game data tables. Mirrors browser/data.js — keep both in sync.
#include <stdint.h>

enum StatId : uint8_t {
  ST_MAXHP, ST_ARMOR, ST_RES, ST_SPEED, ST_PHYS, ST_MAG, ST_HIT, ST_RANGE, ST_ATTACKCD,
  ST_HEALBASE, ST_HEALSCALE, ST_HEALRANGE, ST_HEALCD, ST_PREFDIST, ST_KITEMULT, ST_TAUNT,
  ST_COUNT
};

enum ClassId : uint8_t { CLS_WARRIOR, CLS_TANK, CLS_ARCHER, CLS_MAGE, CLS_HEALER, CLS_COUNT };
enum Behavior : uint8_t { B_MELEE, B_TANK, B_RANGED, B_HEALER };
enum ProjKind : uint8_t { P_NONE, P_ARROW, P_ORB };
enum Slot : uint8_t { SL_ARMOR, SL_ITEM, SL_WEAPON, SLOT_COUNT };
enum Attr : uint8_t { AT_SPEED, AT_PHYS, AT_MAG, AT_ACC, ATTR_COUNT };

struct Mod { uint8_t stat; float v; };

struct ClassDef {
  const char* label;
  char glyph;
  uint8_t behavior;
  uint8_t proj;
  float scPhys, scMag;   // fraction of phys / mag dealt per attack
  Mod base[16];
  uint8_t nbase;
};

struct ItemDef {
  const char* name;
  uint8_t slot;
  uint8_t classMask;     // bit i = ClassId i may roll this item
  Mod mods[3];
  uint8_t nmods;
};

constexpr int ATTR_POINTS = 16;
constexpr float BASE_HIT = 0.50f;
extern const float PER_POINT[ATTR_COUNT];
extern const uint8_t ATTR_STAT[ATTR_COUNT];
extern const char* const ATTR_LABEL[ATTR_COUNT];
extern const char* const SLOT_NAME[SLOT_COUNT];

extern const ClassDef CLASSES[CLS_COUNT];
extern const ItemDef ITEMS[];
extern const int ITEM_COUNT;

extern const char* const NAME_START[]; extern const int NAME_START_N;
extern const char* const NAME_END[];   extern const int NAME_END_N;
extern const char* const TEAM_ADJ[];   extern const int TEAM_ADJ_N;
extern const char* const TEAM_NOUN[];  extern const int TEAM_NOUN_N;
