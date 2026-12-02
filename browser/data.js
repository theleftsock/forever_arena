// ---------- attributes ----------
// Each character gets ATTR_POINTS randomly spread across these 4 attributes.
const ATTRS = ['speed', 'phys', 'mag', 'acc'];
const ATTR_POINTS = 24;
const ATTR_LABEL = { speed: 'SPD', phys: 'PHY', mag: 'MAG', acc: 'ACC' };
// Bonus per point. acc adds to hit chance.
const PER_POINT = { speed: 4, phys: 1.5, mag: 1.5, acc: 0.04 };
const BASE_HIT = 0.50;

// ---------- classes ----------
// base:     stats before attribute points and items. range = center-to-center px.
// scaling:  fraction of the unit's phys / mag stat each attack deals as that damage type.
// armor reduces physical damage, res (resistance) reduces magic damage.
const CLASSES = {
  warrior: {
    label: 'Warrior', glyph: 'W', behavior: 'melee',
    scaling: { phys: 1.0, mag: 0.25 },
    base: { maxHp: 140, armor: 6, res: 3, speed: 58, phys: 10, mag: 2, range: 30, attackCd: 1.0 },
  },
  tank: {
    label: 'Tank', glyph: 'T', behavior: 'tank',
    scaling: { phys: 0.8, mag: 0.2 },
    base: { maxHp: 180, armor: 10, res: 8, speed: 50, phys: 6, mag: 2, range: 30, attackCd: 1.2,
            tauntRadius: 110 },
  },
  archer: {
    label: 'Archer', glyph: 'A', behavior: 'ranged', projectile: 'arrow',
    scaling: { phys: 1.0, mag: 0 },
    base: { maxHp: 105, armor: 3, res: 2, speed: 66, phys: 12, mag: 0, range: 200, attackCd: 1.2,
            preferredDist: 150, kiteSpeedMult: 0.6 },
  },
  mage: {
    label: 'Mage', glyph: 'M', behavior: 'ranged', projectile: 'orb',
    scaling: { phys: 0, mag: 1.32 },
    base: { maxHp: 80, armor: 1, res: 6, speed: 60, phys: 0, mag: 11, range: 180, attackCd: 1.6,
            preferredDist: 140, kiteSpeedMult: 0.6 },
  },
  healer: {
    label: 'Healer', glyph: 'H', behavior: 'healer',
    scaling: { phys: 0.3, mag: 0.4 },
    base: { maxHp: 100, armor: 3, res: 5, speed: 62, phys: 3, mag: 4, range: 30, attackCd: 1.4,
            healBase: 12, healScale: 0.9, healRange: 130, healCd: 1.28 },
  },

  // ---------- monsters ----------
  // monster: true = never rolled for a team; fights solo as a challenger (MONSTER_CHANCE), no items.
  // Each has one standout stat.
  dragon: {
    label: 'Dragon', glyph: 'D', behavior: 'ranged', projectile: 'orb', monster: true,   // high magic damage
    scaling: { phys: 0, mag: 1.3 },
    base: { maxHp: 260, armor: 6, res: 8, speed: 55, phys: 0, mag: 24, range: 170, attackCd: 1.4,
            preferredDist: 120, kiteSpeedMult: 0.6 },
  },
  minotaur: {
    label: 'Minotaur', glyph: 'N', behavior: 'melee', monster: true,                      // high physical damage
    scaling: { phys: 1.1, mag: 0 },
    base: { maxHp: 335, armor: 8, res: 4, speed: 62, phys: 25, mag: 0, range: 32, attackCd: 1.1 },
  },
  golem: {
    label: 'Golem', glyph: 'G', behavior: 'melee', monster: true,                         // high magic resistance
    scaling: { phys: 1.0, mag: 0 },
    base: { maxHp: 420, armor: 10, res: 24, speed: 50, phys: 22, mag: 0, range: 30, attackCd: 1.2 },
  },
  slime: {
    label: 'Slime', glyph: 'S', behavior: 'melee', monster: true,                         // high physical resistance
    scaling: { phys: 0.7, mag: 0.6 },
    base: { maxHp: 380, armor: 24, res: 6, speed: 54, phys: 14, mag: 13, range: 30, attackCd: 1.1 },
  },
};
const HERO_CLASSES = Object.keys(CLASSES).filter(k => !CLASSES[k].monster);
const MONSTER_CLASSES = Object.keys(CLASSES).filter(k => CLASSES[k].monster);
const MONSTER_CHANCE = 0.2;   // chance a new challenger is a solo monster
const MONSTER_SIZE = 1.8;     // monsters are drawn and collide at 1.8x a hero's size

