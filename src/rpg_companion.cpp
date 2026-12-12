// Rogue Mantis: companions. A follower can do what their life says they can do.
//
// Nothing about a companion is assigned. Who they are (rpg_people.cpp, rpg_lore.cpp) and what they wear and carry
// (kit::wardrobe) is read here into nine quiet qualities, a way of meeting a fight, what their blow does, and the
// services they give without being asked. Grit, aim, nerve, mending, lore, woodcraft, hands, tongue, shadow: from their
// role, what's in their hands and on their back, their build, their age and years at the trade, their traits, the marks
// on their face, where they're from, how they came here, what they love and fear and hope for, their habits. The
// player never sees a number. They see Mabel shove a wolf off them with a pitchfork, and old Josse hang back and
// offer them a pear.
//
// They're never hurt by you, never turn on you, and never die in front of you: a hard knock puts them down until the
// fight is over. What their own story makes of them (rpg_quest.cpp composes it; companionGrow applies it) changes their
// recipe, so you can see it on them, and the roster keeps it for the next time you meet them.
#include "rpg_int.h"
#include "scene.h"
#include "universe.h"
#include "haptics.h"
#include "audio.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

namespace mantis {
namespace rpg {

using namespace kit;

static Profile s_prof;                    // the one with you, worked out
static uint32_t s_profId = 0;
static int s_lastCombat = -1;             // (a fight ending: what they do after)
static bool s_fearSaid = false, s_struck = false;

// creature anatomy, as the bestiary rolls it (rpg_bestiary.cpp)
constexpr uint8_t F_CANID_ = 5;
constexpr uint8_t PT_HORNS_ = 1, PT_ANTLERS_ = 2, PT_SPINES_ = 4, PT_MANE_ = 8, PT_TUSKS_ = 16, PT_CLUB_ = 32, PT_EYES_ = 64, PT_SHELL_ = 128;

static inline int clampQ(int v) { return v < 0 ? 0 : v > 100 ? 100 : v; }
static void firstName(const char* full, char* out, int n) { int i = 0; while (full[i] && full[i] != ' ' && i < n - 1) { out[i] = full[i]; i++; } out[i] = 0; }
static uint32_t idOf(const Save::Follow& f) { return f.person ? f.person : (f.seed ^ 0xC0000000u ^ (uint32_t)(uint8_t)f.species); }

// ------------------------------------------------------------------------------------------------ the roster
Save::Growth* growthOf(uint32_t id, bool create) {
    if (!L || !id) return nullptr;
    Save& s = L->s;
    for (int i = 0; i < 6; i++) if (s.grow[i].id == id) return &s.grow[i];
    if (!create) return nullptr;
    int slot = -1;
    for (int i = 0; i < 6 && slot < 0; i++) if (!s.grow[i].id) slot = i;
    if (slot < 0) {                                        // full: the one who became least, and isn't with you, makes room
        const uint32_t cur = s.fol.on ? idOf(s.fol) : 0;
        int best = 1 << 30;
        for (int i = 0; i < 6; i++) {
            if (s.grow[i].id == cur) continue;
            const int w = s.grow[i].beat * 1000 + s.grow[i].walked / 10 + ((s.grow[i].flags & GF_SETTLED) ? 5000 : 0);
            if (w < best) { best = w; slot = i; }
        }
        if (slot < 0) slot = 0;
    }
    Save::Growth& g = s.grow[slot];
    memset(&g, 0, sizeof g);
    g.id = id;
    for (int k = 0; k < 4; k++) g.over[k][0] = 0xFF;
    dirty();
    return &g;
}

// what they became, on them: a weapon of better metal, a book in hand, a fur cloak, a flower; weariness gone
void companionApplyLook(Actor& a, uint32_t id) {
    const Save::Growth* g = growthOf(id, false);
    if (!g || !a.hasLook) return;
    for (int k = 0; k < 4; k++) {
        const uint8_t slot = g->over[k][0], v = g->over[k][1];
        if (slot == 0xFF) continue;
        if (slot < KC_N) a.look.part[slot] = v;
        else if ((slot & 0x7F) < KS_N) a.look.mat[slot & 0x7F] = v;
    }
    if (g->flags & GF_UNWEARY) a.look.marks &= (uint8_t)~KF_WEARY;
    kit::warm(a.person ? a.person : a.seed, a.look);
}
static void setOver(Save::Growth* g, uint8_t slot, uint8_t v) {
    if (!g) return;
    for (int k = 0; k < 4; k++) if (g->over[k][0] == slot) { g->over[k][1] = v; return; }
    for (int k = 0; k < 4; k++) if (g->over[k][0] == 0xFF) { g->over[k][0] = slot; g->over[k][1] = v; return; }
    g->over[3][0] = slot; g->over[3][1] = v;
}

// ------------------------------------------------------------------------------------------------ the person
bool followerPerson(Person& p) {
    memset(&p, 0, sizeof p);
    const Save::Follow& f = L->s.fol;
    if (!f.on || !f.person) return false;
    const Save::FolHome& h = L->s.folHome;
    if (h.valid) {
        p = personAt(h.homeSeed, h.homeKind, h.hx, h.hy, h.slot);
        if (p.id == f.person) return true;
    }
    // (a companion from before homes were kept: as near as their name and role allow)
    memset(&p, 0, sizeof p);
    p.id = f.person; p.role = f.role; snprintf(p.name, sizeof p.name, "%s", f.name);
    p.homeSeed = f.seed; p.homeKind = ST_VILLAGE;
    p.traits = (uint8_t)(1u << (hash32(f.person) % 8u));
    dressPerson(p);
    return true;
}

// ------------------------------------------------------------------------------------------------ the profile
// grit, aim, nerve, mending, lore, woodcraft, hands, tongue, shadow, by what they do
static const uint8_t ROLE_Q[RO_N][CQ_N] = {
    {30, 10, 40, 15, 10, 45, 40, 20, 10},   // farmer
    {30,  5, 40, 10, 15, 15, 60, 30,  5},   // miller
    {60,  5, 55, 10, 15,  5, 75, 20,  5},   // smith
    {25,  5, 35, 55, 20, 10, 35, 60, 10},   // innkeeper
    {75, 25, 70, 15, 15, 20, 30, 25, 15},   // guard
    {20,  5, 45, 70, 55, 15, 15, 45,  5},   // priest
    {45, 75, 60, 20, 25, 80, 30, 15, 50},   // hunter
    {50,  5, 45, 10, 20, 15, 60, 15, 15},   // miner
    {10,  5, 25, 30, 80, 20, 15, 40, 10},   // scholar
    {20, 10, 30, 15, 35, 10, 35, 75, 20},   // merchant
    {15,  5, 30, 45, 25, 40, 45, 45, 15},   // weaver
    {15,  5, 40, 40, 60, 40, 15, 60,  5},   // elder
    {45, 30, 45, 10, 25, 25, 30, 45, 80},   // fence
};
static const uint8_t ROLE_BEST[RO_N] = {CQ_WOOD, CQ_HANDS, CQ_HANDS, CQ_MEND, CQ_GRIT, CQ_MEND, CQ_AIM, CQ_HANDS, CQ_LORE, CQ_TONGUE, CQ_MEND, CQ_LORE, CQ_SHADOW};

static void personProfile(const Person& p, const Recipe& r, const Save::Growth* g, Profile& P) {
    int q[CQ_N];
    for (int k = 0; k < CQ_N; k++) q[k] = ROLE_Q[p.role % RO_N][k];
    const uint8_t R = r.part[KC_HELD_R], Lh = r.part[KC_HELD_L], B = r.part[KC_BACK], X = r.part[KC_EXTRA];
    // what's in their hands, on their back, about them
    switch (R) {
        case P_SPEAR: q[CQ_GRIT] += 15; break;         case P_SWORD: q[CQ_GRIT] += 20; break;
        case P_PITCHFORK: q[CQ_GRIT] += 8; break;      case P_SCYTHE: q[CQ_GRIT] += 10; break;
        case P_HAMMER: q[CQ_GRIT] += 12; break;        case P_PICK: q[CQ_GRIT] += 10; break;
        case P_KNIFE: q[CQ_GRIT] += 5; q[CQ_SHADOW] += 10; break;
        case P_BOW: q[CQ_AIM] += 20; break;
        case P_STAFF: case P_WALKSTICK: q[CQ_GRIT] += 5; break;
        case P_ORBSTAFF: q[CQ_LORE] += 10; break;      case P_QUILL: q[CQ_LORE] += 10; break;
        case P_LADLE: q[CQ_MEND] += 10; break;         case P_MOTHNET: q[CQ_WOOD] += 10; break;
        default: break;
    }
    switch (Lh) {
        case P_SHIELD: q[CQ_GRIT] += 10; q[CQ_NERVE] += 10; break;
        case P_BOOK: q[CQ_LORE] += 10; q[CQ_MEND] += 5; break;
        case P_LANTERN: q[CQ_NERVE] += 8; break;
        case P_MUG: q[CQ_MEND] += 10; q[CQ_TONGUE] += 5; break;
        case P_BASKET: q[CQ_WOOD] += 10; break;
        case P_SCROLL: q[CQ_LORE] += 5; q[CQ_TONGUE] += 5; break;
        case P_SACK: q[CQ_HANDS] += 10; break;
        case P_POTS: q[CQ_HANDS] += 5; q[CQ_MEND] += 5; break;
        case P_FLASK: q[CQ_MEND] += 5; break;
        case P_BUCKET: q[CQ_HANDS] += 5; break;
        default: break;
    }
    if (B == P_QUIVER) q[CQ_AIM] += 10;
    if (B == P_PACK) q[CQ_HANDS] += 10;
    if (X == P_SATCHEL) q[CQ_LORE] += 5;
    if (X == P_POUCH) q[CQ_SHADOW] += 5;
    if (X == P_NECKLACE && r.mat[KS_METAL] == KM_SILVER) q[CQ_MEND] += 5;
    if (X == P_KEYS || X == P_FLOWER) q[CQ_TONGUE] += 5;
    if (r.part[KC_FACE] == P_MASK) q[CQ_SHADOW] += 10;
    if (r.part[KC_FACE] == P_SPECTACLES) q[CQ_LORE] += 10;
    // the body
    switch (r.build) {
        case KB_STOCKY: q[CQ_GRIT] += 10; q[CQ_HANDS] += 5; break;
        case KB_STOUT: q[CQ_GRIT] += 5; q[CQ_HANDS] += 10; q[CQ_SHADOW] -= 10; break;
        case KB_TALL: q[CQ_GRIT] += 5; q[CQ_AIM] += 5; break;
        case KB_SLIGHT: q[CQ_SHADOW] += 10; q[CQ_GRIT] -= 5; break;
        case KB_ELDER: q[CQ_GRIT] -= 15; q[CQ_LORE] += 10; break;
        default: break;
    }
    if (p.age == 0) { q[CQ_NERVE] += 5; q[CQ_GRIT] -= 5; q[CQ_LORE] -= 10; }
    if (p.age == 2) { q[CQ_GRIT] -= 10; q[CQ_LORE] += 15; q[CQ_MEND] += 5; }
    q[ROLE_BEST[p.role % RO_N]] += p.years / 3 > 15 ? 15 : p.years / 3;          // years at the trade
    // how they are
    if (p.traits & TR_BRAVE) { q[CQ_NERVE] += 20; q[CQ_GRIT] += 5; }
    if (p.traits & TR_ANXIOUS) { q[CQ_NERVE] -= 20; q[CQ_SHADOW] += 5; }
    if (p.traits & TR_KIND) q[CQ_MEND] += 10;
    if (p.traits & TR_GREEDY) { q[CQ_TONGUE] += 10; q[CQ_SHADOW] += 5; }
    if (p.traits & TR_PIOUS) { q[CQ_MEND] += 10; q[CQ_LORE] += 5; }
    if (p.traits & TR_CURIOUS) { q[CQ_LORE] += 10; q[CQ_WOOD] += 5; }
    if (p.traits & TR_GRUFF) { q[CQ_GRIT] += 10; q[CQ_TONGUE] -= 15; }
    if (p.traits & TR_MERRY) { q[CQ_TONGUE] += 15; q[CQ_NERVE] += 5; }
    if (r.marks & KF_SCAR) { q[CQ_GRIT] += 5; q[CQ_NERVE] += 5; }
    if ((r.marks & KF_WEARY) && !(g && (g->flags & GF_UNWEARY))) { q[CQ_NERVE] -= 5; q[CQ_MEND] += 5; }
    // where they're from, how they came, what they love, their habits
    switch (p.culture) { case CU_NORTH: q[CQ_WOOD] += 5; q[CQ_GRIT] += 5; break; case CU_WEST: q[CQ_WOOD] += 5; break;
                         case CU_EAST: q[CQ_LORE] += 5; q[CQ_TONGUE] += 5; break; default: q[CQ_HANDS] += 5; break; }
    if (p.origin == OR_DREAM) { q[CQ_LORE] += 10; q[CQ_NERVE] -= 5; }
    if (p.origin == OR_WAYFOLK) { q[CQ_SHADOW] += 10; q[CQ_WOOD] += 5; q[CQ_TONGUE] += 5; }
    switch (p.love) { case 3: q[CQ_WOOD] += 5; break; case 4: q[CQ_GRIT] += 5; q[CQ_SHADOW] += 5; break; case 7: q[CQ_LORE] += 5; break;
                      case 10: q[CQ_NERVE] += 5; break; case 11: case 13: q[CQ_SHADOW] += 5; break; case 15: q[CQ_LORE] += 5; break; default: break; }
    switch (p.quirk) { case 5: q[CQ_NERVE] += 5; break; case 6: q[CQ_WOOD] += 10; break; case 7: q[CQ_GRIT] += 5; break; case 8: q[CQ_LORE] += 5; break; default: break; }
    if (g) for (int k = 0; k < CQ_N; k++) q[k] += g->q[k];
    for (int k = 0; k < CQ_N; k++) P.q[k] = (uint8_t)clampQ(q[k]);

    // what they fear, as a foe (unless a story has seen to it)
    P.fear = FC_NONE;
    if (!(g && (g->flags & GF_FEARLESS))) switch (p.fear) {
        case 0: P.fear = FC_HOLLOW; break; case 2: P.fear = FC_DARK; break; case 3: P.fear = FC_WOLF; break;
        case 7: P.fear = FC_MIRE; break; case 8: P.fear = FC_CROW; break; case 11: P.fear = FC_KEEPER; break; default: break;
    }
    P.warns = p.quirk == 5 || p.quirk == 6;                   // never sits with back to a door; knows every bird by its song

    // the fight: their role's body, made theirs
    const KindDef& k = KINDS[ROLES[p.role % RO_N].look];
    const int grit = P.q[CQ_GRIT], aim = P.q[CQ_AIM];
    float hpMul = 0.7f + grit / 150.f;
    if (r.build == KB_STOCKY || r.build == KB_STOUT) hpMul *= 1.2f;
    if (p.age == 2) hpMul *= 0.85f;
    P.hp = k.hp * hpMul;
    P.dmin = k.dmin * (0.6f + grit / 100.f); P.dmax = k.dmax * (0.6f + grit / 100.f);
    P.reach = k.reach; P.interval = k.interval; P.speed = fmaxf(k.speed, 2.2f) + (p.age == 0 ? 0.3f : 0.f) - (p.age == 2 ? 0.3f : 0.f);
    P.armor = k.armor; P.evade = k.evade + P.q[CQ_SHADOW] / 10.f + (r.build == KB_SLIGHT ? 10.f : 0.f);
    P.range = 0.f; P.act = CA_NONE;
    switch (R) {
        case P_SPEAR: P.reach += 1.2f; P.act = CA_HOLD; break;
        case P_PITCHFORK: P.reach += 0.8f; P.act = CA_SHOVE; P.dmin *= 0.8f; P.dmax *= 0.8f; break;
        case P_SCYTHE: P.reach += 0.5f; P.interval *= 1.3f; P.act = CA_SWEEP; break;
        case P_HAMMER: case P_PICK: P.interval *= 1.3f; P.act = CA_STAGGER; P.dmax += 2.f; break;
        case P_KNIFE: P.interval *= 0.75f; P.act = CA_BACKSTAB; break;
        case P_STAFF: case P_WALKSTICK: P.reach += 0.4f; P.act = CA_TRIP; break;
        case P_SWORD: P.dmin += 1.f; P.dmax += 3.f; break;
        case P_BOW: P.range = 12.f; P.dmin = 3.f * (0.6f + aim / 100.f); P.dmax = 7.f * (0.6f + aim / 100.f); P.interval = 1.6f; break;
        default: break;
    }
    switch (r.part[KC_GARMENT]) { case P_MAIL: P.armor += 3.f; break; case P_PLATE: P.armor += 5.f; break; case P_JERKIN: P.armor += 1.f; break; default: break; }
    if (Lh == P_SHIELD) P.armor += 2.f;
    if (r.part[KC_HAT] == P_KETTLEHELM || r.part[KC_HAT] == P_GREATHELM) P.armor += 1.f;
    float metal = r.mat[KS_METAL] == KM_SILVER ? 1.25f : r.mat[KS_METAL] == KM_STEEL ? 1.15f : 1.f;
    if (R == P_BOW && r.mat[KS_WOOD] == KM_EBONY) metal = 1.2f;
    if (R != P_NONE) { P.dmin *= metal; P.dmax *= metal; }
    P.vsHollow = ((p.traits & TR_PIOUS) ? 1.4f : 1.f) * (r.mat[KS_METAL] == KM_SILVER && R != P_NONE ? 1.3f : 1.f);
    // how they meet a fight
    const int nerve = P.q[CQ_NERVE];
    if (P.range > 0.f && aim >= 45) P.stance = CS_SHOOT;
    else if (nerve < 35 || (grit < 30 && R == P_NONE) || (R == P_NONE && Lh != P_SHIELD && grit < 45)) P.stance = CS_CLEAR;
    else if (Lh == P_SHIELD || ((p.traits & TR_KIND) && (p.traits & TR_BRAVE))) P.stance = CS_COVER;
    else P.stance = CS_FIGHT;

    // services: their trade and their kit, at the right moment
    uint16_t sv = 0;
    const uint8_t role = p.role;
    if (role == RO_PRIEST || ((Lh == P_BOOK || Lh == P_LANTERN) && P.q[CQ_MEND] >= 55)) sv |= SV_MEND;
    if (role == RO_INNKEEPER || Lh == P_MUG) sv |= SV_DRAUGHT;
    if (role == RO_INNKEEPER || Lh == P_POTS || R == P_LADLE) sv |= SV_COOK;
    if (R == P_HAMMER && role == RO_SMITH) sv |= SV_SHARPEN;
    if (role == RO_HUNTER || (R == P_BOW && B == P_QUIVER)) sv |= SV_TRACK;
    if (Lh == P_BASKET) sv |= SV_FORAGE;
    if (Lh == P_SACK || B == P_PACK || P.q[CQ_HANDS] >= 70) sv |= SV_CARRY;
    if (Lh == P_LANTERN || r.part[KC_HAT] == P_CANDLEHELM) sv |= SV_LIGHT;
    if (role == RO_SCHOLAR || R == P_QUILL || P.q[CQ_LORE] >= 75) sv |= SV_LORE;
    if (role == RO_MERCHANT) sv |= SV_TRADE;
    if (role == RO_WEAVER || r.part[KC_OVER] == P_SHAWL) sv |= SV_STITCH;
    if (role == RO_ELDER || (p.age == 2 && R == P_WALKSTICK)) sv |= SV_ROADS;
    if (role == RO_GUARD) sv |= SV_WATCH;
    if (role == RO_THIEF || (R == P_KNIFE && r.part[KC_BELT] == P_BELTPOUCH)) sv |= SV_LOCKS;
    if (P.warns) sv |= SV_WARN;
    P.svc = sv;
}

static void creatureProfile(const Actor& a, const Save::Growth* g, Profile& P) {
    const int sp = a.species;
    const uint8_t niche = speciesNiche(sp), parts = speciesParts(sp), size = speciesSize(sp);
    static const uint8_t NQ[6][CQ_N] = {
        {20, 10, 20, 10, 10, 70, 60, 10, 40},   // grazer: carries, smells danger
        {65, 10, 70, 10, 10, 80, 20,  5, 50},   // hunter
        {60, 10, 60, 10, 10, 60, 10,  5, 80},   // lurker
        {35, 50, 50, 10, 20, 60, 10,  5, 50},   // flier
        {25, 10, 40, 25, 60, 60, 30, 70, 50},   // the small folk
        {95, 20, 95, 10, 30, 60, 60, 10, 30}};  // the land's elite
    int q[CQ_N];
    for (int k = 0; k < CQ_N; k++) q[k] = NQ[niche % 6][k];
    if (size >= 2) { q[CQ_GRIT] += 10; q[CQ_HANDS] += 10; }
    if (parts & PT_MANE_) q[CQ_NERVE] += 10;
    if (g) for (int k = 0; k < CQ_N; k++) q[k] += g->q[k];
    for (int k = 0; k < CQ_N; k++) P.q[k] = (uint8_t)clampQ(q[k]);
    const KindDef* kd = speciesKind(sp);
    KindDef k; memset(&k, 0, sizeof k);
    if (kd) k = *kd; else { k.hp = 16; k.reach = 2.f; k.interval = 1.4f; k.dmin = 2; k.dmax = 4; k.speed = 2.6f; }
    P.hp = k.hp; P.reach = k.reach; P.interval = k.interval; P.dmin = k.dmin; P.dmax = k.dmax + ((parts & PT_SPINES_) ? 1.f : 0.f);
    P.speed = fmaxf(k.speed, 2.4f); P.armor = k.armor; P.evade = k.evade; P.range = 0.f; P.vsHollow = 1.f;
    P.fear = FC_NONE; P.warns = (parts & PT_EYES_) || niche == 0 || niche == 3;
    P.act = (parts & (PT_HORNS_ | PT_ANTLERS_)) ? CA_CHARGE : (parts & PT_TUSKS_) ? CA_GORE : (parts & PT_CLUB_) ? CA_STAGGER : niche == 2 ? CA_AMBUSH : CA_NONE;
    if (niche == 3) { P.dmin *= 0.6f; P.dmax *= 0.6f; }      // fliers harry more than they wound
    P.stance = niche == 0 || niche == 4 ? CS_CLEAR : (parts & PT_SHELL_) ? CS_COVER : CS_FIGHT;
    if (speciesNight(sp) && !isNight() && P.stance != CS_CLEAR) P.stance = CS_CLEAR;   // a night thing, by day: it keeps close and dozes
    uint16_t sv = 0;
    if (niche == 0 && size >= 1) sv |= SV_CARRY;
    if (niche == 1) sv |= SV_TRACK;
    if (niche == 3) sv |= SV_SCOUT;
    if (niche == 4) sv |= SV_LORE | SV_ROADS;
    if (P.warns) sv |= SV_WARN;
    P.svc = sv;
}

const Profile& companion() { return s_prof; }
bool companionHas(uint16_t svc) { return s_prof.on && (s_prof.svc & svc) && L->compKnock <= 0.f; }

void companionRefresh() {
    memset(&s_prof, 0, sizeof s_prof);
    s_profId = 0;
    if (!L || !L->s.fol.on) return;
    const Save::Follow& f = L->s.fol;
    const uint32_t id = idOf(f);
    Save::Growth* g = growthOf(id, true);
    const int i = followerSlot();
    if (f.kind == AK_BEAST) {
        Actor tmp; memset(&tmp, 0, sizeof tmp); tmp.kind = AK_BEAST; tmp.species = f.species; tmp.seed = f.seed;
        creatureProfile(i >= 0 ? L->actors[i] : tmp, g, s_prof);
    } else {
        Person p; followerPerson(p);
        Recipe r = f.look;
        if (i >= 0 && L->actors[i].hasLook) { companionApplyLook(L->actors[i], id); r = L->actors[i].look; }
        else if (g) {                                         // (not here yet: what they'd look like)
            for (int k = 0; k < 4; k++) { const uint8_t slot = g->over[k][0], v = g->over[k][1]; if (slot == 0xFF) continue; if (slot < KC_N) r.part[slot] = v; else if ((slot & 0x7F) < KS_N) r.mat[slot & 0x7F] = v; }
        }
        personProfile(p, r, g, s_prof);
    }
    s_prof.creature = f.kind == AK_BEAST;
    s_prof.on = true;
    s_profId = id;
    if (i >= 0) {                                             // their body, as worked out (keeping how hurt they are)
        Actor& a = L->actors[i];
        const float frac = a.hpMax > 0.f ? a.hp / a.hpMax : 1.f;
        a.hpMax = s_prof.hp; a.hp = fmaxf(1.f, s_prof.hp * (frac > 0.f ? frac : 1.f));
        a.hostile = false; a.aggro = false;
    }
}

// ------------------------------------------------------------------------------------------------ in a fight
static bool fearsFoe(const Actor& e) {
    switch (s_prof.fear) {
        case FC_HOLLOW: return e.kind == AK_HOLLOW || e.kind == AK_MOTHWRAITH;
        case FC_WOLF: return e.kind == AK_THORNWOLF || (e.kind == AK_BEAST && speciesForm(e.species) == F_CANID_);
        case FC_MIRE: return e.kind == AK_MIREKNIGHT;
        case FC_CROW: return e.kind == AK_BEAST && speciesNiche(e.species) == 3;
        case FC_DARK: return L->under != 0;
        case FC_KEEPER: { Person p; if (!followerPerson(p)) return false; return e.kind == hooksFor(p.homeSeed ^ 0x1u, ST_LAIR).keeperKind; }
        default: return false;
    }
}
// who they go for: what you're fighting, or whatever's coming at you
static int pickFoe() {
    if (L->ui == UI_TALK || L->compKnock > 0.f) return -1;
    auto ok = [](int k) {
        if (k < 0 || k >= MAX_ACTORS) return false;
        const Actor& e = L->actors[k];
        if (!e.on || e.deathT > 0.f || !e.hostile || e.follows || e.yielding) return false;
        if (e.person) return false;                                      // never against folk with lives of their own (whatever you've started)
        if (e.kind == AK_KNIGHT && sflag(L->s, SF_KNIGHT_DUEL)) return false;   // a duel is yours alone
        return true;
    };
    if (ok(L->combat)) return L->combat;
    int best = -1; float bd = 14.f;
    for (int k = 0; k < MAX_ACTORS; k++) {
        if (!ok(k) || !L->actors[k].aggro) continue;
        const float d = distTo(L->actors[k].x, L->actors[k].y);
        if (d < bd) { bd = d; best = k; }
    }
    return best;
}
static int s_foe = -1;
bool companionEngaged(int foe) {
    if (!s_prof.on || L->compKnock > 0.f || foe != s_foe) return false;
    if (s_prof.stance != CS_FIGHT && s_prof.stance != CS_COVER) return false;
    const int i = followerSlot(); if (i < 0) return false;
    const Actor& a = L->actors[i]; const Actor& e = L->actors[foe];
    const float dx = a.x - e.x, dy = a.y - e.y;
    return dx * dx + dy * dy < (s_prof.reach + 1.6f) * (s_prof.reach + 1.6f);
}
static void sayNote(const char* fmt, const char* line) {
    char fn[12]; firstName(L->s.fol.name, fn, sizeof fn);
    noteLong(fmt, fn, line);
}
static void strike(Actor& a, int f) {
    Actor& e = L->actors[f];
    const KindDef& ek = kindOf(e);
    if (fearsFoe(e) && (hash32((uint32_t)(L->t * 977.f) ^ a.seed) & 1u)) {    // their fear, met: half their blows don't come
        if (!s_fearSaid && !s_prof.creature) {
            s_fearSaid = true;
            static const char* const FALTER[6] = {"%s: NOT THESE. ANYTHING BUT THESE.", "%s FREEZES", "%s: I CAN'T - I'M SORRY -",
                                                  "%s BACKS AWAY, WHITE", "%s: GODS. GODS.", "%s'S HANDS ARE SHAKING"};
            char fn[12]; firstName(L->s.fol.name, fn, sizeof fn);
            noteLong(FALTER[hash32(a.seed) % 6u], fn);
        }
        return;
    }
    const bool shooting = s_prof.range > 0.f;
    const int skill = shooting ? s_prof.q[CQ_AIM] : s_prof.q[CQ_GRIT];
    const Save::Growth* gr = growthOf(s_profId, false);
    float hit = 55.f + skill * 0.35f - ek.evade + ((gr && (gr->flags & GF_OMEN)) ? 5.f : 0.f);   // a good omen, kept
    hit = hit < 20.f ? 20.f : hit > 92.f ? 92.f : hit;
    const uint32_t r = hash32((uint32_t)(L->t * 1000.f) ^ a.seed ^ (uint32_t)(e.hp * 31.f));
    a.actT = 0.4f;
    if (shooting) actorShoot(a.x, a.y, e.x, e.y, 1);
    if ((r % 100u) >= (uint32_t)hit) return;
    float dmg = s_prof.dmin + frand01(r ^ 7u) * (s_prof.dmax - s_prof.dmin);
    dmg *= 0.7f + skill / 150.f;
    if (e.kind == AK_HOLLOW || e.kind == AK_MOTHWRAITH || (e.kind == AK_RAIDER && e.folkVar == 1)) dmg *= s_prof.vsHollow;
    switch (s_prof.act) {
        case CA_HOLD: e.swingT -= 0.3f; break;                                         // the spear keeps it off
        case CA_SHOVE: { float dx = e.x - L->s.px, dy = e.y - L->s.py, d = sqrtf(dx * dx + dy * dy); if (d > 0.01f) { e.x += dx / d * 0.8f; e.y += dy / d * 0.8f; } break; }
        case CA_STAGGER: e.swingT -= 0.6f; break;
        case CA_BACKSTAB: if (e.aggro) dmg *= 1.5f; break;                              // it's watching you, not them
        case CA_TRIP: if ((r >> 9) % 10u < 3u) e.swingT = -0.8f; break;
        case CA_CHARGE: if (!s_struck) { dmg *= 2.f; float dx = e.x - a.x, dy = e.y - a.y, d = sqrtf(dx * dx + dy * dy); if (d > 0.01f) { e.x += dx / d; e.y += dy / d; } } break;
        case CA_GORE: dmg += 2.f; break;
        case CA_AMBUSH: if (!s_struck) dmg *= 2.5f; break;
        default: break;
    }
    if (s_prof.act == CA_SWEEP)                                                         // the scythe takes the one beside it too
        for (int k = 0; k < MAX_ACTORS; k++) {
            if (k == f) continue;
            Actor& o = L->actors[k];
            if (!o.on || o.deathT > 0.f || !o.hostile || o.follows || o.person || o.yielding || (o.kind == AK_KNIGHT && sflag(L->s, SF_KNIGHT_DUEL))) continue;
            const float dx = o.x - e.x, dy = o.y - e.y;
            if (dx * dx + dy * dy < 2.2f * 2.2f) { o.hp -= fmaxf(1.f, dmg * 0.5f - kindOf(o).armor * 0.4f); o.hurtT = 0.22f; o.aggro = true; actorAfterHit(k); break; }
        }
    s_struck = true;
    dmg -= ek.armor * 0.4f;
    if (dmg < 1.f) dmg = 1.f;
    e.hp -= dmg; e.hurtT = 0.22f; e.aggro = true;
    actorAfterHit(f);
}

bool companionStep(Actor& a, int i, float dt, float& vx, float& vy) {
    (void)i;
    if (!s_prof.on) companionRefresh();
    if (L->compKnock > 0.f) { vx = vy = 0.f; return true; }                           // down: they stay down till it's over
    const int f = pickFoe();
    s_foe = f;
    if (f < 0) return false;
    const Actor& e = L->actors[f];
    // where they want to be
    const float px = L->s.px, py = L->s.py;
    float tx = e.x, ty = e.y, want = s_prof.reach * 0.85f;
    {
        float ux = px - e.x, uy = py - e.y, ud = sqrtf(ux * ux + uy * uy); if (ud < 0.01f) { ux = 1.f; uy = 0.f; ud = 1.f; } ux /= ud; uy /= ud;
        switch (s_prof.stance) {
            case CS_SHOOT: tx = e.x + ux * 9.f; ty = e.y + uy * 9.f; want = 0.6f; break;                 // back with you, loosing over your shoulder
            case CS_COVER: tx = px - ux * 1.3f; ty = py - uy * 1.3f; want = 0.4f; break;                 // between you and it
            case CS_CLEAR: tx = px + ux * 5.f; ty = py + uy * 5.f; want = 0.6f; break;                   // out of it, behind you
            default: break;
        }
    }
    float dx = tx - a.x, dy = ty - a.y, d = sqrtf(dx * dx + dy * dy);
    if (d > want && d > 0.01f) { float sp = s_prof.speed * dt; if (sp > d - want) sp = d - want; vx = dx / d * sp; vy = dy / d * sp; }
    // the blow
    if (s_prof.stance != CS_CLEAR) {
        const float ex = e.x - a.x, ey = e.y - a.y, ed = sqrtf(ex * ex + ey * ey);
        const float reach = s_prof.range > 0.f ? s_prof.range : s_prof.reach + 0.3f;
        a.swingT += dt;
        if (a.swingT >= s_prof.interval && ed <= reach) { a.swingT = 0.f; strike(a, f); }
        if (ed > 0.01f && d <= want + 0.2f) a.head = atan2f(ey, ex);
    }
    return true;
}

void companionHurt(float dmg) {
    const int i = followerSlot();
    if (i < 0 || L->compKnock > 0.f) return;
    Actor& a = L->actors[i];
    dmg -= s_prof.armor * 0.45f;
    if (dmg < 1.f) dmg = 1.f;
    a.hp -= dmg; a.hurtT = 0.22f;
    if (a.hp <= 0.f) {
        a.hp = 0.f; L->compKnock = 0.001f;
        char fn[12]; firstName(a.name, fn, sizeof fn);
        noteLong("%s IS DOWN", fn);
        Save::Growth* g = growthOf(s_profId, true); if (g && g->knocks < 255) g->knocks++;
        hx::bump();
    }
}

bool companionCovers(float dmg) {
    if (!s_prof.on || L->compKnock > 0.f || s_prof.stance != CS_COVER) return false;
    const int i = followerSlot(); if (i < 0) return false;
    const Actor& a = L->actors[i];
    if (distTo(a.x, a.y) > 2.6f) return false;
    const uint32_t r = hash32((uint32_t)(L->t * 733.f) ^ a.seed);
    if ((int)(r % 100u) >= 25 + s_prof.q[CQ_NERVE] / 5) return false;
    companionHurt(dmg * 0.8f);
    if ((r >> 8) % 3u == 0) { char fn[12]; firstName(a.name, fn, sizeof fn); noteLong("%s TAKES THE BLOW", fn); }
    return true;
}

// ------------------------------------------------------------------------------------------------ the road: services and voice
static const char* const WEAK_HOLLOW = "SILVER, IF YOU HAVE IT. THEY HATE IT";
static void nameWeakness(int f) {
    const Actor& e = L->actors[f];
    const uint8_t bit = (uint8_t)(e.kind < 31 ? e.kind : 31);
    if (L->compNamed & (1u << bit)) return;
    L->compNamed |= 1u << bit;
    const char* w = nullptr;
    switch (e.kind) {
        case AK_HOLLOW: w = WEAK_HOLLOW; break;
        case AK_MOTHWRAITH: w = "SILVER. AND DON'T LET IT KEEP ITS DISTANCE"; break;
        case AK_MIREKNIGHT: w = "THAT ARMOUR'S THICK. A BOLT GOES THROUGH IT"; break;
        case AK_THORNWOLF: w = "THEY HUNT IN PAIRS. WATCH YOUR BACK"; break;
        case AK_CUTPURSE: case AK_RAIDER: w = "A KNIFE-FIGHTER. CLOSE IN FAST"; break;
        case AK_BEAST: w = speciesLore(e.species); break;
        default: break;
    }
    if (w) sayNote("%s: %.90s", w);
}

// what they say on the road: from who they are, when the moment calls for it
static bool bark(const Person& p) {
    const Scene& sc = g_scene;
    const char* c[10]; int n = 0;
    char fn[12]; firstName(p.name, fn, sizeof fn);
    if (sc.lakeNear > 0.5f && p.fear == 1) c[n++] = "DEEP WATER. I'LL KEEP BACK, IF IT'S ALL THE SAME";
    if (sc.storm > 0.5f && p.love == 10) c[n++] = "NOW THIS IS WEATHER";
    if (sc.storm > 0.5f && p.fear == 6) c[n++] = "IF THAT LIGHTNING COMES DOWN NEAR US, I'M RUNNING";
    if (isNight() && p.love == 15) c[n++] = "THERE'S THE LANTERN. THERE'S THE STAG. I CAN'T FIND THE THIRD ONE";
    if (isNight() && p.fear == 0) c[n++] = "DID YOU HEAR THAT? NO. NOTHING. KEEP WALKING";
    if (isNight() && p.fear == 10) c[n++] = "IF WE PASS THE STONES, DON'T STOP AT THEM";
    if (sc.snowy > 0.5f && p.love == 5) c[n++] = "SMELL THAT? SNOW. PROPER SNOW";
    if (sc.forestNear > 0.5f && p.quirk == 6) c[n++] = "A WREN. AND A THRUSH, FURTHER OFF. ANGRY ABOUT SOMETHING";
    if (rpgOnRoad(0.f, 0.f) && p.quirk == 4 && (hash32((uint32_t)L->s.walkedM) & 3u) == 0) c[n++] = "(THROWS SALT OVER A SHOULDER)";
    if (sc.forestNear > 0.5f && p.love == 3) c[n++] = "IT'S THE SEASON FOR EGGS. DON'T TELL THE BIRDS I SAID SO";
    if (n < 10 && p.quirk == 1) c[n++] = "(COUNTING, UNDER THE BREATH)";
    if (n < 10 && p.quirk == 0) c[n++] = "(HUMMING SOMETHING OLD)";
    // their want, still wanting
    if (n < 10) switch (p.want) {
        case WT_SUPPER: c[n++] = "WE COULD EAT, IF YOU CAUGHT SOMETHING"; break;
        case WT_DEER: c[n++] = "THERE'LL BE DEER IN THE NEXT CLEARING. I CAN FEEL IT"; break;
        case WT_SKY: c[n++] = "KEEP AN EYE ON THE SKY TONIGHT. I'VE A FEELING"; break;
        case WT_THREAT: case WT_BOUNTY: c[n++] = "THERE'S SOMETHING OUT HERE THAT NEEDS PUTTING DOWN. I CAN SMELL IT"; break;
        case WT_FACE: c[n++] = "YOU SHOULD DRAW THIS. THE LIGHT WON'T LAST"; break;
        case WT_KIN: c[n++] = "I WONDER WHAT THEY'RE DOING AT HOME"; break;
        default: break;
    }
    if (!n) return false;
    const char* line = c[hash32((uint32_t)(L->t * 13.f) ^ p.id) % (uint32_t)n];
    noteLong("%s: %s", fn, line);
    return true;
}

static void service(uint16_t sv, int slot, float every, float dt, bool (*fn)()) {
    if (!(s_prof.svc & sv)) return;
    L->compT[slot] += dt;
    if (L->compT[slot] < every) return;
    if (fn()) L->compT[slot] = 0.f;
}
static bool hurtBadly(float frac) { return L->s.hp < hpMax() * frac; }
static const char* fname() { static char fn[12]; firstName(L->s.fol.name, fn, sizeof fn); return fn; }

void companionTick(float dt) {
    if (!L->s.fol.on) { s_prof.on = false; return; }
    const int i = followerSlot();
    if (i < 0) return;
    if (!s_prof.on || s_profId != idOf(L->s.fol)) companionRefresh();
    Actor& a = L->actors[i];
    const bool fight = L->combat >= 0;
    L->compT[3] += dt;                                        // (since they last saw to you when asked)
    // getting up again, once it's over
    if (L->compKnock > 0.f) {
        bool quiet = !fight;
        for (int k = 0; k < MAX_ACTORS && quiet; k++) if (L->actors[k].on && L->actors[k].hostile && L->actors[k].aggro && L->actors[k].deathT <= 0.f) quiet = false;
        if (quiet) L->compKnock += dt;
        if (L->compKnock > 3.f) { L->compKnock = 0.f; a.hp = a.hpMax * 0.4f; noteLong("%s GETS UP SLOWLY", fname()); }
        return;
    }
    // the end of a fight: what they do after
    if (s_lastCombat >= 0 && !fight) {
        if (L->sharpN) L->sharpN--;
        if (s_prof.svc & SV_STITCH) { healPlayer(5.f); L->s.wardT = fmaxf(L->s.wardT, 20.f); noteLong("%s STITCHES THE TEAR IN YOUR COAT", fname()); }
        if (s_prof.svc & SV_WATCH) repChange(FA_WARDENS, 1);
        s_fearSaid = false; s_struck = false;
    }
    if (fight && L->combat != s_lastCombat && (s_prof.svc & SV_LORE)) nameWeakness(L->combat);
    s_lastCombat = fight ? L->combat : -1;
    // mending: out of a fight when you're hurt; in one, if they keep clear of it
    if (s_prof.svc & SV_MEND) {
        L->compT[0] += dt;
        const float every = fight ? 9.f : 25.f;
        if (L->compT[0] >= every && hurtBadly(fight ? 0.6f : 0.5f) && (!fight || s_prof.stance == CS_CLEAR)) {
            L->compT[0] = 0.f;
            healPlayer((fight ? 6.f : 10.f) + s_prof.q[CQ_MEND] / (fight ? 8.f : 4.f));
            a.actT = 0.6f;
            noteLong(fight ? "%s MENDS YOU UNDER THE BLOWS" : "%s BINDS YOUR CUTS", fname());
        }
    }
    service(SV_DRAUGHT, 1, 45.f, dt, [] { if (!hurtBadly(0.35f)) return false; healPlayer(30.f); noteLong("%s PRESSES A MUG INTO YOUR HANDS", fname()); return true; });
    // the road's finds (by distance walked together)
    const float walked = L->walkSpeed * dt * 9.f;
    L->compWalk += walked;
    {   // metres walked together: the roster keeps them, and every hundred they think a little better of you
        Save::Growth* g = growthOf(s_profId, false); static float acc = 0.f; acc += walked;
        if (g && acc >= 1.f) {
            const int before = g->walked, w = g->walked + (int)acc;
            g->walked = (uint16_t)(w > 65000 ? 65000 : w); acc -= floorf(acc);
            if (!s_prof.creature && g->walked / 100 != before / 100) {
                PersonMem* m = personMemById(L->s.fol.person);
                if (m && m->disp < 60) m->disp++;
            }
        }
    }
    if (L->compWalk >= 320.f && !fight && !L->under && !L->inside) {
        L->compWalk = 0.f;
        const uint32_t h = hash32(L->s.walkedM ^ a.seed);
        char nm[22];
        if ((s_prof.svc & SV_FORAGE) && !isNight() && (h & 1u)) {
            Person p; followerPerson(p);
            static const char* const FIND[4] = {"BLACKBERRIES", "A COMB OF WILD HONEY", "SORREL AND WOOD-GARLIC", "HAZELNUTS"};
            const char* what = p.love == 9 ? "BLACK CHERRIES" : FIND[(h >> 3) % 4u];
            if ((h >> 5) % 3u == 0) giveItem(IT_HONEY); else healPlayer(8.f);
            noteLong("%s FINDS %s", fname(), what);
        } else if ((s_prof.svc & SV_TRACK) && rumourOfKind(ST_LAIR, 360.f, h, nm, sizeof nm)) {
            noteLong("%s: TRACKS. SOMETHING BIG, BY %.20s", fname(), nm);
        } else if ((s_prof.svc & (SV_ROADS | SV_SCOUT)) && rumourOfKind(ST_NONE, 400.f, h ^ 0x51u, nm, sizeof nm)) {
            noteLong(s_prof.creature ? "THE %s LOOKS TOWARD %.20s" : "%s: THERE WAS A ROAD TO %.20s ONCE", s_prof.creature ? L->s.fol.name : fname(), nm);
        }
    }
    // the stones read aloud as you pass (a scholar, the small folk)
    if ((s_prof.svc & SV_LORE) && !fight && !L->under && !L->inside) {
        for (int k = 0; k < L->nNear; k++) {
            Site& st = L->near[k];
            if (st.kind != ST_STONE || (st.flags & KN_READ) || distTo(st.x, st.y) > 14.f) continue;
            setSiteFlags(k, KN_READ);
            char nm[22];
            if (rumourOfKind(ST_NONE, 300.f, st.seed ^ 0x2Eu, nm, sizeof nm)) noteLong("%s READS THE STONE: IT NAMES %.18s", fname(), nm);
            else noteLong("%s READS THE STONE ALOUD", fname());
            storyOnRead(st);
            break;
        }
    }
    // voice: now and then, when the moment calls for it
    if (!s_prof.creature && !fight && L->ui == UI_NONE && L->walkSpeed > 0.05f) {
        L->compT[2] += dt;
        const float every = 80.f + (float)(hash32(a.seed ^ L->s.nights) % 70u);
        if (L->compT[2] >= every) {
            static uint32_t s_hinted = 0;                     // their story, when it's time: a word on the road, then it waits to be asked
            const Save::Growth* g = growthOf(s_profId, false);
            uint8_t def;
            const uint32_t key = s_profId * 31u + (g ? g->beat : 0u) + 1u;
            if (s_hinted != key && companionThreadKind(def)) { s_hinted = key; noteLong("%s: THERE'S SOMETHING I'D LIKE TO ASK YOU, WHEN WE STOP", fname()); L->compT[2] = 0.f; }
            else { Person p; if (followerPerson(p) && bark(p)) L->compT[2] = 0.f; else L->compT[2] = every * 0.6f; }
        }
    }
}

// a night's sleep: what they do at the fire
void companionRest() {
    if (!L->s.fol.on || !s_prof.on) return;
    Save::Growth* g = growthOf(s_profId, true);
    const char* fn = fname();
    // those who've had enough go home (never in anger: they just go)
    if (!s_prof.creature) {
        const PersonMem* m = personMemById(L->s.fol.person);
        if (m && m->disp < -25) { noteLong("%s: I'M GOING HOME. DON'T COME AFTER ME", fn); partWays(); return; }
    }
    if (g && g->knocks >= 4) { noteLong(s_prof.creature ? "THE %s IS GONE IN THE MORNING" : "%s: I'VE BEEN KNOCKED DOWN ENOUGH. I'M GOING HOME", s_prof.creature ? L->s.fol.name : fn); g->knocks = 0; partWays(); return; }
    if (g && g->knocks) g->knocks--;
    const uint16_t sv = s_prof.svc;
    if (sv & SV_COOK) { L->s.draughts[1] = (uint8_t)(L->s.draughts[1] < 9 ? L->s.draughts[1] + 1 : 9); L->s.stamina = staminaMax(); noteLong("%s COOKS. THERE'S SOME LEFT FOR THE ROAD", fn); }
    else if (sv & SV_MEND) { L->s.magicka = magickaMax(); noteLong("%s SAYS A BLESSING OVER YOU WHILE YOU SLEEP", fn); }
    if (sv & SV_SHARPEN) { L->sharpN = 3; noteLong("%s PUTS AN EDGE ON YOUR BLADE", fn); }
    if (sv & SV_WATCH) noteLong("%s KEPT WATCH ALL NIGHT", fn);
    if ((sv & SV_LORE) && !s_prof.creature) { char nm[22]; if (rumourOfKind(ST_NONE, 420.f, hash32(L->s.nights ^ L->s.fol.person), nm, sizeof nm)) noteLong("%s INKED %.18s ON YOUR MAP", fn, nm); }
}

// something you did: their want notices, and their heart
void companionEvent(uint8_t obj, uint32_t tag) {
    (void)tag;
    if (!L->s.fol.on || s_prof.creature || !s_prof.on) return;
    Person p; if (!followerPerson(p)) return;
    static const uint8_t WANT_OBJ[WT_N] = {O_FISH, O_NIGHTBUG, O_VISIT, O_SEARCH, O_CLEAR, O_VISIT, O_WITNESS, O_PET, O_SKETCH, O_VISIT, O_KILL};
    if (p.want < WT_N && WANT_OBJ[p.want] == obj) {
        PersonMem* m = personMem(p, true);
        if (m) { int d = m->disp + 4; m->disp = (int8_t)(d > 100 ? 100 : d); }
        static uint32_t lastAt = 0;
        if (L->s.walkedM - lastAt > 200u || !lastAt) {
            lastAt = L->s.walkedM;
            static const char* const PLEASED[WT_N] = {"NOW THAT'S SUPPER", "THEY'LL GLOW ALL NIGHT IN A JAR", "WE SHOULD STOP IN MORE OFTEN", "FOUND IT. I KNEW WE WOULD",
                                                      "THAT'S ONE THING FEWER IN THE DARK", "THEY'LL BE GLAD OF THAT", "DID YOU SEE IT? DID YOU SEE?", "THERE. SHE WASN'T AFRAID OF YOU",
                                                      "THAT'S IT EXACTLY. KEEP THAT", "THEY'RE TALKING AGAIN. GOOD", "ONE LESS ON THE ROADS"};
            char fn[12]; firstName(p.name, fn, sizeof fn);
            noteLong("%s: %s", fn, PLEASED[p.want]);
        }
    }
}

void companionOpinion(uint8_t ev) {
    if (!L->s.fol.on || s_prof.creature) return;
    Person p; if (!followerPerson(p)) return;
    PersonMem* m = personMem(p, true);
    if (!m) return;
    int d = 0; const char* line = nullptr;
    switch (ev) {
        case OP_WRONGED: d = (p.traits & TR_KIND) ? -10 : (p.traits & TR_PIOUS) ? -6 : (p.traits & (TR_GREEDY | TR_GRUFF)) ? 0 : -4;
                         if (p.traits & TR_KIND) { line = "SAYS NOTHING FOR A LONG WHILE"; }
                         break;
        case OP_HELPED: d = (p.traits & TR_KIND) ? 6 : 3; break;
        case OP_KILLFOLK: d = p.role == RO_GUARD ? -60 : -35; line = "STARES AT YOU, AND DOESN'T STOP"; break;
        case OP_PRAY: d = (p.traits & TR_PIOUS) ? 5 : 0; if (p.traits & TR_PIOUS) line = "KNEELS BESIDE YOU"; break;
        case OP_SPARE: d = (p.traits & TR_KIND) ? 6 : (p.traits & TR_GRUFF) ? -2 : 1; break;
        default: break;
    }
    const int v = m->disp + d;
    m->disp = (int8_t)(v < -100 ? -100 : v > 100 ? 100 : v);
    if (line) { char fn[12]; firstName(p.name, fn, sizeof fn); noteLong("%s %s", fn, line); }
    dirty();
}

int companionTongue() {
    if (!s_prof.on || s_prof.creature || L->compKnock > 0.f || s_prof.q[CQ_TONGUE] < 50) return 0;
    return (s_prof.q[CQ_TONGUE] - 50) / 3;
}
float companionSellBonus() {
    if (!s_prof.on) return 1.f;
    return (s_prof.svc & SV_TRADE) ? 1.15f : (s_prof.svc & SV_LOCKS) ? 1.1f : 1.f;
}
bool companionSettledMeal(uint32_t id) {
    Save::Growth* g = growthOf(id, false);
    if (!g || !(g->flags & GF_SETTLED) || g->night == (uint8_t)(L->s.nights + 1u)) return false;
    g->night = (uint8_t)(L->s.nights + 1u);
    healPlayer(hpMax()); L->s.stamina = staminaMax();
    dirty();
    return true;
}

// ------------------------------------------------------------------------------------------------ their stories
// which story they'd tell next: the n-th that fits who they are (n: how many they've finished)
bool companionThreadKind(uint8_t& def) {
    if (!L->s.fol.on || s_prof.creature) return false;
    Person p; if (!followerPerson(p)) return false;
    const Save::Growth* g = growthOf(L->s.fol.person, false);
    const PersonMem* m = personMemById(p.id);
    if (!g || g->walked < 250 || (m && m->disp < 15) || (g->flags & GF_SETTLED)) return false;
    for (int i = 0; i < MAX_QUESTS; i++) if ((L->s.quests[i].flags & QF_ACTIVE) && L->s.quests[i].giver == p.id && L->s.quests[i].def >= QD_F_WEST) return false;
    uint8_t list[10]; int n = 0;
    if (p.origin == OR_DREAM) list[n++] = QD_F_DREAM;
    if (!(g->flags & GF_FEARLESS)) {
        if (p.fear == 11 || p.fear == 2) list[n++] = QD_F_FEARPLACE;
        else if (p.fear == 0 || p.fear == 3 || p.fear == 7 || p.fear == 8) list[n++] = QD_F_FEARKILL;
    }
    if (p.bond == BO_LOSTSIB) list[n++] = QD_F_KIN;
    if (p.bond == BO_WIDOWED) list[n++] = QD_F_WIDOW;
    if (p.hope == 0 || p.hope == 4) list[n++] = QD_F_WEST;
    if (p.hope == 3) list[n++] = QD_F_LETTERS;
    if (p.hope == 10) list[n++] = QD_F_STAG;
    list[n++] = p.role == RO_HUNTER ? QD_F_HIDES : QD_F_TOOL;
    if (p.hope == 1) list[n++] = QD_F_FIELD;                 // (last: it ends with them staying home)
    if (g->beat >= n) return false;
    def = list[g->beat];
    return true;
}

void companionGrow(uint8_t gk) {
    if (!L->s.fol.on) return;
    const uint32_t id = idOf(L->s.fol);
    Save::Growth* g = growthOf(id, true);
    if (!g) return;
    Person p; const bool person = followerPerson(p);
    const int i = followerSlot();
    const Recipe& r = i >= 0 ? L->actors[i].look : L->s.fol.look;
    auto nudge = [&](uint8_t q, int v) { int x = g->q[q] + v; g->q[q] = (int8_t)(x > 60 ? 60 : x < -40 ? -40 : x); };
    auto metalUp = [&]() { const uint8_t m = r.mat[KS_METAL]; setOver(g, 0x80 | KS_METAL, m == KM_STEEL || m == KM_SILVER ? KM_SILVER : KM_STEEL); };
    switch (gk) {
        case G_WEST: nudge(CQ_NERVE, 15); nudge(CQ_WOOD, 5); if (person && p.fear == 1) g->flags |= GF_FEARLESS; break;
        case G_LETTERS: nudge(CQ_LORE, 25); if (r.part[KC_HELD_L] != P_SHIELD) setOver(g, KC_HELD_L, P_BOOK); break;
        case G_OMEN: g->flags |= GF_OMEN; nudge(CQ_NERVE, 10); nudge(CQ_GRIT, 5); break;
        case G_FEARLESS: g->flags |= GF_FEARLESS; nudge(CQ_NERVE, 20); if (r.part[KC_HELD_R] != P_NONE) metalUp(); break;
        case G_KIN: nudge(CQ_MEND, 10); nudge(CQ_NERVE, 10); g->flags |= GF_UNWEARY; break;
        case G_FLOWER: setOver(g, KC_EXTRA, P_FLOWER); g->flags |= GF_UNWEARY; nudge(CQ_MEND, 10); nudge(CQ_TONGUE, 5); break;
        case G_DREAM: nudge(CQ_LORE, 15); nudge(CQ_NERVE, 10); break;
        case G_MASTER:
            switch (person ? p.role : 255) {
                case RO_HUNTER: setOver(g, KC_OVER, P_CLOAK); setOver(g, 0x80 | KS_OVER, KM_FUR); setOver(g, 0x80 | KS_WOOD, KM_EBONY); nudge(CQ_AIM, 15); break;
                case RO_GUARD: setOver(g, KC_HELD_R, P_SWORD); setOver(g, 0x80 | KS_METAL, KM_STEEL); nudge(CQ_GRIT, 15); break;
                case RO_SMITH: case RO_MINER: metalUp(); nudge(CQ_GRIT, 15); break;
                case RO_THIEF: setOver(g, 0x80 | KS_METAL, KM_SILVER); nudge(CQ_SHADOW, 15); break;
                case RO_FARMER: setOver(g, KC_HELD_R, P_SCYTHE); setOver(g, 0x80 | KS_METAL, KM_STEEL); nudge(CQ_GRIT, 10); nudge(CQ_WOOD, 5); break;
                case RO_PRIEST: setOver(g, KC_EXTRA, P_NECKLACE); setOver(g, 0x80 | KS_GLOW, KM_MOTHLIGHT); nudge(CQ_MEND, 15); break;
                case RO_SCHOLAR: setOver(g, KC_HELD_L, P_BOOK); nudge(CQ_LORE, 20); break;
                case RO_INNKEEPER: nudge(CQ_MEND, 15); nudge(CQ_TONGUE, 10); break;
                case RO_MERCHANT: nudge(CQ_TONGUE, 20); break;
                case RO_WEAVER: setOver(g, 0x80 | KS_OVER, KM_SAFFRON); nudge(CQ_MEND, 10); nudge(CQ_TONGUE, 10); break;
                default: nudge(CQ_HANDS, 15); nudge(CQ_LORE, 10); break;
            }
            break;
        case G_SETTLE: {
            g->flags |= GF_SETTLED;
            char fn[12]; firstName(L->s.fol.name, fn, sizeof fn);
            if (i >= 0) { Actor& a = L->actors[i]; a.follows = false; a.site = -1; a.homeX = a.x; a.homeY = a.y; }
            memset(&L->s.fol, 0, sizeof L->s.fol);
            noteLong("%s STAYS", fn);
            s_prof.on = false;
            break;
        }
        default: break;
    }
    if (g->beat < 255) g->beat++;
    if (gk != G_SETTLE) {
        if (i >= 0) companionApplyLook(L->actors[i], id);
        companionRefresh();
        hx::swell();
    }
    dirty();
}

}   // namespace rpg
}   // namespace mantis
