#include "game.h"
#include <LittleFS.h>
#include "sprites.h"

Team teams[2];
Unit units[MAX_UNITS];
int nUnits = 0;
Projectile projs[MAX_PROJ];
Floater floaters[MAX_FLOAT];
Beam beams[MAX_BEAM];
int8_t winner = -1;
float elapsed = 0, intermission = 0;
uint32_t roundNo = 0;
LeaderEntry leaders[MAX_LEADERS]; int nLeaders = 0;
LoserEntry losers[MAX_LOSERS];    int nLosers = 0;
char logLines[LOG_LINES][56];     int logHead = 0;

static const char* BOARDS_FILE = "/fa_boards.txt";
// Boards are written at most once per BOARDS_SAVE_MS to limit flash wear (a round ends every ~30 s,
// every ~4 s at 8x). Up to this much board progress is lost on power loss.
static const uint32_t BOARDS_SAVE_MS = 5UL * 60 * 1000;
static bool boardsDirty = false;
static uint32_t lastSaveMs = 0;
static int floaterNext = 0;

// ---------- helpers ----------
static float frand(float a, float b) { return a + (b - a) * (float)random(0, 1000001) / 1000000.0f; }
static int pickN(int n) { return (int)random(0, n); }
static float dist(const Unit& a, const Unit& b) { return hypotf(a.x - b.x, a.y - b.y); }
// Ranges are measured as if both units were hero-sized: center distance minus each unit's extra radius.
static float extra(const Unit& a, const Unit& b) { return a.r - UNIT_R + b.r - UNIT_R; }
static float reach(const Unit& a, const Unit& b) { return dist(a, b) - extra(a, b); }
float hpPct(const Unit& u) { return u.hp / u.st[ST_MAXHP]; }
float dmgMult() { return elapsed > SUDDEN_DEATH_AT ? 1 + (elapsed - SUDDEN_DEATH_AT) * 0.04f : 1; }
static float healMult() { return elapsed > SUDDEN_DEATH_AT ? 0.5f : 1; }
static const char* memberName(const Unit& u) { return teams[u.side].m[u.member].name; }

static void logf(const char* fmt, ...) {
  char* line = logLines[logHead];
  int n = snprintf(line, 56, "[R%lu %.1fs] ", (unsigned long)roundNo, elapsed);
  va_list ap; va_start(ap, fmt);
  vsnprintf(line + n, 56 - n, fmt, ap);
  va_end(ap);
  logHead = (logHead + 1) % LOG_LINES;
}

// ---------- generation ----------
static void randomMember(Member& m) {
  snprintf(m.name, sizeof m.name, "%s%s", NAME_START[pickN(NAME_START_N)], NAME_END[pickN(NAME_END_N)]);
  m.cls = pickN(HERO_COUNT);
  m.sprite = pickN(SPRITE_DESIGNS[m.cls]);
  memset(m.attrs, 0, sizeof m.attrs);
  for (int i = 0; i < ATTR_POINTS; i++) m.attrs[pickN(ATTR_COUNT)]++;
  for (int s = 0; s < SLOT_COUNT; s++) {
    int options[32], n = 0;   // >= items per slot
    for (int i = 0; i < ITEM_COUNT; i++)
      if (ITEMS[i].slot == s && (ITEMS[i].classMask & (1 << m.cls))) options[n++] = i;
    m.items[s] = options[pickN(n)];
  }
}

static void randomTeam(Team& t) {
  t.id = (uint32_t)random(1, 0x7fffffff);
  snprintf(t.name, sizeof t.name, "The %s %s", TEAM_ADJ[pickN(TEAM_ADJ_N)], TEAM_NOUN[pickN(TEAM_NOUN_N)]);
  t.wins = 0;
  t.n = 2;
  randomMember(t.m[0]);
  randomMember(t.m[1]);
}

