#pragma once
// Rogue Mantis internals shared by rpg_*.cpp. See docs/ENGINES.md for the design.
// The whole live state is one struct in PSRAM (src/mem.h): the ESP32's static RAM is nearly full.
#include "rpg.h"
#include "kit.h"
#include <stdint.h>
#include <string.h>

namespace mantis {
namespace rpg {

// ================================================================== progression (rpg_progress.cpp)
enum : uint8_t { AT_STR, AT_END, AT_AGI, AT_INT, AT_WIL, AT_PER, AT_LUK, AT_N };
enum : uint8_t {
    SK_BLADE, SK_BLUNT, SK_ARMOR, SK_ATHLETICS, SK_MARKSMAN, SK_STEALTH, SK_ANGLING, SK_ENTOMOLOGY, SK_CARTOGRAPHY,
    SK_ALCHEMY, SK_DESTRUCTION, SK_RESTORATION, SK_MYSTICISM, SK_SPEECH, SK_MERCANTILE, SK_BEASTLORE, SK_OMENS,
    SK_N
};
constexpr uint8_t SK_WAYFARING = SK_ATHLETICS, SK_DREAMCRAFT = SK_DESTRUCTION;   // (older names)
struct AttrDef { char name[12]; char abbr[4]; };
struct SkillDef { char name[12]; uint8_t attr; char noun[13]; char adj[14]; char rise[36]; };
struct MasteryDef { char name[24]; char note[40]; };                  // per skill x 4 (apprentice .. master)
extern const AttrDef ATTRS[AT_N];
extern const SkillDef SKILLS[SK_N];
extern const MasteryDef MASTERY[SK_N][4];
extern const char* const TIER_NAMES[5];

enum : uint8_t { SP_MOTHBOLT, SP_EMBER, SP_FROST, SP_MEND, SP_WARD, SP_LANTERN, SP_CALM, SP_REVEAL, SP_N };
struct SpellDef { char name[12]; uint8_t school; uint8_t cost; uint8_t mag; uint8_t kind; float range; char note[34]; };   // kind: 0 bolt at a foe, 1 self, 2 at anyone, 3 world
extern const SpellDef SPELLS[SP_N];

// ================================================================== items
enum : uint8_t { IK_WEAPON, IK_ARMOR, IK_CHARM, IK_DRAUGHT, IK_QUEST, IK_GOODS };

// rolled things (rpg_items.cpp): base x material x quality x enchantment
enum : uint8_t { GB_NONE, GB_DAGGER, GB_SHORTSWORD, GB_LONGSWORD, GB_AXE, GB_MACE, GB_WARHAMMER, GB_SPEAR, GB_HALBERD, GB_SHORTBOW, GB_LONGBOW,
                 GB_STAFF, GB_WAND, GB_GAMBESON, GB_JERKIN, GB_BRIGANDINE, GB_MAIL, GB_SCALE, GB_PLATE, GB_RING, GB_AMULET, GB_TALISMAN,
                 GB_DRAUGHT, GB_RATION, GB_PELT, GB_HORN, GB_HERBS, GB_GEM, GB_RELIC, GB_N };
enum : uint8_t { GM_NONE, GM_BRONZE, GM_IRON, GM_STEEL, GM_SILVER, GM_BONE, GM_THORNWOOD, GM_DREAMWOOD, GM_MOONGLASS, GM_HIDE, GM_QUILTED, GM_N };
enum : uint8_t { GQ_CRUDE, GQ_PLAIN, GQ_FINE, GQ_MASTER, GQ_DREAMT, GQ_N };
enum : uint8_t { GA_NONE, GA_SWIFT, GA_BITING, GA_THIRST, GA_HOLLOWBANE, GA_HUNT, GA_EMBERS, GA_FOX, GA_WARDING, GA_WAYFARER, GA_STARLIT, GA_N };
struct Gear { uint8_t base, mat, qual, aff; uint16_t seed; };     // seed: look and name; for draughts, how many
constexpr int BAG_N = 12;
constexpr uint8_t BAG_REF = 100;                                  // equipW/A/C >= BAG_REF point into the bag
enum : uint8_t {
    IT_FISTS, IT_KNIFE, IT_THORNBLADE, IT_KNIGHTSWORD, IT_SLING, IT_ASHBOW, IT_ASHSTAFF, IT_MOTHSTAFF,
    IT_COAT, IT_LEATHER, IT_SCALE, IT_DREAMPLATE,
    IT_HAREFOOT, IT_RIVERSTONE, IT_MOTHLAMP, IT_MAPCASE,
    IT_HONEY, IT_SMOKEDFISH,
    IT_N
};
struct ItemDef {
    char name[16]; uint8_t kind, skill;
    float reach, interval, dmin, dmax;
    uint8_t armor;
    uint16_t price;
    uint8_t shot;
    char note[32];
};
extern const ItemDef ITEMS[IT_N];

// ================================================================== people and factions (rpg_people.cpp)
enum : uint8_t { FA_NONE, FA_WARDENS, FA_WAYFOLK, FA_CHOIR, FA_BARROW, FA_HOLLOW, FA_CIRCLE, FA_N };
struct FactionDef { char name[18]; char ranks[4][20]; char note[40]; };
extern const FactionDef FACTIONS[FA_N];

enum : uint8_t {
    RO_FARMER, RO_MILLER, RO_SMITH, RO_INNKEEPER, RO_GUARD, RO_PRIEST, RO_HUNTER, RO_MINER, RO_SCHOLAR, RO_MERCHANT,
    RO_WEAVER, RO_ELDER, RO_THIEF, RO_N
};
struct RoleDef { char name[12]; uint8_t faction; uint8_t look; bool trades; };   // look: an actor kind (rpg AK_*) for now; the kit engine next
extern const RoleDef ROLES[RO_N];
enum : uint8_t { TR_KIND = 1, TR_GREEDY = 2, TR_BRAVE = 4, TR_PIOUS = 8, TR_CURIOUS = 16, TR_GRUFF = 32, TR_ANXIOUS = 64, TR_MERRY = 128 };
enum : uint8_t { WT_SUPPER, WT_GLOW, WT_KIN, WT_LOST, WT_THREAT, WT_PARCEL, WT_SKY, WT_DEER, WT_FACE, WT_FEUD, WT_BOUNTY, WT_N };

struct Person {                       // generated from (world seed, home place, slot); the bits that change are saved
    uint32_t id;
    uint8_t role, faction, traits, want;
    int16_t homeX, homeY;
    uint32_t homeSeed;
    uint8_t homeKind, slot;
    uint8_t away;                         // on the road: met at a fire, a shrine, a stone, passing through a settlement (home: a place far off)
    char name[18];
    // who they are, all of it from the seed and all of it agreeing (rpg_lore.cpp)
    uint8_t sex, age, culture, marks;     // 0 man / 1 woman; 0 young, 1 grown, 2 old; CU_*; kit KF_* marks their life left
    uint8_t origin, bond, love, fear, hope, quirk, years;
    uint32_t kin;                         // the seed of the one their bond is with (a name, a sex, a face of their own)
};
enum : uint8_t { CU_VALE, CU_NORTH, CU_WEST, CU_EAST, CU_N };
struct PersonMem { uint32_t id; int8_t disp; uint8_t flags; uint8_t role; uint8_t faction; char name[18]; };   // flags: PM_*
enum : uint8_t { PM_MET = 1, PM_HELPED = 2, PM_WRONGED = 4, PM_OWES = 8, PM_DEAD = 16, PM_LIED = 32, PM_ASKED = 64 };
constexpr int MAX_PEOPLE = 48;

Person personAt(uint32_t placeSeed, uint8_t placeKind, float px, float py, int slot);
bool personIsAway(uint8_t placeKind, int slot);                        // a traveller (slots 6-7 of a settlement; anyone at a fire, shrine, stone)
PersonMem* personMem(const Person& p, bool create);
PersonMem* personMemById(uint32_t id);
const char* traitWord(uint8_t traits);
void repChange(uint8_t faction, int delta);
int  rep(uint8_t faction);
const char* rankOf(uint8_t faction);

// story hooks seeded into places
enum : uint8_t { OR_BORN, OR_CAME, OR_DREAM, OR_WAYFOLK, OR_N };                                    // where a person came from
enum : uint8_t { BO_ALONE, BO_WED, BO_WIDOWED, BO_COURTING, BO_CHILDREN, BO_LOSTSIB, BO_PARENT, BO_N };   // who they're bound to
struct Hooks { char keeper[18]; char lost[24]; char kinName[18]; char rival[18]; uint8_t keeperKind; uint8_t trouble;  uint32_t kinSeed, rivalSeed; };
Hooks hooksFor(uint32_t placeSeed, uint8_t kind);
struct Actor;
void  setLook(Actor& a, uint32_t nameSeed, uint8_t role, uint8_t traits);   // dress an actor as the person their name belongs to
void  setLookPerson(Actor& a, const Person& p);

// ================================================================== actors
enum : uint8_t {
    AK_FOLK, AK_WIZARD, AK_HERMIT, AK_FERRY, AK_PEDDLER, AK_KNIGHT, AK_MOTHWIFE, AK_WREN, AK_STAG,
    AK_MINER, AK_GUARD,
    AK_CUTPURSE, AK_HOLLOW, AK_THORNWOLF, AK_MOTHWRAITH, AK_MIREKNIGHT,
    AK_BEAST,                         // one of this world's own species (rpg_bestiary.cpp): its stats, look and name are the species'
    AK_RAIDER,                        // a hostile band's member, dressed by the kit: folkVar 0 bandit, 1 moth-cultist, 2 brute
    AK_N
};
struct KindDef {
    char name[16];
    uint8_t frameIdle, frameAct;
    bool foe, trader, side;
    float hp, reach, interval, dmin, dmax, speed, armor, evade, height;
    uint16_t glimmer;
    bool flies;
};
extern const KindDef KINDS[AK_N];
struct Actor;
const KindDef& kindOf(const Actor& a);   // a fixed kind's, or (AK_BEAST) its species'
// ---- the bestiary (rpg_bestiary.cpp)
void     bestiaryRoll(uint32_t worldSeed);
int      bestiaryCount();
const char* speciesName(int i);
const char* speciesLore(int i);
uint8_t  speciesNiche(int i);          // 0 grazer, 1 hunter, 2 lurker, 3 flier, 4 the folk, 5 the land's elite
const KindDef* speciesKind(int i);
uint8_t  speciesPack(int i);
bool     speciesNight(int i);
uint8_t  landAt(float x, float y);
int      speciesFor(float x, float y, uint8_t niche);
enum : uint8_t { CL_STAND, CL_STRIKE, CL_WALK, CL_RUN, CL_HURT, CL_DOWN, CL_N };   // a creature's clips (rpg_bestiary.cpp)
uint8_t clipFrames(uint8_t clip);
const ActorFrame* beastFrame(int sp, bool act, bool hi);
const ActorFrame* beastFrameA(int sp, uint8_t clip, uint8_t fi, bool hi, bool mayPaint = true);   // mayPaint false: only if it's ready (else queued)
void     bestiaryPump();                                  // paint everything queued (sheets, tests)
uint32_t bestiaryPumpFor(uint32_t budgetUs, bool strict = false);   // work the queue for at most budgetUs (strict: never start a part that won't fit)
inline bool isFolk(uint8_t k) { return k == AK_FOLK || k == AK_MINER || k == AK_GUARD; }

struct Actor {
    bool on;
    uint8_t kind;
    uint8_t folkVar;
    bool hostile, aggro, yielding;
    int8_t site;
    float x, y, homeX, homeY;
    float hp, hpMax;
    float swingT, animT, hurtT, deathT, fadeT, actT, calmT;
    float faceX;
    float spd, stride;                // how fast it's going (m/s, smoothed) and where it is in its stride (cycles)
    float head;                       // the way it faces (radians, world)
    uint32_t seed;
    uint32_t person;                  // folk: their Person id (0: none)
    uint8_t role, quest;              // quest: 1 + the quest run this actor belongs to (a keeper, a claimant...)
    char name[18];
    int8_t species;                   // AK_BEAST: which of this world's species
    bool hasLook;                     // a person, painted from the kit
    kit::Recipe look;
    bool follows;                     // walking with you (Save::fol is who): never culled, never left behind
};
constexpr int MAX_ACTORS = 8;

// ================================================================== places and knowledge (rpg_world.cpp)
enum : uint8_t { ST_NONE, ST_HEARTH, ST_VILLAGE, ST_TOWN, ST_FARM, ST_SHRINE, ST_RUIN, ST_STONE, ST_LAIR, ST_TOWER, ST_MINE, ST_DUNGEON, ST_CAVE, ST_N };
// things inside, that you can target and use (sites only while you're in a room; never on a map)
enum : uint8_t { FT_BASE = 40, FT_DOOR = FT_BASE, FT_UP, FT_DOWN, FT_DESK, FT_SHELF, FT_LECTERN, FT_CAULDRON, FT_HERBS, FT_SCOPE, FT_CRYSTAL,
                 FT_BED, FT_OWL, FT_ORRERY, FT_CHART, FT_CHEST, FT_END };
inline bool isFeature(uint8_t k) { return k >= FT_BASE && k < FT_END; }
inline bool isSettlement(uint8_t k) { return k == ST_VILLAGE || k == ST_TOWN || k == ST_FARM; }
inline bool isDelve(uint8_t k) { return k == ST_MINE || k == ST_DUNGEON || k == ST_CAVE; }
struct SiteDef { char word[10]; char glyphNote[26]; };
extern const SiteDef SITE_DEFS[ST_N];

// what you know about a place (saved; carried into the next world when you fall)
enum : uint8_t { KN_VISITED = 1, KN_RUMOUR = 2, KN_CLEARED = 4, KN_LOOTED = 8, KN_READ = 16, KN_PRAYED = 32, KN_HOME = 64, KN_QUEST = 128 };
struct Known { int16_t x, y; uint8_t kind, flags; uint8_t err; uint8_t pad; uint32_t seed; };   // err: a rumour's uncertainty, metres / 2
constexpr int MAX_KNOWN = 72;

struct Site {
    uint8_t kind;
    uint8_t flags;                    // KN_* from what you know
    int8_t known;                     // index into the knowledge, or -1; -2: underground (a delve's own places)
    int16_t cx, cy;
    float x, y;
    uint32_t seed;
    char name[22];
};
constexpr float CELL = 110.f;
constexpr int NEAR_R = 2;
constexpr int MAX_NEAR = 30;

// ================================================================== quests: data-driven graphs (rpg_quest.cpp)
enum : uint8_t {                      // objectives
    O_TALK, O_VISIT, O_CLEAR, O_KILL, O_SEARCH, O_DELIVER, O_FISH, O_BUG, O_NIGHTBUG, O_WITNESS, O_READ, O_SKETCH,
    O_PET, O_LEVEL, O_SLEEP_TOWER, O_END
};
enum : uint8_t { W_GIVER, W_TARGET, W_KIN, W_RIVAL, W_ORRIN, W_WREN, W_KNIGHT, W_ILSABET, W_ANY, W_FOLLOWER };   // who a TALK node is with
enum : uint8_t {                      // conditions
    C_NONE, C_SKILL, C_ATTR, C_GLIMMER, C_REP, C_FLAG, C_NOFLAG, C_TRAIT, C_LEVEL, C_SPEECHCHECK, C_HAS, C_COMP
};
enum : uint8_t {                      // effects
    E_NONE, E_GLIMMER, E_PAYQ, E_ITEM, E_REP, E_FLAG, E_DISP, E_REVEAL, E_REVEALTARGET, E_SPELL, E_PRACTICE, E_HEAL,
    E_TAKEGLIM, E_SPAWNKEEPER, E_SPARE, E_FIGHT, E_START, E_TOWERDREAM, E_HELPED, E_WRONGED, E_TAKEITEM, E_LORE,
    E_FGROW                           // a companion's story: what it makes of them (arg: G_*)
};
struct QCond { uint8_t type, arg; int16_t value; };
struct QEff { uint8_t type, arg; int16_t value; };
struct QChoice { const char* label; QCond cond; const char* fail; uint8_t next; QEff eff[3]; };
struct QNode {
    uint8_t obj, who, count;
    const char* say;                  // spoken when you reach this node in a TALK (tokens: {GIVER} {PLACE} {WHERE} {KEEPER} {LOST} {KIN} {RIVAL} {N} {TITLE} {REWARD} {NAME})
    const char* journal;              // the line in DEEDS
    QChoice ch[3];
    uint8_t next;                     // 255: the quest ends here
    QEff eff[3];                      // on completing the objective
};
constexpr uint8_t Q_DONE = 255;
struct QuestDef { const char* title; uint8_t faction; uint8_t placeKind; uint8_t nNodes; const QNode* nodes; };
extern const QuestDef QUESTS[];
extern const int QUEST_N;
enum : uint8_t {                      // quest defs (index into QUESTS)
    QD_ORRIN, QD_KNIGHT, QD_MOTH, QD_COURT,
    QD_R_CLEAR, QD_R_FETCH, QD_R_DELIVER, QD_R_KIN, QD_R_SUPPER, QD_R_GLOW, QD_R_BOUNTY, QD_R_FEUD, QD_R_SKY, QD_R_DEER, QD_R_FACE,
    // a companion's own story, composed from who they are (rpg_companion.cpp picks which)
    QD_F_WEST, QD_F_LETTERS, QD_F_STAG, QD_F_FEARPLACE, QD_F_FEARKILL, QD_F_KIN, QD_F_WIDOW, QD_F_TOOL, QD_F_HIDES, QD_F_FIELD, QD_F_DREAM,
    QD_N
};
enum : uint8_t { CP_NONE, CP_PLEAD, CP_RIVAL, CP_CLAIMANT, CP_CURSED, CP_OPEN, CP_AMBUSH, CP_HAGGLE, CP_N };

struct QuestRun {
    uint8_t def, node, have, comp;
    uint8_t flags, placeKind, giverRole, pad;
    uint16_t reward;
    int16_t gx, gy, tx, ty;
    uint32_t giver, seed, placeSeed;
    char giverName[18];
    char place[22];
};
enum : uint8_t { QF_ACTIVE = 1, QF_ITEM = 2, QF_SPAWNED = 4, QF_AMBUSHED = 8, QF_OPENED = 16 };
constexpr int MAX_QUESTS = 6;

// story flags (bit index)
enum : uint8_t {
    SF_MET_ORRIN, SF_HAS_MAPCASE, SF_WREN_HOME, SF_WREN_FREE, SF_KNIGHT_FADED, SF_KNIGHT_GUARD, SF_MOTHS_FREED, SF_MOTHS_SOLD,
    SF_DEEP_DREAM, SF_WAKE_DREAM, SF_MET_FERRY, SF_MET_PEDDLER, SF_MET_HERMIT, SF_KNIGHT_DUEL, SF_STAG_SEEN, SF_COURT_FOUND,
    SF_COURT_DONE, SF_N
};

// ================================================================== the save (/rogue/save.bin)
constexpr uint32_t SAVE_MAGIC = 0x524D3033u;   // "RM03"
constexpr uint16_t SAVE_VERSION = 10;                 // 8: a follower; 9: the quest the compass follows; 10: companions (7-9 saves load as they were)
struct Save {
    uint32_t magic;
    uint16_t version, size;
    uint32_t seed, worlds;                     // this world's seed; how many worlds you've woken in
    float px, py, distance, yaw;
    // you
    uint8_t level, rises;                      // rises: skill-ups since you last dreamt (10 = ready)
    uint8_t attr[AT_N];
    uint8_t attrRises[AT_N];                   // governed rises since the last dream (the dream's multipliers)
    uint8_t skill[SK_N];
    uint16_t xp[SK_N];
    float hp, stamina, magicka;
    uint32_t glimmer, owned, spells;
    uint8_t equipW, equipA, equipC, nKnown;
    uint8_t draughts[2];
    uint8_t thread[4];                         // authored threads: their quest def's node (0 not started, 255 done)
    uint32_t sflags;
    int8_t rep[FA_N];
    uint8_t nameBits, nPeople;
    float shadeX, shadeY;
    uint32_t shadeGlimmer;
    float wardT;
    uint32_t walkedM, felled, fish, bugs, nights;
    Known known[MAX_KNOWN];
    QuestRun quests[MAX_QUESTS];
    PersonMem people[MAX_PEOPLE];
    int16_t trail[96][2];
    uint8_t trailHead, trailN;
    uint8_t met[AK_N];
    uint32_t seenSp[2];               // which of this world's 48 species you've laid eyes on
    Gear bag[BAG_N];                  // rolled things you carry
    // ---- 8: who walks with you (one at a time: a person, or a creature you've calmed). Kept whole, so they come back
    // exactly as they were wherever you load.
    struct Follow { uint8_t on, kind, folkVar, role; int8_t species; uint8_t pad[3]; uint32_t seed, person; char name[18]; uint8_t hasLook; kit::Recipe look; } fol;
    // ---- 9: which quest the compass follows (its slot + 1; 0: none chosen, the first in hand)
    uint8_t track; uint8_t pad9[3];
    // ---- 10: who your companion is at home (so the whole person can be rebuilt on the road), and what your companions
    // became: the one with you and up to five you've walked with, so they keep it when you meet them again
    struct FolHome { uint32_t homeSeed; int16_t hx, hy; uint8_t homeKind, slot, valid, pad; } folHome;
    struct Growth { uint32_t id; uint16_t walked; uint8_t beat, knocks, flags, night; int8_t q[9]; uint8_t pad; uint8_t over[4][2]; } grow[6];
};
enum : uint8_t { GF_FEARLESS = 1, GF_OMEN = 2, GF_UNWEARY = 4, GF_SETTLED = 8 };
inline bool sflag(const Save& s, uint8_t f) { return (s.sflags >> f) & 1u; }

// ================================================================== the live state
enum : uint8_t { UI_NONE, UI_TALK, UI_JOURNAL, UI_TRADE, UI_DREAM };
enum : uint8_t { PG_MAP, PG_DEEDS, PG_SELF, PG_GEAR, PG_FOLK, PG_N };
struct Chip { uint8_t verb; const char* label; uint16_t col; bool enabled; char note[12]; int x, y, w, h; };
enum : uint8_t { V_NONE, V_GREET, V_ATTACK, V_TRADE, V_REST, V_PRAY, V_READ, V_SEARCH, V_WATCH, V_RECLAIM, V_PARLEY, V_YIELD, V_ENTER, V_CLIMB, V_CAST, V_USE, V_LEAVE, V_UP, V_DOWN };

constexpr int TALK_OPTS = 6;
struct Talk {
    uint8_t who;                      // actor slot (255 none)
    char speaker[24];
    char text[240];
    char optBuf[TALK_OPTS][28];
    const char* opt[TALK_OPTS];
    uint8_t act[TALK_OPTS];
    uint8_t arg[TALK_OPTS];
    uint8_t nOpt;
};
struct Dream {
    uint8_t kind;                     // 0 sleep, 1 fall, 2 the underdream
    float t;
    uint8_t offer[3];                 // attributes on offer (255 none)
    uint8_t bonus[3];
    uint8_t picked;                   // bits of offer[] taken
    char line1[48], line2[48];
};
struct Shot { bool on; float x0, y0, x1, y1, t, dur; uint8_t kind; };
struct Note { char text[52]; float t; };

struct Live {
    Save s;
    Site near[MAX_NEAR];
    int nNear;
    int16_t nearCx, nearCy;
    bool nearDirty;
    Actor actors[MAX_ACTORS];
    Shot shots[4];
    int target, combat;
    Chip chips[3];
    int nChips;
    uint8_t ui, page;
    Talk talk;
    Dream dream;
    Note notes[3];
    float t, dt, yaw, distance, walkSpeed, stillFor;
    float saveT, regenT, encounterAt, hurtFlash, autoSaveDirty;
    bool teleport;
    float tpYaw;
    bool reseed;
    uint32_t newSeed;
    float mapCx, mapCy, mapScale;
    bool touchDown; int touchX, touchY, touchX0, touchY0; bool dragged;
    int tradeSel;
    float lastTrailX, lastTrailY;
    uint8_t lastMoment;
    float compassA;
    bool compassOut;                  // you've taken the compass out (it goes back when you walk on)
    float pSwing, pAct, wanderM, ferryM;
    bool  dockOn; float dockNx, dockNy, dockFx, dockFy, dockYaw, dockLen;   // water too wide to bridge, near you: Maudlin's dock, the far one
    float tpWalk;                     // a crossing carried you this far: the journey counts it as walked (the dream moves on with you)
    float compKnock;                  // your companion is down (seconds since, while the fight's over; 0: up)
    float compT[8];                   // companions' timers: services, voice
    float compWalk;                   // metres walked with them (for the road's finds)
    uint8_t sharpN;                   // fights left on an edge your companion put on your blade
    uint32_t compNamed;               // kinds of foe your companion has named the weakness of (this session)
    uint8_t spellSel;
    // a delve
    uint8_t under, underKind;
    uint8_t inside, room, fadeWarm;   // inside a building (rooms by floor); a door's warm threshold instead of the dark
    float inX, inY;                   // the room's centre (its own little space, far from the world)
    uint8_t usedToday[FT_END - FT_BASE];   // what you've drawn from today (the cauldron brews once a night...)
    float fade, fadeDir;
    float entryX, entryY, delveX, delveY, delveYaw;
    uint32_t delveSeed;
    bool delveBoss, delveLooted;
    bool loaded;
};
extern Live* L;

// ================================================================== shared helpers
uint32_t h32(uint32_t a, uint32_t b);
float    frand01(uint32_t h);
const char* bearingWord(float dx, float dy);
void     pacesText(char* out, int n, float metres);
void     note(const char* fmt, ...);
void     noteLong(const char* fmt, ...) __attribute__((format(printf, 1, 2)));   // a line too long for one slip: two, broken at a word
void     dirty();
float    distTo(float x, float y);
bool     isNight();
float    todNow();

// progression (rpg_progress.cpp)
void     charNew();
void     practice(uint8_t sk, float amount);
int      skillLv(uint8_t sk);
int      mastery(uint8_t sk);                 // 0 novice .. 4 master
int      attr(uint8_t a);
float    hpMax();
float    staminaMax();
float    magickaMax();
int      level();
const char* title(char* buf, int n);
const ItemDef& weapon();
int      armorValue();
float    luck();
bool     knowsSpell(uint8_t sp);
void     learnSpell(uint8_t sp);
bool     castSpell(uint8_t sp, int targetActor);
void     giveItem(uint8_t it);
void     gainGlimmer(int n, const char* why);
bool     spendGlimmer(int n);
int      priceOf(uint8_t it);
const char* conditionWord(float frac);
void     hurtPlayer(float dmg, uint8_t fromKind);
void     healPlayer(float amt);
// things (rpg_items.cpp)
Gear     rollGear(uint32_t seed, int tier, int what);
bool     bagAdd(const Gear& g, bool announce = true);
void     bagUse(int i);
void     bagDrop(int i);
int      bagSell(int i);
int      bagPrice(int i);
int      bagSellGoods();
int      bagCount();
uint8_t  gearKind(const Gear& g);
void     gearName(const Gear& g, char* out, int n);
const char* gearNote(const Gear& g);
int      gearValue(const Gear& g);
void     gearItem(const Gear& g, ItemDef& d);
float    gearAffix(uint8_t aff);
uint8_t  gearMat(uint8_t slotRef);
void     lootDrop(uint32_t seed, int tier, int what, int chance);
void     fallDown();
void     sleepAtHearth(float hx, float hy);
void     dreamPick(int i);                    // toggle an attribute on offer
void     dreamWake();
int      dreamBonus(uint8_t a);
void     progressTick(float dt);

// world (rpg_world.cpp)
void     worldRefreshNear(bool force);
Site     siteAtCell(int16_t cx, int16_t cy, bool* exists);
constexpr float TOWER_X = 113.f, TOWER_Y = -113.f;     // north-east of where you wake (+y is south), in every world
constexpr float HEARTH0_X = 6.f, HEARTH0_Y = 5.f;
Site     siteFromKnown(int i);
int      knownAt(float x, float y, float r);
int      knowPlace(const Site& s, uint8_t flags, float errM);
void     rumourCentre(const Known& k, float& x, float& y);   // where a rumour's circle is drawn: the place is somewhere inside it
void     setSiteFlags(int nearIdx, uint8_t f);
void     siteVisit(int nearIdx);
void     worldTick(float dt);
struct Building { float x, y, halfW, height; uint32_t siteSeed; int8_t site; uint8_t type, var, nth; };   // a house, the inn, a barn, a well, a field
int      buildingCount();
const Building& buildingAt(int i);
void     buildingPick(int i);                                    // tapped: remembered by its place and which one it is
bool     buildingPicked(Building& out);                          // the tapped one, if it's still standing near you
void     buildingName(const Building& b, char* name, int nn, char* info, int ni);
void     worldPins();
int      nearestSiteOfKind(uint8_t kind, float maxD, bool undone);
bool     findSite(uint8_t kind, float minD, float maxD, uint32_t salt, Site& out);
bool     rumourOfKind(uint8_t kind, float maxD, uint32_t salt, char* out, int n);   // a nearby unknown place, marked roughly
void     siteName(uint8_t kind, uint32_t seed, char* out, int n);
void     worldReseed();                       // a fall: a new world around the places you knew
void     delveEnter(int nearIdx);
// ---- interiors (rpg_interior.cpp)
void     interiorEnter(int si);           // through the door of a site with an inside (Orrin's tower)
void     interiorLeave();
void     interiorClimb(int dir);          // +1 up the stair, -1 down
int      interiorSites(Site* out);        // what in this room can be targeted
void     interiorTick(float dt);          // transitions, the room's pins
bool     interiorUse(int si, uint8_t verb);
void     interiorAbandon();
const char* roomName();
void     delveClimbOut();
void     delveTick(float dt);
int      delveSites(Site* out);
void     delveMark(uint8_t flag);
void     delveAbandon();

// actors (rpg_actors.cpp)
void     actorsTick(float dt);
int      spawnActor(uint8_t kind, float x, float y, int site, uint32_t seed);
int      spawnBand(uint8_t band, float x, float y, uint32_t seed);   // 0 bandits, 1 moth-cultists, 2 a brute war-party
int      spawnBeast(int sp, float x, float y, uint32_t seed);     // one of this world's species (and its herd or pack)
void     despawnActor(int i);
int      findActorKind(uint8_t kind);
int      findActorPerson(uint32_t person);
void     targetPick(int x, int y);
void     buildChips();
void     runVerb(uint8_t v);
// followers (rpg_follow.cpp)
bool     canFollow(const Actor& a);                   // would they walk with you (a person; a creature while calmed)
bool     followHold(int x, int y);                   // a press held on someone: they walk with you (or, the one with you, you part)
void     takeFollower(int slot);                      // they walk with you now (and whoever did goes home)
void     partWays();                                  // the one walking with you goes their own way
int      followerSlot();                              // their actor slot, or -1
void     followUpdate(float dt);                      // keep them with you (each tick)
const char* compassPrimary(float& x, float& y);       // what the compass's big pin points at (its name), or null
int      actorUnder(int x, int y);                    // the person or creature under a finger (panel px), or -1
void     followStep(Actor& a, float dt, float& vx, float& vy);   // the follower's move this tick (from the actors' tick)
// ---- companions: what a follower can do, all of it read off who they are (rpg_companion.cpp)
enum : uint8_t { CQ_GRIT, CQ_AIM, CQ_NERVE, CQ_MEND, CQ_LORE, CQ_WOOD, CQ_HANDS, CQ_TONGUE, CQ_SHADOW, CQ_N };
enum : uint8_t { CS_FIGHT, CS_SHOOT, CS_COVER, CS_CLEAR };                           // how they meet a fight
enum : uint8_t { CA_NONE, CA_HOLD, CA_SHOVE, CA_SWEEP, CA_STAGGER, CA_BACKSTAB, CA_TRIP, CA_CHARGE, CA_GORE, CA_AMBUSH };   // what their blow does
enum : uint16_t { SV_MEND = 1, SV_DRAUGHT = 2, SV_SHARPEN = 4, SV_TRACK = 8, SV_FORAGE = 16, SV_CARRY = 32, SV_LIGHT = 64, SV_LORE = 128,
                  SV_TRADE = 256, SV_STITCH = 512, SV_ROADS = 1024, SV_WATCH = 2048, SV_LOCKS = 4096, SV_COOK = 8192, SV_SCOUT = 16384, SV_WARN = 32768 };
enum : uint8_t { G_WEST, G_LETTERS, G_OMEN, G_FEARLESS, G_KIN, G_FLOWER, G_MASTER, G_SETTLE, G_DREAM };   // what a story makes of them
enum : uint8_t { FC_NONE, FC_KEEPER, FC_DARK, FC_HOLLOW, FC_WOLF, FC_MIRE, FC_CROW };                    // what they fear, as a foe
struct Profile {
    uint8_t q[CQ_N];                  // grit, aim, nerve, mending, lore, woodcraft, hands, tongue, shadow (0-100)
    uint8_t stance, act, fear;        // CS_*, CA_*, FC_*
    uint16_t svc;                     // SV_*
    float hp, reach, interval, dmin, dmax, speed, armor, evade, range;   // range > 0: they shoot from up to this far
    float vsHollow;                   // what their blows do to the hollow things (silver, piety)
    bool creature, warns, on;
};
const Profile& companion();                                   // the one with you (on: false when nobody is)
bool     companionHas(uint16_t svc);
void     companionRefresh();                                  // they joined, came back, or grew: work them out again
bool     companionStep(Actor& a, int i, float dt, float& vx, float& vy);   // in a fight: their move (false: no fight, just walk)
bool     companionEngaged(int foe);                           // is your companion fighting this one, close enough to be hit back?
void     companionHurt(float dmg);                            // a blow meant for them
bool     companionCovers(float dmg);                          // they step into a blow meant for you
void     companionTick(float dt);                             // services, voice, getting up after a knock
void     companionRest();                                     // a night's sleep: what they do at the fire
void     companionEvent(uint8_t obj, uint32_t tag);           // something you did that their want, or their heart, notices
enum : uint8_t { OP_WRONGED, OP_HELPED, OP_KILLFOLK, OP_PRAY, OP_SPARE };
void     companionOpinion(uint8_t ev);
void     companionGrow(uint8_t g);                            // a story's end changes them (their recipe, their nerve, their hands)
void     companionApplyLook(Actor& a, uint32_t id);           // what they became, on them (anywhere you meet them)
Save::Growth* growthOf(uint32_t id, bool create);
int      companionTongue();                                   // their help in a hard conversation (speech checks)
float    companionSellBonus();
bool     companionThreadKind(uint8_t& def);                   // the story they'd tell next, if it's time (def: QD_F_*)
bool     followerPerson(Person& p);                           // your companion, as a person, rebuilt whole
bool     companionSettledMeal(uint32_t id);                   // one who stayed home: supper, once a night
void     actorShoot(float x0, float y0, float x1, float y1, uint8_t kind);
uint8_t  speciesForm(int i);
uint8_t  speciesParts(int i);
uint8_t  speciesSize(int i);
void     folkName(uint32_t seed, char* out, int n);       // a name in the land where you stand (sex from the seed)
// ---- lore (rpg_lore.cpp): who people are
uint8_t  cultureAt(float x, float y);
uint8_t  sexOf(uint32_t seed);
void     personName(uint32_t seed, uint8_t sex, uint8_t culture, char* out, int n);
void     dressPerson(Person& p);                           // sex, age, culture, marks, history: before the name, after the role
void     lifeOf(const Person& p, char* out, int n);        // "ABOUT YOU": their story, two or three sentences, in their voice
void     smallTalk(const Person& p, char* out, int n);     // what's on their mind: the weather, the hour, the land, you
void     gossip(const Person& p, char* out, int n);        // a neighbour, and what they think of them
void     introduce(const Person& p, char* out, int n);     // the first time: who they are, in a line
void     loreExpand(const char* t, const Person& p, char* out, int n);   // [S] [KIN] [SIB] [SPOUSE] [FEAR] [HOPE] [HOME]... in their terms
void     kinFullName(const Person& p, char* out, int n);   // the one their bond is with, whole name
uint8_t  kinSex(const Person& p);
bool     findSiteToward(float dx, float dy, float minD, float maxD, uint32_t salt, Site& out);   // somewhere to go, that way (a settlement, fire, shrine or stone)
const char* shePron(const Person& p, int form);            // 0 SHE/HE, 1 HER/HIM, 2 HER/HIS
void     actorFell(int i);
void     actorAfterHit(int i);           // after any blow, bolt or burn: yields, flees, or falls (and its place is checked for quiet)

// quests and talk (rpg_quest.cpp)
void     talkOpen(int actor);
void     talkChoose(int i);
void     talkClose();
void     sayLine(const char* speaker, const char* text);
void     questsTick(float dt);
void     questEvent(uint8_t obj, int amount, float x, float y, uint32_t tag);
void     questLine(const QuestRun& q, char* out, int n);
const char* questTitle(const QuestRun& q);
void     questsOnFall();
void     questsDropGiver(uint32_t person);                 // a companion's own story ends when they go
void     storyOnRead(const Site& s);
void     storyOnSleep(const Site* hearth);
void     storyOnWitness(uint8_t moment);
void     tradeOpen(int actor);

// ui (rpg_ui.cpp)
void     uiDraw(uint16_t* ov, bool allowed);
bool     uiTap(int x, int y);
void     uiTouch(bool down, int x, int y);

}   // namespace rpg
}   // namespace mantis
