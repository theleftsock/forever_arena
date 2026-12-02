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
  // drain: fraction of damage dealt that heals the attacker.
  robot: {
    label: 'Robot', glyph: 'R', behavior: 'melee',                     // heavy plating, weak to magic, slow
    scaling: { phys: 0.9, mag: 0 },
    base: { maxHp: 170, armor: 12, res: 1, speed: 50, phys: 11, mag: 0, range: 30, attackCd: 1.1 },
  },
  skeleton: {
    label: 'Skeleton', glyph: 'K', behavior: 'melee',                  // fast, fragile, blades slip through bones
    scaling: { phys: 0.9, mag: 0 },
    base: { maxHp: 120, armor: 8, res: 2, speed: 70, phys: 12, mag: 0, range: 28, attackCd: 0.8 },
  },
  skeletonMage: {
    label: 'Skeleton Mage', glyph: 'Q', behavior: 'ranged', projectile: 'orb',   // long-range glass cannon
    scaling: { phys: 0, mag: 1.2 },
    base: { maxHp: 85, armor: 4, res: 8, speed: 62, phys: 0, mag: 12, range: 190, attackCd: 1.6,
            preferredDist: 150, kiteSpeedMult: 0.6 },
  },
  summoner: {
    label: 'Summoner', glyph: 'Z', behavior: 'summoner', projectile: 'orb', spriteAs: 'mage',   // uses the mage sprites
    scaling: { phys: 0, mag: 0.8 },
    // Every summonCd s, while it has fewer than summonMax alive, summons a sphere (CLASSES.sphere)
    // that lasts summonLife s. Sphere magic damage + mag * summonPower, HP + mag * summonHp.
    // At the cap it fires a weak orb instead.
    base: { maxHp: 95, armor: 2, res: 6, speed: 60, phys: 0, mag: 6, range: 170, attackCd: 1.6,
            preferredDist: 150, kiteSpeedMult: 0.6,
            summonCd: 4.0, summonMax: 2, summonLife: 10, summonPower: 0.3, summonHp: 1.0 },
  },
  necromancer: {
    label: 'Necromancer', glyph: 'X', behavior: 'ranged', projectile: 'orb',     // drains life from its target
    scaling: { phys: 0, mag: 1.1 },
    base: { maxHp: 95, armor: 2, res: 7, speed: 58, phys: 0, mag: 9, range: 160, attackCd: 1.5,
            preferredDist: 125, kiteSpeedMult: 0.6, drain: 0.35 },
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
    // absorbSummons: a summoned sphere that hits it is absorbed (destroyed) and does no damage.
    base: { maxHp: 380, armor: 24, res: 6, speed: 54, phys: 15.4, mag: 13, range: 30, attackCd: 1.1, absorbSummons: true },
  },
  // Summoned minion: never rolled, never on a team; lives only during a round. Drawn as a ball.
  sphere: {
    label: 'Sphere', glyph: 'o', behavior: 'melee', minion: true,   // hits for magic damage
    scaling: { phys: 0, mag: 1.0 },
    base: { maxHp: 24, armor: 2, res: 2, speed: 78, phys: 0, mag: 4, range: 24, attackCd: 1.0 },
  },
  skull: {
    label: 'Giant Skull', glyph: 'U', behavior: 'melee', monster: true,                   // life drain
    scaling: { phys: 1.0, mag: 0.5 },
    base: { maxHp: 300, armor: 8, res: 8, speed: 60, phys: 16, mag: 8, range: 30, attackCd: 1.1, drain: 0.4 },
  },
};
const HERO_CLASSES = Object.keys(CLASSES).filter(k => !CLASSES[k].monster && !CLASSES[k].minion);
const MONSTER_CLASSES = Object.keys(CLASSES).filter(k => CLASSES[k].monster);
const MONSTER_CHANCE = 0.2;   // chance a new challenger is a solo monster
const MONSTER_SIZE = 1.8;     // monsters are drawn and collide at 1.8x a hero's size