// Solo monster challenger "{name} the {Monster}": random attribute points, no items.
static void randomMonster(Team& t) {
  Member& m = t.m[0];
  snprintf(m.name, sizeof m.name, "%s%s", NAME_START[pickN(NAME_START_N)], NAME_END[pickN(NAME_END_N)]);
  m.cls = HERO_COUNT + pickN(MONSTER_COUNT);
  m.sprite = 0;
  memset(m.attrs, 0, sizeof m.attrs);
  for (int i = 0; i < ATTR_POINTS; i++) m.attrs[pickN(ATTR_COUNT)]++;
  memset(m.items, NO_ITEM, sizeof m.items);
  t.id = (uint32_t)random(1, 0x7fffffff);
  snprintf(t.name, sizeof t.name, "%s the %s", m.name, CLASSES[m.cls].label);
  t.wins = 0;
  t.n = 1;
}

// New challenger: a solo monster MONSTER_CHANCE of the time, otherwise a team of two.
static void randomChallenger(Team& t) {
  if (frand(0, 1) < MONSTER_CHANCE) randomMonster(t); else randomTeam(t);
}

void buildStats(const Member& m, float* st) {
  memset(st, 0, sizeof(float) * ST_COUNT);
  const ClassDef& c = CLASSES[m.cls];
  for (int i = 0; i < c.nbase; i++) st[c.base[i].stat] = c.base[i].v;
  st[ST_HIT] = BASE_HIT;
  for (int a = 0; a < ATTR_COUNT; a++) st[ATTR_STAT[a]] += m.attrs[a] * PER_POINT[a];
  for (int s = 0; s < SLOT_COUNT; s++) {
    if (m.items[s] == NO_ITEM) continue;
    const ItemDef& it = ITEMS[m.items[s]];
    for (int i = 0; i < it.nmods; i++) st[it.mods[i].stat] += it.mods[i].v;
  }
  st[ST_HIT] = constrain(st[ST_HIT], 0.05f, 0.98f);
  st[ST_ATTACKCD] = max(0.3f, st[ST_ATTACKCD]);
}

void rosterStr(const Team& t, char* out, size_t n) {
  if (t.n == 1) snprintf(out, n, "%s (%s)", t.m[0].name, CLASSES[t.m[0].cls].label);
  else snprintf(out, n, "%s (%s), %s (%s)", t.m[0].name, CLASSES[t.m[0].cls].label,
                t.m[1].name, CLASSES[t.m[1].cls].label);
}

// ---------- movement ----------
static void moveToward(Unit& u, float tx, float ty, float dt, float stopDist) {
  float dx = tx - u.x, dy = ty - u.y, d = hypotf(dx, dy);
  if (d <= stopDist || d == 0) return;
  float step = min(u.st[ST_SPEED] * dt, d - stopDist);
  u.x += dx / d * step;
  u.y += dy / d * step;
}

// Back away; strafe sideways near the wall so the unit slides along it instead of pinning.
static void moveAway(Unit& u, const Unit& from, float dt, float speedMult) {
  float dx = u.x - from.x, dy = u.y - from.y, d = hypotf(dx, dy);
  if (d == 0) d = 1;
  dx /= d; dy /= d;
  float toCenter = hypotf(u.x - ARENA_X, u.y - ARENA_Y) / ARENA_R;
  float strafe = toCenter > 0.7f ? 1.2f : 0.3f;
  float mx = dx - dy * u.strafeDir * strafe, my = dy + dx * u.strafeDir * strafe;
  float m = hypotf(mx, my); if (m == 0) m = 1;
  u.x += mx / m * u.st[ST_SPEED] * speedMult * dt;
  u.y += my / m * u.st[ST_SPEED] * speedMult * dt;
}

// ---------- targeting ----------
static int nearestOf(int ui, bool enemies, bool tauntersOnly) {
  const Unit& u = units[ui];
  int best = -1; float bd = 1e9;
  for (int j = 0; j < nUnits; j++) {
    const Unit& o = units[j];
    if (!o.alive() || (o.side != u.side) != enemies) continue;
    float d = dist(u, o);
    if (tauntersOnly && !(o.st[ST_TAUNT] > 0 && d <= o.st[ST_TAUNT])) continue;
    if (d < bd) { bd = d; best = j; }
  }
  return best;
}

// Enemy tanks within their taunt radius pull aggro; otherwise nearest enemy.
static int pickTarget(int ui) {
  int t = nearestOf(ui, true, true);
  return t >= 0 ? t : nearestOf(ui, true, false);
}