// ---------- items ----------
// Three slots per character. mods are additive. classes = who can roll it.
const SLOTS = ['armor', 'item', 'weapon'];
const ALL_CLASSES = ['warrior', 'tank', 'archer', 'mage', 'healer'];
const ITEMS = {
  longsword:   { name: 'Longsword',     slot: 'weapon', classes: ['warrior', 'tank'],   mods: { phys: 4 } },
  greataxe:    { name: 'Greataxe',      slot: 'weapon', classes: ['warrior'],           mods: { phys: 7, attackCd: 0.2 } },
  runeblade:   { name: 'Runeblade',     slot: 'weapon', classes: ['warrior'],           mods: { phys: 2, mag: 4 } },
  mace:        { name: 'Mace',          slot: 'weapon', classes: ['tank', 'healer'],    mods: { phys: 3, armor: 1 } },
  longbow:     { name: 'Longbow',       slot: 'weapon', classes: ['archer'],            mods: { phys: 3, range: 30 } },
  crossbow:    { name: 'Crossbow',      slot: 'weapon', classes: ['archer'],            mods: { phys: 6, attackCd: 0.3, hit: 0.05 } },
  staff:       { name: 'Staff',         slot: 'weapon', classes: ['mage', 'healer'],    mods: { mag: 4 } },
  wand:        { name: 'Wand',          slot: 'weapon', classes: ['mage'],              mods: { mag: 2, attackCd: -0.3 } },
  holySymbol:  { name: 'Holy Symbol',   slot: 'weapon', classes: ['healer'],            mods: { healBase: 6 } },

  ironShield:  { name: 'Iron Shield',   slot: 'armor',  classes: ['warrior', 'tank'],   mods: { armor: 5, speed: -8 } },
  towerShield: { name: 'Tower Shield',  slot: 'armor',  classes: ['tank'],              mods: { armor: 8, maxHp: 30, speed: -14 } },
  chainmail:   { name: 'Chainmail',     slot: 'armor',  classes: ['warrior', 'tank'],   mods: { armor: 4, res: 1, speed: -4 } },
  leather:     { name: 'Leather Armor', slot: 'armor',  classes: ['warrior', 'archer', 'healer'], mods: { armor: 2, speed: 5 } },
  robe:        { name: 'Robe',          slot: 'armor',  classes: ['mage', 'healer'],    mods: { res: 3, mag: 1 } },
  blessedRobe: { name: 'Blessed Robe',  slot: 'armor',  classes: ['healer'],            mods: { res: 2, healRange: 30, healCd: -0.2 } },
  elvenCloak:  { name: 'Elven Cloak',   slot: 'armor',  classes: ['archer', 'mage'],    mods: { hit: 0.06, speed: 6 } },

  swiftBoots:  { name: 'Swift Boots',   slot: 'item',   classes: ALL_CLASSES,           mods: { speed: 10 } },
  vitalAmulet: { name: 'Vital Amulet',  slot: 'item',   classes: ALL_CLASSES,           mods: { maxHp: 25 } },
  wardCharm:   { name: 'Warding Charm', slot: 'item',   classes: ALL_CLASSES,           mods: { res: 3, armor: 1 } },
  powerRing:   { name: 'Ring of Power', slot: 'item',   classes: ['warrior', 'tank', 'archer'], mods: { phys: 3 } },
  arcaneOrb:   { name: 'Arcane Orb',    slot: 'item',   classes: ['mage', 'healer', 'warrior'], mods: { mag: 3 } },
  eagleEye:    { name: 'Eagle Eye',     slot: 'item',   classes: ['archer', 'mage', 'warrior'], mods: { hit: 0.08 } },
  quiver:      { name: 'Quickdraw Quiver', slot: 'item', classes: ['archer'],           mods: { attackCd: -0.15 } },
  prayerBeads: { name: 'Prayer Beads',  slot: 'item',   classes: ['healer'],            mods: { healBase: 4, healCd: -0.1 } },
  warHorn:     { name: 'War Horn',      slot: 'item',   classes: ['tank'],              mods: { tauntRadius: 40, maxHp: 10 } },
};

// ---------- random names ----------
const NAME_START = ['Bra', 'Elo', 'Gro', 'Vex', 'Ka', 'Mor', 'Thi', 'Lu', 'Dra', 'Syl', 'Ora', 'Fen', 'Zu', 'Ish', 'Rok', 'Bel'];
const NAME_END   = ['kka', 'wen', 'm', 'ra', 'dor', 'lin', 'th', 'via', 'gan', 'mir', 'ek', 'ys', 'na', 'rik', 'ox', 'elle'];
const TEAM_ADJ   = ['Iron', 'Crimson', 'Silent', 'Wild', 'Golden', 'Storm', 'Ashen', 'Frost', 'Grim', 'Lucky', 'Hollow', 'Brass',
                    'Steel', 'Stone', 'White', 'Black', 'Tamed'];
const TEAM_NOUN  = ['Wolves', 'Ravens', 'Blades', 'Owls', 'Hammers', 'Vipers', 'Lions', 'Moths', 'Fangs', 'Wardens', 'Toads', 'Comets',
                    'Monkeys', 'Pirates', 'Torches', 'Cats', 'Dogs', 'Storms', 'Gorillas'];
