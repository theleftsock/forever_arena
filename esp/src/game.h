#pragma once
// Arena simulation. Port of browser/game.js; simulation space is the same 640x640 world
// so balance numbers match the browser version. The renderer scales it to the 240x240 screen.
#include <Arduino.h>
#include "data.h"

constexpr float ARENA_X = 320, ARENA_Y = 320, ARENA_R = 296;
constexpr float UNIT_R = 12;
constexpr float PROJECTILE_SPEED = 340;
constexpr float SUDDEN_DEATH_AT = 45;   // s: damage ramps +4%/s, healing halved
constexpr float TIME_LIMIT = 120;       // s: higher average HP % wins
constexpr float INTERMISSION = 2.5f;    // s between rounds

// Title + leaderboard break: after each round that is a multiple of titleEvery, the screen shows the
// title, then leaderboard ranks 1-10, then ranks 11-20 (skipped with 10 or fewer teams), BREAK_SECONDS
// each, then the next battle starts.
constexpr int TITLE_EVERY_DEFAULT = 200;
constexpr float BREAK_SECONDS = 10;
enum BreakScreen : uint8_t { BRK_NONE, BRK_TITLE, BRK_LEADERS, BRK_LEADERS2 };

// Up to 4 team members plus summoned spheres (2 per Summoner, at most 2 Summoners).
constexpr int MAX_UNITS = 8;
constexpr int MAX_PROJ = 24;
constexpr int MAX_FLOAT = 48;
constexpr int MAX_BEAM = 8;
constexpr int MAX_LEADERS = 20;
constexpr int MAX_LOSERS = 20;
constexpr int LOG_LINES = 12;

enum FxColor : uint8_t { FX_PHYS, FX_MAG, FX_HEAL, FX_MISS };

struct Member {
  char name[10];
  uint8_t cls;
  uint8_t sprite;              // design index 0..SPRITE_DESIGNS[cls]-1 (0 = design A)
  uint8_t attrs[ATTR_COUNT];
  uint8_t items[SLOT_COUNT];   // index into ITEMS, ordered armor, item, weapon; NO_ITEM for monsters
};
constexpr uint8_t NO_ITEM = 0xFF;

struct Team {
  uint32_t id;
  char name[24];
  uint16_t wins;
  uint8_t n;                   // members: 2 for a team, 1 for a solo monster
  Member m[2];
};

struct Unit {
  uint8_t side, cls, member;
  float st[ST_COUNT];
  float hp, x, y, cd, healTimer, swing;
  float size, r;       // draw/collision scale (MONSTER_SIZE for monsters) and radius = UNIT_R * size
  int8_t target;       // unit index or -1
  int8_t strafeDir;
  int8_t facing;       // 1 right, -1 left
  bool minion;         // summoned sphere: not a team member, removed when it dies or expires
  int8_t owner;        // minion: summoning unit index
  float life;          // minion: seconds left
  float summonTimer;   // Summoner: seconds until the next summon
  bool alive() const { return hp > 0; }
};

struct Projectile { bool active; float x, y, angle; int8_t src, tgt; uint8_t kind; };
struct Floater    { bool active; float x, y, t; char text[9]; uint8_t color; int8_t unit; uint16_t row; };
struct Beam       { bool active; int8_t a, b; float t; };

struct LeaderEntry { uint32_t id; char name[24]; uint16_t wins; char roster[56]; };
struct LoserEntry  { char name[24]; uint16_t wins; char beatenBy[24]; uint32_t round; char roster[56]; };

extern Team teams[2];
extern Unit units[MAX_UNITS];
extern int nUnits;
extern Projectile projs[MAX_PROJ];
extern Floater floaters[MAX_FLOAT];
extern Beam beams[MAX_BEAM];
extern int8_t winner;          // -1 while fighting, else winning side
extern float elapsed, intermission;
extern uint32_t roundNo;
extern LeaderEntry leaders[MAX_LEADERS]; extern int nLeaders;
extern LoserEntry losers[MAX_LOSERS];    extern int nLosers;
extern char logLines[LOG_LINES][56];     extern int logHead;
extern uint8_t breakScreen;              // BRK_*: set by gameUpdate between rounds, advanced by main loop
extern uint16_t titleEvery;              // 0 = no title/leaderboard break

void gameBegin();          // load boards, start first round
void gameNewTeams();       // two fresh random teams
void gameUpdate(float dt);
void gameClearBoards();
void buildStats(const Member& m, float* st);
void rosterStr(const Team& t, char* out, size_t n);
float hpPct(const Unit& u);
float dmgMult();