// ---------- combat ----------
static void addFloater(const Unit& t, const char* text, uint8_t color, float dx) {
  Floater& f = floaters[floaterNext];
  floaterNext = (floaterNext + 1) % MAX_FLOAT;
  f.active = true; f.x = t.x + dx; f.y = t.y - t.r; f.t = 0; f.color = color;
  strncpy(f.text, text, sizeof f.text - 1); f.text[sizeof f.text - 1] = 0;
}

// One attack = one hit roll, then a physical and/or magic component based on class scaling.
static void dealHit(int si, int ti) {
  Unit& src = units[si]; Unit& tgt = units[ti];
  if (!tgt.alive()) return;
  if (frand(0, 1) > src.st[ST_HIT]) { addFloater(tgt, "miss", FX_MISS, 0); return; }
  const ClassDef& c = CLASSES[src.cls];
  float power[2] = { src.st[ST_PHYS] * c.scPhys, src.st[ST_MAG] * c.scMag };
  int dmg[2] = { 0, 0 }, parts = 0;
  for (int k = 0; k < 2; k++) {
    if (power[k] < 1) continue;
    float mit = k == 0 ? tgt.st[ST_ARMOR] : tgt.st[ST_RES];
    dmg[k] = (int)roundf(max(1.0f, power[k] - mit * 0.5f) * frand(0.85f, 1.15f) * dmgMult());
    parts++;
  }
  int i = 0;
  for (int k = 0; k < 2; k++) {
    if (!dmg[k]) continue;
    tgt.hp = max(0.0f, tgt.hp - dmg[k]);
    char buf[6]; snprintf(buf, sizeof buf, "-%d", dmg[k]);
    addFloater(tgt, buf, k == 0 ? FX_PHYS : FX_MAG, (i - (parts - 1) / 2.0f) * 22);
    i++;
  }
  if (!tgt.alive()) logf("%s defeated %s", memberName(src), memberName(tgt));
}

static void meleeAttack(int ui, int ti) {
  dealHit(ui, ti);
  units[ui].cd = units[ui].st[ST_ATTACKCD];
  units[ui].swing = 0.15f;
}

static void rangedAttack(int ui, int ti) {
  Unit& u = units[ui];
  for (auto& p : projs) {
    if (p.active) continue;
    p.active = true; p.x = u.x; p.y = u.y; p.angle = 0; p.src = ui; p.tgt = ti;
    p.kind = CLASSES[u.cls].proj;
    break;
  }
  u.cd = u.st[ST_ATTACKCD];
}

static void heal(int ui, int ti) {
  Unit& u = units[ui]; Unit& t = units[ti];
  u.healTimer = u.st[ST_HEALCD];
  // heals roll against hit chance like attacks; a miss still uses the cooldown
  if (frand(0, 1) > u.st[ST_HIT]) { addFloater(t, "miss", FX_MISS, 0); return; }
  int amt = (int)roundf((u.st[ST_HEALBASE] + u.st[ST_MAG] * u.st[ST_HEALSCALE]) * frand(0.9f, 1.1f) * healMult());
  int real = min(amt, (int)(t.st[ST_MAXHP] - t.hp));
  t.hp += real;
  for (auto& b : beams) if (!b.active) { b.active = true; b.a = ui; b.b = ti; b.t = 0; break; }
  char buf[6]; snprintf(buf, sizeof buf, "+%d", real);
  addFloater(t, buf, FX_HEAL, 0);
}

static void approachAndStrike(int ui, int ti, float dt) {
  if (ti < 0) return;
  Unit& u = units[ui]; Unit& t = units[ti];
  u.target = ti;
  if (reach(u, t) > u.st[ST_RANGE]) moveToward(u, t.x, t.y, dt, u.st[ST_RANGE] * 0.9f + extra(u, t));
  else if (u.cd <= 0) meleeAttack(ui, ti);
}

// ---------- AI behaviors ----------
static void behaveMelee(int ui, float dt) { approachAndStrike(ui, pickTarget(ui), dt); }

