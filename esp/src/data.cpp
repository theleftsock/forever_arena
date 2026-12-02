#include "data.h"

const float PER_POINT[ATTR_COUNT]   = { 4.0f, 1.5f, 1.5f, 0.04f };
const uint8_t ATTR_STAT[ATTR_COUNT] = { ST_SPEED, ST_PHYS, ST_MAG, ST_HIT };
const char* const ATTR_LABEL[ATTR_COUNT] = { "SPD", "PHY", "MAG", "ACC" };
const char* const SLOT_NAME[SLOT_COUNT]  = { "armor", "item", "weapon" };

const ClassDef CLASSES[CLS_COUNT] = {
  { "Warrior", 'W', B_MELEE, P_NONE, 1.0f, 0.25f,
    { {ST_MAXHP,140}, {ST_ARMOR,6}, {ST_RES,3}, {ST_SPEED,58}, {ST_PHYS,10}, {ST_MAG,2},
      {ST_RANGE,30}, {ST_ATTACKCD,1.0f} }, 8 },
  { "Tank", 'T', B_TANK, P_NONE, 0.8f, 0.2f,
    { {ST_MAXHP,180}, {ST_ARMOR,10}, {ST_RES,8}, {ST_SPEED,50}, {ST_PHYS,6}, {ST_MAG,2},
      {ST_RANGE,30}, {ST_ATTACKCD,1.2f}, {ST_TAUNT,110} }, 9 },
  { "Archer", 'A', B_RANGED, P_ARROW, 1.0f, 0.0f,
    { {ST_MAXHP,105}, {ST_ARMOR,3}, {ST_RES,2}, {ST_SPEED,66}, {ST_PHYS,12}, {ST_MAG,0},
      {ST_RANGE,200}, {ST_ATTACKCD,1.2f}, {ST_PREFDIST,150}, {ST_KITEMULT,0.6f} }, 10 },
  { "Mage", 'M', B_RANGED, P_ORB, 0.0f, 1.32f,
    { {ST_MAXHP,80}, {ST_ARMOR,1}, {ST_RES,6}, {ST_SPEED,60}, {ST_PHYS,0}, {ST_MAG,11},
      {ST_RANGE,180}, {ST_ATTACKCD,1.6f}, {ST_PREFDIST,140}, {ST_KITEMULT,0.6f} }, 10 },
  { "Healer", 'H', B_HEALER, P_NONE, 0.3f, 0.4f,
    { {ST_MAXHP,100}, {ST_ARMOR,3}, {ST_RES,5}, {ST_SPEED,62}, {ST_PHYS,3}, {ST_MAG,4},
      {ST_RANGE,30}, {ST_ATTACKCD,1.4f}, {ST_HEALBASE,12}, {ST_HEALSCALE,0.9f},
      {ST_HEALRANGE,130}, {ST_HEALCD,1.28f} }, 12 },
  { "Robot", 'R', B_MELEE, P_NONE, 0.9f, 0.0f,                        // heavy plating, weak to magic, slow
    { {ST_MAXHP,170}, {ST_ARMOR,12}, {ST_RES,1}, {ST_SPEED,50}, {ST_PHYS,11}, {ST_MAG,0},
      {ST_RANGE,30}, {ST_ATTACKCD,1.1f} }, 8 },
  { "Skeleton", 'K', B_MELEE, P_NONE, 0.9f, 0.0f,                     // fast, fragile
    { {ST_MAXHP,120}, {ST_ARMOR,8}, {ST_RES,2}, {ST_SPEED,70}, {ST_PHYS,12}, {ST_MAG,0},
      {ST_RANGE,28}, {ST_ATTACKCD,0.8f} }, 8 },
  { "Skeleton Mage", 'Q', B_RANGED, P_ORB, 0.0f, 1.2f,                // long-range glass cannon
    { {ST_MAXHP,85}, {ST_ARMOR,4}, {ST_RES,8}, {ST_SPEED,62}, {ST_PHYS,0}, {ST_MAG,12},
      {ST_RANGE,190}, {ST_ATTACKCD,1.6f}, {ST_PREFDIST,150}, {ST_KITEMULT,0.6f} }, 10 },
  // Every SUMMONCD s, while it has fewer than SUMMONMAX alive, summons a sphere lasting SUMMONLIFE s:
  // magic damage + mag * SUMMONPOWER, HP + mag * SUMMONHP. At the cap it fires a weak orb.
  { "Summoner", 'Z', B_SUMMONER, P_ORB, 0.0f, 0.8f,                   // uses the mage sprites
    { {ST_MAXHP,95}, {ST_ARMOR,2}, {ST_RES,6}, {ST_SPEED,60}, {ST_PHYS,0}, {ST_MAG,6},
      {ST_RANGE,170}, {ST_ATTACKCD,1.6f}, {ST_PREFDIST,150}, {ST_KITEMULT,0.6f},
      {ST_SUMMONCD,4}, {ST_SUMMONMAX,2}, {ST_SUMMONLIFE,10}, {ST_SUMMONPOWER,0.3f}, {ST_SUMMONHP,1} }, 15 },
  { "Necromancer", 'X', B_RANGED, P_ORB, 0.0f, 1.1f,                  // drains life from its target
    { {ST_MAXHP,95}, {ST_ARMOR,2}, {ST_RES,7}, {ST_SPEED,58}, {ST_PHYS,0}, {ST_MAG,9},
      {ST_RANGE,160}, {ST_ATTACKCD,1.5f}, {ST_PREFDIST,125}, {ST_KITEMULT,0.6f}, {ST_DRAIN,0.35f} }, 11 },
  // monsters: one standout each
  { "Dragon", 'D', B_RANGED, P_ORB, 0.0f, 1.3f,                       // high magic damage
    { {ST_MAXHP,260}, {ST_ARMOR,6}, {ST_RES,8}, {ST_SPEED,55}, {ST_PHYS,0}, {ST_MAG,24},
      {ST_RANGE,170}, {ST_ATTACKCD,1.4f}, {ST_PREFDIST,120}, {ST_KITEMULT,0.6f} }, 10 },
  { "Minotaur", 'N', B_MELEE, P_NONE, 1.1f, 0.0f,                     // high physical damage
    { {ST_MAXHP,335}, {ST_ARMOR,8}, {ST_RES,4}, {ST_SPEED,62}, {ST_PHYS,25}, {ST_MAG,0},
      {ST_RANGE,32}, {ST_ATTACKCD,1.1f} }, 8 },
  { "Golem", 'G', B_MELEE, P_NONE, 1.0f, 0.0f,                        // high magic resistance
    { {ST_MAXHP,420}, {ST_ARMOR,10}, {ST_RES,24}, {ST_SPEED,50}, {ST_PHYS,22}, {ST_MAG,0},
      {ST_RANGE,30}, {ST_ATTACKCD,1.2f} }, 8 },
  { "Slime", 'S', B_MELEE, P_NONE, 0.7f, 0.6f,                        // high physical resistance, absorbs summons
    { {ST_MAXHP,380}, {ST_ARMOR,24}, {ST_RES,6}, {ST_SPEED,54}, {ST_PHYS,15.4f}, {ST_MAG,13},
      {ST_RANGE,30}, {ST_ATTACKCD,1.1f}, {ST_ABSORB,1} }, 9 },
  { "Giant Skull", 'U', B_MELEE, P_NONE, 1.0f, 0.5f,                  // life drain
    { {ST_MAXHP,300}, {ST_ARMOR,8}, {ST_RES,8}, {ST_SPEED,60}, {ST_PHYS,16}, {ST_MAG,8},
      {ST_RANGE,30}, {ST_ATTACKCD,1.1f}, {ST_DRAIN,0.4f} }, 9 },
  // summoned minion (CLS_SPHERE): hits for magic damage
  { "Sphere", 'o', B_MELEE, P_NONE, 0.0f, 1.0f,
    { {ST_MAXHP,24}, {ST_ARMOR,2}, {ST_RES,2}, {ST_SPEED,78}, {ST_PHYS,0}, {ST_MAG,4},
      {ST_RANGE,24}, {ST_ATTACKCD,1.0f} }, 8 },
};

