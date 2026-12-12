// Rogue Mantis: things. Everything you carry beyond the few named artifacts is rolled.
//
// A thing is a BASE (what it is: a dagger, a halberd, mail, a ring, a draught, a pelt), a MATERIAL (bronze, iron, steel,
// silver, bone, thornwood, dreamwood, moonglass...), a QUALITY (crude to dreamt) and sometimes an ENCHANTMENT, and every
// part of it does something: steel holds an edge, silver bites the hollows, moonglass gives light, dreamwood feeds a
// caster; a SWIFT blade strikes sooner, a THIRSTING one drinks, a cloak OF THE FOX hides you. Its name is assembled from
// the same parts ("A FINE SILVER LONGSWORD OF THE HOLLOW-BANE"), and so is its price.
//
// Where things come from: ruins and hoards keep gear and relics; raiders drop what they carried; beasts give pelts and
// horn; a land's elite leaves something masterful; folk and merchants buy your goods. The bag holds twelve.
#include "rpg_int.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

namespace mantis {
namespace rpg {

struct BaseDef { char name[12]; uint8_t kind, skill; float reach, interval, dmin, dmax; uint8_t armor; uint16_t price; uint8_t shot; };
//                    name          kind         skill           reach interval dmin dmax armor price shot
static const BaseDef BASES[GB_N] = {
    {"",            0,            0,              0,    0,    0,  0,  0,  0,  0},
    {"DAGGER",      IK_WEAPON,    SK_BLADE,       1.5f, 0.9f, 2,  5,  0,  14, 0},
    {"SHORTSWORD",  IK_WEAPON,    SK_BLADE,       1.8f, 1.1f, 3,  7,  0,  26, 0},
    {"LONGSWORD",   IK_WEAPON,    SK_BLADE,       2.2f, 1.3f, 5,  10, 0,  48, 0},
    {"AXE",         IK_WEAPON,    SK_BLADE,       1.9f, 1.35f, 5, 11, 0,  34, 0},
    {"MACE",        IK_WEAPON,    SK_BLUNT,       1.9f, 1.3f, 5,  9,  0,  30, 0},
    {"WARHAMMER",   IK_WEAPON,    SK_BLUNT,       2.1f, 1.7f, 8,  15, 0,  56, 0},
    {"SPEAR",       IK_WEAPON,    SK_BLADE,       2.8f, 1.35f, 4, 9,  0,  28, 0},
    {"HALBERD",     IK_WEAPON,    SK_BLUNT,       3.0f, 1.7f, 7,  14, 0,  60, 0},
    {"SHORTBOW",    IK_WEAPON,    SK_MARKSMAN,    16.f, 1.3f, 3,  7,  0,  30, 1},
    {"LONGBOW",     IK_WEAPON,    SK_MARKSMAN,    22.f, 1.7f, 5,  11, 0,  58, 1},
    {"STAFF",       IK_WEAPON,    SK_DESTRUCTION, 12.f, 1.5f, 4,  8,  0,  40, 2},
    {"WAND",        IK_WEAPON,    SK_DESTRUCTION, 10.f, 1.0f, 2,  6,  0,  44, 2},
    {"GAMBESON",    IK_ARMOR,     SK_ARMOR,       0,    0,    0,  0,  1,  16, 0},
    {"JERKIN",      IK_ARMOR,     SK_ARMOR,       0,    0,    0,  0,  2,  26, 0},
    {"BRIGANDINE",  IK_ARMOR,     SK_ARMOR,       0,    0,    0,  0,  3,  44, 0},
    {"MAIL",        IK_ARMOR,     SK_ARMOR,       0,    0,    0,  0,  4,  70, 0},
    {"SCALE",       IK_ARMOR,     SK_ARMOR,       0,    0,    0,  0,  5,  90, 0},
    {"PLATE",       IK_ARMOR,     SK_ARMOR,       0,    0,    0,  0,  7,  150, 0},
    {"RING",        IK_CHARM,     SK_MYSTICISM,   0,    0,    0,  0,  0,  40, 0},
    {"AMULET",      IK_CHARM,     SK_MYSTICISM,   0,    0,    0,  0,  0,  46, 0},
    {"TALISMAN",    IK_CHARM,     SK_OMENS,       0,    0,    0,  0,  0,  30, 0},
    {"DRAUGHT",     IK_DRAUGHT,   SK_ALCHEMY,     0,    0,    0,  0,  0,  12, 0},
    {"RATION",      IK_DRAUGHT,   SK_ALCHEMY,     0,    0,    0,  0,  0,  4,  0},
    {"PELT",        IK_GOODS,     SK_BEASTLORE,   0,    0,    0,  0,  0,  10, 0},
    {"HORN",        IK_GOODS,     SK_BEASTLORE,   0,    0,    0,  0,  0,  14, 0},
    {"HERBS",       IK_GOODS,     SK_ALCHEMY,     0,    0,    0,  0,  0,  8,  0},
    {"GEM",         IK_GOODS,     SK_MERCANTILE,  0,    0,    0,  0,  0,  40, 0},
    {"RELIC",       IK_GOODS,     SK_OMENS,       0,    0,    0,  0,  0,  30, 0},
};
struct MatDef2 { char name[10]; float dmg, armor, speed, value; uint8_t good; };   // good: what kinds it suits (1 weapon, 2 armour, 4 charm, 8 staff)
static const MatDef2 GMATS[GM_N] = {
    {"",          1.f,  0.f, 1.f,  1.f, 15},
    {"BRONZE",    0.9f, 0.f, 1.f,  0.8f, 3},
    {"IRON",      1.f,  0.f, 1.f,  1.f, 3},
    {"STEEL",     1.15f, 1.f, 1.f, 1.6f, 3},
    {"SILVER",    1.05f, 0.f, 1.f, 2.4f, 5},
    {"BONE",      0.95f, 0.f, 0.92f, 0.9f, 13},
    {"THORNWOOD", 1.05f, 0.f, 0.95f, 1.3f, 9},
    {"DREAMWOOD", 1.f,  0.f, 0.9f, 2.6f, 12},
    {"MOONGLASS", 1.25f, 1.f, 0.95f, 4.f, 7},
    {"HIDE",      1.f,  0.f, 1.f,  0.9f, 2},
    {"QUILTED",   1.f,  0.f, 1.f,  0.8f, 2},
};
static const char QUALS[GQ_N][11] = {"CRUDE", "", "FINE", "MASTERWORK", "DREAMT"};
static const float QMUL[GQ_N] = {0.8f, 1.f, 1.15f, 1.35f, 1.6f};
static const char AFF_PRE[GA_N][10] = {"", "SWIFT", "BITING", "THIRSTING", "", "", "", "", "", "", ""};
static const char AFF_SUF[GA_N][20] = {"", "", "", "", "OF HOLLOWBANE", "OF THE HUNT", "OF EMBERS", "OF THE FOX", "OF WARDING", "OF THE WAYFARER", "OF STARLIGHT"};
static const char* const AFF_NOTE[GA_N] = {"", "STRIKES SOONER", "OFTEN STRIKES DEEP", "DRINKS WHAT IT CUTS", "BITES THE HOLLOWS", "BITES BEASTS", "SETS ALIGHT",
                                            "HIDES YOU", "TURNS BLOWS", "YOU TIRE LESS", "MAGICKA RETURNS"};

static uint32_t hh(uint32_t a, uint32_t b) { uint32_t h = a * 2654435761u ^ (b + 0x9E3779B9u + (a << 6) + (a >> 2)); h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12; return h; }

uint8_t gearKind(const Gear& g) { return g.base < GB_N ? BASES[g.base].kind : 0; }

void gearName(const Gear& g, char* out, int n) {
    if (!g.base) { if (n > 0) out[0] = 0; return; }
    const BaseDef& b = BASES[g.base];
    char q[14] = ""; if (g.qual != GQ_PLAIN && QUALS[g.qual][0]) snprintf(q, sizeof q, "%s ", QUALS[g.qual]);
    char m[12] = ""; if (g.mat && GMATS[g.mat].name[0] && b.kind != IK_DRAUGHT) snprintf(m, sizeof m, "%s ", GMATS[g.mat].name);
    if (b.kind == IK_DRAUGHT) {
        static const char DR[6][16] = {"HEALING", "MAGICKA", "STAMINA", "WARDING", "CLARITY", "COURAGE"};
        if (g.base == GB_RATION) { static const char FD[4][14] = {"BREAD", "SMOKED MEAT", "HONEY CAKE", "DRIED FRUIT"}; snprintf(out, n, "%s", FD[g.aff % 4]); return; }
        snprintf(out, n, "%sDRAUGHT OF %s", q, DR[g.aff % 6]);
        return;
    }
    if (b.kind == IK_GOODS) {
        static const char PL[6][10] = {"WOLF", "BOAR", "ELK", "LYNX", "BEAR", "HARE"};
        static const char GE[6][10] = {"GARNET", "AMBER", "JET", "OPAL", "MOONSTONE", "PEARL"};
        static const char RE[6][16] = {"BRONZE IDOL", "OLD COIN", "CARVED BONE", "RUNE-STONE", "SILVER BELL", "SEALED LETTER"};
        if (g.base == GB_PELT) snprintf(out, n, "%s PELT", PL[g.seed % 6u]);
        else if (g.base == GB_HORN) snprintf(out, n, "CURVED HORN");
        else if (g.base == GB_HERBS) snprintf(out, n, "BUNDLE OF HERBS");
        else if (g.base == GB_GEM) snprintf(out, n, "%s%s", q, GE[g.seed % 6u]);
        else snprintf(out, n, "%s", RE[g.seed % 6u]);
        return;
    }
    // the whole name if it's short enough to say; else the material goes unsaid, then the quality
    for (int pass = 0; pass < 3; pass++) {
        char buf[64];
        snprintf(buf, sizeof buf, "%s%s%s%s%s%s%s", AFF_PRE[g.aff][0] ? AFF_PRE[g.aff] : "", AFF_PRE[g.aff][0] ? " " : "", pass < 1 ? q : "", pass < 2 ? m : "", b.name,
                 AFF_SUF[g.aff][0] ? " " : "", AFF_SUF[g.aff]);
        if (strlen(buf) <= 33 || pass == 2) { snprintf(out, n, "%s", buf); return; }
    }
}
const char* gearNote(const Gear& g) {
    uint8_t k = gearKind(g);
    if (k == IK_DRAUGHT) {
        if (g.base == GB_RATION) return "EAT: A LITTLE HEALING, FULL BREATH";
        static const char* const DN[6] = {"DRINK: CLOSES WOUNDS", "DRINK: MAGICKA RETURNS", "DRINK: FULL BREATH", "DRINK: A SHIMMERING WARD", "DRINK: MAGICKA AND BREATH", "DRINK: A STEADY HEART"};
        return DN[g.aff % 6];
    }
    if (k == IK_GOODS) return "WORTH SOMETHING TO A TRADER";
    return g.aff < GA_N ? AFF_NOTE[g.aff] : "";
}

int gearValue(const Gear& g) {
    if (!g.base) return 0;
    float v = BASES[g.base].price * GMATS[g.mat].value * QMUL[g.qual] * (g.aff ? 1.5f : 1.f);
    return (int)(v + 0.5f);
}

// what a carried thing does as a weapon, as an ItemDef the fighting already understands
void gearItem(const Gear& g, ItemDef& d) {
    const BaseDef& b = BASES[g.base];
    const MatDef2& m = GMATS[g.mat];
    memset(&d, 0, sizeof d);
    gearName(g, d.name, sizeof d.name);
    d.kind = b.kind; d.skill = b.skill; d.reach = b.reach; d.shot = b.shot;
    d.interval = b.interval * m.speed * (g.aff == GA_SWIFT ? 0.85f : 1.f) * (g.qual >= GQ_MASTER ? 0.95f : 1.f);
    d.dmin = b.dmin * m.dmg * QMUL[g.qual]; d.dmax = b.dmax * m.dmg * QMUL[g.qual];
    d.armor = (uint8_t)(b.armor + (b.armor ? m.armor : 0.f) + (b.armor && g.qual >= GQ_MASTER ? 1 : 0));
    d.price = (uint16_t)gearValue(g);
    snprintf(d.note, sizeof d.note, "%s", gearNote(g));
}

// an enchantment's pull, wherever it's worn or held
float gearAffix(uint8_t aff) {
    float n = 0.f;
    const uint8_t slots[3] = {L->s.equipW, L->s.equipA, L->s.equipC};
    for (uint8_t slot : slots)
        if (slot >= 100 && slot - 100 < BAG_N) { const Gear& g = L->s.bag[slot - 100]; if (g.base && g.aff == aff) n += 1.f; }
    return n;
}

// ------------------------------------------------------------------------------------------------ rolling things
// tier: how deep or far or dangerous the source (0 roadside .. 4 a land's elite). what: 0 anything, 1 weapon, 2 armour,
// 3 charm, 4 consumable, 5 goods
Gear rollGear(uint32_t seed, int tier, int what) {
    Gear g; memset(&g, 0, sizeof g);
    uint32_t h = hh(seed, (uint32_t)tier * 31u + (uint32_t)what);
    if (!what) { uint32_t r = h % 100u; int t4 = tier * 4; what = (int)r < 30 + t4 ? 1 : (int)r < 48 + t4 * 2 ? 2 : (int)r < 56 + t4 * 3 ? 3 : (int)r < 82 ? 4 : 5; }
    h = hh(h, 7u);
    switch (what) {
        case 1: g.base = (uint8_t)(GB_DAGGER + h % (uint32_t)(GB_WAND - GB_DAGGER + 1)); break;
        case 2: { int top = 2 + tier; if (top > 5) top = 5; g.base = (uint8_t)(GB_GAMBESON + h % (uint32_t)(top + 1)); break; }
        case 3: g.base = (uint8_t)(GB_RING + h % 3u); break;
        case 4: g.base = (h & 3u) == 0 ? GB_RATION : GB_DRAUGHT; g.aff = (uint8_t)((h >> 4) % 6u); g.seed = 1; g.qual = (uint8_t)(GQ_PLAIN + (tier >= 2) + (tier >= 4)); if (g.base == GB_RATION) { g.qual = GQ_PLAIN; g.aff = (uint8_t)((h >> 4) % 4u); } return g;   // (aff: which draught; seed: how many)
        default: g.base = (uint8_t)(GB_PELT + h % 5u); g.seed = (uint16_t)(h >> 16); g.qual = (uint8_t)((h >> 8) % 3u); return g;
    }
    h = hh(h, 13u);
    // the material: what suits the thing, better ones deeper
    const BaseDef& b = BASES[g.base];
    uint8_t suit = b.kind == IK_WEAPON ? (b.shot == 2 ? 8 : 1) : b.kind == IK_ARMOR ? 2 : 4;
    for (int tries = 0; tries < 12; tries++) {
        uint32_t r = hh(h, (uint32_t)tries) % 100u + (uint32_t)tier * 6u; if (r > 99u) r = 99u - hh(h, 3u + tries) % 12u;
        int m = r < 30 ? GM_IRON : r < 45 ? GM_BRONZE : r < 58 ? GM_BONE : r < 70 ? GM_HIDE : r < 78 ? GM_QUILTED : r < 86 ? GM_STEEL : r < 91 ? GM_THORNWOOD :
                r < 95 ? GM_SILVER : r < 98 ? GM_DREAMWOOD : GM_MOONGLASS;
        if (tier >= 2 && (m == GM_BRONZE || m == GM_HIDE) && (r & 1u)) continue;
        if (GMATS[m].good & suit) { g.mat = (uint8_t)m; break; }
    }
    if (!g.mat) g.mat = b.kind == IK_ARMOR ? (g.base <= GB_JERKIN ? GM_QUILTED : GM_IRON) : b.shot == 2 ? GM_DREAMWOOD : b.shot == 1 ? GM_THORNWOOD : GM_IRON;
    if (b.kind == IK_ARMOR && g.base >= GB_MAIL && (g.mat == GM_HIDE || g.mat == GM_QUILTED || g.mat == GM_BONE)) g.mat = GM_IRON;
    if (b.kind == IK_ARMOR && g.base <= GB_JERKIN) g.mat = g.base == GB_GAMBESON ? GM_QUILTED : GM_HIDE;
    if (b.shot == 1 && g.mat != GM_THORNWOOD && g.mat != GM_BONE && g.mat != GM_DREAMWOOD) g.mat = GM_THORNWOOD;
    if (b.shot == 2 && g.mat != GM_DREAMWOOD && g.mat != GM_BONE && g.mat != GM_THORNWOOD && g.mat != GM_MOONGLASS) g.mat = GM_DREAMWOOD;
    // quality and enchantment rise with the danger of the source
    uint32_t q = hh(h, 99u) % 100u;
    int qi = (int)q; int qt = qi < 18 - tier * 4 ? GQ_CRUDE : qi < 70 - tier * 10 ? GQ_PLAIN : qi < 92 - tier * 6 ? GQ_FINE : qi < 99 ? GQ_MASTER : GQ_DREAMT;
    if (tier >= 4 && qt < GQ_MASTER) qt = GQ_MASTER;
    g.qual = (uint8_t)qt;
    if ((int)(hh(h, 55u) % 100u) < 12 + tier * 14) {
        static const uint8_t WA[7] = {GA_SWIFT, GA_BITING, GA_THIRST, GA_HOLLOWBANE, GA_HUNT, GA_EMBERS, GA_SWIFT};
        static const uint8_t AA[4] = {GA_WARDING, GA_FOX, GA_WAYFARER, GA_WARDING};
        static const uint8_t CA[4] = {GA_STARLIT, GA_WAYFARER, GA_FOX, GA_WARDING};
        uint32_t a = hh(h, 77u);
        g.aff = b.kind == IK_WEAPON ? WA[a % 7u] : b.kind == IK_ARMOR ? AA[a % 4u] : CA[a % 4u];
    } else if (b.kind == IK_CHARM) g.aff = GA_STARLIT;
    g.seed = (uint16_t)(h >> 16);
    return g;
}

bool bagAdd(const Gear& g, bool announce) {
    if (!g.base) return false;
    Save& s = L->s;
    if (gearKind(g) == IK_DRAUGHT)                                  // draughts and food stack
        for (int i = 0; i < BAG_N; i++) if (s.bag[i].base == g.base && s.bag[i].aff == g.aff && s.bag[i].qual == g.qual) { s.bag[i].seed = (uint16_t)(s.bag[i].seed + (g.seed ? g.seed : 1)); if (announce) { char n[40]; gearName(g, n, sizeof n); note("+ %.48s", n); } dirty(); return true; }
    for (int i = 0; i < BAG_N; i++) {
        if (s.bag[i].base) continue;
        s.bag[i] = g;
        if (announce) { char n[40]; gearName(g, n, sizeof n); note("+ %.48s", n); }
        dirty();
        return true;
    }
    if (announce) note("YOUR BAG IS FULL");
    return false;
}

// use what's in a slot: wear it, wield it, drink it, eat it
void bagUse(int i) {
    Save& s = L->s;
    if (i < 0 || i >= BAG_N || !s.bag[i].base) return;
    Gear& g = s.bag[i];
    uint8_t k = gearKind(g);
    uint8_t ref = (uint8_t)(100 + i);
    if (k == IK_WEAPON || k == IK_ARMOR || k == IK_CHARM) {
        uint8_t& slot = k == IK_WEAPON ? s.equipW : k == IK_ARMOR ? s.equipA : s.equipC;
        if (slot == ref) { slot = k == IK_WEAPON ? IT_FISTS : 255; dirty(); return; }
        slot = ref;
        char n[40]; gearName(g, n, sizeof n);
        const char* how = k == IK_WEAPON ? "IN HAND" : k == IK_ARMOR ? "WORN" : "AT YOUR NECK";
        if (g.aff) note("%s: %.40s", how, gearNote(g)); else note("%s: %.40s", how, n);
    }
    else if (k == IK_DRAUGHT) {
        float alch = 1.f + mastery(SK_ALCHEMY) * 0.15f;
        if (g.base == GB_RATION) { healPlayer(10.f * alch); s.stamina = staminaMax(); note("YOU EAT"); }
        else switch (g.aff % 6) {
            case 0: healPlayer(30.f * alch * QMUL[g.qual]); note("WARMTH, AND THE HURT GOES"); break;
            case 1: s.magicka = fminf(magickaMax(), s.magicka + 30.f * alch); note("YOUR HANDS PRICKLE"); break;
            case 2: s.stamina = staminaMax(); note("YOU COULD RUN ALL NIGHT"); break;
            case 3: s.wardT = 40.f * alch; note("A SHIMMER SETTLES ON YOUR SKIN"); break;
            case 4: s.magicka = fminf(magickaMax(), s.magicka + 15.f * alch); s.stamina = fminf(staminaMax(), s.stamina + 30.f); note("THE WORLD GOES SHARP AND CLEAR"); break;
            default: healPlayer(10.f); note("YOUR HEART STEADIES"); break;
        }
        practice(SK_ALCHEMY, 2.f);
        if (g.seed > 1) g.seed--; else memset(&g, 0, sizeof g);
    } else note("THAT'S FOR SELLING");
    dirty();
}

int bagCount() { int n = 0; for (int i = 0; i < BAG_N; i++) if (L->s.bag[i].base) n++; return n; }

static void unequip(int i) {
    Save& s = L->s; uint8_t ref = (uint8_t)(BAG_REF + i);
    if (s.equipW == ref) s.equipW = IT_FISTS;
    if (s.equipA == ref) s.equipA = 255;
    if (s.equipC == ref) s.equipC = 255;
}
void bagDrop(int i) {
    if (i < 0 || i >= BAG_N || !L->s.bag[i].base) return;
    unequip(i);
    memset(&L->s.bag[i], 0, sizeof L->s.bag[i]);
    dirty();
}
// what a buyer gives for one thing (a stack of draughts sells whole)
static int sellPrice(const Gear& g) {
    float k = 0.35f + attr(AT_PER) * 0.003f + mastery(SK_MERCANTILE) * 0.05f + (gearKind(g) == IK_GOODS ? 0.25f : 0.f);
    k *= companionSellBonus();                                   // (a merchant or a fence beside you, haggling)
    return (int)(gearValue(g) * k * (gearKind(g) == IK_DRAUGHT ? (g.seed ? g.seed : 1) : 1) + 0.5f);
}
int bagSell(int i) {
    if (i < 0 || i >= BAG_N || !L->s.bag[i].base) return 0;
    int p = sellPrice(L->s.bag[i]); if (p < 1) p = 1;
    bagDrop(i);
    gainGlimmer(p, "SOLD");
    practice(SK_MERCANTILE, 1.f + p * 0.05f);
    return p;
}
int bagPrice(int i) { return (i >= 0 && i < BAG_N && L->s.bag[i].base) ? (sellPrice(L->s.bag[i]) > 0 ? sellPrice(L->s.bag[i]) : 1) : 0; }

// what the world leaves you: a chance (in percent) of a rolled thing of this tier
void lootDrop(uint32_t seed, int tier, int what, int chance) {
    if ((int)(hh(seed, 0x700Fu) % 100u) >= chance) return;
    bagAdd(rollGear(seed, tier, what), true);
}
// the material of what's in hand or worn (for the hollows' silver-fear)
uint8_t gearMat(uint8_t ref) { return (ref >= BAG_REF && ref - BAG_REF < BAG_N) ? L->s.bag[ref - BAG_REF].mat : 0; }

// sell every trade good you carry to someone who buys
int bagSellGoods() {
    Save& s = L->s;
    int total = 0;
    for (int i = 0; i < BAG_N; i++) {
        if (!s.bag[i].base || gearKind(s.bag[i]) != IK_GOODS) continue;
        total += sellPrice(s.bag[i]);
        memset(&s.bag[i], 0, sizeof s.bag[i]);
    }
    if (total) { gainGlimmer(total, "SOLD"); practice(SK_MERCANTILE, 2.f + total * 0.05f); dirty(); }
    return total;
}

}   // namespace rpg
}   // namespace mantis