// Protect the most-injured ally: hit whoever is closest to them.
static void behaveTank(int ui, float dt) {
  Unit& u = units[ui];
  int ward = -1;
  for (int j = 0; j < nUnits; j++)
    if (j != ui && units[j].side == u.side && units[j].alive() && (ward < 0 || hpPct(units[j]) < hpPct(units[ward]))) ward = j;
  int t = -1;
  if (ward >= 0) {
    int e = nearestOf(ward, true, false);
    if (e >= 0 && dist(units[e], units[ward]) < 160) t = e;
  }
  approachAndStrike(ui, t >= 0 ? t : nearestOf(ui, true, false), dt);
}

static void behaveRanged(int ui, float dt) {
  Unit& u = units[ui];
  int ti = pickTarget(ui);
  if (ti < 0) return;
  Unit& t = units[ti];
  u.target = ti;
  float d = reach(u, t);
  if (d < u.st[ST_PREFDIST] * 0.75f) moveAway(u, t, dt, u.st[ST_KITEMULT]);   // backpedal is slower
  else if (d > u.st[ST_RANGE]) moveToward(u, t.x, t.y, dt, u.st[ST_RANGE] * 0.9f + extra(u, t));
  if (d <= u.st[ST_RANGE] && u.cd <= 0) rangedAttack(ui, ti);
}

static void behaveHealer(int ui, float dt) {
  Unit& u = units[ui];
  int threat = pickTarget(ui);
  int hurt = -1, buddy = -1;
  for (int j = 0; j < nUnits; j++) {
    const Unit& a = units[j];
    if (a.side != u.side || !a.alive()) continue;
    if (hpPct(a) < 0.95f && (hurt < 0 || hpPct(a) < hpPct(units[hurt]))) hurt = j;
    if (j != ui && buddy < 0 && CLASSES[a.cls].behavior != B_HEALER) buddy = j;
  }
  if (hurt >= 0) {
    u.target = hurt;
    if (dist(u, units[hurt]) > u.st[ST_HEALRANGE]) moveToward(u, units[hurt].x, units[hurt].y, dt, u.st[ST_HEALRANGE] * 0.8f);
    else if (u.healTimer <= 0) heal(ui, hurt);
  } else if (buddy >= 0 && threat >= 0) {
    // stand behind buddy, on the side away from the threat
    const Unit& b = units[buddy]; const Unit& th = units[threat];
    float dx = b.x - th.x, dy = b.y - th.y, d = hypotf(dx, dy); if (d == 0) d = 1;
    u.target = -1;
    moveToward(u, b.x + dx / d * 70, b.y + dy / d * 70, dt, 4);
  } else if (threat >= 0 && reach(u, units[threat]) > u.st[ST_RANGE]) {
    // no one to support: go fight
    u.target = threat;
    moveToward(u, units[threat].x, units[threat].y, dt, u.st[ST_RANGE] * 0.9f + extra(u, units[threat]));
  }
  if (threat >= 0 && reach(u, units[threat]) <= u.st[ST_RANGE] && u.cd <= 0) meleeAttack(ui, threat);
}

// ---------- physics ----------
static void separate() {
  for (int i = 0; i < nUnits; i++) for (int j = i + 1; j < nUnits; j++) {
    Unit& a = units[i]; Unit& b = units[j];
    if (!a.alive() || !b.alive()) continue;
    float dx = b.x - a.x, dy = b.y - a.y, d = hypotf(dx, dy);
    if (d == 0) d = 0.01f;
    float overlap = a.r + b.r - d;
    if (overlap > 0) {
      float px = dx / d * overlap / 2, py = dy / d * overlap / 2;
      a.x -= px; a.y -= py; b.x += px; b.y += py;
    }
  }
}

static void clampToArena(Unit& u) {
  float dx = u.x - ARENA_X, dy = u.y - ARENA_Y, d = hypotf(dx, dy);
  float mx = ARENA_R - u.r - 2;
  if (d > mx) { u.x = ARENA_X + dx / d * mx; u.y = ARENA_Y + dy / d * mx; }
}

// ---------- boards persistence ----------
// Text file, one entry per line, '|' separated:
//   L|id|wins|name|roster
//   X|wins|round|name|beatenBy|roster
//   R|round
static void saveBoards() {
  File f = LittleFS.open(BOARDS_FILE, "w");
  if (!f) return;
  f.printf("R|%lu\n", (unsigned long)roundNo);
  for (int i = 0; i < nLeaders; i++)
    f.printf("L|%lu|%u|%s|%s\n", (unsigned long)leaders[i].id, leaders[i].wins, leaders[i].name, leaders[i].roster);
  for (int i = 0; i < nLosers; i++)
    f.printf("X|%u|%lu|%s|%s|%s\n", losers[i].wins, (unsigned long)losers[i].round, losers[i].name, losers[i].beatenBy, losers[i].roster);
  f.close();
}

