const canvas = document.getElementById('arena');
const ctx = canvas.getContext('2d');
const W = 640, H = 640;   // world size; the canvas is drawn at its on-screen size (fitCanvas)
const ARENA = { x: W / 2, y: H / 2, r: Math.min(W, H) / 2 - 24 };
const UNIT_R = 12;
const PROJECTILE_SPEED = 340;
const SUDDEN_DEATH_AT = 45;   // seconds: damage ramps up, healing halved
const TIME_LIMIT = 120;       // seconds: higher total HP % wins
const INTERMISSION = 2.5;     // seconds between rounds (sim time)
const SIDE_COLORS = ['#2a9d4b', '#c0392b'];
const SIDE_LABELS = ['Champion', 'Challenger'];
const FX_COLORS = { phys: '#1f6fe0', mag: '#e6b800', heal: '#e6b800', miss: '#888' };

// teams[0] = reigning champion (previous winner), teams[1] = new random challenger
let teams, units, projectiles, beams, floaters, winner, elapsed, intermission;
let round = 0;
let boards = { leaders: [], losers: [] };
let timeScale = 8, paused = false;   // default 8x
// Title screen break: after each round whose number (shown on screen) is a multiple of
// settings.titleEvery, the home page (index.html) shows;
// its own countdown (with Pause) ends the break.
let settings = loadSettings();
let titleOn = false;                 // title screen showing
let titleShownFor = 0;               // round the title last showed after (shows once per multiple)

