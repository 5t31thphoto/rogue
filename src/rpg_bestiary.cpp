// Rogue Mantis: the bestiary. Every world dreams its own animals.
//
// A species is rolled from (world seed, biome, niche): a BODY PLAN (four-footed, two-footed, winged, serpentine, many-
// legged, or a drifting wisp), a SIZE, PARTS (horns, antlers, spines, a mane, a crest, tusks, a club or a whip of a tail,
// extra eyes, a shell), MATERIALS from the land it lives in (rime and pale fur in the north, ash and dust in the
// canyons, salt and shell on the coast, moss and jewel-colours in the rainforest, ink and lantern-silk in the east...)
// and a NICHE that decides how it lives: GRAZERS keep their distance and bolt when you come close; HUNTERS run in packs
// and come for you; LURKERS wait until you're near; FLIERS wheel and dive; the FOLK are small sentient people of the wild
// who will talk if you're civil; and one ELITE per land is the thing the stories are about.
//
// Its name, its numbers, its look and the line the journal keeps about it all come from the same roll, so a THORN-BACKED
// BOAR is a boar with thorns on its back, hits like a boar, and lives where thorns grow. 8 lands x 6 niches = 48 species
// a world; a new world (a fall) has a new bestiary.
#include "rpg_int.h"
#include "paint.h"
#include "sculpt.h"
#include "kit.h"
#include "mem.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <stddef.h>