static void copyField(char* dst, size_t n, char*& p) {
  char* end = strchr(p, '|');
  if (end) *end = 0;
  strncpy(dst, p, n - 1); dst[n - 1] = 0;
  p = end ? end + 1 : p + strlen(p);
}

static void loadBoards() {
  nLeaders = nLosers = 0;
  File f = LittleFS.open(BOARDS_FILE, "r");
  if (!f) return;
  char line[200];
  while (f.available()) {
    size_t n = f.readBytesUntil('\n', line, sizeof line - 1);
    line[n] = 0;
    char* p = line + 2; char num[16];
    if (line[0] == 'R') { roundNo = strtoul(p, nullptr, 10); }
    else if (line[0] == 'L' && nLeaders < MAX_LEADERS) {
      LeaderEntry& e = leaders[nLeaders++];
      copyField(num, sizeof num, p); e.id = strtoul(num, nullptr, 10);
      copyField(num, sizeof num, p); e.wins = atoi(num);
      copyField(e.name, sizeof e.name, p);
      copyField(e.roster, sizeof e.roster, p);
    } else if (line[0] == 'X' && nLosers < MAX_LOSERS) {
      LoserEntry& e = losers[nLosers++];
      copyField(num, sizeof num, p); e.wins = atoi(num);
      copyField(num, sizeof num, p); e.round = strtoul(num, nullptr, 10);
      copyField(e.name, sizeof e.name, p);
      copyField(e.beatenBy, sizeof e.beatenBy, p);
      copyField(e.roster, sizeof e.roster, p);
    }
  }
  f.close();
}

void gameClearBoards() {
  nLeaders = nLosers = 0;
  saveBoards();
}

// ---------- rounds ----------
static void startRound() {
  roundNo++;
  nUnits = 0;
  memset(projs, 0, sizeof projs);
  memset(floaters, 0, sizeof floaters);
  memset(beams, 0, sizeof beams);
  winner = -1; elapsed = 0; intermission = 0;
  for (int side = 0; side < 2; side++) {
    float dir = side == 0 ? -1 : 1;
    for (int i = 0; i < teams[side].n; i++) {
      const Member& m = teams[side].m[i];
      Unit& u = units[nUnits++];
      u.side = side; u.cls = m.cls; u.member = i;
      buildStats(m, u.st);
      u.size = isMonster(m.cls) ? MONSTER_SIZE : 1;
      u.r = UNIT_R * u.size;
      uint8_t b = CLASSES[m.cls].behavior;
      bool front = b == B_MELEE || b == B_TANK;
      u.hp = u.st[ST_MAXHP];
      u.x = ARENA_X + dir * ARENA_R * (front ? 0.45f : 0.75f);
      u.y = ARENA_Y + (teams[side].n == 1 ? 0 : i == 0 ? -40 : 40);
      u.cd = frand(0, 0.5f); u.healTimer = 0; u.swing = 0; u.target = -1;
      u.strafeDir = random(2) ? 1 : -1;
      u.facing = side == 0 ? 1 : -1;
    }
  }
  logf("%s (%uW) vs %s", teams[0].name, teams[0].wins, teams[1].name);
}