#define W  (1 << CLS_WARRIOR)
#define T  (1 << CLS_TANK)
#define A  (1 << CLS_ARCHER)
#define M  (1 << CLS_MAGE)
#define H  (1 << CLS_HEALER)
#define RB (1 << CLS_ROBOT)
#define SK (1 << CLS_SKELETON)
#define SM (1 << CLS_SKELMAGE)
#define SU (1 << CLS_SUMMONER)
#define NE (1 << CLS_NECRO)
#define ALL (W | T | A | M | H | RB | SK | SM | SU | NE)

const ItemDef ITEMS[] = {
  // weapons
  { "Longsword",       SL_WEAPON, W | T | RB | SK, { {ST_PHYS,4} }, 1 },
  { "Greataxe",        SL_WEAPON, W,     { {ST_PHYS,7}, {ST_ATTACKCD,0.2f} }, 2 },
  { "Runeblade",       SL_WEAPON, W,     { {ST_PHYS,2}, {ST_MAG,4} }, 2 },
  { "Mace",            SL_WEAPON, T | H | RB | SK, { {ST_PHYS,3}, {ST_ARMOR,1} }, 2 },
  { "Longbow",         SL_WEAPON, A,     { {ST_PHYS,3}, {ST_RANGE,30} }, 2 },
  { "Crossbow",        SL_WEAPON, A,     { {ST_PHYS,6}, {ST_ATTACKCD,0.3f}, {ST_HIT,0.05f} }, 3 },
  { "Staff",           SL_WEAPON, M | H | SM | NE | SU, { {ST_MAG,4} }, 1 },
  { "Wand",            SL_WEAPON, M | SM | NE | SU, { {ST_MAG,2}, {ST_ATTACKCD,-0.3f} }, 2 },
  { "Holy Symbol",     SL_WEAPON, H,     { {ST_HEALBASE,6} }, 1 },
  // armor
  { "Iron Shield",     SL_ARMOR,  W | T | RB, { {ST_ARMOR,5}, {ST_SPEED,-8} }, 2 },
  { "Warded Shield",   SL_ARMOR,  W | T | RB, { {ST_RES,6}, {ST_ARMOR,2}, {ST_SPEED,-6}, {ST_SUMMONWARD,0.3f} }, 4 },
  { "Tower Shield",    SL_ARMOR,  T,     { {ST_ARMOR,8}, {ST_MAXHP,30}, {ST_SPEED,-14} }, 3 },
  { "Chainmail",       SL_ARMOR,  W | T | RB | SK, { {ST_ARMOR,4}, {ST_RES,1}, {ST_SPEED,-4} }, 3 },
  { "Leather Armor",   SL_ARMOR,  W | A | H | SK, { {ST_ARMOR,2}, {ST_SPEED,5} }, 2 },
  { "Robe",            SL_ARMOR,  M | H | SM | NE | SU, { {ST_RES,3}, {ST_MAG,1} }, 2 },
  { "Blessed Robe",    SL_ARMOR,  H,     { {ST_RES,2}, {ST_HEALRANGE,30}, {ST_HEALCD,-0.2f} }, 3 },
  { "Elven Cloak",     SL_ARMOR,  A | M | SM | SU, { {ST_HIT,0.06f}, {ST_SPEED,6} }, 2 },
  // items
  { "Swift Boots",     SL_ITEM,   ALL,   { {ST_SPEED,10} }, 1 },
  { "Vital Amulet",    SL_ITEM,   ALL,   { {ST_MAXHP,25} }, 1 },
  { "Warding Charm",   SL_ITEM,   ALL,   { {ST_RES,3}, {ST_ARMOR,1} }, 2 },
  { "Ring of Power",   SL_ITEM,   W | T | A | RB | SK, { {ST_PHYS,3} }, 1 },
  { "Arcane Orb",      SL_ITEM,   M | H | W | SM | NE | SU, { {ST_MAG,3} }, 1 },
  { "Eagle Eye",       SL_ITEM,   A | M | W | SM, { {ST_HIT,0.08f} }, 1 },
  { "Quickdraw Quiver",SL_ITEM,   A,     { {ST_ATTACKCD,-0.15f} }, 1 },
  { "Prayer Beads",    SL_ITEM,   H,     { {ST_HEALBASE,4}, {ST_HEALCD,-0.1f} }, 2 },
  { "War Horn",        SL_ITEM,   T,     { {ST_TAUNT,40}, {ST_MAXHP,10} }, 2 },
};
const int ITEM_COUNT = sizeof(ITEMS) / sizeof(ITEMS[0]);

