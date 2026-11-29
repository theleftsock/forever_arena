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
  // monsters: one standout stat each
  { "Dragon", 'D', B_RANGED, P_ORB, 0.0f, 1.3f,                       // high magic damage
    { {ST_MAXHP,260}, {ST_ARMOR,6}, {ST_RES,8}, {ST_SPEED,55}, {ST_PHYS,0}, {ST_MAG,21},
      {ST_RANGE,170}, {ST_ATTACKCD,1.4f}, {ST_PREFDIST,120}, {ST_KITEMULT,0.6f} }, 10 },
  { "Minotaur", 'N', B_MELEE, P_NONE, 1.1f, 0.0f,                     // high physical damage
    { {ST_MAXHP,335}, {ST_ARMOR,8}, {ST_RES,4}, {ST_SPEED,62}, {ST_PHYS,22}, {ST_MAG,0},
      {ST_RANGE,32}, {ST_ATTACKCD,1.1f} }, 8 },
  { "Golem", 'G', B_MELEE, P_NONE, 1.0f, 0.0f,                        // high magic resistance
    { {ST_MAXHP,420}, {ST_ARMOR,10}, {ST_RES,24}, {ST_SPEED,50}, {ST_PHYS,19}, {ST_MAG,0},
      {ST_RANGE,30}, {ST_ATTACKCD,1.2f} }, 8 },
  { "Slime", 'S', B_MELEE, P_NONE, 0.7f, 0.6f,                        // high physical resistance
    { {ST_MAXHP,380}, {ST_ARMOR,24}, {ST_RES,6}, {ST_SPEED,54}, {ST_PHYS,12}, {ST_MAG,11},
      {ST_RANGE,30}, {ST_ATTACKCD,1.1f} }, 8 },
};

#define W  (1 << CLS_WARRIOR)
#define T  (1 << CLS_TANK)
#define A  (1 << CLS_ARCHER)
#define M  (1 << CLS_MAGE)
#define H  (1 << CLS_HEALER)
#define ALL (W | T | A | M | H)

const ItemDef ITEMS[] = {
  // weapons
  { "Longsword",       SL_WEAPON, W | T, { {ST_PHYS,4} }, 1 },
  { "Greataxe",        SL_WEAPON, W,     { {ST_PHYS,7}, {ST_ATTACKCD,0.2f} }, 2 },
  { "Runeblade",       SL_WEAPON, W,     { {ST_PHYS,2}, {ST_MAG,4} }, 2 },
  { "Mace",            SL_WEAPON, T | H, { {ST_PHYS,3}, {ST_ARMOR,1} }, 2 },
  { "Longbow",         SL_WEAPON, A,     { {ST_PHYS,3}, {ST_RANGE,30} }, 2 },
  { "Crossbow",        SL_WEAPON, A,     { {ST_PHYS,6}, {ST_ATTACKCD,0.3f}, {ST_HIT,0.05f} }, 3 },
  { "Staff",           SL_WEAPON, M | H, { {ST_MAG,4} }, 1 },
  { "Wand",            SL_WEAPON, M,     { {ST_MAG,2}, {ST_ATTACKCD,-0.3f} }, 2 },
  { "Holy Symbol",     SL_WEAPON, H,     { {ST_HEALBASE,6} }, 1 },
  // armor
  { "Iron Shield",     SL_ARMOR,  W | T, { {ST_ARMOR,5}, {ST_SPEED,-8} }, 2 },
  { "Tower Shield",    SL_ARMOR,  T,     { {ST_ARMOR,8}, {ST_MAXHP,30}, {ST_SPEED,-14} }, 3 },
  { "Chainmail",       SL_ARMOR,  W | T, { {ST_ARMOR,4}, {ST_RES,1}, {ST_SPEED,-4} }, 3 },
  { "Leather Armor",   SL_ARMOR,  W | A | H, { {ST_ARMOR,2}, {ST_SPEED,5} }, 2 },
  { "Robe",            SL_ARMOR,  M | H, { {ST_RES,3}, {ST_MAG,1} }, 2 },
  { "Blessed Robe",    SL_ARMOR,  H,     { {ST_RES,2}, {ST_HEALRANGE,30}, {ST_HEALCD,-0.2f} }, 3 },
  { "Elven Cloak",     SL_ARMOR,  A | M, { {ST_HIT,0.06f}, {ST_SPEED,6} }, 2 },
  // items
  { "Swift Boots",     SL_ITEM,   ALL,   { {ST_SPEED,10} }, 1 },
  { "Vital Amulet",    SL_ITEM,   ALL,   { {ST_MAXHP,25} }, 1 },
  { "Warding Charm",   SL_ITEM,   ALL,   { {ST_RES,3}, {ST_ARMOR,1} }, 2 },
  { "Ring of Power",   SL_ITEM,   W | T | A, { {ST_PHYS,3} }, 1 },
  { "Arcane Orb",      SL_ITEM,   M | H | W, { {ST_MAG,3} }, 1 },
  { "Eagle Eye",       SL_ITEM,   A | M | W, { {ST_HIT,0.08f} }, 1 },
  { "Quickdraw Quiver",SL_ITEM,   A,     { {ST_ATTACKCD,-0.15f} }, 1 },
  { "Prayer Beads",    SL_ITEM,   H,     { {ST_HEALBASE,4}, {ST_HEALCD,-0.1f} }, 2 },
  { "War Horn",        SL_ITEM,   T,     { {ST_TAUNT,40}, {ST_MAXHP,10} }, 2 },
};
const int ITEM_COUNT = sizeof(ITEMS) / sizeof(ITEMS[0]);

const char* const NAME_START[] = { "Bra", "Elo", "Gro", "Vex", "Ka", "Mor", "Thi", "Lu", "Dra", "Syl", "Ora", "Fen", "Zu", "Ish", "Rok", "Bel" };
const char* const NAME_END[]   = { "kka", "wen", "m", "ra", "dor", "lin", "th", "via", "gan", "mir", "ek", "ys", "na", "rik", "ox", "elle" };
const char* const TEAM_ADJ[]   = { "Iron", "Crimson", "Silent", "Wild", "Golden", "Storm", "Ashen", "Frost", "Grim", "Lucky", "Hollow", "Brass" };
const char* const TEAM_NOUN[]  = { "Wolves", "Ravens", "Blades", "Owls", "Hammers", "Vipers", "Lions", "Moths", "Fangs", "Wardens", "Toads", "Comets" };
const int NAME_START_N = sizeof(NAME_START) / sizeof(NAME_START[0]);
const int NAME_END_N   = sizeof(NAME_END) / sizeof(NAME_END[0]);
const int TEAM_ADJ_N   = sizeof(TEAM_ADJ) / sizeof(TEAM_ADJ[0]);
const int TEAM_NOUN_N  = sizeof(TEAM_NOUN) / sizeof(TEAM_NOUN[0]);
