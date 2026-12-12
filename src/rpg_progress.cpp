// Rogue Mantis: the progression engine. You become what you do.
//
// Seven attributes, seventeen skills each governed by one. Skills rise by use; each rise also counts toward its
// governing attribute. After ten rises you are ready to level: sleep, and the dream shows every attribute with the
// bonus your recent life earned it (Oblivion's multipliers: +1 for none, up to +5 for ten or more governed rises);
// you choose three. At 25 / 50 / 75 / 100 a skill reaches a new mastery and its perk takes hold. Health, stamina and
// magicka come from the attributes. Spells are data rows: school, cost, magnitude, what they act on.
#include "rpg_int.h"
#include <string.h>
#include "universe.h"
#include "render.h"
#include "haptics.h"
#include "audio.h"
#include <math.h>
#include <stdio.h>

namespace mantis {
namespace rpg {

const AttrDef ATTRS[AT_N] = {{"STRENGTH", "STR"}, {"ENDURANCE", "END"}, {"AGILITY", "AGI"}, {"INTELLECT", "INT"},
                             {"WILLPOWER", "WIL"}, {"PERSONALITY", "PER"}, {"LUCK", "LUK"}};

const SkillDef SKILLS[SK_N] = {
    {"BLADE",       AT_STR, "SWORD",        "KEEN",          "THE BLADE SITS EASIER IN YOUR HAND"},
    {"BLUNT",       AT_STR, "MAUL",         "HEAVY-HANDED",  "YOUR BLOWS LAND LIKE DOORS SHUTTING"},
    {"ARMOUR",      AT_END, "SHIELD",       "IRON-HIDED",    "BLOWS GLANCE OFF YOU NOW"},
    {"ATHLETICS",   AT_END, "WAYFARER",     "ROAD-WORN",     "YOUR LEGS KNOW THE LONG ROAD"},
    {"MARKSMAN",    AT_AGI, "ARCHER",       "STEADY-EYED",   "YOUR AIM FINDS ITS MARK SOONER"},
    {"STEALTH",     AT_AGI, "SHADOW",       "QUIET",         "YOUR STEP MAKES LESS OF ITSELF"},
    {"ANGLING",     AT_AGI, "ANGLER",       "RIVER-WISE",    "THE LINE FEELS SURER"},
    {"ENTOMOLOGY",  AT_INT, "MOTHCATCHER",  "BRIGHT-HANDED", "SMALL WINGS NO LONGER ESCAPE YOU"},
    {"CARTOGRAPHY", AT_INT, "MAPMAKER",     "FAR-SEEING",    "YOUR MAPS HOLD THEIR SHAPE"},
    {"ALCHEMY",     AT_INT, "ALCHEMIST",    "CUNNING",       "YOU SEE WHAT THINGS ARE MADE OF"},
    {"DESTRUCTION", AT_WIL, "BATTLEMAGE",   "MOTH-LIT",      "THE DREAM BURNS AT YOUR WORD"},
    {"RESTORATION", AT_WIL, "HEALER",       "GENTLE-HANDED", "WOUNDS LISTEN WHEN YOU SPEAK"},
    {"MYSTICISM",   AT_WIL, "MYSTIC",       "DREAM-WISE",    "THE DREAM BENDS A LITTLE FOR YOU"},
    {"SPEECH",      AT_PER, "SILVERTONGUE", "SWEET-WORDED",  "YOUR WORDS COME EASIER"},
    {"MERCANTILE",  AT_PER, "TRADER",       "SHREWD",        "YOU SEE THE TRUE PRICE OF THINGS"},
    {"BEASTLORE",   AT_PER, "BEASTFRIEND",  "GENTLE",        "THE WILD THINGS TRUST YOU MORE"},
    {"OMENS",       AT_LUK, "SEER",         "STAR-TOUCHED",  "THE SKY SPEAKS AND YOU LISTEN"},
};

const char* const TIER_NAMES[5] = {"NOVICE", "APPRENTICE", "JOURNEYMAN", "EXPERT", "MASTER"};

const MasteryDef MASTERY[SK_N][4] = {
    {{"BLADE APPRENTICE", "BLADES BITE 15% DEEPER"}, {"BLADE JOURNEYMAN", "SWINGS COST LESS STAMINA"}, {"BLADE EXPERT", "A CRITICAL CUT STAGGERS"}, {"BLADE MASTER", "BLADES BITE 40% DEEPER"}},
    {{"BLUNT APPRENTICE", "HEAVY BLOWS 15% HARDER"}, {"BLUNT JOURNEYMAN", "BLOWS CRACK ARMOUR"}, {"BLUNT EXPERT", "A HEAVY BLOW STAGGERS"}, {"BLUNT MASTER", "HEAVY BLOWS 40% HARDER"}},
    {{"ARMOUR APPRENTICE", "ARMOUR SOAKS 1 MORE"}, {"ARMOUR JOURNEYMAN", "ARMOUR SOAKS 2 MORE"}, {"ARMOUR EXPERT", "HEAVY ARMOUR DOESN'T SLOW YOU"}, {"ARMOUR MASTER", "ARMOUR SOAKS 4 MORE"}},
    {{"ATHLETICS APPRENTICE", "STAMINA RETURNS FASTER"}, {"ATHLETICS JOURNEYMAN", "A LONGER STRIDE"}, {"ATHLETICS EXPERT", "STAMINA RETURNS FASTER STILL"}, {"ATHLETICS MASTER", "YOU NEVER TIRE ON A ROAD"}},
    {{"MARKSMAN APPRENTICE", "SHOTS FLY 15% FARTHER"}, {"MARKSMAN JOURNEYMAN", "SHOTS FLY TRUER"}, {"MARKSMAN EXPERT", "A FOE HIT AT RANGE STUMBLES"}, {"MARKSMAN MASTER", "SHOTS BITE 40% DEEPER"}},
    {{"STEALTH APPRENTICE", "FOES NOTICE YOU LATER"}, {"STEALTH JOURNEYMAN", "A FIRST BLOW UNSEEN CUTS DOUBLE"}, {"STEALTH EXPERT", "CUTPURSES MISS YOU"}, {"STEALTH MASTER", "NIGHT HIDES YOU"}},
    {{"ANGLING APPRENTICE", "FISH BITE SOONER"}, {"ANGLING JOURNEYMAN", "EACH FISH MENDS YOU"}, {"ANGLING EXPERT", "RARE FISH RISE MORE"}, {"ANGLING MASTER", "EACH FISH PAYS GLIMMER"}},
    {{"ENTOMOLOGY APPRENTICE", "BUGS ARE EASIER TO TAP"}, {"ENTOMOLOGY JOURNEYMAN", "EACH BUG PAYS A GLIMMER"}, {"ENTOMOLOGY EXPERT", "MOTHS COME TO YOU AT NIGHT"}, {"ENTOMOLOGY MASTER", "BUGS MEND YOU"}},
    {{"CARTOGRAPHY APPRENTICE", "RUMOURS ARE 30% SHARPER"}, {"CARTOGRAPHY JOURNEYMAN", "YOU SENSE PLACES NEARBY"}, {"CARTOGRAPHY EXPERT", "RUMOURS ARE EXACT"}, {"CARTOGRAPHY MASTER", "THE FERRY IS HALF PRICE"}},
    {{"ALCHEMY APPRENTICE", "DRAUGHTS MEND MORE"}, {"ALCHEMY JOURNEYMAN", "FOOD MENDS DOUBLE"}, {"ALCHEMY EXPERT", "DRAUGHTS RESTORE MAGICKA"}, {"ALCHEMY MASTER", "DRAUGHTS MEND FULLY"}},
    {{"DESTRUCTION APPRENTICE", "BOLTS 15% STRONGER"}, {"DESTRUCTION JOURNEYMAN", "BOLTS COST LESS"}, {"DESTRUCTION EXPERT", "EMBERS SPREAD"}, {"DESTRUCTION MASTER", "BOLTS 40% STRONGER"}},
    {{"RESTORATION APPRENTICE", "MENDING 20% STRONGER"}, {"RESTORATION JOURNEYMAN", "WOUNDS CLOSE OF THEMSELVES"}, {"RESTORATION EXPERT", "WARDS LAST LONGER"}, {"RESTORATION MASTER", "MENDING COSTS HALF"}},
    {{"MYSTICISM APPRENTICE", "CALM HOLDS LONGER"}, {"MYSTICISM JOURNEYMAN", "REVEAL FINDS TWO PLACES"}, {"MYSTICISM EXPERT", "THE PALE STAG KNOWS YOU"}, {"MYSTICISM MASTER", "MAGICKA RETURNS FASTER"}},
    {{"SPEECH APPRENTICE", "A WORD SOFTENS THE GRUFF"}, {"SPEECH JOURNEYMAN", "ROGUES HEED YOU MORE"}, {"SPEECH EXPERT", "ERRANDS PAY 20% MORE"}, {"SPEECH MASTER", "NO ONE REFUSES TO HEAR YOU"}},
    {{"MERCANTILE APPRENTICE", "PRICES 10% KINDER"}, {"MERCANTILE JOURNEYMAN", "TRADERS KEEP BETTER STOCK"}, {"MERCANTILE EXPERT", "PRICES 25% KINDER"}, {"MERCANTILE MASTER", "THE INN IS FREE"}},
    {{"BEASTLORE APPRENTICE", "DEER LINGER NEAR YOU"}, {"BEASTLORE JOURNEYMAN", "WOLVES ARE SLOW TO ANGER"}, {"BEASTLORE EXPERT", "BEASTS FLEE LATER"}, {"BEASTLORE MASTER", "WOLVES WILL NOT HUNT YOU"}},
    {{"OMENS APPRENTICE", "LUCK LEANS YOUR WAY"}, {"OMENS JOURNEYMAN", "THE SKY SHOWS MORE OFTEN"}, {"OMENS EXPERT", "A LUCKY BLOW CUTS TRIPLE"}, {"OMENS MASTER", "YOUR GLIMMER WAITS TWO FALLS"}},
};

//                   name          school          cost mag kind range note
const SpellDef SPELLS[SP_N] = {
    {"MOTH BOLT",  SK_DESTRUCTION, 12, 8,  0, 14.f, "A MOTH OF LIGHT FLUNG AT A FOE"},
    {"EMBER",      SK_DESTRUCTION, 18, 5,  0, 10.f, "IT KEEPS BURNING A WHILE"},
    {"FROST SEED", SK_DESTRUCTION, 16, 6,  0, 12.f, "IT SLOWS WHAT IT STRIKES"},
    {"MEND",       SK_RESTORATION, 15, 18, 1, 0.f,  "CLOSES WOUNDS"},
    {"WARD",       SK_RESTORATION, 20, 4,  1, 0.f,  "ARMOUR OF THE DREAM, A WHILE"},
    {"LANTERN",    SK_MYSTICISM,   8,  0,  1, 0.f,  "A LIGHT THAT FOLLOWS YOU"},
    {"CALM",       SK_MYSTICISM,   22, 20, 0, 12.f, "A FOE FORGETS ITS ANGER"},
    {"REVEAL",     SK_MYSTICISM,   25, 0,  3, 0.f,  "THE NEAREST HIDDEN PLACE, MARKED"},
};

//                 name             kind        skill            reach  int   dmin dmax arm price shot note
const ItemDef ITEMS[IT_N] = {
    {"BARE HANDS",    IK_WEAPON, SK_BLUNT,       2.4f, 0.8f, 1, 2,  0, 0,   0, "NOTHING BUT KNUCKLES"},
    {"BONE KNIFE",    IK_WEAPON, SK_BLADE,       2.7f, 0.6f, 2, 4,  0, 18,  0, "QUICK AND MEAN"},
    {"THORN BLADE",   IK_WEAPON, SK_BLADE,       3.0f, 0.9f, 4, 7,  0, 60,  0, "GROWN, NOT FORGED"},
    {"KNIGHT'S SWORD",IK_WEAPON, SK_BLADE,       3.3f, 1.1f, 6, 11, 0, 0,   0, "IT REMEMBERS A NAME"},
    {"SLING",         IK_WEAPON, SK_MARKSMAN,   11.f,  1.4f, 2, 5,  0, 22,  1, "A STONE AND A FLICK"},
    {"ASH BOW",       IK_WEAPON, SK_MARKSMAN,   17.f,  1.6f, 4, 8,  0, 85,  2, "PATIENT DEATH"},
    {"ASH STAFF",     IK_WEAPON, SK_DESTRUCTION, 9.f,  1.3f, 3, 6,  0, 40,  3, "LOOSES A MOTH OF LIGHT"},
    {"MOTH STAFF",    IK_WEAPON, SK_DESTRUCTION,13.f,  1.2f, 5, 10, 0, 0,   3, "WREN'S OWN"},
    {"TRAVEL COAT",   IK_ARMOR,  SK_ARMOR,       0, 0, 0, 0,        1, 0,   0, "WORN AT THE ELBOWS"},
    {"BOILED LEATHER",IK_ARMOR,  SK_ARMOR,       0, 0, 0, 0,        3, 45,  0, "STIFF, SMELLS OF SMOKE"},
    {"SCALE COAT",    IK_ARMOR,  SK_ARMOR,       0, 0, 0, 0,        5, 120, 0, "EVERY SCALE A SMALL PROMISE"},
    {"DREAMPLATE",    IK_ARMOR,  SK_ARMOR,       0, 0, 0, 0,        8, 0,   0, "IT WEIGHS WHAT YOU BELIEVE"},
    {"HARE'S FOOT",   IK_CHARM,  SK_OMENS,       0, 0, 0, 0,        0, 30,  0, "LUCK, THEY SAY"},
    {"RIVER STONE",   IK_CHARM,  SK_ANGLING,     0, 0, 0, 0,        0, 30,  0, "WARM WHEN FISH ARE NEAR"},
    {"MOTH LAMP",     IK_CHARM,  SK_MYSTICISM,   0, 0, 0, 0,        0, 0,   0, "THE CHOIR'S LAST SONG, KEPT"},
    {"ORRIN'S MAPCASE",IK_CHARM, SK_CARTOGRAPHY, 0, 0, 0, 0,        0, 0,   0, "RUMOURS WRITE THEMSELVES TRUER"},
    {"HONEY DRAUGHT", IK_DRAUGHT,SK_ALCHEMY,     0, 0, 0, 0,        0, 12,  0, "MENDS 25"},
    {"SMOKED FISH",   IK_DRAUGHT,SK_ALCHEMY,     0, 0, 0, 0,        0, 6,   0, "MENDS 12"},
};

// ------------------------------------------------------------------------------------------------ you
void charNew() {
    Save& s = L->s;
    s.level = 1; s.rises = 0;
    for (int i = 0; i < AT_N; i++) { s.attr[i] = 40; s.attrRises[i] = 0; }
    s.attr[AT_LUK] = 50;
    for (int i = 0; i < SK_N; i++) { s.skill[i] = 5; s.xp[i] = 0; }
    s.glimmer = 10;
    s.owned = (1u << IT_FISTS) | (1u << IT_KNIFE) | (1u << IT_COAT);
    s.equipW = IT_KNIFE; s.equipA = IT_COAT; s.equipC = 255;
    s.draughts[0] = 1; s.draughts[1] = 0;
    s.spells = 1u << SP_MEND;                      // everyone knows how to bind a wound
    s.hp = hpMax(); s.stamina = staminaMax(); s.magicka = magickaMax();
    for (int i = 0; i < FA_N; i++) s.rep[i] = 0;
}
int skillLv(uint8_t sk) { return L->s.skill[sk]; }
int mastery(uint8_t sk) { int v = L->s.skill[sk] / 25; return v > 4 ? 4 : v; }
int attr(uint8_t a) { return L->s.attr[a]; }
int level() { return L->s.level; }
float hpMax() { return 20.f + attr(AT_END) * 0.5f + attr(AT_STR) * 0.1f + (L->s.level - 1) * (2.f + attr(AT_END) / 25.f); }
float staminaMax() { return (attr(AT_END) + attr(AT_AGI) + attr(AT_WIL)) * 0.5f; }
float magickaMax() { return attr(AT_INT) * 1.0f + attr(AT_WIL) * 0.25f + (L->s.equipC == IT_MOTHLAMP ? 15.f : 0.f); }
float luck() {
    float l = 0.05f + (attr(AT_LUK) - 50) / 200.f + skillLv(SK_OMENS) / 300.f + (mastery(SK_OMENS) >= 1 ? 0.06f : 0.f) + (L->s.equipC == IT_HAREFOOT ? 0.08f : 0.f);
    return l < 0.f ? 0.f : l > 0.6f ? 0.6f : l;
}
const ItemDef& weapon() {
    uint8_t w = L->s.equipW;
    if (w >= BAG_REF && w - BAG_REF < BAG_N && gearKind(L->s.bag[w - BAG_REF]) == IK_WEAPON) {
        static ItemDef d; static Gear last = {0, 0, 0, 0, 0};
        const Gear& g = L->s.bag[w - BAG_REF];
        if (memcmp(&g, &last, sizeof g)) { gearItem(g, d); last = g; }
        return d;
    }
    return ITEMS[w < IT_N ? w : IT_FISTS];
}
static int armorOfWorn() {
    uint8_t a = L->s.equipA;
    if (a >= BAG_REF && a - BAG_REF < BAG_N && gearKind(L->s.bag[a - BAG_REF]) == IK_ARMOR) { ItemDef d; gearItem(L->s.bag[a - BAG_REF], d); return d.armor; }
    return a < IT_N ? ITEMS[a].armor : 0;
}
int armorValue() {
    int m = mastery(SK_ARMOR);
    return armorOfWorn() + (int)(gearAffix(GA_WARDING) * 1.f) + (m >= 1 ? 1 : 0) + (m >= 2 ? 1 : 0) + (m >= 4 ? 2 : 0) + (L->s.wardT > 0.f ? 4 : 0);
}

void practice(uint8_t sk, float amount) {
    if (!L || sk >= SK_N) return;
    Save& s = L->s;
    if (s.skill[sk] >= 100) return;
    float need = 10.f + s.skill[sk] * 0.9f;
    float xp = s.xp[sk] / 10.f + amount * (0.85f + attr(SKILLS[sk].attr) / 270.f);   // a strong governing attribute learns faster
    if (xp >= need) {
        xp -= need;
        int before = mastery(sk);
        s.skill[sk]++;
        if (s.rises < 255) s.rises++;
        if (s.attrRises[SKILLS[sk].attr] < 255) s.attrRises[SKILLS[sk].attr]++;
        if (mastery(sk) > before) {
            const MasteryDef& m = MASTERY[sk][mastery(sk) - 1];
            note("%s: %s", m.name, m.note);
            hx::swell();
        } else note("%s", SKILLS[sk].rise);
        hx::fishTick(0.4f);
        if (s.rises == 10) note("YOU ARE READY TO DREAM");
        dirty();
    }
    if (xp > 6000.f) xp = 6000.f;
    s.xp[sk] = (uint16_t)(xp * 10.f);
}

const char* title(char* buf, int n) {
    int a = 0, b = -1;
    for (int i = 1; i < SK_N; i++) if (L->s.skill[i] > L->s.skill[a]) a = i;
    for (int i = 0; i < SK_N; i++) if (i != a && (b < 0 || L->s.skill[i] > L->s.skill[b])) b = i;
    if (L->s.skill[a] <= 6) snprintf(buf, n, "THE WANDERER");
    else snprintf(buf, n, "THE %s %s", SKILLS[b].adj, SKILLS[a].noun);
    return buf;
}

// ------------------------------------------------------------------------------------------------ spells
bool knowsSpell(uint8_t sp) { return sp < SP_N && ((L->s.spells >> sp) & 1u); }
void learnSpell(uint8_t sp) {
    if (sp >= SP_N || knowsSpell(sp)) return;
    L->s.spells |= 1u << sp;
    note("YOU LEARN %s", SPELLS[sp].name);
    hx::swell();
    dirty();
}
static float spellCost(uint8_t sp) {
    const SpellDef& d = SPELLS[sp];
    float c = d.cost * (1.f - skillLv(d.school) / 250.f);
    if (d.school == SK_DESTRUCTION && mastery(SK_DESTRUCTION) >= 2) c *= 0.8f;
    if (sp == SP_MEND && mastery(SK_RESTORATION) >= 4) c *= 0.5f;
    return c;
}
bool castSpell(uint8_t sp, int ti) {
    if (!knowsSpell(sp)) return false;
    const SpellDef& d = SPELLS[sp];
    float cost = spellCost(sp);
    if (L->s.magicka < cost) { note("NOT ENOUGH MAGICKA"); return false; }
    float power = 1.f + skillLv(d.school) / 100.f + (attr(AT_WIL) - 40) / 200.f;
    if (d.school == SK_DESTRUCTION) power *= mastery(SK_DESTRUCTION) >= 4 ? 1.4f : mastery(SK_DESTRUCTION) >= 1 ? 1.15f : 1.f;
    switch (d.kind) {
        case 0: {                                          // at a foe
            if (ti < 0 || ti >= MAX_ACTORS || !L->actors[ti].on) return false;
            Actor& a = L->actors[ti];
            if (distTo(a.x, a.y) > d.range) { note("TOO FAR FOR %s", d.name); return false; }
            L->s.magicka -= cost;
            if (sp == SP_CALM) {
                float resist = kindOf(a).hp / 3.f + level() * 2.f;
                if (d.mag * power * (mastery(SK_MYSTICISM) >= 1 ? 1.3f : 1.f) + luck() * 20.f > resist) {
                    a.calmT = 20.f * power; a.aggro = false;
                    if (L->combat == ti) L->combat = -1;
                    note("%s FORGETS ITS ANGER", a.name);
                } else note("%s SHRUGS IT OFF", a.name);
            } else {
                float dmg = d.mag * power * (0.8f + frand01((uint32_t)(L->t * 1000.f)) * 0.4f) - kindOf(a).armor * 0.3f;
                if (dmg < 1.f) dmg = 1.f;
                a.hp -= dmg; a.hurtT = 0.25f; a.aggro = true;
                if (sp == SP_EMBER) a.calmT = -4.f;           // (negative: burning a few seconds more)
                if (sp == SP_FROST) a.swingT = -1.2f;         // slowed
                if (L->combat < 0) L->combat = ti;
                actorAfterHit(ti);                                // (falls, flees, or the knight yields: the same as a blow)
            }
            break;
        }
        case 1:                                            // on yourself
            L->s.magicka -= cost;
            if (sp == SP_MEND) healPlayer(d.mag * power * (mastery(SK_RESTORATION) >= 1 ? 1.2f : 1.f));
            if (sp == SP_WARD) L->s.wardT = 30.f * (mastery(SK_RESTORATION) >= 3 ? 2.f : 1.f);
            if (sp == SP_LANTERN) renderSetFlashlight(true);
            break;
        case 3: {                                          // on the world
            L->s.magicka -= cost;
            char nm[22];
            static const uint8_t ANY[6] = {ST_SHRINE, ST_VILLAGE, ST_CAVE, ST_STONE, ST_RUIN, ST_TOWN};
            bool got = false;
            int tries = mastery(SK_MYSTICISM) >= 2 ? 2 : 1;
            for (int k = 0; k < 6 && tries > 0; k++)
                if (rumourOfKind(ANY[(k + L->s.walkedM) % 6u], 330.f, L->s.walkedM + k, nm, sizeof nm)) { note("THE DREAM SHOWS YOU %s", nm); got = true; tries--; }
            if (!got) note("NOTHING HIDDEN NEARBY");
            break;
        }
        default: break;
    }
    practice(d.school, 3.f + cost * 0.15f);
    sfxMoment(MOMENT_TEMPLE);
    hx::fishTick(0.4f);
    dirty();
    return true;
}

// ------------------------------------------------------------------------------------------------ gear and purse
void giveItem(uint8_t it) {
    if (it >= IT_N) return;
    if (ITEMS[it].kind == IK_DRAUGHT) { L->s.draughts[it == IT_HONEY ? 0 : 1]++; note("+1 %s", ITEMS[it].name); dirty(); return; }
    if (!((L->s.owned >> it) & 1u)) note("YOU HAVE %s", ITEMS[it].name);
    L->s.owned |= 1u << it;
    if (ITEMS[it].kind == IK_WEAPON && ITEMS[it].dmax > weapon().dmax) L->s.equipW = it;
    if (ITEMS[it].kind == IK_ARMOR && ITEMS[it].armor > armorOfWorn()) L->s.equipA = it;
    if (ITEMS[it].kind == IK_CHARM && L->s.equipC == 255) L->s.equipC = it;
    dirty();
}
void gainGlimmer(int n, const char* why) {
    if (n <= 0) return;
    L->s.glimmer += (uint32_t)n;
    if (why) note("+%d GLIMMER %s", n, why); else note("+%d GLIMMER", n);
    dirty();
}
bool spendGlimmer(int n) { if ((int)L->s.glimmer < n) return false; L->s.glimmer -= (uint32_t)n; dirty(); return true; }
int priceOf(uint8_t it) {
    int m = mastery(SK_MERCANTILE);
    float k = 1.15f - skillLv(SK_MERCANTILE) / 300.f - (attr(AT_PER) - 40) / 300.f - (m >= 3 ? 0.25f : m >= 1 ? 0.1f : 0.f);
    if (k < 0.45f) k = 0.45f;
    int p = (int)(ITEMS[it].price * k + 0.5f);
    return p < 1 ? 1 : p;
}
const char* conditionWord(float f) { return f > 0.95f ? "UNHURT" : f > 0.66f ? "GRAZED" : f > 0.4f ? "WOUNDED" : f > 0.18f ? "BLOODIED" : "FALTERING"; }

void healPlayer(float amt) { L->s.hp += amt; if (L->s.hp > hpMax()) L->s.hp = hpMax(); }
void hurtPlayer(float dmg, uint8_t fromKind) {
    (void)fromKind;
    float soak = armorValue() * 0.45f * (1.f + skillLv(SK_ARMOR) / 120.f);
    float d = dmg - soak;
    if (d < 1.f) d = 1.f;
    L->s.hp -= d;
    if (L->s.equipA != IT_COAT) practice(SK_ARMOR, 0.5f + d * 0.25f);
    L->hurtFlash = 1.f;
    hx::bump();
    sfxBump(BUMP_ROCK);
    if (L->s.hp <= 0.f) fallDown();
}

// ------------------------------------------------------------------------------------------------ falling, sleeping, the dream
// You fall: the glimmer you carried stays where you fell; you wake by the tower in a new world, carrying only what you
// knew. (Your shade keeps through one more fall if your omens are mastered.)
void fallDown() {
    Save& s = L->s;
    bool under = L->under != 0 || L->inside != 0;
    float fx = under ? L->entryX : s.px, fy = under ? L->entryY : s.py;   // a fall underground leaves your light at the mouth
    delveAbandon();
    interiorAbandon();
    if (s.shadeGlimmer > 0 && mastery(SK_OMENS) < 4) note("YOUR OLD GLIMMER IS LOST");
    s.shadeX = fx; s.shadeY = fy;
    s.shadeGlimmer = s.glimmer + (mastery(SK_OMENS) >= 4 ? s.shadeGlimmer : 0);
    s.glimmer = 0;
    s.hp = hpMax() * 0.6f; s.stamina = staminaMax(); s.magicka = magickaMax();
    L->combat = -1; L->target = -1;
    for (int i = 0; i < MAX_ACTORS; i++) if (L->actors[i].on) despawnActor(i);
    Dream& d = L->dream;
    memset(&d, 0, sizeof d);
    d.kind = 1;
    snprintf(d.line1, sizeof d.line1, "THE DREAM LETS GO OF YOU");
    snprintf(d.line2, sizeof d.line2, "YOU WAKE. THE HILLS HAVE MOVED IN THE NIGHT");
    L->ui = UI_DREAM;
    hx::heartbeat();
    sfxMoment(MOMENT_TEMPLE);
}

static int bonusFor(uint8_t a) { int r = L->s.attrRises[a]; return r == 0 ? 1 : r < 5 ? 2 : r < 8 ? 3 : r < 10 ? 4 : 5; }
void sleepAtHearth(float hx_, float hy_) {
    (void)hx_; (void)hy_;
    Save& s = L->s;
    Dream& d = L->dream;
    memset(&d, 0, sizeof d);
    d.kind = 0;
    if (s.rises >= 10) {
        snprintf(d.line1, sizeof d.line1, "YOU DREAM OF WHAT YOU HAVE BECOME");
        snprintf(d.line2, sizeof d.line2, "CHOOSE THREE TO WAKE STRONGER IN");
    } else {
        static const char* const IDLE[4] = {"YOU DREAM OF RIVERS RUNNING UPHILL", "YOU DREAM OF A DOOR IN A TREE",
                                            "YOU DREAM OF MOTHS SPELLING YOUR NAME", "YOU DREAM OF NOTHING YOU CAN KEEP"};
        snprintf(d.line1, sizeof d.line1, "%s", IDLE[(s.nights + s.worlds) & 3]);
        snprintf(d.line2, sizeof d.line2, "%d MORE RISES BEFORE YOU GROW", 10 - s.rises);
    }
    L->ui = UI_DREAM;
    L->combat = -1;
    sfxMoment(MOMENT_GOLDEN);
    hx::swell();
}
int dreamBonus(uint8_t a) { return bonusFor(a); }
void dreamPick(int i) {
    Dream& d = L->dream;
    if (d.kind != 0 || L->s.rises < 10 || i < 0 || i >= AT_N) return;
    uint8_t bit = (uint8_t)(1u << i);
    int n = 0; for (int k = 0; k < AT_N; k++) if (d.picked & (1u << k)) n++;
    if (d.picked & bit) d.picked &= (uint8_t)~bit;
    else if (n < 3) d.picked |= bit;
    hx::fishTick(0.2f);
}
void dreamWake() {
    Save& s = L->s;
    Dream& d = L->dream;
    if (d.kind == 0) {
        if (s.rises >= 10) {
            int n = 0; for (int k = 0; k < AT_N; k++) if (d.picked & (1u << k)) n++;
            if (n < 3) { note("CHOOSE THREE"); return; }
            for (int k = 0; k < AT_N; k++) if (d.picked & (1u << k)) { int v = s.attr[k] + bonusFor((uint8_t)k); s.attr[k] = (uint8_t)(v > 100 ? 100 : v); }
            s.level++;
            s.rises -= 10;
            for (int k = 0; k < AT_N; k++) s.attrRises[k] = 0;
            note("YOU WAKE AT LEVEL %d", s.level);
        }
        s.nights++;
        s.hp = hpMax(); s.stamina = staminaMax(); s.magicka = magickaMax();
        setTimeOfDay(0.27f, L->t, L->distance);          // you wake at dawn
        storyOnSleep(nullptr);
        companionRest();                                 // what the one with you did at the fire (or that they've had enough)
    } else if (d.kind == 1) {
        worldReseed();                                   // a new world around what you knew
    }
    L->ui = UI_NONE;
    hx::fishTick(0.3f);
    rpgSave();
}

void progressTick(float dt) {
    Save& s = L->s;
    float sm = staminaMax(), mm = magickaMax();
    float sreg = (4.f + attr(AT_END) / 20.f) * (mastery(SK_ATHLETICS) >= 3 ? 1.8f : mastery(SK_ATHLETICS) >= 1 ? 1.35f : 1.f);
    sreg *= 1.f + gearAffix(GA_WAYFARER) * 0.35f;
    if (companionHas(SV_CARRY)) sreg *= 1.3f;          // someone else carrying the heavy things
    if (L->combat >= 0) sreg *= 0.4f;
    s.stamina = fminf(sm, s.stamina + sreg * dt);
    s.magicka = fminf(mm, s.magicka + (0.4f + attr(AT_WIL) * 0.02f) * (mastery(SK_MYSTICISM) >= 4 ? 2.f : 1.f) * (1.f + gearAffix(GA_STARLIT) * 0.6f) * dt);
    if (s.wardT > 0.f) s.wardT -= dt;
    L->regenT += dt;
    if (L->regenT > 1.f) {
        L->regenT -= 1.f;
        if (L->combat < 0 && s.hp < hpMax()) healPlayer((0.15f + attr(AT_END) * 0.004f + level() * 0.02f) * (mastery(SK_RESTORATION) >= 2 ? 2.f : 1.f));
    }
}

}   // namespace rpg
}   // namespace mantis