namespace mantis {
namespace rpg {
using namespace paint;

enum : uint8_t { BP_QUAD, BP_BIPED, BP_WINGED, BP_SERPENT, BP_INSECT, BP_WISP, BP_N };
// what a species is shaped like (from what it's called): its anatomy
enum : uint8_t { F_BOAR, F_DEER, F_GOAT, F_HARE, F_OX, F_CANID, F_CAT, F_TOAD, F_BIPED, F_BRUTE, F_FOLK, F_INSECT, F_SPIDER, F_SERPENT,
                 F_BAT, F_BIRD, F_MOTH, F_WISP, F_DRAKE, F_N };
static const uint8_t NOUN_FORM[6][6] = {
    {F_BOAR, F_DEER, F_GOAT, F_HARE, F_OX, F_DEER}, {F_CANID, F_CAT, F_CANID, F_BIPED, F_BIPED, F_INSECT}, {F_SERPENT, F_SPIDER, F_CAT, F_TOAD, F_SERPENT, F_TOAD},
    {F_BAT, F_MOTH, F_BIRD, F_WISP, F_BIRD, F_BIRD}, {F_FOLK, F_FOLK, F_FOLK, F_FOLK, F_FOLK, F_FOLK}, {F_DRAKE, F_BRUTE, F_SPIDER, F_OX, F_SERPENT, F_BOAR}};
enum : uint8_t { PT_HORNS = 1, PT_ANTLERS = 2, PT_SPINES = 4, PT_MANE = 8, PT_TUSKS = 16, PT_CLUB = 32, PT_EYES = 64, PT_SHELL = 128 };

struct Species {
    char name[20];
    char lore[64];
    uint8_t plan, niche, size, parts, land, pack, form, coat;
    uint8_t hide[3], belly[3], accent[3], eye[3];
    bool night;
    KindDef kind;
};
static Species* s_sp = nullptr;
static uint32_t s_spSeed = 0;

// the eight lands (by bearing from the first fire): their materials and their words
struct Land { char pre[6][8]; uint8_t hide[3][3], accent[3], eye[3]; };
static const Land LANDS[8] = {
    {{"LANTERN", "INK", "SILK", "PAPER", "PLUM", "TEMPLE"}, {{60, 50, 70}, {180, 60, 50}, {230, 225, 210}}, {240, 170, 60}, {255, 220, 120}},      // E: the lantern-lands
    {{"GLASS", "HOLLOW", "CAVE", "PALE", "DRIP", "BLIND"}, {{150, 150, 160}, {90, 100, 110}, {200, 200, 190}}, {120, 200, 220}, {170, 230, 255}},  // SE: karst
    {{"MOSS", "VINE", "JEWEL", "FROG", "RAIN", "ORCHID"}, {{50, 110, 60}, {40, 80, 130}, {180, 60, 120}}, {240, 200, 40}, {255, 240, 90}},          // S: rainforest
    {{"ASH", "DUST", "SUN", "RED", "BONE", "SCORCH"}, {{170, 90, 50}, {200, 160, 110}, {110, 70, 50}}, {230, 200, 150}, {255, 140, 40}},          // SW: canyons
    {{"SALT", "SHELL", "TIDE", "GULL", "WRACK", "BRINE"}, {{110, 130, 140}, {190, 180, 160}, {70, 90, 80}}, {240, 120, 100}, {200, 240, 255}},    // W: the coast
    {{"BARK", "GIANT", "RED", "FERN", "STUMP", "OLD"}, {{100, 60, 40}, {70, 80, 50}, {140, 100, 70}}, {200, 160, 90}, {230, 255, 140}},           // NW: redwoods
    {{"RIME", "FROST", "PALE", "SNOW", "WHITE", "WIND"}, {{220, 225, 230}, {150, 160, 175}, {90, 100, 120}}, {150, 200, 255}, {150, 220, 255}},   // N: tundra
    {{"THORN", "BRIAR", "MOSS", "DUSK", "BLOSSOM", "HOLLY"}, {{90, 70, 50}, {60, 70, 40}, {130, 110, 80}}, {190, 60, 70}, {255, 200, 80}}};      // NE: the grove

static const char* const NOUN[6][6] = {     // [niche][plan-ish]
    {"BOAR", "ELK", "GOAT", "HARE", "AUROCHS", "DEER"},            // grazers
    {"WOLF", "LYNX", "HOUND", "STALKER", "GHOUL", "MANTIS"},       // hunters
    {"ADDER", "SPIDER", "LURKER", "TOAD", "WYRM", "MAW"},          // lurkers
    {"BAT", "MOTH", "KITE", "WISP", "CROW", "HARPY"},              // fliers
    {"KIN", "FOLK", "IMPS", "GOBS", "PEOPLE", "TRIBE"},            // the folk
    {"DRAKE", "TITAN", "MOTHER", "KING", "HORROR", "BEHEMOTH"}};    // elites
static const char* const PART_WORD[8] = {"HORNED", "ANTLERED", "SPINED", "MANED", "TUSKED", "CLUB-TAILED", "MANY-EYED", "SHELLED"};
static const char* const LORE[6][4] = {
    {"IT BOLTS AT A SHADOW AND FORGIVES NOTHING.", "THE HERD KEEPS ONE AWAKE ALL NIGHT. YOU'LL NEVER GUESS WHICH.", "GOOD MEAT, IF YOU CAN CATCH IT.", "IT REMEMBERS FACES."},
    {"THEY HUNT IN SILENCE AND CALL ONLY WHEN IT'S OVER.", "IT CAN SMELL FEAR. IT CAN SMELL MOST THINGS.", "THE PACK PICKS THE SLOWEST. DON'T BE THE SLOWEST.", "IT PLAYS WITH WHAT IT CATCHES."},
    {"IT WAITS. IT HAS ALWAYS BEEN WAITING.", "YOU'LL SEE IT WHEN IT WANTS YOU TO.", "IT EATS ONLY WHAT IT HAS WATCHED SLEEP.", "IT IS PATIENT IN A WAY NOTHING ALIVE SHOULD BE."},
    {"IT WHEELS OVER THE DYING, AND OVER THE NEARLY DYING.", "IT SINGS AT DUSK. THE SONG IS ABOUT YOU.", "IT CANNOT LAND. NOBODY KNOWS WHY.", "IT STEALS SHINY THINGS AND EYES."},
    {"SMALL PEOPLE OF THE WILD. THEY TRADE IN RIDDLES AND BUTTONS.", "THEY WERE HERE FIRST. THEY WILL TELL YOU SO.", "THEY TALK TO THE DREAM. IT ANSWERS THEM MORE THAN US.", "CIVIL, IF YOU ARE. UNFORGETTING, IF YOU AREN'T."},
    {"THE STORIES ABOUT THIS LAND ARE ALL ABOUT IT.", "IT IS OLD ENOUGH TO HAVE A NAME. IT WILL NOT TELL YOU.", "WHERE IT SLEEPS, THE GROUND IS WARM FOR A YEAR.", "THE BRAVE GO TO SEE IT. THE BRAVE ARE FEWER EVERY SPRING."}};

static uint32_t hh(uint32_t a, uint32_t b) { uint32_t h = a * 2654435761u ^ (b + 0x9E3779B9u + (a << 6) + (a >> 2)); h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12; return h; }
static float fr(uint32_t h) { return (h & 0xFFFFu) / 65535.f; }

static void roll(Species& sp, uint32_t seed, int land, int niche) {
    memset(&sp, 0, sizeof sp);
    uint32_t h = hh(seed, (uint32_t)(land * 16 + niche));
    sp.land = (uint8_t)land; sp.niche = (uint8_t)niche;
    // what it is (its name's animal) decides its anatomy, and that its body plan
    int nounIdx = (int)((h >> 28) % 6u);
    sp.form = NOUN_FORM[niche][nounIdx];
    static const uint8_t PLAN_OF[F_N] = {BP_QUAD, BP_QUAD, BP_QUAD, BP_QUAD, BP_QUAD, BP_QUAD, BP_QUAD, BP_QUAD, BP_BIPED, BP_BIPED, BP_BIPED,
                                         BP_INSECT, BP_INSECT, BP_SERPENT, BP_WINGED, BP_WINGED, BP_WINGED, BP_WISP, BP_WINGED};
    sp.plan = PLAN_OF[sp.form];
    sp.coat = (uint8_t)((h >> 19) % 4u);                      // plain, dark back, stripes, spots
    sp.size = niche == 5 ? 3 : niche == 4 ? 0 : (uint8_t)(1 + (h >> 3) % 2u);
    if (niche == 0 && (h >> 5) % 4u == 0) sp.size = 0;                               // small grazers: hares and their kind
    uint8_t parts = 0;
    for (int k = 0; k < 8; k++) if (((h >> (8 + k * 2)) & 7u) == 0) parts |= (uint8_t)(1u << k);
    if (niche == 5) parts |= (uint8_t)(1u << ((h >> 4) % 8u));                        // elites always have something
    if (sp.plan == BP_WISP || sp.plan == BP_SERPENT) parts &= (uint8_t)~(PT_ANTLERS | PT_MANE | PT_TUSKS);
    if (sp.plan == BP_BIPED && niche == 4) parts &= (uint8_t)(PT_HORNS | PT_EYES);
    if (sp.form == F_OX) parts |= PT_HORNS;
    if (sp.form == F_DEER && ((h >> 9) & 1u)) parts |= PT_ANTLERS;
    if (sp.form == F_BOAR) parts |= PT_TUSKS;
    if (sp.form == F_DRAKE) parts |= PT_HORNS;
    sp.parts = parts;
    const Land& Ld = LANDS[land];
    const uint8_t* hide = Ld.hide[(h >> 7) % 3u];
    for (int c = 0; c < 3; c++) {
        sp.hide[c] = (uint8_t)fminf(255.f, hide[c] * (0.85f + 0.3f * fr(h >> c)));
        sp.belly[c] = (uint8_t)fminf(255.f, sp.hide[c] * 0.6f + 90.f);
        sp.accent[c] = Ld.accent[c]; sp.eye[c] = Ld.eye[c];
    }
    sp.night = niche == 2 || (niche == 1 && (h >> 21) & 1u) || sp.plan == BP_WISP;
    sp.pack = niche == 0 ? (uint8_t)(2 + (h >> 23) % 3u) : niche == 1 ? (uint8_t)(2 + (h >> 23) % 2u) : niche == 4 ? (uint8_t)(2 + (h >> 23) % 2u) : 1;
    // its name: the land's word, maybe a part's, and what it is
    char pre[24];
    int pw = -1; for (int k = 0; k < 8; k++) if (parts & (1u << k)) { pw = k; if ((h >> (k + 3)) & 1u) break; }
    if (pw >= 0 && ((h >> 25) & 1u)) snprintf(pre, sizeof pre, "%s", PART_WORD[pw]);
    else snprintf(pre, sizeof pre, "%s", Ld.pre[(h >> 26) % 6u]);
    const char* noun = NOUN[niche][nounIdx];
    if (niche == 4) snprintf(sp.name, sizeof sp.name, "%s %s", Ld.pre[(h >> 26) % 6u], noun);
    else snprintf(sp.name, sizeof sp.name, "%s %s", pre, noun);
    snprintf(sp.lore, sizeof sp.lore, "%s", LORE[niche][(h >> 14) % 4u]);
    // its numbers: the niche, the size, the parts
    KindDef& k = sp.kind;
    memset(&k, 0, sizeof k);
    snprintf(k.name, sizeof k.name, "%.15s", sp.name);
    k.foe = niche == 1 || niche == 2 || niche == 3 || niche == 5;
    k.side = sp.plan == BP_QUAD || sp.plan == BP_SERPENT || sp.plan == BP_INSECT || sp.plan == BP_WINGED;
    float sz = 0.6f + sp.size * 0.45f;
    k.hp = (niche == 5 ? 70.f : niche == 0 ? 12.f : niche == 4 ? 18.f : 16.f) * sz * (parts & PT_SHELL ? 1.4f : 1.f);
    k.reach = 1.6f + sz * 0.9f + (sp.plan == BP_SERPENT ? 0.8f : 0.f);
    k.interval = sp.plan == BP_INSECT ? 1.0f : 1.4f + sz * 0.2f;
    k.dmin = (niche == 0 ? 1.f : 2.f) * sz + (parts & PT_HORNS ? 1.f : 0.f); k.dmax = k.dmin * 2.f + (parts & (PT_TUSKS | PT_CLUB) ? 2.f : 0.f) + (niche == 5 ? 6.f : 0.f);
    k.speed = sp.plan == BP_WINGED || sp.plan == BP_WISP ? 3.2f : niche == 0 ? 3.0f : 2.2f + (sp.plan == BP_INSECT ? 0.6f : 0.f);
    k.armor = parts & PT_SHELL ? 4.f : sp.size;
    k.evade = sp.size == 0 ? 25.f : 10.f;
    k.height = sp.plan == BP_BIPED ? (niche == 4 ? 1.0f : 1.8f) * sz : 0.9f * sz;
    k.glimmer = (uint16_t)((niche == 5 ? 60 : niche == 0 ? 2 : 6) * sz);
    k.flies = (sp.plan == BP_WINGED && sp.form != F_DRAKE) || sp.plan == BP_WISP;
    k.frameIdle = k.frameAct = AFR_FOLK0_IDLE;
}

void bestiaryRoll(uint32_t worldSeed) {
    if (!s_sp) { s_sp = (Species*)memSlow(sizeof(Species) * 48); if (!s_sp) return; }
    if (s_spSeed == worldSeed && s_spSeed) return;
    s_spSeed = worldSeed;
    for (int land = 0; land < 8; land++) for (int n = 0; n < 6; n++) roll(s_sp[land * 6 + n], worldSeed, land, n);
}
int bestiaryCount() { return s_sp ? 48 : 0; }
const char* speciesName(int i) { return s_sp && i >= 0 && i < 48 ? s_sp[i].name : ""; }
const char* speciesLore(int i) { return s_sp && i >= 0 && i < 48 ? s_sp[i].lore : ""; }
uint8_t speciesNiche(int i) { return s_sp && i >= 0 && i < 48 ? s_sp[i].niche : 0; }
uint8_t speciesForm(int i) { return s_sp && i >= 0 && i < 48 ? s_sp[i].form : 0; }
uint8_t speciesParts(int i) { return s_sp && i >= 0 && i < 48 ? s_sp[i].parts : 0; }
uint8_t speciesSize(int i) { return s_sp && i >= 0 && i < 48 ? s_sp[i].size : 1; }
bool speciesNight(int i) { return s_sp && i >= 0 && i < 48 && s_sp[i].night; }
const KindDef* speciesKind(int i) { return s_sp && i >= 0 && i < 48 ? &s_sp[i].kind : nullptr; }
uint8_t speciesPack(int i) { return s_sp && i >= 0 && i < 48 ? s_sp[i].pack : 1; }

uint8_t landAt(float x, float y) {
    float dx = x - HEARTH0_X, dy = y - HEARTH0_Y;
    return (uint8_t)(((int)lroundf(atan2f(dy, dx) / 0.7853982f) + 8) % 8);     // 0 east, 2 south, 4 west, 6 north
}
int speciesFor(float x, float y, uint8_t niche) { return landAt(x, y) * 6 + (niche % 6); }

// ------------------------------------------------------------------------------------------------ painting them
static int M(Fig& f, const uint8_t* c, float k = 1.f) {
    auto cl = [](float v) { return (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : v); };
    RGB m = {cl(c[0] * k), cl(c[1] * k), cl(c[2] * k)};
    return f.mat(tones3(T(m, 0.6f), m, T(m, 1.22f)));
}
// ------------------------------------------------------------------------------------------------ anatomy
// Facing left, standing on the bottom row. Each animal is SCULPTED (sculpt.h): its skull, muzzle, neck, chest, barrel,
// haunch and every bone of every leg are solids that melt into one surface, so a shoulder flows into a foreleg and a
// muzzle out of a skull, and the light falls on the form that's there. Far-side legs stand in their own layer, horns and
// hooves in a hard one. Then the hide is coloured by the body: pale where it faces the ground, a dark saddle, stripes
// or spots wrapped round the barrel; and last the face: an eye that fits the animal, a nostril, a mouth line.
// ------------------------------------------------------------------------------------------------ the rig
// Every body is a skeleton: the anatomy below places each joint at rest, then a POSE turns the joints (forward
// kinematics down each limb: shoulder, elbow, knee, fetlock; hip, stifle, hock, fetlock) and moves the trunk, neck, head,
// jaw and tail; the sculpted forms hang on the bones, so whatever pose the skeleton takes, the body is whole. Clips are
// authored here as gaits (which leg is where in the stride) and a few held poses, so the device spends nothing on them
// beyond painting each frame once.
struct Anim { uint8_t clip; uint8_t fi; float ph; };
static Anim s_an = {CL_STAND, 0, 0.f};
static const uint8_t CLIP_N[CL_N] = {2, 2, 4, 4, 1, 1};          // frames per clip: stand (breathing), strike (wind-up, blow), walk, run, hurt, down
uint8_t clipFrames(uint8_t clip) { return clip < CL_N ? CLIP_N[clip] : 1; }
static float rotX(float x, float y, float a) { return x * cosf(a) - y * sinf(a); }
static float rotY(float x, float y, float a) { return x * sinf(a) + y * cosf(a); }
// a limb's chain of joints p[0..4] at rest, turned joint by joint (positive swings the limb forward, toward -x)
static void fk(float* px, float* py, const float* d, float G) {
    float vx[4], vy[4];
    for (int i = 0; i < 4; i++) { vx[i] = px[i + 1] - px[i]; vy[i] = py[i + 1] - py[i]; }
    float a = 0.f;
    for (int i = 0; i < 4; i++) {
        a += d[i];
        px[i + 1] = px[i] + rotX(vx[i], vy[i], a); py[i + 1] = py[i] + rotY(vx[i], vy[i], a);
    }
    for (int i = 1; i < 5; i++) if (py[i] > G - 0.55f) py[i] = G - 0.55f;      // the ground is solid
}
// what each leg's joints do at this point in the clip. leg: 0 near fore, 1 near hind, 2 far fore, 3 far hind
static void legDeltas(int leg, bool hoof, float* d) {
    d[0] = d[1] = d[2] = d[3] = 0.f;
    const bool fore = !(leg & 1);
    const uint8_t c = s_an.clip;
    if (c == CL_WALK || c == CL_RUN) {
        static const float WALK[4] = {0.25f, 0.f, 0.75f, 0.5f}, RUN[4] = {0.55f, 0.1f, 0.45f, 0.f};
        float p = s_an.ph + (c == CL_RUN ? RUN[leg] : WALK[leg]);
        float sn = sinf(p * 6.2832f), cs = cosf(p * 6.2832f), lift = cs > 0.f ? cs : 0.f;
        float A = c == CL_RUN ? 0.55f : 0.3f;
        d[0] = A * sn;
        if (fore) { d[1] = 0.12f * lift; d[2] = -(c == CL_RUN ? 1.5f : 1.1f) * lift; d[3] = -0.5f * lift; }
        else { d[1] = 0.35f * lift; d[2] = -(c == CL_RUN ? 0.9f : 0.7f) * lift; d[3] = -0.4f * lift; }
        if (!hoof) d[3] *= 0.5f;
    } else if (c == CL_STRIKE) {
        if (s_an.fi == 0) { d[0] = fore ? -0.15f : 0.25f; d[2] = fore ? 0.f : -0.2f; }          // gathering: haunches under
        else { d[0] = fore ? 0.35f : -0.3f; }                                                 // the lunge: reaching, driving
    } else if (c == CL_HURT) { d[0] = fore ? -0.25f : 0.25f; d[1] = fore ? 0.f : 0.1f; }    // splayed, braced against it
    else if (c == CL_DOWN) {                                                                // collapsed, legs folded under
        if (fore) { d[0] = -0.5f; d[1] = 0.3f; d[2] = 2.1f; d[3] = 0.3f; }
        else { d[0] = 0.9f; d[1] = 0.6f; d[2] = -1.9f; d[3] = -0.3f; }
    }
}

enum : uint8_t { L_FAR, L_MAIN, L_SOFT, L_HARD };
enum : uint8_t { T_NONE, T_BODY, T_NECK, T_HEAD, T_LEG, T_TAIL };
struct QF { float len, chest, haunch, leg, legR, neck, nAng, head, snL, snR; uint8_t ear, tail; bool hoof; uint8_t eye, nose; bool jaw; };
// eye: 0 a prey animal's dark eye, 1 round pupil, 2 slit, 3 a goat's bar. nose: 0 dark leather, 1 a boar's disc, 2 a broad muffle
static const QF QFORM[8] = {
    //  len   chest haunch leg   legR  neck  nAng   head  snL   snR   ear tail hoof eye nose jaw
    {15.f, 6.0f, 5.2f, 6.5f, 1.3f, 2.4f, -0.25f, 3.8f, 4.2f, 2.0f, 1, 3, true,  0, 1, true},    // boar
    {14.f, 4.6f, 4.4f, 13.f, 0.75f, 7.f, -1.15f, 2.5f, 3.6f, 1.15f, 2, 2, true, 0, 0, false},  // deer
    {12.f, 4.6f, 4.2f, 9.f,  0.9f, 4.0f, -0.95f, 2.6f, 2.9f, 1.2f, 1, 2, true,  3, 0, false},   // goat
    {6.f,  3.0f, 4.0f, 2.6f, 0.8f, 1.2f, -0.7f, 2.4f, 1.5f, 1.25f, 3, 4, false, 0, 0, false},  // hare
    {17.f, 7.2f, 6.0f, 8.f,  1.55f, 2.2f, -0.2f, 3.9f, 3.0f, 2.4f, 1, 0, true,  0, 2, false},  // ox
    {14.f, 4.8f, 4.0f, 9.f,  0.95f, 4.2f, -0.6f, 2.9f, 4.0f, 1.25f, 4, 1, false, 1, 0, true},  // wolf, hound
    {15.f, 4.3f, 4.5f, 7.5f, 1.05f, 2.6f, -0.45f, 3.0f, 1.8f, 1.5f, 5, 5, false, 2, 0, true},  // cat
    {9.f,  5.5f, 6.5f, 2.5f, 1.5f, 0.f,  0.f,   4.4f, 0.f,  0.f,  0, 6, false, 1, 0, true}};   // toad
struct BM { int hide, belly, dark, back, mark, bone, claw, eye, acc, nose, pink, lid, limb; };
static BM s_bm;

// the coat, written onto the sculpted hide by where each pixel faces and what part of the body it's on
static void coatPass(Fig& f, const Species& sp, const uint8_t* tag) {
    static const uint8_t BAYER[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
    const float S = (float)f.S;
    for (int y = 0; y < f.h; y++)
        for (int x = 0; x < f.w; x++) {
            int k = f.m[y * 128 + x];
            if (k != s_bm.hide && k != s_bm.limb) continue;
            int t = tag[y * 128 + x];
            float nx = f.nx[y * 128 + x] / 127.f, ny = f.ny[y * 128 + x] / 127.f;
            float th = (BAYER[(y & 3) * 4 + (x & 3)] + 0.5f) / 16.f;
            // countershading: what faces the ground is paler (belly, throat, under the jaw and tail)
            float pale = (ny - 0.12f) / 0.42f;
            if (t == T_LEG) pale = (ny - 0.5f) / 0.4f + (nx > 0.35f ? -1.f : 0.f);
            if (pale > th) { f.rawN(x, y, s_bm.belly, nx, ny); continue; }
            float ux = x / S, uy = y / S;
            bool body = t == T_BODY || t == T_NECK || t == T_TAIL;
            if (sp.coat == 1 && body && -ny - 0.25f > th * 0.5f) { f.rawN(x, y, s_bm.back, nx, ny); continue; }     // a dark saddle
            if (sp.coat == 2 && (body || (t == T_LEG && ny < 0.2f))) {                                             // stripes, wrapping round
                float ph = ux * 0.9f + sinf(uy * 0.45f) * 1.4f - nx * 1.6f;
                float fr2 = ph / 3.1f - floorf(ph / 3.1f);
                if (fr2 < 0.3f && -ny > -0.1f - th * 0.2f) { f.rawN(x, y, s_bm.mark, nx, ny); continue; }
            }
            if (sp.coat == 3 && (body || t == T_LEG)) {                                                          // spots, scattered
                int gx = (int)floorf(ux / 2.6f), gy = (int)floorf(uy / 2.4f);
                uint32_t q = (uint32_t)gx * 73856093u ^ (uint32_t)gy * 19349663u ^ (uint32_t)sp.land * 83492791u;
                q ^= q >> 13; q *= 0x5bd1e995u; q ^= q >> 15;
                float cx = (gx + 0.25f + (q & 255) / 512.f) * 2.6f, cy = (gy + 0.25f + ((q >> 8) & 255) / 512.f) * 2.4f;
                float rr = 0.55f + ((q >> 16) & 255) / 512.f;
                if ((q >> 24) % 3u != 0 && (ux - cx) * (ux - cx) + (uy - cy) * (uy - cy) < rr * rr && ny < 0.3f) { f.rawN(x, y, s_bm.mark, nx, ny); continue; }
            }
        }
}

// an eye that fits the animal, at a figure-unit point; r is roughly its radius in units
static void eyeAt(Fig& f, float ex, float ey, float r, int kind) {
    const int S = f.S;
    int X = (int)floorf(ex * S + 0.5f), Y = (int)floorf(ey * S + 0.5f);
    if (S < 2) { f.raw(X, Y, kind == 0 ? s_bm.lid : s_bm.eye); return; }
    int R = r * S < 1.6f ? 1 : (int)(r * S + 0.3f);
    int glint = f.mat(detail(255, 255, 240)), pupil = f.mat(detail(12, 8, 10));
    for (int j = -R; j <= R; j++)
        for (int i = -R - 1; i <= R + 1; i++) {
            float u = i / (R + 0.9f), v = j / (R * 0.82f + 0.3f);
            if (u * u + v * v > 1.f) continue;
            bool rim = u * u + v * v > 0.55f;
            int k = kind == 0 ? pupil : rim ? s_bm.lid : s_bm.eye;
            if (kind == 1 && i * i + j * j <= (R > 1 ? 1 : 0)) k = pupil;
            if (kind == 2 && i == 0 && !rim) k = pupil;
            if (kind == 3 && j == 0 && !rim) k = pupil;
            f.raw(X + i, Y + j, k);
        }
    for (int i = -R - 1; i <= R; i++) f.raw(X + i, Y - R - 1, s_bm.lid);       // the upper lid's line
    f.raw(X - (R > 1 ? 1 : 0), Y - (R > 1 ? 1 : 0), glint);
}

// a four-footed animal (and a drake, which is a great cat with a reptile's head, spines and wings)
static void quad(Fig& f, const Species& sp, bool act, bool reptile, Sculpt& K, uint8_t* tag) {
    const BM& m = s_bm;
    QF q = QFORM[sp.form <= F_TOAD ? sp.form : 0];
    if (reptile) { q.neck = 5.5f; q.nAng = -0.85f; q.head = 3.0f; q.snL = 4.2f; q.snR = 1.35f; q.ear = 0; q.tail = 7; q.eye = 2; q.jaw = true; }
    const float W = f.w / f.S, G = f.h / f.S - 1.f;
    const float sc = sp.niche == 5 ? 1.2f : 1.f;
    float len = q.len * sc, ch = q.chest * sc, hu = q.haunch * sc, leg = q.leg * sc, lr = q.legR * sc, hr = q.head * sc;
    float cx = W * 0.5f + 2.f;
    float bb = G - leg;
    (void)cx;                                          // the underline, where legs meet body
    float chX = cx - len * 0.34f, haX = cx + len * 0.3f;
    float chY = bb - ch * 0.62f, haY = bb - hu * 0.55f;
    float zL = fminf(ch, hu) * 0.5f;
    // the trunk's pose: the bob of a stride, a pitch, a lunge, a collapse, a breath
    {
        const uint8_t c = s_an.clip; const float p = s_an.ph * 6.2832f;
        float bob = 0.f, pitch = 0.f, push = 0.f;
        if (c == CL_WALK) bob = 0.25f * cosf(p * 2.f) * sc;
        else if (c == CL_RUN) { bob = -0.7f * sinf(p) * sc; pitch = 0.07f * cosf(p); }
        else if (c == CL_STRIKE) { if (s_an.fi == 0) { pitch = -0.08f; push = 0.8f; bob = 0.3f; } else { pitch = 0.06f; push = -1.6f; } }
        else if (c == CL_HURT) { pitch = -0.06f; push = 0.6f; bob = 0.2f; }
        else if (c == CL_DOWN) { bob = leg * 0.62f; pitch = 0.04f; }
        else if (c == CL_STAND && s_an.fi == 1) { ch *= 1.025f; bob = -0.12f; }
        chX += push; haX += push; cx += push;
        chY += bob - pitch * len * 0.5f; haY += bob + pitch * len * 0.5f; bb += bob;
    }
    const bool walking = s_an.clip == CL_WALK || s_an.clip == CL_RUN;
    float sw = act ? 1.6f : walking ? 0.f : 0.5f;
    bool toad = sp.form == F_TOAD && !reptile;
    K.reset();
    // ---- the trunk: chest, barrel, haunch; the shoulder blade and withers riding on top
    K.ell(L_MAIN, m.hide, chX, chY, 0, ch * 1.02f, ch * 0.98f, ch * 0.8f, T_BODY);
    K.ell(L_MAIN, m.hide, haX, haY, 0, hu * 0.98f, hu * 0.94f, hu * 0.8f, T_BODY);
    K.cap(L_MAIN, m.hide, chX + ch * 0.4f, chY + ch * 0.14f, 0, ch * 0.8f, haX - hu * 0.4f, haY + hu * 0.1f, 0, hu * 0.76f, 0.95f, T_BODY);
    if (!toad) K.ell(L_MAIN, m.hide, chX + ch * 0.12f, chY - ch * 0.3f, zL * 0.55f, ch * 0.42f, ch * 0.62f, ch * 0.42f, T_BODY);
    // ---- legs: shoulder, elbow, knee, fetlock, foot; hip, stifle, hock, fetlock, foot
    auto foot = [&](float x, float y, float z, int lay, int mat) {
        y += 0.15f;
        if (q.hoof) K.ell(L_HARD, m.claw, x - 0.15f, y, z, lr * 0.95f, 0.75f, lr * 0.8f);
        else K.ell(lay, mat, x - lr * 0.45f, y + 0.6f - lr * 0.5f - 0.15f, z, lr * 1.3f, lr * 0.62f, lr * 0.9f, T_LEG);
    };
    auto fore = [&](bool near, float s) {
        int lay = near ? L_MAIN : L_FAR, mat = near ? m.hide : m.dark; float z = near ? zL : -zL;
        // the rest skeleton: shoulder, elbow, knee, fetlock, toe
        float X[5] = {chX - ch * 0.12f, chX - ch * 0.02f + s * 0.15f, 0, 0, 0}, Y[5] = {chY + ch * 0.12f, bb + leg * 0.06f, G - leg * 0.36f, G - leg * 0.1f - 0.4f, G - 0.7f};
        X[2] = X[1] - 0.2f + s * 0.45f; X[3] = X[2] - 0.1f + s * 0.4f; X[4] = X[3] - (q.hoof ? 0.5f : 0.3f);
        float d[4]; legDeltas(near ? 0 : 2, q.hoof, d); fk(X, Y, d, G);
        K.cap(lay, mat, X[0], Y[0], z * 0.6f, ch * 0.42f, X[1], Y[1], z, lr * 1.45f, 1.f, T_LEG);
        K.cap(lay, mat, X[1], Y[1], z, lr * 1.3f, X[2], Y[2], z, lr * 0.95f, 1.f, T_LEG);
        K.cap(lay, mat, X[2], Y[2], z, lr * 0.9f, X[3], Y[3], z, lr * 0.78f, 1.f, T_LEG);
        K.cap(lay, mat, X[3], Y[3], z, lr * 0.8f, X[4], Y[4], z, lr * 0.72f, 1.f, T_LEG);
        foot(X[4], Y[4], z, lay, mat);
    };
    auto hind = [&](bool near, float s) {
        int lay = near ? L_MAIN : L_FAR, mat = near ? m.hide : m.dark; float z = near ? zL : -zL;
        // the rest skeleton: hip, stifle, hock, fetlock, toe
        float X[5] = {haX + hu * 0.05f, haX - hu * 0.32f + s * 0.15f, haX + hu * 0.32f + s * 0.35f, 0, 0}, Y[5] = {haY + hu * 0.05f, bb + leg * 0.1f, G - leg * 0.4f, G - leg * 0.1f - 0.4f, G - 0.7f};
        X[3] = X[2] - 0.5f + s * 0.4f; X[4] = X[3] - (q.hoof ? 0.5f : 0.3f);
        if (sp.form == F_HARE && !reptile) { X[2] = haX + hu * 0.5f; Y[2] = G - 1.4f; X[3] = X[2] - 1.f; Y[3] = G - 0.8f; X[4] = X[3] - 2.6f; }
        float d[4]; legDeltas(near ? 1 : 3, q.hoof, d); fk(X, Y, d, G);
        K.cap(lay, mat, X[0], Y[0], z * 0.6f, hu * 0.6f, X[1], Y[1], z, lr * 1.6f, 1.f, T_LEG);       // the thigh, out of the haunch
        K.cap(lay, mat, X[1], Y[1], z, lr * 1.45f, X[2], Y[2], z, lr * 0.8f, 1.f, T_LEG);          // gaskin back to the hock
        K.cap(lay, mat, X[2], Y[2], z, lr * 0.8f, X[3], Y[3], z, lr * 0.75f, 1.f, T_LEG);
        K.cap(lay, mat, X[3], Y[3], z, lr * 0.76f, X[4], Y[4], z, lr * 0.7f, 1.f, T_LEG);
        foot(X[4], Y[4], z, lay, mat);
    };
    if (toad) {                                                                  // a toad squats, elbows out
        for (int side = 0; side < 2; side++) {
            int lay = side ? L_SOFT : L_FAR, mat = side ? m.limb : m.dark; float z = side ? zL * 1.2f : -zL;
            K.cap(lay, mat, haX, haY + 1.f, z, hu * 0.55f, haX + 2.5f, G - 2.f, z, 1.6f, 1.f, T_LEG);
            K.cap(lay, mat, haX + 2.5f, G - 2.f, z, 1.5f, haX - 1.5f, G - 0.8f, z, 1.f, 1.f, T_LEG);
            K.ell(lay, mat, haX - 2.5f, G - 0.6f, z, 2.2f, 0.7f, 1.2f, T_LEG);
            K.cap(lay, mat, chX - 0.5f, chY + 2.f, z, 1.3f, chX - 1.8f, G - 0.8f, z, 0.9f, 1.f, T_LEG);
            K.ell(lay, mat, chX - 2.6f, G - 0.5f, z, 1.6f, 0.6f, 1.f, T_LEG);
        }
    } else { fore(false, -sw); hind(false, sw); fore(true, sw); hind(true, -sw); }
    // ---- the tail
    float tx = haX + hu * 0.86f, ty = haY - hu * 0.32f;
    const float tsw = s_an.clip == CL_WALK ? sinf(s_an.ph * 6.2832f) * 0.8f : s_an.clip == CL_RUN ? -1.5f : s_an.clip == CL_DOWN ? 1.5f : 0.f;   // a tail swings, streams, drops
    switch (q.tail) {
        case 1: K.cap(L_MAIN, m.hide, tx - 0.5f, ty, 0, 1.0f * sc, tx + 3.f * sc, ty + 3.5f * sc, 0, 1.6f * sc, 1.f, T_TAIL);
                K.cap(L_MAIN, m.hide, tx + 3.f * sc, ty + 3.5f * sc, 0, 1.6f * sc, tx + 4.5f * sc + tsw, ty + 7.f * sc + tsw * 0.5f, 0, 0.7f, 1.f, T_TAIL); break;   // a brush
        case 2: K.ell(L_SOFT, m.belly, tx + 0.4f, ty + 0.2f, 0.3f, 1.2f, 1.0f, 0.9f); break;                          // a scut
        case 3: K.cap(L_MAIN, m.hide, tx - 0.5f, ty, 0, 0.5f, tx + 1.6f, ty + 1.f, 0, 0.4f, 1.f, T_TAIL); K.cap(L_MAIN, m.hide, tx + 1.6f, ty + 1.f, 0, 0.4f, tx + 1.f, ty + 2.4f, 0, 0.35f, 1.f, T_TAIL); break;
        case 4: K.ell(L_SOFT, m.belly, tx + 0.2f, ty - 0.2f, 0.4f, 1.4f, 1.3f, 1.1f); break;                           // a puff
        case 5: K.cap(L_MAIN, m.hide, tx - 0.5f, ty, 0, 0.85f, tx + 4.5f * sc, ty + 2.5f, 0, 0.7f, 1.f, T_TAIL);
                K.cap(L_MAIN, m.hide, tx + 4.5f * sc, ty + 2.5f, 0, 0.7f, tx + 7.5f * sc, ty - 1.f + (act ? -1.5f : 0.f) + tsw, 0, 0.6f, 1.f, T_TAIL); break;
        case 0: K.cap(L_MAIN, m.hide, tx - 0.5f, ty, 0, 0.55f, tx + 1.2f, ty + 6.f, 0, 0.35f, 1.f, T_TAIL); K.ell(L_SOFT, m.dark, tx + 1.3f, ty + 6.6f, 0, 0.8f, 1.3f, 0.7f); break;
        case 7: {                                                                                                     // a reptile's: thick, long, tapering
            float px = tx - 1.f, py = ty + 0.5f, r = hu * 0.48f;
            for (int k = 1; k <= 4; k++) {
                float nx2 = tx + k * 3.2f * sc, ny2 = ty + 1.f + sinf(k * 0.9f + (act ? 1.f : 0.f) + s_an.ph * 6.2832f) * 1.6f + k * 0.7f, r2 = r * (1.f - k * 0.22f) + 0.25f;
                K.cap(L_MAIN, m.hide, px, py, 0, r, nx2, ny2, 0, r2, 1.f, T_TAIL); px = nx2; py = ny2; r = r2;
            }
            break;
        }
        default: break;
    }
    if (sp.parts & PT_CLUB) { K.cap(L_MAIN, m.hide, tx, ty, 0, 0.9f, tx + 6.f, ty + 2.f, 0, 0.7f, 1.f, T_TAIL); K.ell(L_HARD, m.bone, tx + 6.6f, ty + 2.f, 0, 1.9f, 1.6f, 1.5f); }
    // ---- the neck and head
    float nx0 = chX - ch * 0.5f, ny0 = chY - ch * 0.3f;
    float lift = -q.nAng - (act ? 0.35f : 0.f);                                    // how high the head is carried; lowered to strike
    if (s_an.clip == CL_WALK) lift += 0.07f * sinf(s_an.ph * 12.566f);             // the nod of a stride
    else if (s_an.clip == CL_RUN) lift -= 0.22f;                                    // stretched out running
    else if (s_an.clip == CL_STRIKE && s_an.fi == 0) lift += 0.3f;                  // drawing back
    else if (s_an.clip == CL_HURT) lift += 0.35f;                                   // flinching
    else if (s_an.clip == CL_DOWN) lift = -0.75f;                                   // head to the ground
    else if (s_an.clip == CL_STAND && s_an.fi == 1) lift += 0.03f;
    float hx = nx0 - cosf(lift) * q.neck * sc, hy = ny0 - sinf(lift) * q.neck * sc;
    if (toad) { hx = chX - ch * 0.55f; hy = chY - 0.2f; }
    else K.cap(L_MAIN, m.hide, nx0 + 0.6f, ny0 + 0.4f, 0, ch * 0.62f, hx + hr * 0.25f, hy + hr * 0.15f, 0, hr * 0.78f, 0.9f, T_NECK);
    if (sp.form == F_OX && !reptile) K.cap(L_MAIN, m.hide, nx0, ny0 + ch * 0.4f, 0, ch * 0.45f, hx + hr * 0.2f, hy + hr * 0.6f, 0, hr * 0.5f, 0.6f, T_NECK);   // the dewlap
    if (reptile) K.ell(L_MAIN, m.hide, hx, hy, 0, hr * 1.15f, hr * 0.72f, hr * 0.7f, T_HEAD);
    else K.ell(L_MAIN, m.hide, hx, hy, 0, hr * (toad ? 1.1f : 1.f), hr * (toad ? 0.72f : 0.88f), hr * 0.78f, T_HEAD);
    float tipx = hx - hr * 0.35f - q.snL * sc, tipy = hy + hr * 0.22f + q.snL * sc * 0.18f;
    if (reptile) tipy = hy + hr * 0.05f;
    if (q.snL > 0.f) K.cap(L_MAIN, m.hide, hx - hr * 0.3f, hy + hr * 0.08f, 0, q.snR * sc * 1.15f, tipx, tipy, 0, q.snR * sc * 0.82f, 0.9f, T_HEAD);
    float gape = (act || s_an.clip == CL_HURT) && q.jaw ? 1.3f : 0.f;
    if (q.jaw && q.snL > 0.f) K.cap(L_MAIN, m.hide, hx - hr * 0.1f, hy + hr * 0.5f, 0, hr * 0.42f, tipx + q.snL * 0.18f, tipy + q.snR * sc * 0.6f + gape, 0, q.snR * sc * 0.48f, 0.85f, T_HEAD);
    if (sp.form == F_CAT && !reptile) K.ell(L_MAIN, m.hide, hx - hr * 0.55f, hy + hr * 0.35f, hr * 0.3f, hr * 0.5f, hr * 0.42f, hr * 0.4f, T_HEAD);   // the whisker pads
    if (reptile) K.ell(L_MAIN, m.hide, hx - hr * 0.2f, hy - hr * 0.48f, hr * 0.35f, hr * 0.62f, hr * 0.3f, hr * 0.3f, T_HEAD);                       // the brow ridge
    // the nose: leather, a boar's disc, an ox's muffle
    if (q.snL > 0.f) {
        float nr = q.snR * sc;
        if (q.nose == 1) K.ell(L_HARD, m.pink, tipx - nr * 0.55f, tipy, nr * 0.15f, nr * 0.38f, nr * 0.85f, nr * 0.7f);
        else if (q.nose == 2) K.ell(L_HARD, m.nose, tipx - nr * 0.45f, tipy + nr * 0.05f, nr * 0.2f, nr * 0.55f, nr * 0.75f, nr * 0.7f);
        else if (!reptile) K.ell(L_HARD, m.nose, tipx - nr * 0.6f, tipy - nr * 0.2f, nr * 0.25f, nr * 0.4f, nr * 0.42f, nr * 0.4f);
    }
    // ears: flattened, set behind the skull, one each side
    float ebx = hx + hr * 0.35f, eby = hy - hr * 0.55f;
    for (int side = 0; side < 2; side++) {
        float z = side ? hr * 0.35f : -hr * 0.35f, o = side ? 0.f : 0.9f; int mat = side ? m.hide : m.dark;
        switch (q.ear) {
            case 1: K.cap(L_SOFT, mat, ebx + o, eby + 0.3f, z, 0.95f * sc, ebx + o + 2.4f * sc, eby - 0.3f * sc, z, 0.5f * sc, 0.4f); break;
            case 2: K.cap(L_SOFT, mat, ebx + o, eby, z, 0.8f * sc, ebx + o + 3.0f * sc, eby - 1.7f * sc, z, 0.75f * sc, 0.4f); break;
            case 3: K.cap(L_SOFT, mat, ebx + o - 0.2f, eby, z, 0.75f, ebx + o + 1.4f, eby - 6.f * sc, z, 0.6f, 0.4f); break;
            case 4: K.cap(L_SOFT, mat, ebx + o, eby + 0.3f, z, 1.05f * sc, ebx + o + 0.9f, eby - 2.9f * sc, z, 0.2f, 0.45f); break;
            case 5: K.cap(L_SOFT, mat, ebx + o - 0.2f, eby + 0.3f, z, 1.0f * sc, ebx + o + 0.4f, eby - 2.3f * sc, z, 0.25f, 0.45f); break;
            default: break;
        }
    }
    // horns, antlers, tusks: hard, crisp on the skull
    if (reptile) {
        for (int side = 0; side < 2; side++) {
            float z = side ? hr * 0.4f : -hr * 0.4f, o = side ? 0.f : 0.8f;
            K.cap(L_HARD, m.bone, hx + hr * 0.4f + o, hy - hr * 0.45f, z, 0.75f, hx + hr * 1.5f + 3.f * sc + o, hy - hr * 0.9f - 1.5f * sc, z, 0.4f);
            K.cap(L_HARD, m.bone, hx + hr * 1.5f + 3.f * sc + o, hy - hr * 0.9f - 1.5f * sc, z, 0.4f, hx + hr * 1.5f + 4.8f * sc + o, hy - hr * 0.6f - 2.6f * sc, z, 0.12f);
        }
    }
    if (sp.parts & PT_HORNS) {
        if (sp.form == F_OX) for (int side = 0; side < 2; side++) { float z = side ? hr * 0.5f : -hr * 0.5f, o = side ? 0.f : 0.6f;
            K.cap(L_HARD, m.bone, ebx - 0.6f + o, eby + 0.6f, z, 0.85f, ebx - 2.8f * sc + o, eby - 1.6f * sc, z, 0.6f); K.cap(L_HARD, m.bone, ebx - 2.8f * sc + o, eby - 1.6f * sc, z, 0.6f, ebx - 1.8f * sc + o, eby - 4.2f * sc, z, 0.2f); }
        else if (sp.form == F_GOAT) for (int side = 0; side < 2; side++) { float z = side ? hr * 0.3f : -hr * 0.3f, o = side ? 0.f : 0.6f;
            K.cap(L_HARD, m.bone, ebx - 0.5f + o, eby + 0.2f, z, 0.8f, ebx + 2.6f * sc + o, eby - 2.6f * sc, z, 0.6f); K.cap(L_HARD, m.bone, ebx + 2.6f * sc + o, eby - 2.6f * sc, z, 0.6f, ebx + 3.8f * sc + o, eby + 0.4f, z, 0.2f); }
        else if (!reptile) K.cap(L_HARD, m.bone, ebx - 1.2f, eby + 0.2f, hr * 0.2f, 0.7f, ebx - 1.8f, eby - 3.4f * sc, hr * 0.2f, 0.15f);
    }
    if (sp.parts & PT_ANTLERS) for (int side = 0; side < 2; side++) {
        float z = side ? hr * 0.3f : -hr * 0.3f, ax = ebx - 0.4f + (side ? 0.f : 1.f), ay = eby - 0.2f;
        K.cap(L_HARD, m.bone, ax, ay, z, 0.42f, ax + 1.4f * sc, ay - 5.5f * sc, z, 0.3f);
        K.cap(L_HARD, m.bone, ax + 1.4f * sc, ay - 5.5f * sc, z, 0.3f, ax + 3.6f * sc, ay - 7.8f * sc, z, 0.16f);
        K.cap(L_HARD, m.bone, ax + 0.6f * sc, ay - 2.6f * sc, z, 0.28f, ax - 1.4f * sc, ay - 5.f * sc, z, 0.14f);
        K.cap(L_HARD, m.bone, ax + 1.2f * sc, ay - 4.6f * sc, z, 0.26f, ax + 3.4f * sc, ay - 4.6f * sc, z, 0.14f);
    }
    if ((sp.parts & PT_TUSKS) && q.snL > 0.f) K.cap(L_HARD, m.bone, tipx + 0.7f, tipy + q.snR * sc * 0.45f, q.snR * 0.6f, 0.45f, tipx - 0.5f, tipy - q.snR * sc * 0.9f, q.snR * 0.6f, 0.15f);
    if (sp.form == F_GOAT) K.cap(L_SOFT, m.belly, hx - hr * 0.5f, hy + hr * 0.7f, hr * 0.3f, 0.7f, hx - hr * 0.75f, hy + hr * 1.9f, hr * 0.3f, 0.2f, 0.5f);   // a beard
    // mane, shell, spines
    if (sp.parts & PT_MANE) for (int k = 0; k < 6; k++) {
        float t = k / 5.f, mx = nx0 + (hx - nx0) * t + 0.8f, my = ny0 + (hy - ny0) * t - ch * 0.45f * (1.f - t) - hr * 0.6f * t;
        K.cap(L_SOFT, m.dark, mx, my + 0.6f, 0, 1.3f * sc, mx + 1.4f, my - 1.6f * sc, 0, 0.5f, 0.7f);
    }
    if ((sp.parts & PT_SHELL) && !reptile) for (int k = 0; k < 5; k++) {          // armour: overlapping plates along the back, each its own
        float t = (k + 0.5f) / 5.f, x = chX - ch * 0.4f + (haX + hu * 0.5f - chX + ch * 0.4f) * t, y = chY + (haY - chY) * t - fminf(ch, hu) * 0.42f;
        K.ell(L_HARD, m.acc, x, y, 0.2f, len * 0.13f + 0.6f, fminf(ch, hu) * 0.68f, fminf(ch, hu) * 0.86f);
    }
    if ((sp.parts & PT_SPINES) || reptile) for (int k = 0; k < 7; k++) {
        float t = k / 6.f, x = chX - ch * 0.2f + (haX + hu * 0.4f - chX + ch * 0.2f) * t, y = chY - ch * 0.92f + (haY - hu * 0.85f - chY + ch * 0.92f) * t + sinf(t * 3.1f) * -0.5f;
        K.cap(L_HARD, reptile ? m.acc : m.acc, x, y + 1.f, 0, 0.75f, x + 0.9f, y - 2.4f * sc, 0, 0.12f);
    }
    K.bake(f, tag);
    coatPass(f, sp, tag);
    // ---- the face
    float ex = hx - hr * (reptile ? 0.2f : 0.32f), ey = hy - hr * (reptile ? 0.22f : 0.18f);
    if (toad) { ex = hx - hr * 0.15f; ey = hy - hr * 0.55f; }
    float er = q.eye == 0 ? 0.55f + hr * 0.06f : 0.5f + hr * 0.05f;
    if (s_an.clip == CL_DOWN) { for (float k = -er; k <= er; k += 0.5f) f.hpx(ex + k, ey, s_bm.lid); } else
    eyeAt(f, ex, ey, er, q.eye);
    if (sp.parts & PT_EYES) { eyeAt(f, ex + 1.5f, ey - 0.8f, er * 0.7f, q.eye); eyeAt(f, ex + 0.9f, ey + 1.1f, er * 0.6f, q.eye); }
    if (f.S >= 2) {
        int dk = f.mat(detail(26, 18, 18)), tooth = f.mat(detail(236, 228, 206));
        if (q.snL > 0.f) {
            float nr = q.snR * sc;
            f.hpx(tipx - nr * 0.7f, tipy - nr * 0.15f, dk);                                           // the nostril
            float my = tipy + nr * 0.55f;                                                             // the mouth's line, back toward the cheek
            for (float k = 0.f; k < q.snL * sc * 0.75f + hr * 0.2f; k += 0.5f) f.hpx(tipx - nr * 0.45f + k, my + k * 0.1f + gape * (1.f - k / (q.snL * sc + 1.f)) * 0.4f, dk);
            if (q.jaw && (reptile || sp.form == F_CANID || sp.form == F_CAT)) for (float k = 0.6f; k < q.snL * sc * 0.6f; k += 1.0f) f.hpx(tipx - nr * 0.2f + k, my + 0.5f, tooth);   // teeth
        }
        if (toad) for (float k = -hr * 0.9f; k < hr * 0.7f; k += 0.5f) f.hpx(hx + k, hy + hr * 0.35f, dk);
    }
}

// a two-legged hunter stoops forward on digitigrade legs, claws held up before its chest; a brute is a slab of shoulder on
// short legs, walking on its knuckles, its head slung low between its shoulders
static void biped(Fig& f, const Species& sp, bool act, Sculpt& K, uint8_t* tag) {
    const BM& m = s_bm;
    const float W = f.w / f.S, G = f.h / f.S - 1.f, cx = W * 0.5f;
    const bool brute = sp.form == F_BRUTE;
    const float sc = sp.niche == 5 ? 1.15f : 1.f;
    const float bw = (brute ? 7.2f : 4.4f) * sc, zL = bw * 0.62f;
    const float hipX = cx + (brute ? 5.f : 4.f), hipY = G - (brute ? 15.f : 16.f) * sc;
    const bool walking = s_an.clip == CL_WALK || s_an.clip == CL_RUN;
    const float bob = walking ? -fabsf(sinf(s_an.ph * 6.2832f)) * 0.6f : s_an.clip == CL_HURT ? 0.6f : 0.f;
    const float sx = cx - (brute ? 4.5f : 5.f) * sc + (s_an.clip == CL_HURT ? 1.2f : s_an.clip == CL_RUN ? -1.5f : 0.f), sy = G - (brute ? 27.f : 26.f) * sc + bob;       // the shoulders
    K.reset();
    // trunk: pelvis, a long back up to the shoulders, the ribcage hung under them, the hunch over them
    K.ell(L_MAIN, m.hide, hipX, hipY, 0, bw * 0.7f, bw * 0.62f, bw * 0.62f, T_BODY);
    K.cap(L_MAIN, m.hide, hipX - 0.5f, hipY - 0.5f, 0, bw * 0.62f, sx + 1.5f, sy + 2.f, 0, bw * 0.9f, 0.9f, T_BODY);
    K.ell(L_MAIN, m.hide, sx + 0.5f, sy + bw * 0.45f, 0, bw * 0.95f, bw * 0.9f, bw * 0.78f, T_BODY);        // the chest
    K.ell(L_MAIN, m.hide, sx + 2.f, sy - bw * 0.1f, -bw * 0.1f, bw * 0.8f, bw * 0.6f, bw * 0.62f, T_BODY);  // the hunch
    if (brute) K.ell(L_MAIN, m.hide, hipX - 2.f, hipY + 1.f, 0, bw * 0.6f, bw * 0.55f, bw * 0.55f, T_BODY);  // the gut
    // legs: thigh forward, shin back to a high heel, a long foot (a brute's are shorter, nearly flat)
    for (int side = 0; side < 2; side++) {
        int lay = side ? L_MAIN : L_FAR, mat = side ? m.hide : m.dark; float z = side ? zL : -zL, s = (side ? 1.f : -1.f) * (act ? 1.4f : 0.5f);
        float lift = 0.f;
        if (walking) {                                                           // a stride: legs opposite, the swinging foot lifted
            float p = (s_an.ph + (side ? 0.f : 0.5f)) * 6.2832f;
            s = -sinf(p) * (s_an.clip == CL_RUN ? 3.2f : 2.2f); lift = fmaxf(0.f, cosf(p)) * (s_an.clip == CL_RUN ? 2.5f : 1.6f);
        }
        float kx = hipX - (brute ? 2.5f : 4.5f) + s, ky = G - (brute ? 8.f : 9.f) * sc - lift * 0.6f;
        float hx2 = hipX + (brute ? 0.5f : 1.f) + s * 0.5f, hy2 = G - (brute ? 2.2f : 4.2f) * sc - lift;
        float fx = kx - 0.5f + s, fy = G - 0.8f - lift;
        K.cap(lay, mat, hipX - 0.5f, hipY + 0.5f, z * 0.6f, bw * 0.55f, kx, ky, z, bw * 0.36f, 1.f, T_LEG);
        K.cap(lay, mat, kx, ky, z, bw * 0.33f, hx2, hy2, z, bw * 0.2f, 1.f, T_LEG);
        K.cap(lay, mat, hx2, hy2, z, bw * 0.21f, fx, fy, z, bw * 0.18f, 1.f, T_LEG);
        K.ell(lay, mat, fx - 1.f, G - 0.6f - lift, z, bw * 0.4f, 0.75f, bw * 0.22f, T_LEG);
        for (int t = 0; t < 3; t++) K.cap(L_HARD, m.claw, fx - 1.9f, G - 0.75f - lift, z + (t - 1) * 0.45f, 0.3f, fx - 2.8f, G - 0.3f - lift, z + (t - 1) * 0.45f, 0.1f);
    }
    // arms
    for (int side = 0; side < 2; side++) {
        int lay = side ? L_SOFT : L_FAR, mat = side ? m.limb : m.dark; float z = side ? zL * 1.15f : -zL * 1.15f;
        bool strike = act && side;
        float ex, ey, hx2, hy2;
        const float swing = walking ? sinf((s_an.ph + (side ? 0.5f : 0.f)) * 6.2832f) * 2.f : 0.f;
        if (brute) { ex = sx - 1.f + (side ? 0.f : 1.5f); ey = sy + 9.f * sc; hx2 = strike ? sx - 5.f : sx - 3.f + (side ? 0.f : 2.f) + swing; hy2 = strike ? sy - 6.f : G - 1.6f; if (strike) { ex = sx - 4.f; ey = sy + 2.f; } }
        else { ex = sx + 1.5f + (side ? 0.f : 1.f); ey = sy + 6.5f * sc; hx2 = strike ? sx - 7.f : sx - 4.f + (side ? 0.f : 1.f) + swing; hy2 = strike ? sy - 2.f : sy + 4.5f * sc; }
        K.cap(lay, mat, sx, sy + 1.f, z * 0.7f, bw * (brute ? 0.55f : 0.45f), ex, ey, z, bw * (brute ? 0.4f : 0.3f), 1.f, T_LEG);
        K.cap(lay, mat, ex, ey, z, bw * (brute ? 0.4f : 0.28f), hx2, hy2, z, bw * (brute ? 0.34f : 0.2f), 1.f, T_LEG);
        K.ell(lay, mat, hx2 - 0.4f, hy2 + (brute && !strike ? -0.4f : 0.4f), z, bw * (brute ? 0.38f : 0.26f), bw * (brute ? 0.3f : 0.24f), bw * 0.22f, T_LEG);
        if (!brute || strike) for (int t = 0; t < 3; t++) { float d = (t - 1) * 0.6f;
            K.cap(L_HARD, m.claw, hx2 - 1.f, hy2 + 0.4f + d, z, 0.32f, hx2 - 2.6f, hy2 + 1.6f + d * 1.4f, z, 0.08f); }
    }
    // neck and head
    float hr = (brute ? 3.4f : 3.f) * sc, hx = sx - (brute ? 3.f : 4.6f) * sc, hy = sy - (brute ? 0.5f : 2.8f) * sc;
    K.cap(L_MAIN, m.hide, sx + 0.5f, sy, 0, bw * 0.48f, hx + hr * 0.4f, hy + hr * 0.2f, 0, hr * 0.72f, 0.9f, T_NECK);
    K.ell(L_MAIN, m.hide, hx, hy, 0, hr, hr * 0.9f, hr * 0.8f, T_HEAD);
    float tipx = hx - hr * (brute ? 1.f : 1.8f), tipy = hy + hr * (brute ? 0.45f : 0.35f);
    K.cap(L_MAIN, m.hide, hx - hr * 0.3f, hy + hr * 0.15f, 0, hr * 0.62f, tipx, tipy, 0, hr * 0.46f, 0.9f, T_HEAD);
    K.cap(L_MAIN, m.hide, hx - hr * 0.05f, hy + hr * 0.58f, 0, hr * (brute ? 0.62f : 0.48f), tipx + 0.4f, tipy + hr * 0.42f + (act ? 1.f : 0.f), 0, hr * (brute ? 0.5f : 0.32f), 0.85f, T_HEAD);   // the jaw
    K.ell(L_MAIN, m.hide, hx - hr * 0.3f, hy - hr * 0.5f, hr * 0.35f, hr * 0.58f, hr * 0.28f, hr * 0.3f, T_HEAD);                                   // the brow
    K.ell(L_HARD, m.nose, tipx - hr * 0.3f, tipy - hr * 0.05f, hr * 0.15f, hr * 0.28f, hr * 0.26f, hr * 0.25f);
    for (int side = 0; side < 2; side++) {
        float z = side ? hr * 0.35f : -hr * 0.35f, o = side ? 0.f : 0.8f;
        K.cap(L_SOFT, side ? m.hide : m.dark, hx + hr * 0.4f + o, hy - hr * 0.35f, z, hr * 0.32f, hx + hr * 1.3f + o, hy - hr * (brute ? 0.8f : 1.5f), z, 0.15f, 0.4f);
    }
    if (brute) for (int side = 0; side < 2; side++) K.cap(L_HARD, m.bone, tipx + 0.9f, tipy + hr * 0.75f, side ? hr * 0.4f : -hr * 0.1f, 0.55f, tipx + 0.3f, tipy - hr * 0.45f, side ? hr * 0.4f : -hr * 0.1f, 0.15f);
    if (sp.parts & PT_HORNS) for (int side = 0; side < 2; side++) K.cap(L_HARD, m.bone, hx + 0.5f + (side ? 0.f : 0.8f), hy - hr * 0.7f, side ? hr * 0.3f : -hr * 0.3f, 0.8f, hx + 3.5f, hy - hr * 2.f, side ? hr * 0.3f : -hr * 0.3f, 0.2f);
    if (sp.parts & PT_SPINES) for (int k = 0; k < 5; k++) { float t = k / 4.f, x = sx + 1.5f + (hipX - sx) * t, y = sy - bw * 0.5f + (hipY - sy) * t - bw * 0.3f * (1.f - t); K.cap(L_HARD, m.acc, x, y + 1.f, 0, 0.6f, x + 1.4f, y - 1.8f, 0, 0.12f); }
    if (sp.parts & PT_MANE) for (int k = 0; k < 5; k++) { float t = k / 4.f, x = sx + 0.5f + (hipX - sx) * t * 0.5f, y = sy - bw * 0.5f + (hipY - sy) * t * 0.5f; K.cap(L_SOFT, m.dark, x, y + 1.f, 0, 1.5f, x + 1.6f, y - 1.4f, 0, 0.5f, 0.7f); }
    if (sp.parts & PT_SHELL) for (int k = 0; k < 3; k++) { float t = (k + 0.5f) / 3.f; K.ell(L_HARD, m.acc, sx + 1.5f + (hipX - sx) * t, sy - bw * 0.2f + (hipY - sy) * t, -0.2f, bw * 0.55f, bw * 0.5f, bw * 0.62f); }
    float eyeX = hx - hr * 0.4f, eyeY = hy - hr * 0.2f;
    if (s_an.clip == CL_DOWN) {                                                  // fallen on its back
        const float a = 1.45f, px = hipX, py = G;
        K.topple(a, px, py, G);
        K.centre(W * 0.5f);
    }
    K.bake(f, tag);
    coatPass(f, sp, tag);
    if (s_an.clip == CL_DOWN) { (void)eyeX; (void)eyeY; return; }                 // (the face is turned away)
    eyeAt(f, eyeX, eyeY, 0.55f + hr * 0.05f, 1);
    if (sp.parts & PT_EYES) { eyeAt(f, hx + 0.8f, hy - hr * 0.55f, 0.4f, 1); eyeAt(f, hx + 0.2f, hy + 0.6f, 0.35f, 1); }
    if (f.S >= 2) {
        int dk = f.mat(detail(26, 18, 18)), tooth = f.mat(detail(236, 228, 206));
        float my = tipy + hr * 0.3f + (act ? 0.5f : 0.f);
        for (float k = 0.f; k < (brute ? 3.f : 4.f); k += 0.5f) f.hpx(tipx - 0.2f + k, my + k * 0.1f, dk);
        for (float k = 0.4f; k < (brute ? 2.5f : 3.f); k += 1.f) f.hpx(tipx + k, my + 0.5f, tooth);
    }
}

// a serpent is one long tube: no segments, only a body that tapers to a tail
static void serpent(Fig& f, const Species& sp, bool act, Sculpt& K, uint8_t* tag) {
    const BM& m = s_bm;
    const float W = f.w / f.S, G = f.h / f.S - 1.f, cx = W * 0.5f;
    K.reset(); K.K[L_MAIN] = 7.f;
    float ph = (act ? 1.3f : 0.f) + s_an.ph * 6.2832f;
    float px = cx + 21.f, py = G - 0.8f, pr = 0.35f;
    float hx = 0, hy = 0;
    for (int k = 1; k <= 16; k++) {
        float t = k / 16.f, x = cx + 21.f - t * 34.f, rise = t > 0.74f ? (t - 0.74f) * 38.f : 0.f;
        float r = 0.45f + 2.0f * sinf(fminf(1.f, t * 1.15f) * 2.75f);
        float y = G - r - 0.1f - fabsf(sinf(t * 6.f + ph)) * 1.2f * (1.f - t) - rise;
        K.cap(L_MAIN, m.hide, px, py, sinf(t * 6.f + ph) * 1.5f, pr, x, y, sinf((t + 0.06f) * 6.f + ph) * 1.5f, r, 1.f, T_BODY);
        px = x; py = y; pr = r; hx = x; hy = y;
    }
    float hr = 2.3f;
    hx -= 1.f; hy -= 0.6f;
    K.ell(L_MAIN, m.hide, hx, hy, 0, hr * 1.2f, hr * 0.78f, hr * 0.75f, T_HEAD);
    K.cap(L_MAIN, m.hide, hx - hr * 0.5f, hy + 0.2f, 0, hr * 0.65f, hx - hr * 1.8f, hy + 0.5f, 0, hr * 0.42f, 0.85f, T_HEAD);
    K.ell(L_MAIN, m.hide, hx - hr * 0.2f, hy - hr * 0.45f, hr * 0.3f, hr * 0.55f, hr * 0.28f, hr * 0.3f, T_HEAD);   // the brow scale
    if (sp.parts & PT_HORNS) for (int side = 0; side < 2; side++) K.cap(L_HARD, m.bone, hx + 0.6f + (side ? 0.f : 0.6f), hy - 1.f, side ? 0.8f : -0.8f, 0.5f, hx + 2.8f, hy - 3.6f, side ? 0.8f : -0.8f, 0.15f);
    if (sp.parts & PT_SPINES) for (int k = 2; k < 12; k += 2) { float t = k / 16.f; float x = cx + 21.f - t * 34.f, y = G - 3.8f; K.cap(L_HARD, m.acc, x, y + 1.f, 0, 0.45f, x + 0.6f, y - 1.6f, 0, 0.1f); }
    K.bake(f, tag);
    coatPass(f, sp, tag);
    eyeAt(f, hx - hr * 0.45f, hy - hr * 0.2f, 0.6f, 2);
    if (sp.parts & PT_EYES) eyeAt(f, hx + 0.4f, hy - hr * 0.5f, 0.4f, 2);
    if (f.S >= 2) {
        int dk = f.mat(detail(26, 18, 18)), tongue = f.mat(detail(200, 44, 56));
        for (float k = 0.f; k < hr * 1.6f; k += 0.5f) f.hpx(hx - hr * 1.95f + k, hy + hr * 0.3f + k * 0.05f, dk);
        f.hpx(hx - hr * 2.05f, hy - 0.1f, dk);
        float tl = act ? 2.4f : 1.4f;
        for (float k = 0.f; k < tl; k += 0.5f) f.hpx(hx - hr * 2.2f - k, hy + 0.5f + (k > tl - 0.6f ? -0.4f : 0.f), tongue);
        f.hpx(hx - hr * 2.2f - tl, hy + 0.9f, tongue);
    }
}

// what a painting works on: its canvas, its sculpt and its tags (a frame built over several ticks has its own)
static Fig* s_bf = nullptr; static Sculpt* s_bK = nullptr; static uint8_t* s_btag = nullptr;
static void beastPaint(const Species& sp, bool act) {
    Fig& f = s_bf ? *s_bf : *canvas();
    static Sculpt* K0 = nullptr; static uint8_t* tag0 = nullptr;
    if (!K0) { K0 = (Sculpt*)memSlow(sizeof(Sculpt)); tag0 = (uint8_t*)memSlow(128 * 128); if (!K0 || !tag0) { K0 = nullptr; return; } }
    Sculpt* K = s_bK ? s_bK : K0; uint8_t* tag = s_btag ? s_btag : tag0;
    if (Sculpt::mode() != 2) memset(tag, 0, 128 * 128);              // (a staged frame's last pass keeps the tags its carving wrote)
    const bool hi = f.S >= 2;
    BM& m = s_bm;
    m.hide = M(f, sp.hide); m.dark = M(f, sp.hide, 0.7f); m.acc = M(f, sp.accent);
    m.belly = f.mat(merged(f.mats[M(f, sp.belly) - 1]));
    { Mat b = f.mats[m.hide - 1]; for (int i = 0; i < 3; i++) b.t[i] = T(b.t[i], 0.68f); m.back = f.mat(merged(b)); }
    { Mat b = f.mats[m.hide - 1]; for (int i = 0; i < 3; i++) b.t[i] = T(b.t[i], 0.55f); m.mark = f.mat(merged(b)); }
    m.eye = f.mat(solid(sp.eye[0], sp.eye[1], sp.eye[2]));
    m.lid = f.mat(detail((uint8_t)(sp.hide[0] * 0.3f), (uint8_t)(sp.hide[1] * 0.3f), (uint8_t)(sp.hide[2] * 0.3f)));
    m.bone = f.mat(tones(226, 214, 186)); m.claw = f.mat(tones(52, 44, 38));
    m.nose = f.mat(tones(40, 32, 34)); m.pink = f.mat(tones(196, 132, 128));
    { Mat b = f.mats[m.hide - 1]; b.t[0].r ^= 1; b.t[1].r ^= 1; m.limb = f.mat(b); }        // the hide, on a limb that crosses the body: drawn with a contour
    int hide = m.hide, belly = m.belly, dark = m.dark, acc = m.acc, eye = m.eye, bone = m.bone, claw = m.claw;
    const float W = f.w / f.S, H = f.h / f.S, G = H - 1.f, cx = W * 0.5f;
    switch (sp.form) {
        case F_BOAR: case F_DEER: case F_GOAT: case F_HARE: case F_OX: case F_CANID: case F_CAT: case F_TOAD:
            quad(f, sp, act, false, *K, tag); break;
        case F_DRAKE: {
            Species s2 = sp; s2.form = F_CAT;                                              // a great cat's frame, a reptile's head, winged
            float up = act ? -5.f : s_an.clip == CL_RUN ? -3.f * cosf(s_an.ph * 6.2832f) : 0.f;
            const bool down = s_an.clip == CL_DOWN;
            const float shx = cx - 5.f + (s_an.clip == CL_STRIKE && s_an.fi == 1 ? -1.6f : 0.f), shy = G - 18.f + (down ? 4.6f : 0.f);   // the shoulder
            auto wing = [&](float dx, float dy, int mem, int arm) {
                float wx = shx + (down ? 12.f : 6.f) + dx, wy = shy - (down ? 6.f : 15.f) + up + dy;   // the wrist, high (or the wing spread on the ground)
                float tips[4][2] = {{wx + 14.f, wy - 3.f}, {wx + 15.f, wy + 6.f}, {wx + 12.f, wy + 13.f}, {wx + 5.f, wy + 16.f}};
                if (down) for (int k = 0; k < 4; k++) { tips[k][1] = fminf(tips[k][1] - 3.f, G - 1.f); }
                float prevx = shx + 8.f + dx, prevy = shy + 2.f + dy;
                for (int k = 3; k >= 0; k--) {
                    float mx = (prevx + tips[k][0]) * 0.5f - 1.2f, my = (prevy + tips[k][1]) * 0.5f - 1.4f;   // the scallop's curve inward
                    float tri[8] = {wx, wy, prevx, prevy, mx, my, tips[k][0], tips[k][1]};
                    f.poly(tri, 4, mem);
                    prevx = tips[k][0]; prevy = tips[k][1];
                }
                f.capsule(shx + dx, shy + dy, wx, wy, 1.4f, 0.9f, arm);                       // the arm
                for (int k = 0; k < 4; k++) f.capsule(wx, wy, tips[k][0], tips[k][1], 0.55f, 0.22f, arm);   // the fingers
                f.capsule(wx, wy, wx - 1.5f, wy - 2.f, 0.5f, 0.2f, claw);                    // the thumb-claw
            };
            int memFar = M(f, sp.accent, 0.45f), memNear = M(f, sp.accent, 0.7f);
            wing(4.f, 2.f, memFar, dark);
            quad(f, s2, act, true, *K, tag);
            wing(0.f, 0.f, memNear, hide);
            break;
        }
        case F_BIPED: case F_BRUTE: biped(f, sp, act, *K, tag); break;
        case F_SERPENT: serpent(f, sp, act, *K, tag); break;
        case F_INSECT: case F_SPIDER: case F_MOTH: {
            bool spider = sp.form == F_SPIDER, moth = sp.form == F_MOTH;
            float by = moth ? G - 16.f : G - (spider ? 9.f : 7.f);
            if (moth) {
                float up = act ? -5.f : 1.f;
                float w1[8] = {cx - 1, by, cx - 13, by - 11 + up, cx - 15, by - 2 + up, cx - 3, by + 3}; f.poly(w1, 4, acc);
                float w2[8] = {cx + 1, by, cx + 13, by - 11 + up, cx + 15, by - 2 + up, cx + 3, by + 3}; f.poly(w2, 4, acc);
                f.ellipse(cx - 9, by - 4 + up * 0.5f, 2.2f, 2.f, dark); f.ellipse(cx + 9, by - 4 + up * 0.5f, 2.2f, 2.f, dark);   // the eye-spots
                K->reset();
                K->cap(L_MAIN, hide, cx, by - 3, 0, 1.8f, cx, by + 6, 0, 1.1f, 1.f, T_BODY); K->ell(L_MAIN, hide, cx, by - 4.6f, 0, 1.6f, 1.5f, 1.4f, T_HEAD);
                K->bake(f, tag);
                f.capsule(cx - 0.6f, by - 5.5f, cx - 3.f, by - 9.f, 0.25f, 0.2f, dark); f.capsule(cx + 0.6f, by - 5.5f, cx + 3.f, by - 9.f, 0.25f, 0.2f, dark);
                f.ellipse(cx - 0.8f, by - 4.8f, 0.4f, 0.4f, eye); f.ellipse(cx + 0.8f, by - 4.8f, 0.4f, 0.4f, eye);
                break;
            }
            int legs = spider ? 4 : 3;
            for (int pass = 0; pass < 2; pass++)                                            // far legs, then near: chitin, jointed
                for (int i = 0; i < legs; i++) {
                    float lx = cx - 3.f + i * (spider ? 2.6f : 3.4f) + (pass ? 0.8f : 0.f), sw = ((i + pass) & 1) == ((act || ((s_an.clip == CL_WALK || s_an.clip == CL_RUN) && (s_an.fi & 1))) ? 1 : 0) ? 1.4f : -1.f;
                    float kx = lx - 2.5f + sw * 0.5f - (spider ? 1.5f : 0.f) + i * (spider ? 1.2f : 0.6f), ky = by - (spider ? 6.f : 3.f);
                    f.capsule(lx, by, kx, ky, 0.55f, 0.45f, pass ? hide : dark); f.capsule(kx, ky, kx - 1.f + sw + (spider ? i * 0.6f - 1.f : 0.f), G - 0.5f, 0.45f, 0.3f, pass ? hide : dark);
                }
            if (spider) {
                f.ellipse(cx + 5.f, by - 1.f, 6.f, 5.f, hide);                              // the abdomen
                if (sp.coat >= 2) for (int k = 0; k < 4; k++) f.ellipse(cx + 4.f + (k & 1) * 2.f, by - 3.f + k * 1.2f, 0.7f, 0.5f, acc);
                f.ellipse(cx - 2.f, by, 3.2f, 2.7f, hide);
                for (int k = 0; k < 4; k++) f.ellipse(cx - 4.2f + (k & 1) * 0.9f, by - 1.2f + (k >> 1) * 0.9f, 0.4f, 0.4f, eye);
                f.capsule(cx - 4.5f, by + 1.f, cx - 5.5f, by + 3.f, 0.5f, 0.25f, claw);
            } else {                                                                         // a mantis or a beetle
                f.ellipse(cx + 6.f, by - 1.f, 6.f, 3.6f, sp.parts & PT_SHELL ? acc : hide);
                f.capsule(cx - 1.f, by - 1.f, cx - 5.f, by - 6.f, 1.6f, 1.2f, hide);             // the thorax, rising
                f.ellipse(cx - 6.f, by - 7.f, 2.2f, 1.9f, hide);
                f.ellipse(cx - 7.2f, by - 7.4f, 0.8f, 0.8f, eye);
                f.capsule(cx - 6.f, by - 8.5f, cx - 9.f, by - 13.f, 0.25f, 0.2f, dark); f.capsule(cx - 5.5f, by - 8.5f, cx - 6.5f, by - 13.5f, 0.25f, 0.2f, dark);
                float ra = act ? -3.f : 0.f;                                                  // the raptorial forelegs, folded or striking
                f.capsule(cx - 4.5f, by - 4.5f, cx - 8.f, by - 2.f + ra, 0.8f, 0.6f, hide); f.capsule(cx - 8.f, by - 2.f + ra, cx - 7.f + ra, by - 6.f + ra, 0.6f, 0.35f, claw);
            }
            break;
        }
        case F_BAT: case F_BIRD: {
            float by = G - 18.f, up = act ? -6.f : 2.f;
            if (s_an.clip == CL_WALK || s_an.clip == CL_RUN) { up = -6.f + 8.f * (0.5f + 0.5f * cosf(s_an.ph * 6.2832f)); by += sinf(s_an.ph * 6.2832f) * 0.8f; }
            if (s_an.clip == CL_DOWN) { by = G - 3.f; up = 4.f; }
            bool bird = sp.form == F_BIRD;
            K->reset();
            if (bird) {
                // the wing raised behind: an arm of coverts and a fan of long flight feathers, each its own blade
                float wx = cx + 1.f, wy = by - 2.f, tx2 = cx + 9.f, ty2 = by - 10.f + up;
                for (int k = 0; k < 7; k++) {                                            // primaries and secondaries, longest at the tip
                    float t = k / 6.f, bx2 = wx + (tx2 - wx) * (0.35f + t * 0.65f), by2 = wy + (ty2 - wy) * (0.35f + t * 0.65f);
                    float ang = -0.2f - t * 0.9f + (act ? -0.4f : 0.f), L2 = 5.5f + t * 4.5f;
                    K->cap(L_FAR, dark, bx2, by2, -1.f - k * 0.1f, 0.85f, bx2 + cosf(ang) * L2, by2 + sinf(ang) * L2 * 0.4f + L2 * 0.55f * (1.f - t), -1.f - k * 0.1f, 0.3f, 0.3f);
                }
                K->cap(L_FAR, hide, wx, wy, -0.6f, 1.8f, tx2, ty2, -0.6f, 1.f, 0.5f);         // the leading edge, coverts over the bones
                for (int k = 0; k < 4; k++) { float t = (k + 0.5f) / 4.f; K->cap(L_FAR, dark, cx + 3.f + k * 1.f, by - 0.5f, -0.4f, 0.8f, cx + 9.f + k * 0.6f, by - 1.2f + k * 0.9f, -0.4f, 0.35f, 0.35f); (void)t; }   // the tail's fan
                K->ell(L_MAIN, hide, cx, by, 0, 4.4f, 3.1f, 3.f, T_BODY);
                K->cap(L_MAIN, hide, cx - 2.f, by - 1.f, 0, 2.4f, cx - 4.f, by - 2.f, 0, 2.f, 1.f, T_NECK);
                K->ell(L_MAIN, hide, cx - 4.3f, by - 2.2f, 0, 2.2f, 2.f, 1.9f, T_HEAD);
                K->bake(f, tag);
                coatPass(f, sp, tag);
                float bk[6] = {cx - 6.f, by - 2.6f, cx - 9.f, by - 1.6f, cx - 6.f, by - 1.f}; f.poly(bk, 3, f.mat(tones(220, 170, 60)));
                eyeAt(f, cx - 4.8f, by - 2.7f, 0.5f, 1);
                f.capsule(cx, by + 3.f, cx - 0.5f, by + 6.f, 0.3f, 0.25f, claw);
            } else {
                for (int side = -1; side <= 1; side += 2) {                              // membranes stretched on finger-bones
                    float ax = cx + side * 2.f, ay = by - 1.f;
                    float w[10] = {ax, ay, cx + side * 9.f, by - 7.f + up, cx + side * 15.f, by - 5.f + up, cx + side * 12.f, by + 1.f + up * 0.3f, cx + side * 4.f, by + 3.f};
                    f.poly(w, 5, dark);
                    for (int k = 0; k < 3; k++) f.capsule(ax, ay, cx + side * (9.f + k * 3.f), by - 7.f + up + k * 2.5f, 0.35f, 0.2f, hide);
                }
                K->ell(L_MAIN, hide, cx, by + 0.3f, 0, 2.7f, 3.5f, 2.4f, T_BODY);
                K->ell(L_MAIN, hide, cx, by - 4.f, 0, 2.2f, 2.f, 2.f, T_HEAD);
                K->cap(L_SOFT, hide, cx - 1.4f, by - 5.f, 0.3f, 0.8f, cx - 2.6f, by - 8.f, 0.3f, 0.25f, 0.5f);
                K->cap(L_SOFT, hide, cx + 1.4f, by - 5.f, 0.3f, 0.8f, cx + 2.6f, by - 8.f, 0.3f, 0.25f, 0.5f);
                K->bake(f, tag);
                coatPass(f, sp, tag);
                eyeAt(f, cx - 0.9f, by - 4.2f, 0.4f, 1); eyeAt(f, cx + 0.9f, by - 4.2f, 0.4f, 1);
            }
            break;
        }
        case F_WISP: {
            float by = G - 16.f - (act ? 3.f : 0.f) + sinf(s_an.ph * 6.2832f) * 1.2f + (s_an.clip == CL_DOWN ? 8.f : 0.f);
            int glow = f.mat(solid(sp.accent[0], sp.accent[1], sp.accent[2])), core = f.mat(solid(sp.eye[0], sp.eye[1], sp.eye[2]));
            f.ellipse(cx, by, 4.5f, 5.5f, glow); f.ellipse(cx, by, 2.2f, 2.6f, core);
            for (int k = 0; k < 5; k++) f.capsule(cx - 2.f + k, by + 5.f, cx - 3.f + k * 1.4f, by + 10.f + (k & 1) * 2.f, 0.5f, 0.2f, glow);
            break;
        }
        default: break;
    }
    (void)belly; (void)bone;
    if (hi && (sp.form == F_INSECT || sp.form == F_SPIDER || sp.form == F_MOTH)) {     // chitin eyes catch the light
        int glint = f.mat(detail(255, 255, 245));
        for (int y = 1; y < f.h; y++) for (int x = 1; x < f.w; x++) if (f.at(x, y) == eye && f.at(x - 1, y) != eye && f.at(x, y - 1) != eye) f.raw(x, y, glint);
    }
}

struct BSlot { uint32_t key; uint32_t used; ActorFrame fr; uint8_t px[128 * 96]; uint16_t rgb[128 * 96]; };   // a near frame (true colour kept)
struct FSlot { uint32_t key; uint32_t used; ActorFrame fr; uint8_t px[64 * 64]; };                             // a far one
// the folk are people, of their own kin: dressed by the kit like anyone, small, big-eared, their skin their land's
static const ActorFrame* folkFrame(const Species& S, int sp, uint8_t frame, bool hi, ActorFrame& fr, uint8_t* px, uint16_t* rgb) {
    static const uint8_t SKIN[8] = {kit::KM_SKIN_DUSK, kit::KM_SKIN_ASH, kit::KM_SKIN_MOSS, kit::KM_SKIN_CLAY, kit::KM_SKIN_ASH, kit::KM_SKIN_MOSS, kit::KM_SKIN_DUSK, kit::KM_SKIN_MOSS};
    static const uint8_t ROLE[4] = {6, 12, 10, 0};
    uint32_t h = s_spSeed * 977u + (uint32_t)sp * 131u;
    kit::Look w = {h, ROLE[h % 4u], (uint8_t)(1u << (h >> 3) % 8u), (uint8_t)((h >> 7) & 1u), 1, (uint8_t)(S.land & 3), 0};
    kit::Recipe r = kit::wardrobe(w);
    r.kin = 1; r.build = kit::KB_CHILD;
    r.mat[kit::KS_SKIN] = SKIN[S.land & 7];
    r.mat[kit::KS_GLOW] = S.land == 6 ? kit::KM_FROSTLIGHT : S.land == 2 ? kit::KM_BANE : kit::KM_LAMPLIGHT;
    r.part[kit::KC_HAT] = kit::P_NONE;
    kit::paintFigure(r, frame, hi);
    Fig* F = canvas();
    F->outline = {30, 20, 14};
    if (!bakeTo(*F, hi ? 52.f : 26.f, fr, px, hi ? rgb : nullptr)) return nullptr;
    return &fr;
}
constexpr int BCACHE_N = 16, FCACHE_N = 48;                              // near frames ~37 KB each, far ~4 KB (PSRAM)
static BSlot* s_bc = nullptr;
static FSlot* s_fc = nullptr;
static uint32_t s_bt = 0;
static uint32_t bkey(int sp, uint8_t clip, uint8_t fi, bool hi) {
    uint32_t k = s_spSeed * 2654435761u ^ ((uint32_t)sp << 9 | (uint32_t)clip << 5 | (uint32_t)fi << 1 | (hi ? 1u : 0u)) * 0x9E3779B1u;
    return k | 1u;
}
// frames the world is about to want, painted one per pump
struct BReq { int16_t sp; uint8_t clip, fi; bool hi; };
static BReq s_q[16]; static int s_qn = 0;
struct CJob { bool on; uint32_t key; int16_t sp; uint8_t clip, fi; bool hi, act; int phase, y; Fig* F; Sculpt* K; uint8_t* tag; uint32_t *sk, *su; uint8_t* px; uint16_t* rgb; };
static CJob s_cj;
static bool cachesReady() {
    if (!s_bc) { s_bc = (BSlot*)memSlow(sizeof(BSlot) * BCACHE_N); if (!s_bc) return false; memset(s_bc, 0, sizeof(BSlot) * BCACHE_N); }
    if (!s_fc) { s_fc = (FSlot*)memSlow(sizeof(FSlot) * FCACHE_N); if (!s_fc) return false; memset(s_fc, 0, sizeof(FSlot) * FCACHE_N); }
    return true;
}
// find a frame, or the least-recently-used slot to paint it into
static ActorFrame* lookup(uint32_t key, bool hi, uint32_t*& slotKey, uint32_t*& slotUsed, uint8_t*& px, uint16_t*& rgb) {
    int n = hi ? BCACHE_N : FCACHE_N, lru = 0;
    for (int i = 0; i < n; i++) {
        uint32_t k = hi ? s_bc[i].key : s_fc[i].key, u = hi ? s_bc[i].used : s_fc[i].used;
        if (k == key) { if (hi) { s_bc[i].used = s_bt; return &s_bc[i].fr; } s_fc[i].used = s_bt; return &s_fc[i].fr; }
        if (u < (hi ? s_bc[lru].used : s_fc[lru].used)) lru = i;
    }
    if (hi) { slotKey = &s_bc[lru].key; slotUsed = &s_bc[lru].used; px = s_bc[lru].px; rgb = s_bc[lru].rgb; return nullptr; }
    slotKey = &s_fc[lru].key; slotUsed = &s_fc[lru].used; px = s_fc[lru].px; rgb = nullptr; return nullptr;
}
static_assert(offsetof(BSlot, fr) == offsetof(FSlot, fr), "near and far slots share a head");
static ActorFrame* frameOf(uint32_t* slotKey) {      // the ActorFrame that sits beside a slot's key (both kinds of slot begin alike)
    return (ActorFrame*)((uint8_t*)slotKey + offsetof(BSlot, fr));
}
static const ActorFrame* paintInto(uint32_t* slotKey, uint32_t* slotUsed, uint8_t* px, uint16_t* rgb, int sp, uint8_t clip, uint8_t fi, bool hi, uint32_t key) {
    const Species& S = s_sp[sp];
    Fig* F = canvas();
    ActorFrame& fr = *frameOf(slotKey);
    *slotKey = 0;
    bool tall = S.plan == BP_BIPED && clip != CL_DOWN;            // (a fallen biped lies long)
    s_an.clip = clip < CL_N ? clip : CL_STAND; s_an.fi = fi; s_an.ph = (float)fi / (float)clipFrames(s_an.clip);
    bool act = clip == CL_STRIKE && fi == 1;
    const ActorFrame* out = nullptr;
    if (S.form == F_FOLK) out = folkFrame(S, sp, (clip == CL_WALK || clip == CL_RUN) ? (uint8_t)(2 + (fi % 4) * 2) : act ? 1 : 0, hi, fr, px, rgb);   // the folk walk like people
    else {
        F->init(tall ? 40 : 64, tall ? 64 : 48, hi ? 2 : 1);
        if (S.niche == 4) F->outline = {30, 20, 14};
        beastPaint(S, act);
        float ppm = (hi ? 2.f : 1.f) * (tall ? 26.f : 22.f) / fmaxf(1.f, (0.7f + S.size * 0.3f) * (S.niche == 5 ? 1.35f : 1.f));
        if (bakeTo(*F, ppm, fr, px, hi ? rgb : nullptr)) out = &fr;
    }
    s_an = {CL_STAND, 0, 0.f};
    if (out) { *slotKey = key; *slotUsed = s_bt; }
    return out;
}
const ActorFrame* beastFrameA(int sp, uint8_t clip, uint8_t fi, bool hi, bool mayPaint) {
    if (!s_sp || sp < 0 || sp >= 48 || !ready() || !cachesReady()) return nullptr;
    if (clip >= CL_N) clip = CL_STAND;
    fi = (uint8_t)(fi % clipFrames(clip));
    uint32_t key = bkey(sp, clip, fi, hi);
    s_bt++;
    uint32_t *sk, *su; uint8_t* px; uint16_t* rgb;
    if (ActorFrame* f = lookup(key, hi, sk, su, px, rgb)) return f;
    if (!mayPaint) {                                                     // not yet: ask for it, and make do
        bool have = false;
        for (int i = 0; i < s_qn; i++) if (s_q[i].sp == sp && s_q[i].clip == clip && s_q[i].fi == fi && s_q[i].hi == hi) have = true;
        if (s_cj.on && s_cj.key == key) have = true;
        if (!have && s_qn < 16) s_q[s_qn++] = BReq{(int16_t)sp, clip, fi, hi};
        return nullptr;
    }
    return paintInto(sk, su, px, rgb, sp, clip, fi, hi, key);
}
const ActorFrame* beastFrame(int sp, bool act, bool hi) { return beastFrameA(sp, act ? CL_STRIKE : CL_STAND, act ? 1 : 0, hi, true); }
void bestiaryPump() { bestiaryPumpFor(0xFFFFFFFFu, false); }
// A creature's frame over several ticks, in parts: (0) its drawing up to the carving, (1..) the carving a band of rows at a
// time, then its drawing again past the carving (the face, the coat; the canvas muted until the carving's point), then the
// bake a band of rows at a time into the slot it will live in. Every part puts down exactly what one go would have.
static void cjAnim() { s_an.clip = s_cj.clip < CL_N ? s_cj.clip : CL_STAND; s_an.fi = s_cj.fi; s_an.ph = (float)s_cj.fi / (float)clipFrames(s_an.clip); }
static bool cjStart(const BReq& r, uint32_t key) {
    CJob& J = s_cj;
    if (!J.F) { J.F = (Fig*)memSlow(sizeof(Fig)); J.K = (Sculpt*)memSlow(sizeof(Sculpt)); J.tag = (uint8_t*)memSlow(128 * 128); }
    if (!J.F || !J.K || !J.tag) return false;
    J.key = key; J.sp = r.sp; J.clip = r.clip; J.fi = r.fi; J.hi = r.hi; J.act = r.clip == CL_STRIKE && r.fi == 1;
    J.phase = 0; J.y = 0; J.sk = nullptr; J.on = true;
    return true;
}
static int cjStep() {                                                  // one part; returns what kind it was (0 drawing, 1 carving, 2 bake)
    CJob& J = s_cj;
    const Species& S = s_sp[J.sp];
    const bool tall = S.plan == BP_BIPED && J.clip != CL_DOWN;
    s_bf = J.F; s_bK = J.K; s_btag = J.tag;
    int kind = 0;
    if (J.phase == 0) {                                                  // the drawing, up to the carving
        J.F->init(tall ? 40 : 64, tall ? 64 : 48, J.hi ? 2 : 1);
        if (S.niche == 4) J.F->outline = {30, 20, 14};
        cjAnim(); Sculpt::asked() = false; Sculpt::mode() = 1; beastPaint(S, J.act); Sculpt::mode() = 0; J.F->mute = false;
        if (Sculpt::asked()) { J.K->begin(*J.F); J.phase = 1; }
        else J.phase = 3;                                                // (drawn without a carving: it's all down already)
    } else if (J.phase == 1) {                                           // the carving, a band of rows
        kind = 1;
        if (J.K->step(*J.F, J.tag, J.hi ? 12 : 24)) J.phase = 2;
    } else if (J.phase == 2) {                                           // the drawing past the carving
        cjAnim(); J.F->mute = true; Sculpt::mode() = 2; beastPaint(S, J.act); Sculpt::mode() = 0; J.F->mute = false;
        J.phase = 3;
    } else {                                                             // the bake, a band of rows, into its slot
        kind = 2;
        if (!J.sk) { s_bt++; if (lookup(J.key, J.hi, J.sk, J.su, J.px, J.rgb)) { J.on = false; s_bf = nullptr; s_bK = nullptr; s_btag = nullptr; return kind; } *J.sk = 0; }
        J.y = bakeRows(*J.F, J.px, J.hi ? J.rgb : nullptr, J.y, J.y + (J.hi ? 12 : 24), 24);
        *J.su = ++s_bt;
        if (J.y >= J.F->h) {
            const float ppm = (J.hi ? 2.f : 1.f) * (tall ? 26.f : 22.f) / fmaxf(1.f, (0.7f + S.size * 0.3f) * (S.niche == 5 ? 1.35f : 1.f));
            *frameOf(J.sk) = {(uint8_t)J.F->w, (uint8_t)J.F->h, ppm, J.px, J.hi ? J.rgb : nullptr};
            *J.sk = J.key;
            J.on = false;
        }
    }
    s_an = {CL_STAND, 0, 0.f};
    s_bf = nullptr; s_bK = nullptr; s_btag = nullptr;
    return kind;
}
// at most budgetUs, a part at a time (the first part of a call always goes, so the queue never stalls)
#ifdef HOST
uint32_t g_dbgBParts = 0;
#endif
uint32_t bestiaryPumpFor(uint32_t budgetUs, bool strict) {
    static uint32_t cost[4] = {300, 200, 100, 300};                   // drawing, carving band, bake band, a folk frame (running estimates)
    const uint32_t t0 = kit::nowUs();
    bool did = strict;                                                // (strict: never start a part the time left won't cover)
    if (!s_sp || !cachesReady()) return 0;
    for (;;) {
        const uint32_t used = kit::nowUs() - t0;
        if (s_cj.on) {
            const int k = s_cj.phase == 1 ? 1 : s_cj.phase == 3 ? 2 : 0;
            if (did && used + cost[k] > budgetUs) break;
            did = true;
            const uint32_t ta = kit::nowUs();
#ifdef HOST
            g_dbgBParts++;
#endif
            cjStep();
            cost[k] = (cost[k] * 3 + (kit::nowUs() - ta)) / 4;
            continue;
        }
        if (s_qn <= 0) break;
        BReq r = s_q[0];
        uint32_t key = bkey(r.sp, r.clip, r.fi, r.hi);
        uint32_t *sk, *su; uint8_t* px; uint16_t* rgb;
        s_bt++;
        if (lookup(key, r.hi, sk, su, px, rgb)) { for (int i = 1; i < s_qn; i++) s_q[i - 1] = s_q[i]; s_qn--; continue; }
        if (s_sp[r.sp].form == F_FOLK) {                                 // the folk are people: one of the kit's frames
            if (did && used + cost[3] > budgetUs) break;
            did = true;
            for (int i = 1; i < s_qn; i++) s_q[i - 1] = s_q[i]; s_qn--;
            const uint32_t ta = kit::nowUs();
            paintInto(sk, su, px, rgb, r.sp, r.clip, r.fi, r.hi, key);
            cost[3] = (cost[3] * 3 + (kit::nowUs() - ta)) / 4;
            continue;
        }
        if (!cjStart(r, key)) break;
        for (int i = 1; i < s_qn; i++) s_q[i - 1] = s_q[i]; s_qn--;
    }
    return kit::nowUs() - t0;
}

}   // namespace rpg
}   // namespace mantis