// ---------- items ----------
// Three slots per character. mods are additive. classes = who can roll it.
const SLOTS = ['armor', 'item', 'weapon'];
const ALL_CLASSES = ['warrior', 'tank', 'archer', 'mage', 'healer', 'robot', 'skeleton', 'skeletonMage', 'necromancer', 'summoner'];
const ITEMS = {
  longsword:   { name: 'Longsword',     slot: 'weapon', classes: ['warrior', 'tank', 'robot', 'skeleton'], mods: { phys: 4 } },
  greataxe:    { name: 'Greataxe',      slot: 'weapon', classes: ['warrior'],           mods: { phys: 7, attackCd: 0.2 } },
  runeblade:   { name: 'Runeblade',     slot: 'weapon', classes: ['warrior'],           mods: { phys: 2, mag: 4 } },
  mace:        { name: 'Mace',          slot: 'weapon', classes: ['tank', 'healer', 'robot', 'skeleton'], mods: { phys: 3, armor: 1 } },
  longbow:     { name: 'Longbow',       slot: 'weapon', classes: ['archer'],            mods: { phys: 3, range: 30 } },
  crossbow:    { name: 'Crossbow',      slot: 'weapon', classes: ['archer'],            mods: { phys: 6, attackCd: 0.3, hit: 0.05 } },
  staff:       { name: 'Staff',         slot: 'weapon', classes: ['mage', 'healer', 'skeletonMage', 'necromancer', 'summoner'], mods: { mag: 4 } },
  wand:        { name: 'Wand',          slot: 'weapon', classes: ['mage', 'skeletonMage', 'necromancer', 'summoner'], mods: { mag: 2, attackCd: -0.3 } },
  holySymbol:  { name: 'Holy Symbol',   slot: 'weapon', classes: ['healer'],            mods: { healBase: 6 } },

  ironShield:  { name: 'Iron Shield',   slot: 'armor',  classes: ['warrior', 'tank', 'robot'], mods: { armor: 5, speed: -8 } },
  // summonWard: fraction less damage taken from summoned creatures (on top of res, since they hit with magic).
  wardShield:  { name: 'Warded Shield', slot: 'armor',  classes: ['warrior', 'tank', 'robot'], mods: { res: 6, armor: 2, speed: -6, summonWard: 0.3 } },
  towerShield: { name: 'Tower Shield',  slot: 'armor',  classes: ['tank'],              mods: { armor: 8, maxHp: 30, speed: -14 } },
  chainmail:   { name: 'Chainmail',     slot: 'armor',  classes: ['warrior', 'tank', 'robot', 'skeleton'], mods: { armor: 4, res: 1, speed: -4 } },
  leather:     { name: 'Leather Armor', slot: 'armor',  classes: ['warrior', 'archer', 'healer', 'skeleton'], mods: { armor: 2, speed: 5 } },
  robe:        { name: 'Robe',          slot: 'armor',  classes: ['mage', 'healer', 'skeletonMage', 'necromancer', 'summoner'], mods: { res: 3, mag: 1 } },
  blessedRobe: { name: 'Blessed Robe',  slot: 'armor',  classes: ['healer'],            mods: { res: 2, healRange: 30, healCd: -0.2 } },
  elvenCloak:  { name: 'Elven Cloak',   slot: 'armor',  classes: ['archer', 'mage', 'skeletonMage', 'summoner'], mods: { hit: 0.06, speed: 6 } },

  swiftBoots:  { name: 'Swift Boots',   slot: 'item',   classes: ALL_CLASSES,           mods: { speed: 10 } },
  vitalAmulet: { name: 'Vital Amulet',  slot: 'item',   classes: ALL_CLASSES,           mods: { maxHp: 25 } },
  wardCharm:   { name: 'Warding Charm', slot: 'item',   classes: ALL_CLASSES,           mods: { res: 3, armor: 1 } },
  powerRing:   { name: 'Ring of Power', slot: 'item',   classes: ['warrior', 'tank', 'archer', 'robot', 'skeleton'], mods: { phys: 3 } },
  arcaneOrb:   { name: 'Arcane Orb',    slot: 'item',   classes: ['mage', 'healer', 'warrior', 'skeletonMage', 'necromancer', 'summoner'], mods: { mag: 3 } },
  eagleEye:    { name: 'Eagle Eye',     slot: 'item',   classes: ['archer', 'mage', 'warrior', 'skeletonMage'], mods: { hit: 0.08 } },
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
