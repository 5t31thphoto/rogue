// Rogue Mantis: who stands in the world. Folk at their hamlets, named characters where the story puts them, foes at
// ruins and lairs and abroad at night. Tap one to target it (corner brackets, a name, how it fares) and choose a verb
// from the chips beside it, as in Space Mantis. ATTACK starts a fight that runs itself with whatever you have in hand:
// in reach you swing every so often, out of reach you close the distance yourself by walking.
#include "rpg_int.h"
#include "field.h"
#include "actor_frames.h"
#include "universe.h"
#include "scene.h"
#include "haptics.h"
#include "audio.h"
#include "ui.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

namespace mantis {
namespace rpg {

//                name              idle                  act                  foe   trade side  hp   reach int  dmin dmax spd  arm  ev   hgt  glim fly
const KindDef KINDS[AK_N] = {
    {"",                AFR_FOLK0_IDLE,      AFR_FOLK0_ACT,      false, false, false, 20, 1.6f, 1.2f, 2, 4, 1.4f, 0, 10, 2.0f, 0,  false},
    {"ORRIN VAEL",      AFR_WIZARD_IDLE,     AFR_WIZARD_ACT,     false, false, false, 90, 9.f,  1.4f, 6, 12,1.0f, 2, 20, 2.1f, 0,  false},
    {"BROTHER THISTLE", AFR_HERMIT_IDLE,     AFR_HERMIT_ACT,     false, true,  false, 40, 1.8f, 1.4f, 3, 6, 1.0f, 1, 10, 2.0f, 0,  false},
    {"MAUDLIN REED",    AFR_FERRY_IDLE,      AFR_FERRY_ACT,      false, false, false, 40, 2.0f, 1.3f, 3, 6, 1.2f, 1, 15, 2.1f, 0,  false},
    {"TOBIAS KETTLE",   AFR_PEDDLER_IDLE,    AFR_PEDDLER_ACT,    false, true,  false, 30, 1.6f, 1.3f, 2, 4, 1.0f, 1, 5,  2.0f, 0,  false},
    {"SIR GALLOWMERE",  AFR_KNIGHT_IDLE,     AFR_KNIGHT_ACT,     false, false, false, 60, 3.2f, 1.3f, 4, 8, 2.2f, 4, 10, 2.1f, 0,  false},
    {"ILSABET MOTH",    AFR_MOTHWIFE_IDLE,   AFR_MOTHWIFE_ACT,   false, true,  false, 30, 1.6f, 1.3f, 2, 4, 1.0f, 0, 15, 2.1f, 0,  false},
    {"WREN",            AFR_WREN_IDLE,       AFR_WREN_ACT,      false, false, false, 30, 9.f,  1.3f, 3, 6, 1.4f, 0, 20, 2.0f, 0,  false},
    {"THE PALE STAG",   AFR_PALESTAG_IDLE,   AFR_PALESTAG_ACT,   false, false, true,  80, 2.f,  2.f,  0, 0, 3.0f, 9, 60, 2.2f, 0,  false},
    {"",                AFR_MINER_IDLE,      AFR_MINER_ACT,      false, false, false, 24, 1.7f, 1.2f, 2, 5, 1.3f, 1, 10, 2.0f, 0,  false},
    {"",                AFR_GUARD_IDLE,      AFR_GUARD_ACT,      false, false, false, 40, 2.4f, 1.2f, 3, 7, 2.0f, 4, 15, 2.1f, 0,  false},
    {"CUTPURSE",        AFR_CUTPURSE_IDLE,   AFR_CUTPURSE_ACT,   true,  false, false, 16, 2.8f, 1.0f, 2, 4, 2.6f, 1, 15, 2.0f, 10, false},
    {"HOLLOW",          AFR_HOLLOW_IDLE,     AFR_HOLLOW_ACT,     true,  false, false, 14, 2.8f, 1.6f, 2, 4, 1.2f, 0, 5,  2.3f, 6,  false},
    {"THORNWOLF",       AFR_THORNWOLF_IDLE,  AFR_THORNWOLF_ACT,  true,  false, true,  18, 2.6f, 1.1f, 2, 5, 3.4f, 1, 20, 1.3f, 8,  false},
    {"MOTH-WRAITH",     AFR_MOTHWRAITH_IDLE, AFR_MOTHWRAITH_ACT, true,  false, false, 22, 7.f,  2.0f, 3, 6, 1.6f, 0, 25, 2.4f, 14, true},
    {"MIRE KNIGHT",     AFR_MIREKNIGHT_IDLE, AFR_MIREKNIGHT_ACT, true,  false, false, 42, 3.2f, 1.8f, 5, 9, 1.3f, 4, 5,  2.5f, 30, false},
    {"BEAST",           AFR_FOLK0_IDLE,      AFR_FOLK0_ACT,      false, false, true,  12, 2.0f, 1.4f, 1, 3, 2.f,  0, 10, 1.0f, 2,  false},   // (a species stands in)
    {"BANDIT",          AFR_CUTPURSE_IDLE,   AFR_CUTPURSE_ACT,   true,  false, false, 22, 2.4f, 1.3f, 2, 6, 1.4f, 1, 10, 1.7f, 12, false},
};

const KindDef& kindOf(const Actor& a) {
    if (a.kind == AK_BEAST) { const KindDef* k = speciesKind(a.species); if (k) return *k; }
    return KINDS[a.kind];
}

static float scaleHp() { return 1.f + 0.12f * (level() - 1); }
static float scaleDmg() { return 1.f + 0.07f * (level() - 1); }

int spawnActor(uint8_t kind, float x, float y, int site, uint32_t seed) {
    int slot = -1;
    for (int i = 0; i < MAX_ACTORS; i++) if (!L->actors[i].on) { slot = i; break; }
    if (slot < 0) {                                          // full: the farthest idle stranger makes room
        float far = 0.f;
        for (int i = 0; i < MAX_ACTORS; i++) {
            const Actor& a = L->actors[i];
            if (a.aggro || a.follows || a.quest || i == L->combat || i == L->target || (L->ui == UI_TALK && L->talk.who == i)) continue;   // (never someone a deed needs, or the one you've picked)
            float d = distTo(a.x, a.y);
            if (d > far) { far = d; slot = i; }
        }
        if (slot < 0) return -1;
        despawnActor(slot);
    }
    Actor& a = L->actors[slot];
    memset(&a, 0, sizeof a);
    a.head = (float)(seed & 1023u) * (6.2832f / 1024.f);           // which way it was facing when you came
    { float ddx = x - L->s.px, ddy = y - L->s.py; if (ddx * ddx + ddy * ddy < 20.f * 20.f) a.fadeT = 1.f; }   // near you, it's simply there (only the far edge fades in)
    a.on = true; a.kind = kind; a.site = (int8_t)site; a.seed = seed;
    a.x = a.homeX = x; a.y = a.homeY = y;
    const KindDef& k = KINDS[kind];
    a.hpMax = k.foe ? k.hp * scaleHp() : k.hp;
    a.hp = a.hpMax;
    a.hostile = k.foe;
    a.folkVar = (uint8_t)(hash32(seed ^ 0xF0u) & 3u);
    a.animT = frand01(seed) * 5.f;
    a.faceX = 1.f;
    if (isFolk(kind)) folkName(seed, a.name, sizeof a.name);   // (populate replaces this with the person's own name)
    else snprintf(a.name, sizeof a.name, "%s", k.name);
    // anyone human the kit can dress (named characters wear their own recipes; see actorgen)
    switch (kind) {
        case AK_FOLK: setLook(a, seed, (uint8_t)(hash32(seed) % 2u ? RO_FARMER : RO_WEAVER), (uint8_t)(1u << (hash32(seed ^ 3u) % 8u))); break;
        case AK_MINER: setLook(a, seed, RO_MINER, (uint8_t)(1u << (hash32(seed ^ 3u) % 8u))); break;
        case AK_GUARD: setLook(a, seed, RO_GUARD, TR_BRAVE); break;
        case AK_CUTPURSE: setLook(a, seed, RO_THIEF, TR_GREEDY | TR_GRUFF); a.look.part[kit::KC_FACE] = kit::P_MASK; break;
        default: break;
    }
    return slot;
}

// a hostile band, dressed by the kit like anyone: bandits on the roads, the moth-cult by night, brutes far out
int spawnBand(uint8_t band, float x, float y, uint32_t seed) {
    static const char* const NAMES[3] = {"BANDIT", "MOTH-CULTIST", "BRUTE RAIDER"};
    int n = band == 2 ? 2 + (int)(hash32(seed) % 2u) : 2 + (int)(hash32(seed) % 3u), first = -1;
    for (int k = 0; k < n; k++) {
        uint32_t sd = hash32(seed ^ (0x51u * (k + 1)));
        int i = spawnActor(AK_RAIDER, x + (k % 2 ? 2.2f : -2.f) * (k + 1) * 0.6f, y + k * 1.5f - 1.f, -1, sd);
        if (i < 0) continue;
        if (first < 0) first = i;
        Actor& a = L->actors[i];
        a.folkVar = band;
        snprintf(a.name, sizeof a.name, "%s", NAMES[band % 3]);
        uint8_t role = band == 1 ? RO_PRIEST : band == 2 ? RO_SMITH : RO_THIEF;
        setLook(a, sd, role, TR_GRUFF | TR_BRAVE);
        kit::Recipe& r = a.look;
        using namespace kit;
        if (band == 0) {                                   // road-bandits: hoods and masks, leather, a blade or a bow
            r.part[KC_HAT] = (sd & 1u) ? P_HOOD : P_FEATHERCAP; r.part[KC_FACE] = (sd >> 1) & 1u ? P_MASK : r.part[KC_FACE];
            r.part[KC_GARMENT] = P_JERKIN; r.part[KC_OVER] = P_CLOAK; r.part[KC_LEGS] = P_TROUSERS;
            static const uint8_t W[3] = {P_KNIFE, P_SWORD, P_BOW}; r.part[KC_HELD_R] = W[(sd >> 2) % 3u]; r.part[KC_HELD_L] = (sd >> 4) & 1u ? P_SHIELD : P_NONE;
            if (r.part[KC_HELD_R] == P_BOW) r.part[KC_BACK] = P_QUIVER;
            r.mat[KS_MAIN] = (sd >> 5) & 1u ? KM_LEATHER_DK : KM_LEATHER; r.mat[KS_OVER] = (sd >> 6) & 1u ? KM_CHARCOAL : KM_MOSS; r.mat[KS_HAT] = r.mat[KS_OVER];
            r.mat[KS_TRIM] = KM_MADDER; r.mat[KS_METAL] = KM_IRON;
        } else if (band == 1) {                            // the moth-cult: dark robes, hooded, staves that burn with bane-light
            r.part[KC_GARMENT] = P_ROBE; r.part[KC_OVER] = P_STOLE; r.part[KC_HAT] = P_HOOD; r.part[KC_HELD_R] = P_ORBSTAFF; r.part[KC_HELD_L] = (sd & 1u) ? P_LANTERN : P_BOOK;
            r.part[KC_LEGS] = P_NONE; r.part[KC_BELT] = P_ROPEBELT; r.part[KC_EXTRA] = P_NECKLACE;
            r.mat[KS_MAIN] = (sd >> 3) & 1u ? KM_PLUM : KM_CHARCOAL; r.mat[KS_HAT] = r.mat[KS_MAIN]; r.mat[KS_OVER] = KM_HEATHER; r.mat[KS_TRIM] = KM_PARCHMENT;
            r.mat[KS_GLOW] = KM_BANE; r.mat[KS_METAL] = KM_SILVER;
            r.marks |= KF_WEARY;
        } else {                                           // brutes: their own kin, broad and tusked, in hides, with clubs and picks
            r.kin = 2; r.build = KB_STOCKY; r.sex = (sd >> 2) % 5u == 0 ? 1 : 0;
            r.mat[KS_SKIN] = (sd >> 3) & 1u ? KM_SKIN_MOSS : KM_SKIN_ASH;
            r.part[KC_GARMENT] = P_JERKIN; r.mat[KS_MAIN] = KM_FUR; r.part[KC_OVER] = P_SASH; r.mat[KS_OVER] = KM_LEATHER_DK;
            r.part[KC_HAT] = P_NONE; r.part[KC_HAIR] = (sd >> 4) & 1u ? P_WILDHAIR : P_TAIL; r.part[KC_FACE] = r.sex ? P_NONE : P_STUBBLE;
            r.part[KC_HELD_R] = (sd >> 5) & 1u ? P_HAMMER : P_PICK; r.part[KC_HELD_L] = P_NONE; r.mat[KS_METAL] = KM_IRON;
            a.hpMax = a.hp = a.hpMax * 1.8f;
        }
        kit::warm(sd, r);
    }
    return first;
}

// one of this world's species, and its herd or pack
int spawnBeast(int sp, float x, float y, uint32_t seed) {
    const KindDef* k = speciesKind(sp);
    if (!k) return -1;
    int i = spawnActor(AK_BEAST, x, y, -1, seed);
    if (i < 0) return -1;
    Actor& a = L->actors[i];
    a.species = (int8_t)sp;
    a.hpMax = k->foe ? k->hp * scaleHp() : k->hp; a.hp = a.hpMax;
    a.hostile = k->foe && speciesNiche(sp) != 2;          // lurkers wait until you're close
    snprintf(a.name, sizeof a.name, "%s", speciesName(sp));
    return i;
}

void despawnActor(int i) {
    if (i < 0 || i >= MAX_ACTORS) return;
    L->actors[i].on = false;
    if (L->combat == i) L->combat = -1;
    if (L->target == i) L->target = -1;
    if (L->ui == UI_TALK && L->talk.who == i) talkClose();
}

int findActorKind(uint8_t kind) {
    for (int i = 0; i < MAX_ACTORS; i++) if (L->actors[i].on && L->actors[i].kind == kind) return i;
    return -1;
}
static bool siteHasActors(int site) {
    for (int i = 0; i < MAX_ACTORS; i++) if (L->actors[i].on && L->actors[i].site == site) return true;
    return false;
}

// ------------------------------------------------------------------------------------------------ who lives where
// a person who lives here, at their spot, as themselves
// (chance < 1: a traveller, here on some days and not others; always here while they've a deed of yours in hand, or if
// they walked with you and stayed)
static bool personHere(const Site& st, const Person& p, int slot, float chance) {
    if (chance >= 1.f) return true;
    for (int i = 0; i < MAX_QUESTS; i++) if ((L->s.quests[i].flags & QF_ACTIVE) && L->s.quests[i].giver == p.id) return true;
    const Save::Growth* g = growthOf(p.id, false);
    if (g && (g->flags & GF_SETTLED)) return true;
    return frand01(h32(st.seed ^ (uint32_t)(slot * 0x9E37), L->s.nights)) < chance;
}
static void placePerson(const Site& st, int si, int slot, float ox, float oy, float chance = 1.f) {
    Person p = personAt(st.seed, st.kind, st.x, st.y, slot);
    PersonMem* m = personMemById(p.id);
    if (m && (m->flags & PM_DEAD)) return;
    if (L->s.fol.on && L->s.fol.person == p.id) return;              // (walking with you: not at home)
    if (!personHere(st, p, slot, chance)) return;
    if (chance < 1.f) { int fr = 0; for (int i = 0; i < MAX_ACTORS; i++) if (!L->actors[i].on) fr++; if (fr < 2) return; }   // (a traveller never crowds out a resident)
    float o = frand01(st.seed) * kTau, co = cosf(o), so = sinf(o);
    int k = spawnActor(ROLES[p.role].look, st.x + ox * co - oy * so, st.y + ox * so + oy * co, si, p.id);
    if (k < 0) return;
    Actor& a = L->actors[k];
    a.person = p.id; a.role = p.role; a.hostile = false;
    snprintf(a.name, sizeof a.name, "%s", p.name);
    setLookPerson(a, p);
    companionApplyLook(a, p.id);                                     // what walking with you made of them
    if (m && (m->flags & PM_WRONGED) && (p.traits & TR_BRAVE) && p.role == RO_GUARD) a.hostile = true;   // the watch remembers
}

static void populate(int si) {
    const Site& st = L->near[si];
    const Save& s = L->s;
    uint32_t h = h32(st.seed, s.nights);
    float co = cosf(frand01(st.seed) * kTau), so = sinf(frand01(st.seed) * kTau);
    auto place = [&](uint8_t kind, float ox, float oy, uint32_t salt) {
        return spawnActor(kind, st.x + ox * co - oy * so, st.y + ox * so + oy * co, si, hash32(st.seed ^ salt));
    };
    bool night = isNight();
    switch (st.kind) {
        case ST_TOWER:
            place(AK_WIZARD, 3.4f, 3.6f, 1);                // at his door
            if (sflag(s, SF_WREN_HOME)) place(AK_WREN, -3.6f, 3.8f, 2);
            break;
        case ST_VILLAGE: case ST_TOWN: case ST_FARM: {
            bool town = st.kind == ST_TOWN, farm = st.kind == ST_FARM;
            int n = town ? 6 : farm ? 2 : 3;
            static const float SPOT[6][2] = {{3.4f, 2.2f}, {6.f, -1.f}, {-4.f, 6.f}, {1.5f, -6.f}, {-8.f, 3.f}, {9.f, 5.f}};
            for (int k = 0; k < n; k++) placePerson(st, si, k, SPOT[k][0], SPOT[k][1]);
            placePerson(st, si, 6, -2.6f, -3.4f, town ? 0.5f : farm ? 0.25f : 0.4f);           // someone passing through
            if (town) placePerson(st, si, 7, 2.6f, 3.6f, 0.25f);
            if (!town && frand01(h ^ 5u) < 0.35f && findActorKind(AK_PEDDLER) < 0) place(AK_PEDDLER, 1.f, 4.6f, 13);
            if (!farm && night && s.thread[2] != 255 && findActorKind(AK_MOTHWIFE) < 0) place(AK_MOTHWIFE, -2.5f, 3.5f, 14);
            break;
        }
        case ST_MINE:
            if (L->under) break;
            if (!night) { placePerson(st, si, 0, 2.5f, -4.5f); placePerson(st, si, 1, -2.f, -5.f); }
            break;
        case ST_SHRINE:
            if (!sflag(s, SF_MET_HERMIT) || (st.seed & 1u)) place(AK_HERMIT, 0.f, 2.6f, 21);
            placePerson(st, si, 0, 2.4f, -1.8f, 0.4f);                    // a pilgrim
            break;
        case ST_HEARTH:
            if (st.cx == 0 && st.cy == 0 && s.level == 1 && s.walkedM < 40) break;     // you wake alone
            if (frand01(h ^ 7u) < 0.3f && findActorKind(AK_PEDDLER) < 0) place(AK_PEDDLER, 2.4f, -2.f, 31);
            if (sflag(s, SF_KNIGHT_GUARD) && st.cx == 0 && st.cy == 0) place(AK_KNIGHT, -2.6f, 1.8f, 32);   // he keeps the first fire
            if (sflag(s, SF_WREN_FREE) && frand01(h ^ 9u) < 0.4f && findActorKind(AK_WREN) < 0) place(AK_WREN, 2.f, 2.6f, 33);
            placePerson(st, si, 0, 1.0f, -1.8f, 0.55f);                   // whoever's sharing the fire tonight
            placePerson(st, si, 1, -1.5f, -1.5f, 0.3f);
            break;
        case ST_RUIN:
            if (st.flags & KN_CLEARED) break;
            if (L->under) {                                  // the deep chamber's keeper
                if (L->underKind == ST_MINE) { place(AK_MIREKNIGHT, 0.f, 3.f, 81); place(AK_HOLLOW, 3.f, 1.f, 82); }
                else if (L->underKind == ST_DUNGEON) { place(AK_MIREKNIGHT, 0.f, 3.f, 83); place(AK_CUTPURSE, -3.f, 2.f, 84); place(AK_CUTPURSE, 3.f, 2.f, 85); }
                else { place(AK_THORNWOLF, 2.f, 3.f, 86); place(AK_THORNWOLF, -2.f, 3.f, 87); place(AK_MOTHWRAITH, 0.f, 5.f, 88); }
                break;
            }
            for (int k = 0; k < 1 + (int)(h % 3u); k++) place(night ? AK_HOLLOW : AK_CUTPURSE, 3.f + k * 2.2f, (k & 1) ? 2.f : -2.f, 40 + k);
            break;
        case ST_LAIR:
            if (st.flags & KN_CLEARED) break;
            if ((h & 3u) == 0 || abs(st.cx) + abs(st.cy) > 4) place(AK_MIREKNIGHT, 0.f, 3.f, 51);
            else { place(AK_THORNWOLF, 2.f, 3.f, 52); place(AK_THORNWOLF, -2.5f, 3.5f, 53); }
            if (night) place(AK_HOLLOW, 4.f, 1.f, 54);
            break;
        case ST_STONE:
            if (!night) placePerson(st, si, 0, 2.5f, -2.5f, 0.25f);      // someone copying what it says
            if (night && (frand01(h ^ 3u) < 0.18f || sflag(s, SF_MOTHS_FREED)) && findActorKind(AK_STAG) < 0) place(AK_STAG, 0.f, 6.f, 61);
            break;
        default: break;
    }
}

static void checkCleared(int site) {
    if (site < 0 || site >= L->nNear) return;
    const Site& st = L->near[site];
    if (st.kind != ST_RUIN && st.kind != ST_LAIR) return;
    for (int i = 0; i < MAX_ACTORS; i++) if (L->actors[i].on && L->actors[i].site == site && kindOf(L->actors[i]).foe && L->actors[i].deathT <= 0.f) return;
    Site& s2 = L->near[site];
    if (s2.known == -2) {                                   // the deep chamber: its place on the surface remembers
        s2.flags |= KN_CLEARED;
        delveMark(KN_CLEARED);
        note("%s IS QUIET NOW", s2.name);
        gainGlimmer(20 + level() * 4, nullptr);
        questEvent(O_CLEAR, 1, L->entryX, L->entryY, s2.seed);
        rpgSave();
        return;
    }
    setSiteFlags(site, KN_CLEARED | KN_VISITED);
    note("%s IS QUIET NOW", s2.name);
    repChange(FA_WARDENS, 3);
    questEvent(O_CLEAR, 1, s2.x, s2.y, s2.seed);
    rpgSave();
}

// ------------------------------------------------------------------------------------------------ the wild at large
static void wanderers(float dt) {
    (void)dt;
    Save& s = L->s;
#ifdef HOST
    if (getenv("ROGUE_PEACEFUL")) return;                    // tests of other things: an empty road
#endif
    if (L->inside) return;                                   // nothing comes through Orrin's door uninvited
    if (L->under) {                                          // the dark has its own tenants, and they come often
        if (L->wanderM < L->encounterAt) return;
        L->wanderM = 0.f;
        uint32_t h = hash32(s.walkedM * 2654435761u ^ L->delveSeed);
        L->encounterAt = 45.f + frand01(h) * 35.f + (companionHas(SV_LIGHT) ? 20.f : 0.f);   // (a lantern beside you keeps them further off)
        if (distTo(L->near[1].x, L->near[1].y) < 40.f) return;   // the chamber has its own
        float ang = L->yaw + (frand01(h ^ 1u) - 0.5f) * 0.5f;
        float r = frand01(h ^ 3u);
        uint8_t kind = L->underKind == ST_MINE ? (r < 0.7f ? AK_HOLLOW : AK_MIREKNIGHT) : L->underKind == ST_DUNGEON ? (r < 0.5f ? AK_HOLLOW : AK_CUTPURSE) : (r < 0.6f ? AK_THORNWOLF : AK_MOTHWRAITH);
        spawnActor(kind, s.px + cosf(ang) * 16.f, s.py + sinf(ang) * 16.f, -1, h);
        return;
    }
    // a safe radius around hearths and hamlets (and a guarded home)
    for (int i = 0; i < L->nNear; i++) {
        uint8_t k = L->near[i].kind;
        if ((k == ST_HEARTH || isSettlement(k) || k == ST_TOWER || k == ST_SHRINE) && distTo(L->near[i].x, L->near[i].y) < 45.f) return;
    }
    if (L->wanderM < L->encounterAt) return;
    L->wanderM = 0.f;
    uint32_t h = hash32(s.walkedM * 2654435761u ^ s.worlds);
    bool night = isNight();
    L->encounterAt = night ? 70.f + frand01(h) * 90.f : 240.f + frand01(h) * 220.f;
    float ang = L->yaw + (frand01(h ^ 1u) - 0.5f) * 1.3f, d = 19.f + frand01(h ^ 2u) * 6.f;
    float x = s.px + cosf(ang) * d, y = s.py + sinf(ang) * d;
    // most of what you meet out there is this world's own life: what grazes, what hunts, what waits, what flies, the
    // small people of the wild, and (far out, rarely) the thing the land's stories are about
    float r = frand01(h ^ 3u);
    float far = sqrtf((s.px - HEARTH0_X) * (s.px - HEARTH0_X) + (s.py - HEARTH0_Y) * (s.py - HEARTH0_Y));
    int niche;
    if (far > 500.f && r < 0.04f) niche = 5;
    else if (night) niche = r < 0.22f ? -1 : r < 0.55f ? 1 : r < 0.75f ? 2 : r < 0.9f ? 3 : 0;
    else niche = r < 0.42f ? 0 : r < 0.58f ? 1 : r < 0.69f ? 4 : r < 0.80f ? 3 : r < 0.86f ? 2 : -2;
    if (niche == -1) {                                     // the dream's own nightmares, and those who serve them
        float q = frand01(h ^ 5u);
        bool holy = false; for (int i = 0; i < L->nNear; i++) if ((L->near[i].kind == ST_STONE || L->near[i].kind == ST_SHRINE) && distTo(L->near[i].x, L->near[i].y) < 120.f) holy = true;
        if (holy && q < 0.35f) { spawnBand(1, x, y, h); return; }
        if (far > 600.f && q > 0.9f) { spawnBand(2, x, y, h); return; }
        spawnActor(q < 0.6f ? AK_HOLLOW : AK_MOTHWRAITH, x, y, -1, h); return;
    }
    if (niche == -2) {                                     // people on the roads, and not the kind you'd want
        float q = frand01(h ^ 6u);
        if (far > 600.f && q < 0.25f) spawnBand(2, x, y, h);
        else if (q < 0.55f) spawnBand(0, x, y, h);
        else spawnActor(AK_CUTPURSE, x, y, -1, h);
        return;
    }
    int sp = speciesFor(x, y, (uint8_t)niche);
    int n = speciesPack(sp);
    for (int k = 0; k < n; k++) spawnBeast(sp, x + (k % 2 ? 2.5f : -2.f) * k * 0.7f, y + (k * 1.7f) - 1.f, h ^ (0x99u * (k + 1)));
}

static void ferry(float dt) {
    (void)dt;
    // water too wide for a bridge on a way near you: there's a dock, and Maudlin is at it (or on her way to it)
    float nx, ny, fx, fy, fyaw;
    L->dockOn = rpgFerryDock(nx, ny, fx, fy, fyaw);
    if (L->dockOn) {
        L->dockNx = nx; L->dockNy = ny; L->dockFx = fx; L->dockFy = fy; L->dockYaw = fyaw;
        L->dockLen = sqrtf((fx - nx) * (fx - nx) + (fy - ny) * (fy - ny));
        const int m = findActorKind(AK_FERRY);
        if (m < 0) spawnActor(AK_FERRY, nx, ny, -1, hash32((uint32_t)(int)(nx * 7.f) ^ (uint32_t)(int)(ny * 13.f) ^ 0xD0Cu));
        else { L->actors[m].homeX = nx; L->actors[m].homeY = ny; }
        return;
    }
    if (L->ferryM < 260.f || g_scene.lakeNear < 0.45f || findActorKind(AK_FERRY) >= 0) return;
    L->ferryM = 0.f;
    float ang = L->yaw + 0.5f;
    spawnActor(AK_FERRY, L->s.px + cosf(ang) * 7.f, L->s.py + sinf(ang) * 7.f, -1, hash32(L->s.walkedM ^ 0xFE44u));
}

// ------------------------------------------------------------------------------------------------ fighting
static void shoot(float x0, float y0, float x1, float y1, uint8_t kind) {
    for (int i = 0; i < 4; i++) {
        Shot& sh = L->shots[i];
        if (sh.on) continue;
        sh.on = true; sh.x0 = x0; sh.y0 = y0; sh.x1 = x1; sh.y1 = y1; sh.t = 0.f; sh.kind = kind;
        float d = sqrtf((x1 - x0) * (x1 - x0) + (y1 - y0) * (y1 - y0));
        sh.dur = 0.12f + d * 0.025f;
        return;
    }
}
void actorShoot(float x0, float y0, float x1, float y1, uint8_t kind) { shoot(x0, y0, x1, y1, kind); }

void actorFell(int i) {
    Actor& a = L->actors[i];
    const KindDef& k = kindOf(a);
    a.deathT = 0.001f;
    a.aggro = false;
    if (L->combat == i) L->combat = -1;
    L->s.felled++;
    int g = (int)(k.glimmer * (0.8f + 0.2f * level()));
    if (g > 0) gainGlimmer(g, nullptr);
    if (a.kind == AK_MIREKNIGHT && frand01(a.seed) < 0.5f) giveItem((L->s.owned >> IT_SCALE) & 1u ? IT_HONEY : IT_SCALE);
    if (a.kind == AK_CUTPURSE && frand01(a.seed ^ 3u) < 0.3f) giveItem(IT_SLING);
    {   // what they carried
        int far = (int)(hypotf(a.x - HEARTH0_X, a.y - HEARTH0_Y) / 450.f); if (far > 3) far = 3;
        if (a.kind == AK_RAIDER) lootDrop(a.seed ^ 0xD80Bu, a.folkVar == 2 ? far + 1 : far, a.folkVar == 1 ? 3 : 0, a.folkVar == 2 ? 55 : 40);
        if (a.kind == AK_CUTPURSE) lootDrop(a.seed ^ 0xC07u, far, 4, 35);
        if (a.kind == AK_MIREKNIGHT) lootDrop(a.seed ^ 0x313Eu, 3, 1, 45);
        if (a.kind == AK_HOLLOW || a.kind == AK_MOTHWRAITH) lootDrop(a.seed ^ 0x401u, far, 5, 25);
        if (a.kind == AK_BEAST) {
            uint8_t n = speciesNiche(a.species);
            if (n == 5) bagAdd(rollGear(a.seed ^ 0xE1u, 4, (a.seed >> 3) % 2u ? 1 : 3), true);       // a land's elite leaves something masterful
            else if (n == 0 || n == 1) { Gear p = {(uint8_t)(n == 0 && (a.seed & 1u) ? GB_HORN : GB_PELT), 0, (uint8_t)((a.seed >> 5) % 3u), 0, (uint16_t)a.seed};
                                         if (frand01(a.seed ^ 0xBE1u) < 0.45f + mastery(SK_BEASTLORE) * 0.1f + (companionHas(SV_TRACK) ? 0.25f : 0.f)) bagAdd(p, true); }   // (a hunter skins it clean)
        }
    }
    questEvent(O_KILL, 1, a.x, a.y, a.kind == AK_BEAST ? (uint32_t)a.kind | ((uint32_t)(uint8_t)a.species << 8) : (uint32_t)a.kind);   // (a beast: which species)
    if (a.kind == AK_RAIDER) { repChange(FA_WARDENS, 2); if (a.folkVar == 1) repChange(FA_CHOIR, 3); }
    if (a.kind == AK_BEAST) {
        uint8_t n = speciesNiche(a.species);
        practice(SK_BEASTLORE, n == 5 ? 25.f : 3.f);
        if (n == 0) { L->s.draughts[1] = (uint8_t)(L->s.draughts[1] < 9 ? L->s.draughts[1] + 1 : 9); note("MEAT FOR THE POT"); }
        if (n == 4) { repChange(FA_WAYFOLK, -6); note("THE %s WILL REMEMBER THIS", a.name); }
        if (n == 5) { note("THE %s IS DEAD. THE LAND IS QUIETER.", a.name); gainGlimmer(80, nullptr); rpgSave(); }
    }
    if (a.kind == AK_HOLLOW || a.kind == AK_MOTHWRAITH) repChange(FA_HOLLOW, -2);
    if (a.person) { PersonMem* m = personMemById(a.person); if (m) m->flags |= PM_DEAD; repChange(ROLES[a.role].faction, -25); companionOpinion(OP_KILLFOLK); }
    hx::fishSnap();
    sfxBump(BUMP_TREE);
    dirty();
}

static void playerSwing(int i, float dist) {
    Actor& a = L->actors[i];
    const ItemDef& w = weapon();
    const KindDef& k = kindOf(a);
    float sk = (float)skillLv(w.skill);
    float hit = 62.f + sk * 0.35f + luck() * 30.f - k.evade;
    if (w.skill == SK_MARKSMAN && mastery(SK_MARKSMAN) >= 2) hit += 10.f;
    if (!a.aggro && mastery(SK_STEALTH) >= 2) hit += 15.f;
    hit = hit < 15.f ? 15.f : hit > 95.f ? 95.f : hit;
    uint32_t r = hash32((uint32_t)(L->t * 1000.f) ^ a.seed ^ (uint32_t)(a.hp * 77.f));
    L->pAct = 0.25f;
    L->s.stamina -= (w.skill == SK_BLADE && mastery(SK_BLADE) >= 2) ? 2.5f : 4.f;
    if (L->s.stamina < 0.f) L->s.stamina = 0.f;
    if (w.shot) shoot(L->s.px, L->s.py, a.x, a.y, (uint8_t)(w.shot - 1));
    else { hx::fishKick(0.5f); }
    sfxFish(FISH_CAST, 0.f);
    if ((r % 100u) >= (uint32_t)hit) { practice(w.skill, 0.25f); return; }   // a miss still teaches a little
    float dmg = w.dmin + frand01(r ^ 9u) * (w.dmax - w.dmin);
    dmg *= 0.75f + sk / 100.f;
    { int m = mastery(w.skill); if (w.skill == SK_BLADE || w.skill == SK_BLUNT || w.skill == SK_MARKSMAN || w.skill == SK_DESTRUCTION) dmg *= m >= 4 ? 1.4f : m >= 1 ? 1.15f : 1.f; }
    dmg *= 0.85f + attr(w.skill == SK_MARKSMAN ? AT_AGI : w.skill == SK_DESTRUCTION ? AT_WIL : AT_STR) / 270.f;
    if (!a.aggro && mastery(SK_STEALTH) >= 2) { dmg *= 2.f; note("AN UNSEEN BLOW"); }
    if (L->s.stamina < 5.f) dmg *= 0.6f;                     // swinging on empty
    if (L->s.equipW == IT_FISTS) dmg *= 0.7f;
    else if (L->sharpN) dmg *= 1.2f;                         // the edge your companion put on it
    if (frand01(r ^ 5u) < luck() * 0.4f) { dmg *= mastery(SK_OMENS) >= 3 ? 3.f : 1.6f; hx::fishHookSet(); }
    {   // what the thing in your hand is made of, and what's been worked into it
        uint8_t ref = L->s.equipW; Gear none = {0, 0, 0, 0, 0};
        const Gear& g = (ref >= BAG_REF && ref - BAG_REF < BAG_N) ? L->s.bag[ref - BAG_REF] : none;
        bool hollowish = a.kind == AK_HOLLOW || a.kind == AK_MOTHWRAITH || (a.kind == AK_RAIDER && a.folkVar == 1);
        if (hollowish && g.mat == GM_SILVER) dmg *= 1.3f;
        if (hollowish && g.aff == GA_HOLLOWBANE) dmg *= 1.5f;
        if ((a.kind == AK_BEAST || a.kind == AK_THORNWOLF) && g.aff == GA_HUNT) dmg *= 1.4f;
        if (g.aff == GA_EMBERS) dmg += 2.f + (float)(r % 3u);
        if (g.aff == GA_BITING && frand01(r ^ 0xB17Eu) < 0.18f) { dmg *= 1.8f; hx::fishHookSet(); }
        if (g.aff == GA_THIRST) healPlayer(dmg * 0.15f);
    }
    dmg -= k.armor * 0.4f;
    if (dmg < 1.f) dmg = 1.f;
    a.hp -= dmg;
    a.hurtT = 0.22f;
    a.aggro = true;
    practice(w.skill, 0.8f + dmg * 0.12f);
    (void)dist;
    actorAfterHit(i);
}

// after any blow, bolt or burn: the knight yields at a quarter (whatever struck him); what isn't a foe flees rather than
// dies; what falls, falls, and its place is checked for quiet (a lair cleared with fire is as cleared as one with steel)
void actorAfterHit(int i) {
    Actor& a = L->actors[i];
    if (!a.on || a.deathT > 0.f) return;
    const KindDef& k = kindOf(a);
    if (a.kind == AK_KNIGHT && sflag(L->s, SF_KNIGHT_DUEL) && a.hp < a.hpMax * 0.25f) {
        if (a.hp < 1.f) a.hp = 1.f;
        a.hostile = false; a.aggro = false; a.yielding = true; a.calmT = 0.f; L->combat = -1;
        L->s.sflags &= ~(1u << SF_KNIGHT_DUEL);
        L->s.met[AK_KNIGHT] = 70;
        talkOpen(i);
        return;
    }
    if (a.hp > 0.f) return;
    if (!k.foe && !isFolk(a.kind)) { a.hp = 1.f; a.hostile = false; a.aggro = false; if (L->combat == i) L->combat = -1; note("%s FLEES", a.name); a.deathT = 0.001f; return; }
    actorFell(i);
    checkCleared(a.site);
}

static void foeSwing(int i, float dist) {
    Actor& a = L->actors[i];
    const KindDef& k = kindOf(a);
    a.actT = 0.4f;
    bool ranged = k.reach > 4.f;
    if (ranged) shoot(a.x, a.y, L->s.px, L->s.py, 3);
    uint32_t r = hash32((uint32_t)(L->t * 1000.f) * 2654435761u ^ a.seed);
    float hit = 70.f - skillLv(SK_ARMOR) * 0.15f - luck() * 20.f;
    if (a.kind == AK_THORNWOLF && mastery(SK_BEASTLORE) >= 2) hit -= 10.f;
    if (a.kind == AK_CUTPURSE && mastery(SK_STEALTH) >= 3) hit -= 20.f;
    if ((r % 100u) >= (uint32_t)hit) return;
    float dmg = (k.dmin + frand01(r ^ 2u) * (k.dmax - k.dmin)) * scaleDmg();
    (void)dist;
    if (companionCovers(dmg)) return;                        // the one beside you takes it
    hurtPlayer(dmg, a.kind);
}
// a foe that's busy with your companion swings at them instead (they're knocked down, never killed)
static void foeSwingCompanion(int i, int fi) {
    Actor& a = L->actors[i];
    const KindDef& k = kindOf(a);
    a.actT = 0.4f;
    if (k.reach > 4.f) shoot(a.x, a.y, L->actors[fi].x, L->actors[fi].y, 3);
    uint32_t r = hash32((uint32_t)(L->t * 1000.f) * 2246822519u ^ a.seed);
    float hit = 70.f - companion().evade;
    if ((r % 100u) >= (uint32_t)(hit < 15.f ? 15.f : hit)) return;
    companionHurt((k.dmin + frand01(r ^ 2u) * (k.dmax - k.dmin)) * scaleDmg());
}

// ------------------------------------------------------------------------------------------------ tick
void actorsTick(float dt) {
    Save& s = L->s;
    L->wanderM += L->walkSpeed * dt * 9.f;
    L->ferryM += L->walkSpeed * dt * 9.f;
    for (int i = 0; i < L->nNear; i++) {
        float d = distTo(L->near[i].x, L->near[i].y);
        if (d < 44.f && !siteHasActors(i)) populate(i);
    }
    wanderers(dt);
    ferry(dt);
    followUpdate(dt);                                        // the one walking with you: here, or on their way
    companionTick(dt);                                       // and what they do: mend, forage, keep watch, say their piece
    for (int i = 0; i < 4; i++) if (L->shots[i].on && (L->shots[i].t += dt) > L->shots[i].dur) L->shots[i].on = false;
    if (L->pAct > 0.f) L->pAct -= dt;

    const float rx = -sinf(L->yaw), ry = cosf(L->yaw);      // the screen's rightward direction in the plane
    for (int i = 0; i < MAX_ACTORS; i++) {
        Actor& a = L->actors[i];
        if (!a.on) continue;
        const KindDef& k = kindOf(a);
        a.animT += dt;
        if (a.fadeT < 1.f) a.fadeT += dt * 1.5f;
        if (a.hurtT > 0.f) a.hurtT -= dt;
        if (a.actT > 0.f) a.actT -= dt;
        if (a.calmT > 0.f) { a.calmT -= dt; if (a.calmT <= 0.f) a.calmT = 0.f; }
        else if (a.calmT < 0.f) {                            // burning (ember)
            a.calmT += dt; a.hp -= 1.6f * dt;
            if (a.hp <= 0.f || (a.kind == AK_KNIGHT && a.hp < a.hpMax * 0.25f)) { actorAfterHit(i); if (!a.on || a.deathT > 0.f) continue; }
        }
        if (a.deathT > 0.f) { a.deathT += dt; if (a.deathT > 1.2f) despawnActor(i); continue; }
        float dx = s.px - a.x, dy = s.py - a.y, d = sqrtf(dx * dx + dy * dy);
        if (d > 75.f && i != L->combat && !a.follows) { despawnActor(i); continue; }
        if (a.kind == AK_BEAST && !a.follows) {
            int sp = a.species;
            if (sp >= 0 && sp < 48 && d < 22.f && !(s.seenSp[sp >> 5] & (1u << (sp & 31)))) {   // a new kind of creature: the journal keeps it
                s.seenSp[sp >> 5] |= 1u << (sp & 31);
                note("NEW: %.44s", speciesName(sp));
                practice(SK_BEASTLORE, 4.f);
                dirty();
            }
            uint8_t niche = speciesNiche(sp);
            static uint32_t s_warned = 0;
            if (niche == 2 && !a.hostile && d < 13.f && s_warned != a.seed && companionHas(SV_WARN | SV_LIGHT | SV_SCOUT)) {   // someone with you sees it first
                s_warned = a.seed; a.hostile = true;
                if (companion().creature) noteLong("THE %.14s FREEZES, STARING AT %s", s.fol.name, a.name);
                else { char fn[12]; int c = 0; while (s.fol.name[c] && s.fol.name[c] != ' ' && c < 11) { fn[c] = s.fol.name[c]; c++; } fn[c] = 0; noteLong("%s: STOP. THERE'S A %.16s IN THERE", fn, a.name); }
            }
            if (niche == 2 && !a.hostile && d < 4.5f * (1.f - mastery(SK_STEALTH) * 0.15f)) { a.hostile = true; a.aggro = true; note("%s STRIKES FROM HIDING", a.name); if (L->combat < 0) { L->combat = i; L->target = i; } hx::heartbeat(); }
            if (niche == 0 && !a.hostile && a.calmT <= 0.f) {   // grazers keep their distance, and bolt if you rush them
                float wary = (L->walkSpeed > 0.6f ? 11.f : 7.f) * (1.f - mastery(SK_BEASTLORE) * 0.12f - mastery(SK_STEALTH) * 0.08f);
                if ((d < wary || a.hurtT > 0.f) && d > 0.01f) {
                    float run = k.speed * dt * (a.hurtT > 0.f ? 1.4f : 1.f);
                    a.x -= dx / d * run; a.y -= dy / d * run; a.homeX = a.x; a.homeY = a.y;
                    float lat = -(dx * rx + dy * ry); a.faceX = lat > 0.f ? 1.f : -1.f;
                    continue;
                }
            }
        }
        // who notices you
        if (a.hostile && !a.aggro && L->ui != UI_DREAM) {
            float reach = isNight() ? 9.f : 6.5f;
            if (a.kind == AK_THORNWOLF) reach = mastery(SK_BEASTLORE) >= 4 ? 0.f : mastery(SK_BEASTLORE) >= 2 ? 6.f : 12.f;
            reach *= 1.f - mastery(SK_STEALTH) * 0.12f - (isNight() && mastery(SK_STEALTH) >= 4 ? 0.3f : 0.f) - gearAffix(GA_FOX) * 0.25f;
            if (a.calmT > 0.f) reach = 0.f;
            if (a.kind == AK_MOTHWRAITH) reach = 11.f;
            if (d < reach) {
                a.aggro = true;
                if (a.kind == AK_CUTPURSE && !a.yielding && companionHas(SV_WATCH)) {   // the watch walks with you: they think better of it
                    a.hostile = false; a.aggro = false; a.deathT = 0.001f; if (L->target == i) L->target = -1;
                    noteLong("THE CUTPURSE SEES WHO YOU'RE WITH, AND THINKS BETTER OF IT"); continue;
                }
                if (a.kind == AK_CUTPURSE && !a.yielding) { a.yielding = true; L->target = i; talkOpen(i); continue; }   // "your purse or your life"
                if (L->combat < 0) { L->combat = i; L->target = i; hx::heartbeat(); }
            }
        }
        if (a.aggro && d > 30.f) { a.aggro = false; if (L->combat == i) L->combat = -1; }
        // moving
        float vx = 0.f, vy = 0.f;
        if (a.follows) { if (!companionStep(a, i, dt, vx, vy)) followStep(a, dt, vx, vy); }   // at your side in a fight; otherwise walking with you
        else if (a.aggro && a.hostile && L->ui != UI_TALK) {
            // whoever it's fighting: you, or your companion if they're on it and nearer
            float tdx = dx, tdy = dy, td = d; int fi = -1;
            if (companionEngaged(i)) {
                fi = followerSlot();
                const float fdx = L->actors[fi].x - a.x, fdy = L->actors[fi].y - a.y, fd = sqrtf(fdx * fdx + fdy * fdy);
                if (fd < d) { tdx = fdx; tdy = fdy; td = fd; } else fi = -1;
            }
            float want = k.reach > 4.f ? k.reach * 0.75f : k.reach * 0.85f;   // melee foes hold just inside their reach
            if (td > want && td > 0.01f) { float sp = k.speed * dt; if (sp > td - want) sp = td - want; vx = tdx / td * sp; vy = tdy / td * sp; }
            else if (k.reach > 4.f && td < want * 0.6f && td > 0.01f) { vx = -tdx / td * k.speed * 0.5f * dt; vy = -tdy / td * k.speed * 0.5f * dt; }
            a.swingT += dt;
            if (a.swingT >= k.interval && td <= k.reach + 0.3f) { a.swingT = 0.f; if (fi >= 0) foeSwingCompanion(i, fi); else foeSwing(i, d); }
            if (L->combat < 0) L->combat = i;
        } else if (!a.aggro) {
            // drift about home; folk amble, beasts graze, the named mostly stand
            float hx_ = a.homeX - a.x, hy_ = a.homeY - a.y, hd = sqrtf(hx_ * hx_ + hy_ * hy_);
            float wander = isFolk(a.kind) ? 2.5f : k.foe ? 3.5f : 0.6f;
            float phase = a.animT * 0.25f + (a.seed & 255) * 0.1f;
            float tx = a.homeX + cosf(phase) * wander, ty = a.homeY + sinf(phase * 0.7f) * wander;
            float ex = tx - a.x, ey = ty - a.y, ed = sqrtf(ex * ex + ey * ey);
            float sp = (hd > wander * 2.f ? 1.2f : 0.35f) * dt;
            if (ed > 0.2f && d > 3.f) { vx = ex / ed * sp; vy = ey / ed * sp; }
        }
        // don't walk through the player
        float nx = a.x + vx, ny = a.y + vy, ndx = s.px - nx, ndy = s.py - ny;
        if (ndx * ndx + ndy * ndy > 1.1f * 1.1f || ndx * ndx + ndy * ndy > d * d) { a.x = nx; a.y = ny; }
        else { vx = vy = 0.f; }
        {   // the stride: how far the legs have carried it, in cycles of its gait
            float moved = sqrtf(vx * vx + vy * vy), v = dt > 1e-4f ? moved / dt : 0.f;
            a.spd += (v - a.spd) * fminf(1.f, dt * 8.f);
            float len = a.spd > 2.6f ? 2.4f : 1.3f;                 // a running stride is longer
            a.stride += moved / len; if (a.stride > 1000.f) a.stride -= 1000.f;
            if (moved > 1e-4f) a.head = atan2f(vy, vx);            // facing the way it goes
            else if (d < 6.f && (L->target == i || (L->ui == UI_TALK && L->talk.who == i) || !k.foe))
                a.head = atan2f(s.py - a.y, s.px - a.x);           // standing near you: it turns to you
        }
        float lat = vx * rx + vy * ry;
        if (fabsf(lat) > 1e-4f) a.faceX = lat > 0.f ? 1.f : -1.f;
        else if (k.side) a.faceX = (-(dx) * rx - dy * ry) > 0.f ? 1.f : -1.f;   // face across toward you
    }
    // your own blows
    if (L->combat >= 0) {
        Actor& a = L->actors[L->combat];
        if (!a.on || a.deathT > 0.f) L->combat = -1;
        else if (L->ui == UI_NONE || L->ui == UI_JOURNAL) {
            float d = distTo(a.x, a.y);
            float reach = weapon().reach * (weapon().skill == SK_MARKSMAN && mastery(SK_MARKSMAN) >= 1 ? 1.15f : 1.f);
            if (d <= reach + 0.2f) {
                L->pSwing += L->dt;
                if (L->pSwing >= weapon().interval) { L->pSwing = 0.f; playerSwing(L->combat, d); }
            } else L->pSwing = fminf(L->pSwing, weapon().interval * 0.6f);
        }
    }
}

// ------------------------------------------------------------------------------------------------ targeting
// the person or creature under a finger, or -1 (the same hit test as targeting, which this doesn't touch)
int actorUnder(int x, int y) {
    float best = 1e9f; int pick = -1;
    for (int i = 0; i < MAX_ACTORS; i++) {
        const Actor& a = L->actors[i];
        if (!a.on || a.deathT > 0.f) continue;
        const KindDef& k = kindOf(a);
        const float rx = a.x - L->s.px, ry = a.y - L->s.py;
        float sx, by, ty;
        if (!renderProject(rx, ry, k.height + (k.flies ? 1.2f : 0.f), sx, by, ty)) continue;
        float cx = sx * 2.f, cy = (by + ty), hh = (by - ty);
        float hw = fmaxf(hh * (k.side ? 0.6f : 0.3f), 10.f);
        float dd = fmaxf(fabsf(x - cx) - hw, 0.f) + fmaxf(fabsf(y - cy) - hh, 0.f);
        if (dd > 8.f) continue;
        float score = dd + sqrtf(rx * rx + ry * ry) * 0.25f;
        if (score < best) { best = score; pick = i; }
    }
    return pick;
}

void targetPick(int x, int y) {
    float best = 1e9f; int pick = -1;
    auto consider = [&](int id, float rx, float ry, float hgt, float halfW, float bias = 0.f) {
        float sx, by, ty;
        if (!renderProject(rx, ry, hgt, sx, by, ty)) return;
        float cx = sx * 2.f, cy = (by + ty), hh = (by - ty);           // panel pixels (the fb is doubled)
        float hw = fmaxf(hh * halfW, 10.f);
        float ddx = fabsf(x - cx) - hw, ddy = fabsf(y - cy) - hh;
        float dd = fmaxf(ddx, 0.f) + fmaxf(ddy, 0.f);
        if (dd > 8.f) return;                                         // on it, or very nearly: a tap elsewhere is for the rod
        float score = dd + sqrtf(rx * rx + ry * ry) * 0.25f + bias;
        if (score < best) { best = score; pick = id; }
    };
    for (int i = 0; i < MAX_ACTORS; i++) {
        const Actor& a = L->actors[i];
        if (!a.on || a.deathT > 0.f) continue;
        const KindDef& k = kindOf(a);
        consider(i, a.x - L->s.px, a.y - L->s.py, k.height + (k.flies ? 1.2f : 0.f), k.side ? 0.6f : 0.3f);
    }
    for (int i = 0; i < L->nNear; i++) {
        const Site& st = L->near[i];
        float d = distTo(st.x, st.y);
        if (d > 32.f) continue;
        consider(100 + i, st.x - L->s.px, st.y - L->s.py, st.kind == ST_TOWER ? 9.f : st.kind == ST_HEARTH ? 1.2f : 3.f, 0.5f, isSettlement(st.kind) ? 2.f : 0.f);
    }
    for (int i = 0; i < buildingCount(); i++) {                       // a house, the inn, a barn, a well, a field: named when tapped
        const Building& b = buildingAt(i);
        const float rx = b.x - L->s.px, ry = b.y - L->s.py;
        if (rx * rx + ry * ry > 40.f * 40.f) continue;
        consider(300 + i, rx, ry, b.height, fminf(1.4f, b.halfW / fmaxf(b.height, 0.5f)));
    }
    float shx, shy;
    if (rpgShadeView(shx, shy)) consider(200, shx, shy, 1.2f, 0.5f);
    if (pick >= 300) { buildingPick(pick - 300); pick = 300; if (L->target == 300) { hx::fishTick(0.25f); return; } }
    if (pick >= 0 && pick != L->target) { L->target = pick; hx::fishTick(0.25f); }
    else if (pick < 0 && L->target >= 0 && L->combat != L->target) L->target = -1;
}

void buildChips() {
    L->nChips = 0;
    if (L->target < 0) return;
    const uint16_t G = rgb565(60, 200, 110), R = rgb565(230, 70, 70), B = rgb565(70, 140, 255), A = rgb565(230, 170, 60),
                   V = rgb565(180, 120, 255), Y = rgb565(240, 205, 90);
    auto add = [&](uint8_t v, const char* label, uint16_t col, float range, float d, const char* blocked) {
        if (L->nChips >= 3) return;
        Chip& c = L->chips[L->nChips++];
        memset(&c, 0, sizeof c);
        c.verb = v; c.label = label; c.col = col; c.enabled = true;
        if (blocked) { c.enabled = false; snprintf(c.note, sizeof c.note, "%s", blocked); }
        else if (range > 0.f && d > range) { c.enabled = false; snprintf(c.note, sizeof c.note, "%dM", (int)(d + 0.5f)); }
    };
    if (L->target < 100) {
        const Actor& a = L->actors[L->target];
        if (!a.on) { L->target = -1; return; }
        const KindDef& k = kindOf(a);
        float d = distTo(a.x, a.y);
        float reach = weapon().reach;
        if (a.kind == AK_STAG) { add(V_WATCH, "WATCH", V, 16.f, d, nullptr); return; }
        if (a.follows) { add(V_GREET, "TALK", G, 6.5f, d, nullptr); return; }   // the one walking with you: a word on the road
        if (a.kind == AK_BEAST && !a.hostile) {                // the wild: study it, hunt it, or (the folk) greet it
            uint8_t n = speciesNiche(a.species);
            add(V_WATCH, "WATCH", B, 14.f, d, nullptr);
            if (n == 4) add(V_GREET, "GREET", G, 6.5f, d, nullptr);
            else add(V_ATTACK, n == 0 ? "HUNT" : "ATTACK", R, 0.f, d, nullptr);
            return;
        }
        if (a.hostile) {
            add(V_ATTACK, L->combat == L->target ? (d <= reach + 0.2f ? "FIGHTING" : "CLOSE IN") : "ATTACK", R, 0.f, d, nullptr);
            if (L->spellSel < SP_N && knowsSpell(L->spellSel) && SPELLS[L->spellSel].kind == 0) {
                static char lab[14]; snprintf(lab, sizeof lab, "%.13s", SPELLS[L->spellSel].name);
                add(V_CAST, lab, V, SPELLS[L->spellSel].range, d, L->s.magicka < SPELLS[L->spellSel].cost * 0.6f ? "NO MAGICKA" : nullptr);
            }
            if (a.kind == AK_CUTPURSE) add(V_PARLEY, "PARLEY", G, 9.f, d, nullptr);
            return;
        }
        add(V_GREET, "GREET", G, 6.5f, d, nullptr);
        if (k.trader) add(V_TRADE, "TRADE", A, 6.5f, d, nullptr);
        if (a.kind == AK_KNIGHT && L->s.thread[1] == 1) add(V_ATTACK, "DUEL", R, 0.f, d, nullptr);
        else if (isFolk(a.kind) || a.kind == AK_PEDDLER) add(V_ATTACK, "ATTACK", R, 0.f, d, nullptr);
        return;
    }
    if (L->target == 200) { float x, y; if (rpgShadeView(x, y)) add(V_RECLAIM, "RECLAIM", Y, 3.f, sqrtf(x * x + y * y), nullptr); else L->target = -1; return; }
    if (L->target == 300) {                                  // a building: the inn has beds; the rest aren't open yet
        Building b; if (!buildingPicked(b)) { L->target = -1; return; }
        if (b.type == ::mantis::OBJ_HUT && b.nth == 0 && b.site >= 0 && b.site < L->nNear && L->near[b.site].kind == ST_TOWN)
            add(V_REST, "INN (8)", B, 12.f, distTo(b.x, b.y), rpgInCombat() ? "NOT NOW" : nullptr);
        return;
    }
    int si = L->target - 100;
    if (si >= L->nNear) { L->target = -1; return; }
    const Site& st = L->near[si];
    float d = distTo(st.x, st.y);
    for (int q = 0; q < MAX_QUESTS; q++) {                  // a quest wants something searched for here
        const QuestRun& r = L->s.quests[q];
        if ((r.flags & QF_ACTIVE) && QUESTS[r.def].nodes[r.node].obj == O_SEARCH && fabsf(r.tx - st.x) < 2.f && fabsf(r.ty - st.y) < 2.f) {
            bool foes = false;
            for (int k = 0; k < MAX_ACTORS; k++) if (L->actors[k].on && L->actors[k].hostile && L->actors[k].deathT <= 0.f && distTo(L->actors[k].x, L->actors[k].y) < 20.f) foes = true;
            add(V_SEARCH, "SEARCH", A, 8.f, d, foes ? "GUARDED" : nullptr);
            return;
        }
    }
    if (isFeature(st.kind)) {                               // a thing in a room
        const bool night = isNight();
        switch (st.kind) {
            case FT_DOOR: add(V_LEAVE, "LEAVE", Y, 3.f, d, nullptr); break;
            case FT_UP: add(V_UP, "CLIMB", Y, 3.f, d, nullptr); break;
            case FT_DOWN: add(V_DOWN, "DESCEND", Y, 3.f, d, nullptr); break;
            case FT_DESK: add(V_USE, "READ", V, 3.f, d, nullptr); break;
            case FT_SHELF: add(V_USE, "STUDY", V, 3.f, d, nullptr); break;
            case FT_LECTERN: add(V_USE, "READ", V, 3.f, d, nullptr); break;
            case FT_CAULDRON: add(V_USE, "BREW", G, 3.f, d, L->usedToday[FT_CAULDRON - FT_BASE] ? "TOMORROW" : nullptr); break;
            case FT_HERBS: add(V_USE, "GATHER", G, 3.f, d, nullptr); break;
            case FT_SCOPE: add(V_USE, night ? "STARGAZE" : "LOOK", B, 3.f, d, nullptr); break;
            case FT_CRYSTAL: add(V_USE, "SCRY", V, 3.f, d, L->s.magicka < 5.f ? "NO MAGICKA" : nullptr); break;
            case FT_BED: add(V_USE, "SLEEP", B, 3.f, d, rpgInCombat() ? "NOT NOW" : nullptr); break;
            case FT_OWL: add(V_USE, "PIP", A, 3.f, d, nullptr); break;
            case FT_ORRERY: add(V_USE, "WATCH", B, 3.f, d, nullptr); break;
            case FT_CHART: add(V_USE, "READ", B, 3.f, d, nullptr); break;
            case FT_CHEST: add(V_USE, "OPEN", A, 3.f, d, nullptr); break;
            default: break;
        }
        return;
    }
    switch (st.kind) {
        case ST_HEARTH: add(V_REST, "REST", B, 7.f, d, rpgInCombat() ? "NOT NOW" : nullptr); break;
        case ST_SHRINE: add(V_PRAY, "PRAY", V, 7.f, d, (st.flags & KN_PRAYED) ? "SPENT" : nullptr); break;
        case ST_STONE:  add(V_READ, "READ", V, 6.f, d, (st.flags & KN_READ) ? "KNOWN" : nullptr); break;
        case ST_RUIN: case ST_LAIR:
            add(V_SEARCH, "SEARCH", A, 7.f, d, !(st.flags & KN_CLEARED) ? "GUARDED" : (st.flags & KN_LOOTED) ? "EMPTY" : nullptr); break;
        case ST_TOWER: add(V_ENTER, "ENTER", Y, 10.f, d, rpgInCombat() ? "NOT NOW" : nullptr); break;
        case ST_TOWN: case ST_VILLAGE:
            if (st.kind == ST_TOWN) add(V_REST, "INN (8)", B, 12.f, d, rpgInCombat() ? "NOT NOW" : nullptr);
            break;
        case ST_MINE: case ST_DUNGEON: case ST_CAVE:
            if (L->under) add(V_CLIMB, "CLIMB OUT", Y, 6.f, d, rpgInCombat() ? "NOT NOW" : nullptr);
            else add(V_ENTER, "ENTER", Y, 7.f, d, rpgInCombat() ? "NOT NOW" : nullptr);
            break;
        default: break;
    }
}

static void inscription(const Site& st) {
    static const char* const LINES[8] = {
        "HERE THE RIVER FORGOT ITS NAME AND RAN BOTH WAYS FOR A YEAR.",
        "WHAT IS INKED IS KEPT. WHAT IS KEPT IS LOVED. WHAT IS LOVED IS NEVER QUITE GONE.",
        "THE STAG WALKS WHERE THE SKY BURNS GREEN. DO NOT FOLLOW. WATCH.",
        "SLEEP IS THE TIDE. THE DREAMER IS THE SHORE.",
        "WE SET OUR NAMES DOWN HERE SO THE DREAM WOULD NOT TAKE THEM.",
        "A MOTH IS A LETTER THE NIGHT WRITES TO THE LAMP.",
        "THE TOWER WAS HERE BEFORE THE LAND. ASK ORRIN WHAT HE TRADED FOR IT.",
        "FALL, AND YOUR LIGHT WAITS WHERE YOU FELL. WALK BACK FOR IT.",
    };
    sayLine(st.name, LINES[hash32(st.seed) % 8u]);
}

void runVerb(uint8_t v) {
    Save& s = L->s;
    hx::fishTick(0.2f);
    if (L->target >= 0 && L->target < 100) {
        Actor& a = L->actors[L->target];
        switch (v) {
            case V_GREET: practice(SK_SPEECH, 1.f); talkOpen(L->target); return;
            case V_TRADE: tradeOpen(L->target); return;
            case V_PARLEY: talkOpen(L->target); return;
            case V_CAST: castSpell(L->spellSel, L->target); return;
            case V_WATCH:
                if (a.kind == AK_BEAST) {                          // you watch it a while: the journal learns it, and so do you
                    char t[160]; snprintf(t, sizeof t, "%s. %s", speciesName(a.species), speciesLore(a.species));
                    sayLine("YOUR JOURNAL", t);
                    practice(SK_BEASTLORE, 3.f); practice(SK_STEALTH, 1.f);
                    a.calmT = 6.f;
                    return;
                }
                practice(SK_OMENS, 10.f); practice(SK_BEASTLORE, 6.f);
                s.sflags |= 1u << SF_STAG_SEEN;
                healPlayer(hpMax());
                sayLine("THE PALE STAG", "IT REGARDS YOU FOR A LONG MOMENT. NOTHING IN THE GRASS MOVES. THEN IT IS SIMPLY NOT THERE.");
                a.deathT = 0.001f;
                rpgSave();
                return;
            case V_ATTACK:
                if (a.follows) partWays();                         // (turning on them ends it)
                if (a.kind == AK_KNIGHT) s.sflags |= 1u << SF_KNIGHT_DUEL;
                else if (a.kind == AK_BEAST && speciesNiche(a.species) != 4) {
                    const KindDef& bk = kindOf(a);
                    if (bk.hp < 14.f) a.hurtT = 0.5f;                       // small things only run
                    note("THE %s %s", a.name, bk.hp < 14.f ? "STARTLES" : "TURNS ON YOU");
                }
                else if (!kindOf(a).foe && !a.hostile) {
                    note("%s CRIES OUT", a.name);
                    companionOpinion(OP_WRONGED);
                    if (isFolk(a.kind)) for (int i = 0; i < MAX_ACTORS; i++) if (L->actors[i].on && L->actors[i].site == a.site) L->actors[i].hostile = true;
                    s.met[a.kind] = 1;
                }
                a.hostile = true; a.aggro = true;
                L->combat = L->target;
                L->pSwing = weapon().interval * 0.7f;           // the first blow comes quickly
                return;
            default: return;
        }
    }
    if (L->target == 200 && v == V_RECLAIM) {
        gainGlimmer((int)s.shadeGlimmer, "RECLAIMED"); s.shadeGlimmer = 0; L->target = -1; rpgSave(); return;
    }
    int si = L->target - 100;
    if (L->target == 300) { Building b; si = buildingPicked(b) ? b.site : -1; }   // (the inn's beds are the town's)
    if (si < 0 || si >= L->nNear) return;
    Site& st = L->near[si];
    switch (v) {
        case V_ENTER: if (st.kind == ST_TOWER) interiorEnter(si); else delveEnter(si); return;
        case V_LEAVE: interiorLeave(); return;
        case V_UP: interiorClimb(+1); return;
        case V_DOWN: interiorClimb(-1); return;
        case V_USE: interiorUse(si, v); return;
        case V_CLIMB: delveClimbOut(); return;
        case V_REST:
            if (st.kind == ST_TOWER) { storyOnSleep(&st); return; }
            if (st.kind == ST_TOWN && mastery(SK_MERCANTILE) < 4 && !spendGlimmer(8)) { note("THE INNKEEPER WANTS 8 GLIMMER"); return; }
            sleepAtHearth(st.x, st.y);
            storyOnSleep(&st);
            return;
        case V_PRAY: {
            healPlayer(hpMax() * 0.6f);
            practice(SK_RESTORATION, 4.f); practice(SK_MYSTICISM, 3.f); practice(SK_OMENS, 1.f);
            L->s.magicka = magickaMax();
            repChange(FA_CHOIR, 2);
            setSiteFlags(si, KN_PRAYED);
            companionOpinion(OP_PRAY);
            sayLine(st.name, "YOU KNEEL. THE LANTERNS GUTTER AND STEADY. SOMETHING KIND HAS NOTICED YOU.");
            sfxMoment(MOMENT_TEMPLE);
            rpgSave();
            return;
        }
        case V_READ: {
            practice(SK_OMENS, 4.f); practice(SK_CARTOGRAPHY, 2.f);
            setSiteFlags(si, KN_READ);
            { char nm[22]; if (rumourOfKind(ST_NONE, 300.f, st.seed, nm, sizeof nm)) note("THE STONE NAMES %s", nm); }   // stones remember who passed, and where to
            inscription(st);
            storyOnRead(st);
            rpgSave();
            return;
        }
        case V_SEARCH: {
            uint32_t h = hash32(st.seed ^ 0x10070u);
            int g = 12 + (int)(h % 20u) + level() * 3;
            if (companionHas(SV_LOCKS)) g = g * 3 / 2;               // someone who knows where people hide things
            gainGlimmer(g, "FOUND");
            static const uint8_t LOOT[6] = {IT_HONEY, IT_THORNBLADE, IT_ASHBOW, IT_LEATHER, IT_HAREFOOT, IT_ASHSTAFF};
            questEvent(O_SEARCH, 1, st.x, st.y, st.seed);
            if (st.known == -2) {                            // a delve's hoard: better things, more of them
                static const uint8_t DEEP[3][3] = {{IT_SCALE, IT_THORNBLADE, IT_RIVERSTONE}, {IT_DREAMPLATE, IT_ASHBOW, IT_SCALE}, {IT_ASHSTAFF, IT_HAREFOOT, IT_ASHBOW}};
                int row = L->underKind == ST_MINE ? 0 : L->underKind == ST_DUNGEON ? 1 : 2;
                gainGlimmer(g * 2, "IN THE DEEP");
                if ((h >> 20) % 3u == 0) giveItem(DEEP[row][(h >> 12) % 3u]);
                bagAdd(rollGear(st.seed ^ 0xDEE9u, 3, (int)((h >> 4) % 3u) + 1), true);          // gear worth the dark
                bagAdd(rollGear(st.seed ^ 0x6E3u, 3, 5), true);                                  // and something to sell
                giveItem(IT_HONEY);
                setSiteFlags(si, KN_LOOTED);
                rpgSave();
                return;
            }
            {
                int far = (int)(sqrtf((st.x - HEARTH0_X) * (st.x - HEARTH0_X) + (st.y - HEARTH0_Y) * (st.y - HEARTH0_Y)) / 400.f); if (far > 3) far = 3;
                uint32_t r = (h >> 8) % 10u;
                if (r == 0) giveItem(LOOT[(h >> 12) % 6u]);                                    // one of the named things
                else if (r < 6) bagAdd(rollGear(st.seed ^ 0x5EA5u, far, 0), true);              // whatever was left here
                else if (r < 8) bagAdd(rollGear(st.seed ^ 0x5EA6u, far, 5), true);
                else giveItem(IT_HONEY);
            }
            setSiteFlags(si, KN_LOOTED);
            rpgSave();
            return;
        }
        default: return;
    }
}

}   // namespace rpg

using namespace rpg;

static int namedKit(uint8_t kind) {
    switch (kind) {
        case AK_WIZARD: return kit::NK_ORRIN; case AK_HERMIT: return kit::NK_THISTLE; case AK_FERRY: return kit::NK_MAUDLIN;
        case AK_PEDDLER: return kit::NK_TOBIAS; case AK_KNIGHT: return kit::NK_GALLOWMERE; case AK_MOTHWIFE: return kit::NK_ILSABET;
        case AK_WREN: return kit::NK_WREN; default: return -1;
    }
}
int rpgActorViews(ActorView* out, int max) {
    if (!L) return 0;
    int n = 0;
    for (int i = 0; i < MAX_ACTORS && n < max; i++) {
        const Actor& a = L->actors[i];
        if (!a.on) continue;
        const KindDef& k = kindOf(a);
        ActorView& v = out[n++];
        v.x = a.x - L->s.px; v.y = a.y - L->s.py;
        v.h = k.flies ? 1.1f + 0.25f * sinf(a.animT * 2.3f) : 0.f;
        uint8_t idle = k.frameIdle, act = k.frameAct;
        if (a.kind == AK_FOLK) { idle = (uint8_t)(AFR_FOLK0_IDLE + a.folkVar * 2); act = (uint8_t)(idle + 1); }
        bool gesture = a.actT > 0.f || (L->ui == UI_TALK && L->talk.who == i && fmodf(a.animT, 1.6f) < 0.8f) ||
                       (!a.hostile && !k.foe && fmodf(a.animT + (a.seed & 15), 9.f) < 0.6f) || (k.flies && fmodf(a.animT, 0.5f) < 0.25f);
        v.frame = gesture ? act : idle;
        v.flip = k.side && a.faceX > 0.f;
        float al = a.fadeT < 1.f ? a.fadeT : 1.f;
        if (a.deathT > 0.f) al *= 1.f - a.deathT / 1.2f;
        if (a.follows && L->compKnock > 0.f) al *= 0.5f;          // knocked down: they're out of it till the fight's over
        v.alpha = al;
        v.flash = a.hurtT > 0.f ? 1.f : 0.f;
        v.targeted = L->target == i;
        // a person's frame: which way they face from here (one of five views, mirrored for the other side) and their
        // pose (walking if they're going somewhere, else standing or the gesture). Painted ahead; until it's ready, the
        // front standing frame stands in.
        uint8_t pose = v.frame == act ? 1 : 0;
        if (a.spd > 0.12f && a.deathT <= 0.f) pose = kit::walkFrame(a.stride);
        uint8_t view = 0;
        {
            float toYou = atan2f(L->s.py - a.y, L->s.px - a.x), rel = a.head - toYou;
            while (rel > 3.14159f) rel -= 6.28318f; while (rel < -3.14159f) rel += 6.28318f;
            view = (uint8_t)fminf(4.f, floorf(fabsf(rel) / 0.7854f + 0.5f));
            const float rx = -sinf(L->yaw), ry = cosf(L->yaw);
            if (a.hasLook || namedKit(a.kind) >= 0) {
                if (view >= 1 && view <= 3) v.flip = (cosf(a.head) * rx + sinf(a.head) * ry) > 0.f;   // the painted turns face screen-left
                else v.flip = false;
            }
        }
        // how much each frame matters: the one walking with you and the one you've picked come before the rest
        const uint8_t pri = (a.follows || L->target == i) ? 1 : 2;
        const uint8_t farPose = pose >= 2 ? kit::walkFrame(a.stride, false) : pose;   // (far off, a stride in four)
        uint8_t pf = kit::frameOf(view, farPose);
        const uint32_t pkey = a.person ? a.person : a.seed;
        bool shown = true;
        if (a.hasLook && !kit::figureReady(pkey, a.look, pf)) {         // (nothing is painted on the spot during play: it's queued)
            kit::warmFrame(pkey, a.look, pf, false, pri);
            uint8_t alt = kit::frameOf(view, 0);                       // the same side standing, if that's ready; else the front
            if (kit::figureReady(pkey, a.look, alt)) pf = alt;
            else {
                kit::warmFrame(pkey, a.look, alt, false, pri);
                shown = kit::figureReady(pkey, a.look, 0);
                kit::warmFrame(pkey, a.look, 0, false, shown ? pri : 0);   // nothing of them to show at all yet: most urgent
                pf = 0;
            }
        }
        v.art = a.hasLook && shown ? kit::figure(pkey, a.look, pf) : nullptr;
        if (a.hasLook && !shown) v.alpha = 0.f;                         // not built yet: not seen yet (never a stand-in)
        v.artHi = nullptr;
        if (a.kind == AK_BEAST) {
            // which clip, and where in it: from what the animal is doing
            uint8_t clip = CL_STAND, fi = (uint8_t)(fmodf(a.animT * 0.6f + (a.seed & 7) * 0.13f, 1.f) < 0.5f ? 0 : 1);
            if (a.deathT > 0.f) { clip = CL_DOWN; fi = 0; }
            else if (a.hurtT > 0.f) { clip = CL_HURT; fi = 0; }
            else if (v.frame == act && !k.flies) { clip = CL_STRIKE; fi = a.actT > 0.25f ? 0 : 1; }
            else if (a.spd > 2.6f || k.flies) { clip = CL_RUN; fi = (uint8_t)((int)((k.flies ? a.animT * 3.f : a.stride) * 4.f) & 3); }
            else if (a.spd > 0.12f) { clip = CL_WALK; fi = (uint8_t)((int)(a.stride * 4.f) & 3); }
            // painted frames come from the cache; one not yet painted is queued, and the standing frame stands in
            const bool nearby = v.x * v.x + v.y * v.y < 7.f * 7.f;
            v.art = beastFrameA(a.species, clip, fi, false, false);
            if (!v.art) v.art = beastFrameA(a.species, CL_STAND, 0, false, false);
            if (!v.art) v.alpha = 0.f;                                   // not built yet: not seen yet
            if (nearby) {
                v.artHi = beastFrameA(a.species, clip, fi, true, false);
                if (!v.artHi) v.artHi = beastFrameA(a.species, CL_STAND, 0, true, false);
            }
        }
        {   // within a few paces: the near frame (named people included: they're recipes too)
            float d2 = v.x * v.x + v.y * v.y;
            const kit::Recipe* rr = nullptr; kit::Recipe nr; uint32_t key = a.person ? a.person : a.seed;
            if (a.hasLook) rr = &a.look;
            else { int nk = namedKit(a.kind); if (nk >= 0) { nr = kit::named((uint8_t)nk); rr = &nr; key = 0x4E00u + nk; } }
            if (rr) {
                uint8_t hf = kit::frameOf(view, pose);
                // near frames: from 7 m, the one they'll be seen in and their standing frame from that side; the rest of
                // the stride, ahead of need, only for someone close and walking
                if (d2 < 7.f * 7.f) {
                    const uint8_t np = (a.follows || L->target == i || d2 < 4.5f * 4.5f) ? 1 : 2;
                    kit::warmFrame(key, *rr, hf, true, np);
                    kit::warmFrame(key, *rr, kit::frameOf(view, 0), true, np);
                    if (pose >= 2) for (uint8_t q = 2; q < 10; q++) kit::warmFrame(key, *rr, kit::frameOf(view, q), true, 3);
                }
                if (d2 < 6.5f * 6.5f) {
                    if (kit::figureReady(key, *rr, hf, true)) v.artHi = kit::figure(key, *rr, hf, true);
                    else {                                             // not painted yet: the nearest painted pose from the same side
                        for (int dq = 1; dq < 8 && !v.artHi; dq++) {
                            uint8_t q = pose >= 2 ? (uint8_t)(2 + ((pose - 2 + 8 - dq) & 7)) : 0;
                            if (kit::figureReady(key, *rr, kit::frameOf(view, q), true)) v.artHi = kit::figure(key, *rr, kit::frameOf(view, q), true);
                            if (pose < 2) break;
                        }
                        if (!v.artHi && kit::figureReady(key, *rr, kit::frameOf(view, 0), true)) v.artHi = kit::figure(key, *rr, kit::frameOf(view, 0), true);
                    }
                }
            }
        }
    }
    return n;
}

int rpgShotViews(ShotView* out, int max) {
    if (!L) return 0;
    int n = 0;
    for (int i = 0; i < 4 && n < max; i++) {
        const Shot& s = L->shots[i];
        if (!s.on) continue;
        ShotView& v = out[n++];
        v.x0 = s.x0 - L->s.px; v.y0 = s.y0 - L->s.py; v.x1 = s.x1 - L->s.px; v.y1 = s.y1 - L->s.py;
        v.t = s.t / s.dur; v.kind = s.kind;
    }
    return n;
}

}   // namespace mantis