const char* const NAME_START[] = { "Bra", "Elo", "Gro", "Vex", "Ka", "Mor", "Thi", "Lu", "Dra", "Syl", "Ora", "Fen", "Zu", "Ish", "Rok", "Bel" };
const char* const NAME_END[]   = { "kka", "wen", "m", "ra", "dor", "lin", "th", "via", "gan", "mir", "ek", "ys", "na", "rik", "ox", "elle" };
const char* const TEAM_ADJ[]   = { "Iron", "Crimson", "Silent", "Wild", "Golden", "Storm", "Ashen", "Frost", "Grim", "Lucky", "Hollow", "Brass",
                                 "Steel", "Stone", "White", "Black", "Tamed" };
const char* const TEAM_NOUN[]  = { "Wolves", "Ravens", "Blades", "Owls", "Hammers", "Vipers", "Lions", "Moths", "Fangs", "Wardens", "Toads", "Comets",
                                 "Monkeys", "Pirates", "Torches", "Cats", "Dogs", "Storms", "Gorillas" };
const int NAME_START_N = sizeof(NAME_START) / sizeof(NAME_START[0]);
const int NAME_END_N   = sizeof(NAME_END) / sizeof(NAME_END[0]);
const int TEAM_ADJ_N   = sizeof(TEAM_ADJ) / sizeof(TEAM_ADJ[0]);
const int TEAM_NOUN_N  = sizeof(TEAM_NOUN) / sizeof(TEAM_NOUN[0]);