static void endRound(int ws, const char* reason) {
  winner = ws;
  intermission = INTERMISSION;
  Team& w = teams[ws]; Team& l = teams[1 - ws];
  w.wins++;

  // leaderboard: update or insert, keep sorted by wins
  int idx = -1;
  for (int i = 0; i < nLeaders; i++) if (leaders[i].id == w.id) idx = i;
  if (idx < 0) {
    if (nLeaders < MAX_LEADERS) idx = nLeaders++;
    else if (leaders[MAX_LEADERS - 1].wins <= w.wins) idx = MAX_LEADERS - 1;   // replace lowest entry
    if (idx >= 0) {
      leaders[idx].id = w.id;
      strncpy(leaders[idx].name, w.name, sizeof leaders[idx].name);
      rosterStr(w, leaders[idx].roster, sizeof leaders[idx].roster);
    }
  }
  if (idx >= 0) {
    leaders[idx].wins = w.wins;
    while (idx > 0 && leaders[idx - 1].wins < leaders[idx].wins) {
      LeaderEntry tmp = leaders[idx - 1]; leaders[idx - 1] = leaders[idx]; leaders[idx] = tmp; idx--;
    }
  }

  // loser board: newest first
  if (nLosers < MAX_LOSERS) nLosers++;
  memmove(&losers[1], &losers[0], sizeof(LoserEntry) * (nLosers - 1));
  LoserEntry& e = losers[0];
  strncpy(e.name, l.name, sizeof e.name);
  e.wins = l.wins;
  strncpy(e.beatenBy, w.name, sizeof e.beatenBy);
  e.round = roundNo;
  rosterStr(l, e.roster, sizeof e.roster);

  boardsDirty = true;   // written by gameUpdate() on the save interval
  logf("%s win%s%s (%u total)", w.name, reason ? " " : "", reason ? reason : "", w.wins);
}

void gameNewTeams() {
  randomTeam(teams[0]);
  randomChallenger(teams[1]);
  startRound();
}

void gameBegin() {
  memset(logLines, 0, sizeof logLines);
  loadBoards();
  gameNewTeams();
}

// ---------- update ----------
void gameUpdate(float dt) {
  if (boardsDirty && millis() - lastSaveMs >= BOARDS_SAVE_MS) {
    saveBoards();
    boardsDirty = false;
    lastSaveMs = millis();
  }
  for (auto& b : beams) if (b.active && (b.t += dt) >= 0.35f) b.active = false;
  for (auto& f : floaters) if (f.active) { f.t += dt; f.y -= 30 * dt; if (f.t >= 0.9f) f.active = false; }

  if (winner >= 0) {
    intermission -= dt;
    if (intermission <= 0) {
      // winners stay as champion; a fresh random team challenges them
      if (winner == 1) teams[0] = teams[1];
      randomChallenger(teams[1]);
      startRound();
    }
    return;
  }

  elapsed += dt;
  for (int i = 0; i < nUnits; i++) {
    Unit& u = units[i];
    if (!u.alive()) continue;
    u.cd -= dt; u.healTimer -= dt; u.swing -= dt;
    switch (CLASSES[u.cls].behavior) {
      case B_MELEE:  behaveMelee(i, dt); break;
      case B_TANK:   behaveTank(i, dt); break;
      case B_RANGED: behaveRanged(i, dt); break;
      case B_HEALER: behaveHealer(i, dt); break;
    }
    if (u.target >= 0) u.facing = units[u.target].x < u.x ? -1 : 1;
  }
  separate();
  for (int i = 0; i < nUnits; i++) clampToArena(units[i]);

  for (auto& p : projs) {
    if (!p.active) continue;
    Unit& t = units[p.tgt];
    if (!t.alive()) { p.active = false; continue; }
    float dx = t.x - p.x, dy = t.y - p.y, d = hypotf(dx, dy);
    float step = PROJECTILE_SPEED * dt;
    if (d <= t.r || step >= d) { dealHit(p.src, p.tgt); p.active = false; continue; }
    p.x += dx / d * step; p.y += dy / d * step;
    p.angle = atan2f(dy, dx);
  }

  bool aliveSide[2] = { false, false };
  for (int i = 0; i < nUnits; i++) if (units[i].alive()) aliveSide[units[i].side] = true;
  if (!aliveSide[0] || !aliveSide[1]) {
    endRound(aliveSide[0] ? 0 : 1, nullptr);
  } else if (elapsed >= TIME_LIMIT) {
    // average HP % so a solo monster and a team of two compare fairly
    float score[2] = { 0, 0 };
    for (int i = 0; i < nUnits; i++) score[units[i].side] += hpPct(units[i]) / teams[units[i].side].n;
    int ws = score[0] == score[1] ? (int)random(2) : (score[0] > score[1] ? 0 : 1);
    endRound(ws, "on time (HP %)");
  }
}