// ---------- helpers ----------
const rand = (a, b) => a + Math.random() * (b - a);
const pick = arr => arr[Math.floor(Math.random() * arr.length)];
const dist = (a, b) => Math.hypot(a.x - b.x, a.y - b.y);
const alive = u => u.hp > 0;
const enemiesOf = u => units.filter(o => o.side !== u.side && alive(o));
const alliesOf = u => units.filter(o => o.side === u.side && alive(o));
const nearest = (u, list) => list.reduce((best, o) => (!best || dist(u, o) < dist(u, best) ? o : best), null);
const hpPct = u => u.hp / u.stats.maxHp;
// Per-unit size: monsters are MONSTER_SIZE x bigger. Ranges are measured as if both were hero-sized,
// i.e. center distance minus the extra radius of each unit.
const radius = u => u.r || UNIT_R;
const extra = (u, t) => radius(u) - UNIT_R + radius(t) - UNIT_R;
const reach = (u, t) => dist(u, t) - extra(u, t);
const esc = s => String(s).replace(/[&<>"]/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' }[c]));
const dmgMult = () => (elapsed > SUDDEN_DEATH_AT ? 1 + (elapsed - SUDDEN_DEATH_AT) * 0.04 : 1);
const healMult = () => (elapsed > SUDDEN_DEATH_AT ? 0.5 : 1);

// ---------- generation ----------
let uidCounter = 0;
const uid = () => Date.now().toString(36) + (uidCounter++).toString(36) + Math.random().toString(36).slice(2, 6);

function randomAttrs() {
  const a = Object.fromEntries(ATTRS.map(k => [k, 0]));
  for (let i = 0; i < ATTR_POINTS; i++) a[pick(ATTRS)]++;
  return a;
}

const itemsFor = (cls, slot) =>
  Object.keys(ITEMS).filter(id => ITEMS[id].slot === slot && ITEMS[id].classes.includes(cls));

// Sprite design keys for a class: 'A' = SPRITES[cls], others from SPRITE_VARIANTS (sprite-variants.js, optional).
// A class with spriteAs (Summoner) uses another class's designs.
const spriteClass = cls => CLASSES[cls]?.spriteAs || cls;
const spriteKeys = cls =>
  ['A', ...Object.keys((typeof SPRITE_VARIANTS !== 'undefined' && SPRITE_VARIANTS[spriteClass(cls)]) || {})];
const spriteRows = (cls, key) => {
  cls = spriteClass(cls);
  return (key !== 'A' && typeof SPRITE_VARIANTS !== 'undefined' && SPRITE_VARIANTS[cls]?.[key]) ||
    SPRITES[cls] || SPRITE_MONSTERS[cls];
};

function randomMember() {
  const cls = pick(HERO_CLASSES);
  return {
    name: pick(NAME_START) + pick(NAME_END),
    cls,
    sprite: pick(spriteKeys(cls)),
    attrs: randomAttrs(),
    items: SLOTS.map(slot => pick(itemsFor(cls, slot))),
  };
}

function randomMonster() {
  const cls = pick(MONSTER_CLASSES);
  const name = pick(NAME_START) + pick(NAME_END);
  return { id: uid(), name: `${name} the ${CLASSES[cls].label}`, wins: 0, monster: true,
           members: [{ name, cls, sprite: 'A', attrs: randomAttrs(), items: [] }] };
}

function randomTeam() {
  return { id: uid(), name: `The ${pick(TEAM_ADJ)} ${pick(TEAM_NOUN)}`, wins: 0,
           members: [randomMember(), randomMember()] };
}

// New challenger: a solo monster MONSTER_CHANCE of the time, otherwise a team of two.
const randomChallenger = () => (Math.random() < MONSTER_CHANCE ? randomMonster() : randomTeam());

function buildStats(m) {
  const s = { ...CLASSES[m.cls].base, hit: BASE_HIT };
  for (const k of ATTRS) s[k === 'acc' ? 'hit' : k] += m.attrs[k] * PER_POINT[k];
  for (const id of m.items) {
    for (const [k, v] of Object.entries(ITEMS[id].mods)) s[k] = (s[k] || 0) + v;
  }
  s.hit = Math.min(0.98, Math.max(0.05, s.hit));
  s.attackCd = Math.max(0.3, s.attackCd);
  return s;
}

const rosterStr = t => t.members.map(m => `${m.name} (${CLASSES[m.cls].label})`).join(', ');

// Snapshot of a character for the leaderboard (saved in browser storage and data/boards.json):
// what it was built from plus its stats and gear as they were, so later balance changes don't
// alter the record.
const STAT_KEYS = ['maxHp', 'armor', 'res', 'speed', 'phys', 'mag', 'hit', 'range', 'attackCd'];
function memberRecord(m) {
  const st = buildStats(m), stats = {};
  for (const k of STAT_KEYS) stats[k] = +(+st[k]).toFixed(k === 'hit' || k === 'attackCd' ? 2 : 1);
  return { name: m.name, cls: m.cls, classLabel: CLASSES[m.cls].label, sprite: m.sprite || 'A',
    attrs: { ...m.attrs }, items: [...m.items],
    gear: m.items.map(id => `${ITEMS[id].slot}: ${ITEMS[id].name}`), stats };
}

// Character card as on the arena page (team panel and Boards view). r = memberRecord(...).
function memberCard(r, color) {
  const s = r.stats;
  const pts = ATTRS.map(k => `${ATTR_LABEL[k]} ${r.attrs[k] ?? 0}`).join(' ');
  return `<div class="unit" style="border-color:${color}">
    <h3>${esc(r.name)} — ${esc(r.classLabel)}</h3>
    <div class="sub">${r.gear.map(esc).join(' · ') || 'monster: no items'}<br>points: ${pts}</div>
    <div class="stats">HP ${s.maxHp} ARM ${s.armor} RES ${s.res} SPD ${s.speed}<br>` +
    `PHY ${+(+s.phys).toFixed(1)} MAG ${+(+s.mag).toFixed(1)} HIT ${Math.round(s.hit * 100)}% RNG ${s.range} CD ${+(+s.attackCd).toFixed(2)}s</div>
  </div>`;
}

// ---------- movement ----------
function moveToward(u, tx, ty, dt, stopDist = 0) {
  const dx = tx - u.x, dy = ty - u.y;
  const d = Math.hypot(dx, dy);
  if (d <= stopDist || d === 0) return;
  const step = Math.min(u.stats.speed * dt, d - stopDist);
  u.x += (dx / d) * step;
  u.y += (dy / d) * step;
}

// Back away from a point; strafe sideways so the unit slides along the wall instead of pinning.
function moveAway(u, from, dt, speedMult = 1) {
  let dx = u.x - from.x, dy = u.y - from.y;
  const d = Math.hypot(dx, dy) || 1;
  dx /= d; dy /= d;
  const toCenter = Math.hypot(u.x - ARENA.x, u.y - ARENA.y) / ARENA.r;
  const strafe = toCenter > 0.7 ? 1.2 : 0.3;
  const mx = dx - dy * u.strafeDir * strafe, my = dy + dx * u.strafeDir * strafe;
  const m = Math.hypot(mx, my) || 1;
  u.x += (mx / m) * u.stats.speed * speedMult * dt;
  u.y += (my / m) * u.stats.speed * speedMult * dt;
}

// ---------- combat ----------
// Damage, heal and miss numbers: rise for FLOAT_LIFE s, solid until the last FLOAT_FADE s.
// All of a unit's numbers share one stack of up to FLOAT_STACK rows: a new row pushes the
// older ones up (FLOAT_GAP px apart) and starts the oldest fading once there are more than 3.
// A hit with physical and magic parts is one row, side by side (newRow = false for the 2nd part).
const FLOAT_LIFE = 3.0, FLOAT_FADE = 0.8, FLOAT_STACK = 3, FLOAT_GAP = 15, FLOAT_RISE = 10;
let floaterRow = 0;
function floater(t, text, color, dx = 0, newRow = true) {
  const y = t.y - radius(t);
  if (newRow) {
    const live = floaters.filter(f => f.unit === t && f.t < FLOAT_LIFE - FLOAT_FADE);
    const rows = [...new Set(live.map(f => f.row))].sort((a, b) => b - a);   // newest first
    let top = y;
    rows.forEach((row, i) => {
      const parts = live.filter(f => f.row === row);
      const ny = Math.min(parts[0].y, top - FLOAT_GAP);
      parts.forEach(f => { f.y = ny; if (i >= FLOAT_STACK - 1) f.t = FLOAT_LIFE - FLOAT_FADE; });
      top = ny;
    });
    floaterRow++;
  }
  floaters.push({ unit: t, row: floaterRow, x: t.x + dx, y, text, color, t: 0 });
}

// One attack = one hit roll, then a physical and/or magic component based on class scaling.
function dealHit(src, tgt) {
  if (!alive(tgt)) return;
  if (Math.random() > src.stats.hit) { floater(tgt, 'miss', FX_COLORS.miss); return; }
  // Slime: a summoned sphere that hits it is absorbed and does no damage
  if (src.minion && tgt.stats.absorbSummons) { src.hp = 0; floater(tgt, 'absorbed', FX_COLORS.mag); return; }
  const sc = CLASSES[src.cls].scaling;
  const parts = [];
  for (const type of ['phys', 'mag']) {
    const power = src.stats[type] * (sc[type] || 0);
    if (power < 1) continue;
    const mitigation = type === 'phys' ? tgt.stats.armor : tgt.stats.res;
    const ward = src.minion ? 1 - (tgt.stats.summonWard || 0) : 1;   // Warded Shield vs summoned creatures
    parts.push({ type, dmg: Math.round(Math.max(1, power - mitigation * 0.5) * rand(0.85, 1.15) * dmgMult() * ward) });
  }
  let dealt = 0;
  parts.forEach((p, i) => {
    dealt += Math.min(tgt.hp, p.dmg);
    tgt.hp = Math.max(0, tgt.hp - p.dmg);
    floater(tgt, `-${p.dmg}`, FX_COLORS[p.type], (i - (parts.length - 1) / 2) * 22, i === 0);
  });
  // Life drain (Necromancer, Giant Skull): heal a fraction of the damage actually dealt.
  const drained = Math.min(src.stats.maxHp - src.hp, Math.round(dealt * (src.stats.drain || 0)));
  if (drained > 0) { src.hp += drained; floater(src, `+${drained}`, FX_COLORS.heal); }
  if (!alive(tgt) && !tgt.minion) log(`${src.name} defeated ${tgt.name}`, SIDE_COLORS[src.side]);
}

function meleeAttack(u, t) {
  dealHit(u, t);
  u.cd = u.stats.attackCd;
  u.swing = 0.15;
}

function rangedAttack(u, t) {
  projectiles.push({ x: u.x, y: u.y, src: u, tgt: t, kind: CLASSES[u.cls].projectile });
  u.cd = u.stats.attackCd;
}

function heal(u, t) {
  u.healTimer = u.stats.healCd;
  // heals roll against hit chance like attacks; a miss still uses the cooldown
  if (Math.random() > u.stats.hit) { floater(t, 'miss', FX_COLORS.miss); return; }
  const amt = Math.round((u.stats.healBase + u.stats.mag * u.stats.healScale) * rand(0.9, 1.1) * healMult());
  const real = Math.min(amt, t.stats.maxHp - t.hp);
  t.hp += real;
  beams.push({ a: u, b: t, t: 0 });
  floater(t, `+${real}`, FX_COLORS.heal);
}

// Enemy tanks within their taunt radius pull aggro; otherwise nearest enemy.
// Monsters ignore summoned spheres: never target or chase them.
function pickTarget(u) {
  const enemies = enemiesOf(u).filter(e => !(CLASSES[u.cls].monster && e.minion));
  const taunters = enemies.filter(e => e.stats.tauntRadius && dist(u, e) <= e.stats.tauntRadius);
  return nearest(u, taunters.length ? taunters : enemies);
}

function approachAndStrike(u, t, dt) {
  if (!t) return;
  u.target = t;
  if (reach(u, t) > u.stats.range) moveToward(u, t.x, t.y, dt, u.stats.range * 0.9 + extra(u, t));
  else if (u.cd <= 0) meleeAttack(u, t);
}

// ---------- summoning ----------
const MINION_SIZE = 0.5;   // spheres are drawn and collide at 0.5x a hero
function summon(u, t) {
  u.summonTimer = u.stats.summonCd;
  const base = CLASSES.sphere.base, mag = u.stats.mag;
  const stats = { ...base, hit: u.stats.hit,
    maxHp: Math.round(base.maxHp + mag * u.stats.summonHp), mag: base.mag + mag * u.stats.summonPower };
  // appear beside the summoner, on the side toward its target
  const a = Math.atan2(t.y - u.y, t.x - u.x) + rand(-0.8, 0.8);
  units.push({
    name: '', cls: 'sphere', side: u.side, stats, hp: stats.maxHp, size: MINION_SIZE, r: UNIT_R * MINION_SIZE,
    x: u.x + Math.cos(a) * 22, y: u.y + Math.sin(a) * 22,
    cd: 0.4, healTimer: 0, swing: 0, target: null, strafeDir: 1, facing: 1,
    minion: true, owner: u, life: u.stats.summonLife,
  });
  beams.push({ a: u, b: units[units.length - 1], t: 0, color: FX_COLORS.mag });
}

// Spheres expire after their lifetime or when their summoner dies, and are removed (no X mark).
function updateMinions(dt) {
  for (const m of units) if (m.minion && alive(m) && ((m.life -= dt) <= 0 || !alive(m.owner))) m.hp = 0;
  units = units.filter(o => !o.minion || alive(o));
}

// ---------- AI behaviors ----------
const BEHAVIORS = {
  melee(u, dt) {
    approachAndStrike(u, pickTarget(u), dt);
  },

  // Protect the most-injured ally: hit whoever is closest to them.
  tank(u, dt) {
    const enemies = enemiesOf(u);
    if (!enemies.length) return;
    const ward = alliesOf(u).filter(a => a !== u && !a.minion).sort((a, b) => hpPct(a) - hpPct(b))[0];
    let t = null;
    if (ward) {
      const e = nearest(ward, enemies);
      if (dist(e, ward) < 160) t = e;
    }
    approachAndStrike(u, t || nearest(u, enemies), dt);
  },

  ranged(u, dt) {
    const t = pickTarget(u);
    if (!t) return;
    u.target = t;
    const d = reach(u, t);
    if (d < u.stats.preferredDist * 0.75) moveAway(u, t, dt, u.stats.kiteSpeedMult); // backpedal is slower
    else if (d > u.stats.range) moveToward(u, t.x, t.y, dt, u.stats.range * 0.9 + extra(u, t));
    if (d <= u.stats.range && u.cd <= 0) rangedAttack(u, t);
  },

  // Kites like a ranged unit; summons spheres up to its cap, and fires a weak orb when at the cap.
  summoner(u, dt) {
    const t = pickTarget(u);
    if (!t) return;
    u.target = t;
    const d = reach(u, t);
    if (d < u.stats.preferredDist * 0.75) moveAway(u, t, dt, u.stats.kiteSpeedMult);
    else if (d > u.stats.range) moveToward(u, t.x, t.y, dt, u.stats.range * 0.9 + extra(u, t));
    u.summonTimer = (u.summonTimer ?? 0.5) - dt;
    const mine = units.filter(o => o.owner === u && alive(o)).length;
    if (mine < u.stats.summonMax) {
      if (u.summonTimer <= 0) summon(u, t);
    } else if (d <= u.stats.range && u.cd <= 0) rangedAttack(u, t);
  },

  healer(u, dt) {
    const allies = alliesOf(u).filter(a => !a.minion);   // summoned spheres aren't healed
    const threat = pickTarget(u);
    const hurt = allies.filter(a => hpPct(a) < 0.95).sort((a, b) => hpPct(a) - hpPct(b))[0];

    if (hurt) {
      u.target = hurt;
      if (dist(u, hurt) > u.stats.healRange) moveToward(u, hurt.x, hurt.y, dt, u.stats.healRange * 0.8);
      else if (u.healTimer <= 0) heal(u, hurt);
    } else {
      const buddy = allies.find(a => a !== u && CLASSES[a.cls].behavior !== 'healer');
      if (buddy && threat) {
        // stand behind buddy, on the side away from the threat
        const dx = buddy.x - threat.x, dy = buddy.y - threat.y;
        const d = Math.hypot(dx, dy) || 1;
        moveToward(u, buddy.x + (dx / d) * 70, buddy.y + (dy / d) * 70, dt, 4);
      } else if (threat && reach(u, threat) > u.stats.range) {
        // no one to support: go fight
        moveToward(u, threat.x, threat.y, dt, u.stats.range * 0.9 + extra(u, threat));
      }
    }
    if (threat && reach(u, threat) <= u.stats.range && u.cd <= 0) meleeAttack(u, threat);
  },
};

// ---------- physics ----------
function separate() {
  const live = units.filter(alive);
  for (let i = 0; i < live.length; i++) {
    for (let j = i + 1; j < live.length; j++) {
      const a = live[i], b = live[j];
      const dx = b.x - a.x, dy = b.y - a.y;
      const d = Math.hypot(dx, dy) || 0.01;
      const overlap = radius(a) + radius(b) - d;
      // Slime runs straight over summoned spheres, absorbing them, without being pushed or slowed.
      const sphere = a.minion && b.stats.absorbSummons ? a : b.minion && a.stats.absorbSummons ? b : null;
      if (sphere) {
        if (overlap > 0 && alive(sphere)) { sphere.hp = 0; floater(sphere === a ? b : a, 'absorbed', FX_COLORS.mag); }
        continue;
      }
      if (overlap > 0) {
        const px = (dx / d) * overlap / 2, py = (dy / d) * overlap / 2;
        a.x -= px; a.y -= py; b.x += px; b.y += py;
      }
    }
  }
}

function clampToArena(u) {
  const dx = u.x - ARENA.x, dy = u.y - ARENA.y;
  const d = Math.hypot(dx, dy);
  const max = ARENA.r - radius(u) - 2;
  if (d > max) {
    u.x = ARENA.x + (dx / d) * max;
    u.y = ARENA.y + (dy / d) * max;
  }
}

// ---------- rounds & boards ----------
function newGame() {
  teams = [randomTeam(), randomChallenger()];
  startRound();
}

function startRound() {
  round++;
  units = []; projectiles = []; beams = []; floaters = [];
  winner = null; elapsed = 0; intermission = 0;
  teams.forEach((team, side) => {
    const dir = side === 0 ? -1 : 1;
    team.members.forEach((m, i) => {
      const stats = buildStats(m);
      const size = CLASSES[m.cls].monster ? MONSTER_SIZE : 1;
      const front = ['melee', 'tank'].includes(CLASSES[m.cls].behavior);
      units.push({
        name: m.name, cls: m.cls, sprite: m.sprite, side, stats, hp: stats.maxHp, size, r: UNIT_R * size,
        x: ARENA.x + dir * ARENA.r * (front ? 0.45 : 0.75),
        y: ARENA.y + (team.members.length === 1 ? 0 : i === 0 ? -40 : 40),
        cd: rand(0, 0.5), healTimer: 0, swing: 0, target: null,
        strafeDir: Math.random() < 0.5 ? 1 : -1,
        facing: side === 0 ? 1 : -1,
      });
    });
  });
  renderRoster();
  renderBoards();
  log(`Round ${round}: ${teams[0].name} (${teams[0].wins}W) vs ${teams[1].name}`);
}

function endRound(winSide, reason) {
  winner = winSide;
  intermission = INTERMISSION;
  const w = teams[winSide], l = teams[1 - winSide];
  w.wins++;

  const entry = boards.leaders.find(e => e.id === w.id);
  if (entry) { entry.wins = w.wins; if (!entry.members) entry.members = w.members.map(memberRecord); }
  else boards.leaders.push({ id: w.id, name: w.name, wins: w.wins, roster: rosterStr(w), members: w.members.map(memberRecord) });
  boards.losers.unshift({ id: l.id, name: l.name, wins: l.wins, roster: rosterStr(l), beatenBy: w.name, round });
  trimBoards();

  saveBoards();
  renderBoards();
  log(`${w.name} win${reason ? ' ' + reason : ''} (${w.wins} total)`, SIDE_COLORS[winSide]);
}

// Leaderboard: top settings.leaderMax by wins. Loser board: last settings.loserMax.
function trimBoards() {
  boards.leaders.sort((a, b) => b.wins - a.wins);
  boards.leaders = boards.leaders.slice(0, settings.leaderMax);
  boards.losers = boards.losers.slice(0, settings.loserMax);
}

// ---------- boards file (permanent storage) ----------
// Served by tools/server/serve.js (http://localhost:8080), the boards and round are also kept
// in data/boards.json: loaded at start (it wins over this browser's storage) and written after
// every change. Opened as a local file there is no server; Download/Load in settings instead.
// Several arena windows (even in different browsers) share the file: it carries a revision
// number, a window checks it every few seconds and takes any newer boards, and a round result
// from a window that hasn't seen the latest boards is refused (the window then takes the file's).
// Clears, resets, size changes and Load are forced, so they always win.
const FILE_MODE = /^https?:$/.test(location.protocol || '');
const FILE_POLL_MS = 3000;
let fileState = FILE_MODE ? 'connecting' : 'off';   // off | connecting | ok | error
let fileRev = 0;                                     // revision of the file this window last saw
let filePutBusy = false, filePutAgain = false, filePutForce = false;
function boardsData() {
  return { version: 1, saved: new Date().toISOString(), round, leaders: boards.leaders, losers: boards.losers };
}
const boardsJson = () => JSON.stringify(boardsData());
function writeBoardsFile(force = false) {
  if (!FILE_MODE || fileState === 'connecting') return;
  if (force) filePutForce = true;
  if (filePutBusy) { filePutAgain = true; return; }
  filePutBusy = true;
  const forced = filePutForce;
  filePutForce = false;
  fetch('api/boards', { method: 'PUT', headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify({ ...boardsData(), baseRev: fileRev, force: forced }) })
    .then(r => (r.ok || r.status === 409 ? r.json().then(d => [r.status, d]) : Promise.reject(r.status)))
    .then(([status, d]) => {
      fileState = 'ok';
      if (status === 409) { if (!filePutForce) filePutAgain = false; adoptFile(d); }   // stale: take the file's
      else fileRev = d.rev;
    })
    .catch(() => { fileState = 'error'; })
    .finally(() => {
      filePutBusy = false;
      if (filePutAgain) { filePutAgain = false; writeBoardsFile(); }
    });
}
// Replace boards and round with a saved file's contents (server load or Load boards.json).
function applyBoardsData(d) {
  if (!d || !Array.isArray(d.leaders) || !Array.isArray(d.losers)) return false;
  boards = { leaders: d.leaders, losers: d.losers };
  if (Number.isFinite(d.round)) { round = d.round; titleShownFor = 0; }
  trimBoards();
  return true;
}
// Take boards changed by another window; saved to this browser's storage, not written back.
function adoptFile(d) {
  if (!applyBoardsData(d)) return;
  fileRev = d.rev || 0;
  saveLocal();
  renderBoards();
}
function loadBoardsFile() {
  if (!FILE_MODE) return;
  fetch('api/boards', { cache: 'no-store' })
    .then(r => (r.status === 204 ? null : r.ok ? r.json() : Promise.reject(r.status)))   // 204: no file yet
    .then(d => {
      fileState = 'ok';
      if (d && applyBoardsData(d)) {
        fileRev = d.rev || 0;
        log(`Boards loaded from data/boards.json (${boards.leaders.length} leaders, ${boards.losers.length} losers)`);
        saveLocal();
      } else saveBoards(true);   // first run: writes this browser's boards to the file
      renderBoards();
      setInterval(pollBoardsFile, FILE_POLL_MS);
    })
    .catch(() => { fileState = 'error'; log('No boards server: boards kept in this browser only', '#c0392b'); renderBoards(); });
}
function pollBoardsFile() {
  if (filePutBusy) return;
  fetch('api/boards', { cache: 'no-store' })
    .then(r => (r.ok && r.status !== 204 ? r.json() : null))
    .then(d => {
      fileState = 'ok';
      if (d && (d.rev || 0) > fileRev && !filePutBusy) { adoptFile(d); log('Boards updated from data/boards.json (changed in another window)'); }
    })
    .catch(() => { fileState = 'error'; });
}

// resets counts Reset Round Counter presses (settings.html adds 1), so a running or
// back-button-restored arena can tell a reset apart from its own earlier save.
let roundResets = 0;
const readStore = () => { try { return JSON.parse(localStorage.getItem(STORE_KEY) || 'null'); } catch { return null; } };

function loadBoards() {
  const d = readStore();
  if (d) {
    boards = { leaders: d.leaders || [], losers: d.losers || [] };
    round = d.round || 0;
    roundResets = d.resets || 0;
  }
}

function saveLocal() {
  try { localStorage.setItem(STORE_KEY, JSON.stringify({ ...boards, round, resets: roundResets })); } catch { /* ignore */ }
}
// force: a deliberate change (clear, reset, sizes, Load) that overrides other windows' boards.
function saveBoards(force = false) {
  // A reset made elsewhere (settings.html, or another arena tab) wins over this tab's round.
  const d = readStore();
  if (d && (d.resets || 0) > roundResets) {
    roundResets = d.resets; round = d.round || 0; titleShownFor = 0;
    log('Round counter reset');
  }
  saveLocal();
  writeBoardsFile(force);
}

// Apply changes made on settings.html: board clears, round reset, settings.
// Keeps this arena's own round number unless a reset happened since it last saw the store.
function syncFromStorage() {
  settings = loadSettings();
  const d = readStore();
  if (!d) return;
  boards = { leaders: d.leaders || [], losers: d.losers || [] };
  if ((d.resets || 0) !== roundResets) {
    roundResets = d.resets || 0;
    round = d.round || 0;
    titleShownFor = 0;
    log('Round counter reset');
  }
  renderBoards();
}

// ---------- DOM panels ----------
function log(msg, color = '#111') {
  const el = document.getElementById('log');
  const line = document.createElement('div');
  line.style.color = color;
  line.textContent = `[R${round} ${elapsed.toFixed(1)}s] ${msg}`;
  el.prepend(line);
  while (el.childNodes.length > 100) el.removeChild(el.lastChild);
}

function renderRoster() {
  const el = document.getElementById('roster');
  el.innerHTML = teams.map((team, side) => `
    <div class="team">
      <h2 style="color:${SIDE_COLORS[side]}">${SIDE_LABELS[side]}: ${esc(team.name)} — ${team.wins}W</h2>
      ${team.members.map(m => memberCard(memberRecord(m), SIDE_COLORS[side])).join('')}
    </div>`).join('');
}

const BOARD_SHOWN = 15;   // leaderboard rows on the arena page; the Boards view shows all
const leaderItems = (list, champId) => list.map(e => `
    <li class="${e.id === champId ? 'champ' : ''}">${esc(e.name)} — ${e.wins}W${e.id === champId ? ' ★' : ''}
      <div class="sub">${esc(e.roster)}</div></li>`).join('') || '<li class="sub">No winners yet</li>';
const openLeaders = new Set();   // Boards view: leader ids whose character cards are open
function renderBoards() {
  if (!$id('settings').hidden) renderSettings();
  const champId = teams && teams[0].wins > 0 ? teams[0].id : null;
  $id('leaders').innerHTML = leaderItems(boards.leaders.slice(0, BOARD_SHOWN), champId);
  if ($id('boards').hidden) return;
  $id('all-leaders-h').textContent = `Leaderboard: top ${settings.leaderMax} (${boards.leaders.length})`;
  $id('all-losers-h').textContent = `Loser Board: last ${settings.loserMax} (${boards.losers.length})`;
  $id('all-leaders').innerHTML = boards.leaders.map(e => `
    <li class="${e.id === champId ? 'champ' : ''}">
      <button class="team-btn" data-id="${esc(e.id)}" aria-expanded="${openLeaders.has(e.id)}">${openLeaders.has(e.id) ? '▾' : '▸'} ${esc(e.name)} — ${e.wins}W${e.id === champId ? ' ★' : ''}</button>
      <div class="sub">${esc(e.roster)}</div>
      ${!openLeaders.has(e.id) ? '' : e.members ? `<div class="cards">${e.members.map(m => memberCard(m, '#b8860b')).join('')}</div>`
        : '<div class="sub">No stats saved: this team was recorded before character stats were kept.</div>'}
    </li>`).join('') || '<li class="sub">No winners yet</li>';
  $id('all-losers').innerHTML = boards.losers.map(e => `
    <li>${esc(e.name)} — ${e.wins}W, lost to ${esc(e.beatenBy)} (R${e.round})
      <div class="sub">${esc(e.roster)}</div></li>`).join('') || '<li class="sub">No losers yet</li>';
}

// ---------- update ----------
function update(dt) {
  beams.forEach(b => (b.t += dt));
  beams = beams.filter(b => b.t < 0.35);
  floaters.forEach(f => { f.t += dt; f.y -= FLOAT_RISE * dt; });
  floaters = floaters.filter(f => f.t < FLOAT_LIFE);

  if (winner !== null) {
    intermission -= dt;
    if (intermission <= 0) {
      if (settings.titleEvery > 0 && round % settings.titleEvery === 0 && titleShownFor !== round) { titleShownFor = round; showTitle(); return; }
      // winners stay as champion; a fresh random team challenges them
      teams = [teams[winner], randomChallenger()];
      startRound();
    }
    return;
  }

  elapsed += dt;
  for (const u of units) {
    if (!alive(u)) continue;
    u.cd -= dt; u.healTimer -= dt; u.swing -= dt;
    BEHAVIORS[CLASSES[u.cls].behavior](u, dt);
  }
  updateMinions(dt);
  separate();
  units.forEach(clampToArena);

  for (const p of projectiles) {
    if (!alive(p.tgt)) { p.done = true; continue; }
    const dx = p.tgt.x - p.x, dy = p.tgt.y - p.y;
    const d = Math.hypot(dx, dy);
    const step = PROJECTILE_SPEED * dt;
    if (d <= radius(p.tgt) || step >= d) { dealHit(p.src, p.tgt); p.done = true; continue; }
    p.x += (dx / d) * step; p.y += (dy / d) * step;
    p.angle = Math.atan2(dy, dx);
  }
  projectiles = projectiles.filter(p => !p.done);

  // summoned spheres don't count: a side is beaten when its real members are down
  const aliveSide = [0, 1].map(s => units.some(u => u.side === s && alive(u) && !u.minion));
  if (!aliveSide[0] || !aliveSide[1]) {
    endRound(aliveSide[0] ? 0 : 1);
  } else if (elapsed >= TIME_LIMIT) {
    // average HP % so a solo monster and a team of two compare fairly
    const score = s => { const us = units.filter(u => u.side === s && !u.minion); return us.reduce((t, u) => t + hpPct(u), 0) / us.length; };
    const a = score(0), b = score(1);
    endRound(a === b ? (Math.random() < 0.5 ? 0 : 1) : a > b ? 0 : 1, 'on time (HP %)');
  }
}

// ---------- render ----------
// Draw at the canvas's on-screen pixel size (sharp when scaled up) in 640x640 world units.
function fitCanvas() {
  const px = Math.max(1, Math.round(canvas.clientWidth * (window.devicePixelRatio || 1)));
  if (canvas.width !== px) canvas.width = canvas.height = px;
  ctx.setTransform(px / W, 0, 0, px / H, 0, 0);
}

function draw() {
  fitCanvas();
  ctx.fillStyle = '#fff';
  ctx.fillRect(0, 0, W, H);

  ctx.beginPath();
  ctx.arc(ARENA.x, ARENA.y, ARENA.r, 0, Math.PI * 2);
  ctx.lineWidth = 3;
  ctx.strokeStyle = '#000';
  ctx.stroke();

  ctx.fillStyle = '#111';
  ctx.font = '13px system-ui';
  ctx.textAlign = 'left';
  ctx.fillText(`Round ${round} · ${elapsed.toFixed(1)}s`, 10, 20);
  if (winner === null && elapsed > SUDDEN_DEATH_AT) {
    ctx.fillStyle = '#c0392b';
    ctx.fillText(`SUDDEN DEATH x${dmgMult().toFixed(1)} dmg, ½ heals`, 10, 38);
  }

  for (const b of beams) {
    ctx.globalAlpha = 1 - b.t / 0.35;
    ctx.strokeStyle = b.color || FX_COLORS.heal;
    ctx.lineWidth = 4;
    ctx.beginPath(); ctx.moveTo(b.a.x, b.a.y); ctx.lineTo(b.b.x, b.b.y); ctx.stroke();
    ctx.globalAlpha = 1;
  }

  for (const u of units.filter(u => !alive(u))) drawDead(u);
  for (const u of units.filter(alive)) drawUnit(u);

  for (const p of projectiles) {
    ctx.save();
    ctx.translate(p.x, p.y); ctx.rotate(p.angle || 0);
    if (p.kind === 'orb') {
      ctx.fillStyle = FX_COLORS.mag; ctx.strokeStyle = '#000'; ctx.lineWidth = 1;
      ctx.beginPath(); ctx.arc(0, 0, 5, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
    } else {
      ctx.strokeStyle = FX_COLORS.phys; ctx.lineWidth = 2;
      ctx.beginPath(); ctx.moveTo(-8, 0); ctx.lineTo(4, 0); ctx.stroke();
      ctx.fillStyle = FX_COLORS.phys;
      ctx.beginPath(); ctx.moveTo(6, 0); ctx.lineTo(1, -3); ctx.lineTo(1, 3); ctx.fill();
    }
    ctx.restore();
  }

  ctx.font = 'bold 14px system-ui';
  ctx.textAlign = 'center';
  ctx.lineJoin = 'round';
  for (const f of floaters) {
    ctx.globalAlpha = Math.min(1, (FLOAT_LIFE - f.t) / FLOAT_FADE);
    ctx.strokeStyle = '#000'; ctx.lineWidth = 3;
    ctx.strokeText(f.text, f.x, f.y);
    ctx.fillStyle = f.color;
    ctx.fillText(f.text, f.x, f.y);
  }
  ctx.globalAlpha = 1;

  if (winner !== null) {
    ctx.fillStyle = 'rgba(255,255,255,0.85)';
    ctx.fillRect(0, H / 2 - 40, W, 80);
    ctx.fillStyle = SIDE_COLORS[winner];
    ctx.font = 'bold 30px system-ui';
    ctx.fillText(`${teams[winner].name} win!`, W / 2, H / 2 + 2);
    ctx.font = '14px system-ui';
    ctx.fillStyle = '#333';
    ctx.fillText('New challenger approaching…', W / 2, H / 2 + 26);
  }
  ctx.textAlign = 'start';
}

// Pre-render each class x design x side sprite once into a 12x12 offscreen canvas.
const spriteCache = {};
function spriteFor(cls, sprite, side) {
  const key = cls + '|' + sprite + '|' + side;
  if (spriteCache[key]) return spriteCache[key];
  const rows = spriteRows(cls, sprite);
  const c = document.createElement('canvas');
  c.width = rows[0].length; c.height = rows.length;
  const g = c.getContext('2d');
  rows.forEach((row, y) => [...row].forEach((ch, x) => {
    if (ch === '.') return;
    g.fillStyle = ch === 'T' ? SIDE_COLORS[side] : SPRITE_PALETTE[ch];
    g.fillRect(x, y, 1, 1);
  }));
  return (spriteCache[key] = c);
}

function drawUnit(u) {

  if (u.stats.tauntRadius) {
    ctx.setLineDash([4, 6]);
    ctx.strokeStyle = 'rgba(0,0,0,0.15)'; ctx.lineWidth = 1;
    ctx.beginPath(); ctx.arc(u.x, u.y, u.stats.tauntRadius, 0, Math.PI * 2); ctx.stroke();
    ctx.setLineDash([]);
  }

  if (u.swing > 0) {
    ctx.strokeStyle = FX_COLORS.phys; ctx.lineWidth = 2;
    ctx.beginPath(); ctx.arc(u.x, u.y, radius(u) + 6, 0, Math.PI * 2); ctx.stroke();
  }

  const img = spriteFor(u.cls, u.sprite || 'A', u.side);
  const size = u.size || 1;
  const w = img.width * SPRITE_SCALE * SPRITE_WIDTH_SCALE * size, h = img.height * SPRITE_SCALE * size;
  if (u.target) u.facing = u.target.x < u.x ? -1 : 1;
  ctx.save();
  ctx.imageSmoothingEnabled = false;
  ctx.translate(u.x, u.y);
  ctx.scale(u.facing, 1);
  ctx.drawImage(img, -w / 2, -h / 2, w, h);
  ctx.restore();
  ctx.textAlign = 'center';

  const bw = 32 * size, bh = 4, bx = u.x - bw / 2, by = u.y - radius(u) - 10;
  ctx.fillStyle = '#ddd'; ctx.fillRect(bx, by, bw, bh);
  const pct = hpPct(u);
  ctx.fillStyle = pct > 0.5 ? '#2ecc71' : pct > 0.25 ? '#f1c40f' : '#e74c3c';
  ctx.fillRect(bx, by, bw * pct, bh);
  ctx.strokeStyle = '#000'; ctx.lineWidth = 1; ctx.strokeRect(bx, by, bw, bh);

  if (u.minion) return;   // summoned spheres: no name
  ctx.fillStyle = '#111';
  ctx.font = '11px system-ui';
  ctx.fillText(u.name, u.x, u.y + radius(u) + 13);
}

function drawDead(u) {
  ctx.globalAlpha = 0.35;
  ctx.strokeStyle = '#666'; ctx.lineWidth = 3;
  const s = 8 * (u.size || 1);
  ctx.beginPath();
  ctx.moveTo(u.x - s, u.y - s); ctx.lineTo(u.x + s, u.y + s);
  ctx.moveTo(u.x + s, u.y - s); ctx.lineTo(u.x - s, u.y + s);
  ctx.stroke();
  ctx.fillStyle = '#666'; ctx.font = '11px system-ui'; ctx.textAlign = 'center';
  ctx.fillText(u.name, u.x, u.y + radius(u) + 13);
  ctx.globalAlpha = 1;
}

// ---------- loop & controls ----------
let last = performance.now();
// Title screen: index.html in a full-window overlay. The arena waits between battles until
// the home page's countdown ends (it posts TITLE_DONE), then shows the leaderboard screen for
// the same countdown, then the next battle starts.
const TITLE_DONE = 'forever-arena:title-done', TITLE_SKIP = 'forever-arena:title-skip';
function showTitle() {
  titleOn = true;
  const ov = document.getElementById('title-overlay');
  document.getElementById('title-frame').src = `index.html?countdown=${settings.countdown}`;
  ov.hidden = false;
}

function hideTitle() {
  const ov = document.getElementById('title-overlay');
  ov.hidden = true;
  document.getElementById('title-frame').src = 'about:blank';
  showLeaderScreen();
}

// Leaderboard screen: top 15 teams, counts down settings.countdown seconds (Pause holds it,
// Enter the Arena skips it), then the arena carries on. titleOn keeps the battles waiting.
let lsLeft = 0, lsLast = 0, lsPaused = false, lsTimer = null;
function showLeaderScreen() {
  titleOn = true;
  const champId = teams && teams[0].wins > 0 ? teams[0].id : null;
  $id('leader-big').innerHTML = boards.leaders.slice(0, 15).map((e, i) => `
    <li class="${e.id === champId ? 'champ' : ''}"><span class="rank">${i + 1}</span>
      <span>${esc(e.name)}${e.id === champId ? ' ★' : ''}</span><span class="wins">${e.wins}W</span>
      <span class="roster">${esc(e.roster)}</span></li>`).join('') || '<li><span></span><span>No winners yet</span></li>';
  lsLeft = settings.countdown * 1000; lsLast = performance.now(); lsPaused = false;
  $id('ls-pause').textContent = 'Pause';
  $id('ls-text').firstChild.textContent = 'Arena starts in ';
  $id('leader-screen').hidden = false;
  clearInterval(lsTimer);
  lsTimer = setInterval(lsTick, 200);
  lsTick();
}
function lsTick() {
  const now = performance.now();
  if (!lsPaused) lsLeft -= now - lsLast;
  lsLast = now;
  $id('ls-cd').textContent = Math.max(0, Math.ceil(lsLeft / 1000));
  if (lsLeft <= 0) hideLeaderScreen();
}
function hideLeaderScreen() {
  clearInterval(lsTimer);
  $id('leader-screen').hidden = true;
  titleOn = false;   // update() then starts the next battle
}

function frame(now) {
  const dt = Math.min(0.05, (now - last) / 1000);
  last = now;
  if (!paused) for (let i = 0; i < timeScale && !titleOn; i++) update(dt);
  draw();
  requestAnimationFrame(frame);
}

document.getElementById('new').onclick = newGame;
// settings.html (another tab) changes the boards, round counter and settings in localStorage;
// the storage event brings them into this running arena.
// ---------- settings view (arena.html#settings) ----------
// Lives in this page, not a separate file: Firefox gives each local file its own storage,
// so a separate settings page couldn't reach the arena's boards.
const $id = id => document.getElementById(id);
function renderSettings() {
  $id('board-counts').textContent = `Leaderboard: ${boards.leaders.length} of ${settings.leaderMax} teams. Loser board: ${boards.losers.length} of ${settings.loserMax} teams.`;
  $id('file-status').textContent = {
    ok: 'Saved permanently in data/boards.json after every round (served by tools/server/serve.js).',
    connecting: 'Connecting to the boards server...',
    error: 'The boards server did not answer: boards are kept in this browser only. Start it with node tools/server/serve.js.',
    off: 'Opened as a local file: boards are kept in this browser only. For permanent storage in data/boards.json, run node tools/server/serve.js and open http://localhost:8080/. Or download a copy here.',
  }[fileState];
  $id('round-now').textContent = `Current round: ${round}. Resetting makes the next battle round 1 and restarts the title screen count.`;
}
// Views over the arena: #settings and #boards. The arena keeps running underneath.
function showSettings() {
  const open = location.hash === '#settings';
  $id('settings').hidden = !open;
  $id('boards').hidden = location.hash !== '#boards';
  if (open) {
    $id('title-every').value = settings.titleEvery;
    $id('countdown').value = settings.countdown;
    $id('leader-max').value = settings.leaderMax;
    $id('loser-max').value = settings.loserMax;
    for (const m of ['title-msg', 'sizes-msg', 'board-msg', 'round-msg', 'file-msg']) $id(m).textContent = '';
    renderSettings();
  }
  renderBoards();
}
window.addEventListener('hashchange', showSettings);
const closeView = () => {
  history.replaceState(null, '', location.pathname + location.search);   // drop #settings / #boards
  showSettings();
};
$id('settings-close').onclick = closeView;
$id('boards-close').onclick = closeView;
// Boards view: click a leaderboard team to show or hide its characters' stats.
$id('all-leaders').onclick = ev => {
  const b = ev.target.closest('.team-btn');
  if (!b) return;
  const id = b.dataset.id;
  if (openLeaders.has(id)) openLeaders.delete(id); else openLeaders.add(id);
  renderBoards();
};
$id('save-boards').onclick = () => {
  const lm = Math.round(+$id('leader-max').value), xm = Math.round(+$id('loser-max').value);
  const bad = n => !Number.isFinite(n) || n < 1 || n > BOARD_MAX_LIMIT;
  if (bad(lm) || bad(xm)) { $id('sizes-msg').textContent = `Enter whole numbers from 1 to ${BOARD_MAX_LIMIT}.`; return; }
  settings = { ...settings, leaderMax: lm, loserMax: xm };
  saveSettings(settings);
  trimBoards(); saveBoards(true); renderBoards();
  $id('leader-max').value = lm; $id('loser-max').value = xm;
  $id('sizes-msg').textContent = `Saved: leaderboard keeps the top ${lm}, loser board the last ${xm}.`;
};
$id('download-boards').onclick = () => {
  const a = document.createElement('a');
  a.href = URL.createObjectURL(new Blob([boardsJson()], { type: 'application/json' }));
  a.download = 'boards.json';
  a.click();
  setTimeout(() => URL.revokeObjectURL(a.href), 1000);
};
$id('load-boards-btn').onclick = () => $id('load-boards').click();
$id('load-boards').onchange = ev => {
  const f = ev.target.files[0];
  ev.target.value = '';
  if (!f) return;
  f.text().then(t => {
    let d = null;
    try { d = JSON.parse(t); } catch { /* reported below */ }
    if (!applyBoardsData(d)) { $id('file-msg').textContent = `${f.name}: not a boards file.`; return; }
    saveBoards(true); renderBoards();
    $id('file-msg').textContent = `Loaded ${f.name}: ${boards.leaders.length} leaders, ${boards.losers.length} losers, round ${round}.`;
  });
};
$id('save-title').onclick = () => {
  const n = Math.round(+$id('title-every').value), cd = Math.round(+$id('countdown').value);
  if (!Number.isFinite(n) || n < 0 || n > 10000) { $id('title-msg').textContent = 'Title screen: enter a whole number from 0 to 10000.'; return; }
  if (!Number.isFinite(cd) || cd < 1 || cd > 300) { $id('title-msg').textContent = 'Countdown: enter a whole number of seconds from 1 to 300.'; return; }
  settings = { ...settings, titleEvery: n, countdown: cd };
  saveSettings(settings);
  $id('title-every').value = n; $id('countdown').value = cd;
  $id('title-msg').textContent = (n ? `Saved: title screen after rounds ${n}, ${2 * n}, ${3 * n}, ...` : 'Saved: title screen off.') +
    ` Countdown ${cd} s.`;
};
$id('clear-leaders').onclick = () => {
  boards.leaders = []; saveBoards(true); renderBoards(); renderSettings();
  $id('board-msg').textContent = 'Leaderboard cleared.';
};
$id('clear-losers').onclick = () => {
  boards.losers = []; saveBoards(true); renderBoards(); renderSettings();
  $id('board-msg').textContent = 'Loser board cleared.';
};
$id('reset-rounds').onclick = () => {
  round = 0; titleShownFor = 0; roundResets++;
  saveBoards(true); renderSettings();
  log('Round counter reset');
  $id('round-msg').textContent = 'Round counter reset. The next battle is round 1.';
};

// Another arena tab (same browser storage) can change the boards or reset the round.
window.addEventListener('storage', ev => { if (ev.key === STORE_KEY || ev.key === SETTINGS_KEY) syncFromStorage(); });
// Returning with the Back button restores this page from the browser's page cache, which
// misses storage events fired while it was away.
window.addEventListener('pageshow', ev => { if (ev.persisted) syncFromStorage(); });
window.addEventListener('message', ev => {
  if (!titleOn || ev.source !== document.getElementById('title-frame').contentWindow) return;
  if (ev.data === TITLE_DONE) hideTitle();                      // then the leaderboard screen
  else if (ev.data === TITLE_SKIP) { hideTitle(); hideLeaderScreen(); }
});
document.getElementById('pause').onclick = e => {
  paused = !paused;
  e.target.textContent = paused ? 'Resume' : 'Pause';
};
document.querySelectorAll('.speed').forEach(btn => {
  btn.onclick = () => {
    timeScale = +btn.dataset.s;
    document.querySelectorAll('.speed').forEach(b => b.classList.toggle('on', b === btn));
  };
});

loadBoards();
trimBoards();
newGame();
showSettings();
loadBoardsFile();
$id('ls-pause').onclick = e => {
  lsPaused = !lsPaused;
  e.target.textContent = lsPaused ? 'Resume' : 'Pause';
  $id('ls-text').firstChild.textContent = lsPaused ? 'Paused at ' : 'Arena starts in ';
};
$id('ls-go').onclick = hideLeaderScreen;
// Arriving from the home page's countdown (arena.html#leaders): leaderboard screen first.
if (location.hash === '#leaders') {
  history.replaceState(null, '', location.pathname + location.search);
  showLeaderScreen();
}
requestAnimationFrame(frame);
