// Rogue Mantis: the parts kit. See kit.h.
#include "kit.h"
#include "paint.h"
#include "sculpt.h"
#include "mem.h"
#include <math.h>
#include <string.h>
#include <stdlib.h>
#include <initializer_list>

namespace mantis {
namespace kit {
using namespace paint;

// ================================================================================================ the tables
//                         name           shadow          body            light           glow
const MatDef MATS[KM_N] = {
    {"FAIR",       {150, 110, 90},  {214, 176, 146}, {238, 210, 184}, 0},
    {"ROSY",       {150, 96, 72},   {206, 150, 112}, {232, 186, 150}, 0},
    {"OLIVE",      {120, 86, 56},   {182, 136, 96},  {214, 172, 128}, 0},
    {"TAWNY",      {96, 62, 40},    {150, 104, 68},  {190, 140, 98},  0},
    {"DEEP",       {52, 32, 24},    {96, 62, 42},    {136, 94, 66},   0},
    {"BLACK",      {14, 12, 16},    {34, 30, 34},    {64, 58, 62},    0},
    {"BROWN",      {40, 26, 18},    {74, 50, 32},    {112, 80, 52},   0},
    {"CHESTNUT",   {70, 34, 20},    {120, 64, 36},   {164, 100, 60},  0},
    {"AUBURN",     {96, 34, 20},    {160, 70, 36},   {206, 112, 62},  0},
    {"FLAX",       {140, 110, 60},  {200, 172, 110}, {236, 214, 156}, 0},
    {"GREY",       {110, 112, 118}, {176, 178, 184}, {206, 206, 210}, 0},
    {"WHITE",      {176, 178, 184}, {230, 230, 226}, {244, 244, 240}, 0},
    {"UNDYED",     {120, 104, 80},  {176, 160, 130}, {210, 198, 170}, 0},
    {"LINEN",      {150, 142, 120}, {206, 198, 176}, {236, 230, 212}, 0},
    {"MADDER",     {90, 26, 26},    {150, 46, 40},   {196, 82, 64},   0},
    {"WOAD",       {28, 40, 90},    {50, 72, 140},   {88, 116, 186},  0},
    {"WELD",       {140, 120, 30},  {200, 176, 60},  {236, 218, 110}, 0},
    {"MOSS",       {40, 60, 30},    {70, 96, 52},    {104, 134, 74},  0},
    {"PLUM",       {34, 26, 44},    {62, 48, 76},    {92, 74, 110},   0},
    {"CHARCOAL",   {24, 22, 24},    {48, 46, 50},    {78, 76, 80},    0},
    {"RUSSET",     {80, 38, 20},    {130, 66, 36},   {170, 98, 58},   0},
    {"OCHRE",      {120, 80, 30},   {176, 124, 52},  {214, 166, 86},  0},
    {"TEAL",       {20, 64, 64},    {36, 104, 100},  {66, 146, 136},  0},
    {"ROSE",       {130, 60, 80},   {190, 100, 120}, {226, 150, 164}, 0},
    {"SLATE",      {36, 44, 56},    {64, 76, 92},    {100, 114, 130}, 0},
    {"HEATHER",    {84, 70, 104},   {130, 112, 156}, {176, 160, 200}, 0},
    {"SNOW",       {170, 170, 176}, {222, 222, 222}, {246, 246, 244}, 0},
    {"SAFFRON",    {150, 86, 20},   {216, 136, 36},  {246, 186, 80},  0},
    {"LEATHER",    {70, 44, 28},    {110, 72, 44},   {150, 104, 66},  0},
    {"DARK HIDE",  {30, 20, 16},    {58, 40, 28},    {90, 64, 44},    0},
    {"STRAW",      {150, 120, 60},  {206, 170, 100}, {236, 210, 140}, 0},
    {"FUR",        {70, 56, 44},    {120, 100, 80},  {170, 150, 124}, 0},
    {"IRON",       {48, 50, 56},    {86, 90, 98},    {130, 134, 142}, 0},
    {"STEEL",      {96, 100, 110},  {150, 156, 166}, {206, 210, 218}, 0},
    {"BRASS",      {120, 88, 30},   {190, 150, 60},  {236, 206, 120}, 0},
    {"GOLD",       {150, 100, 20},  {226, 170, 40},  {255, 226, 120}, 0},
    {"SILVER",     {120, 124, 134}, {184, 188, 198}, {236, 238, 244}, 0},
    {"OAK",        {70, 44, 26},    {110, 74, 44},   {150, 108, 68},  0},
    {"ASH",        {130, 100, 64},  {178, 146, 100}, {214, 186, 140}, 0},
    {"EBONY",      {20, 16, 18},    {40, 32, 34},    {70, 58, 58},    0},
    {"STONE",      {70, 68, 66},    {120, 116, 110}, {164, 160, 152}, 0},
    {"GLASS",      {90, 130, 140},  {150, 196, 206}, {220, 240, 244}, 0},
    {"PARCHMENT",  {170, 144, 100}, {222, 200, 156}, {244, 232, 200}, 0},
    {"LAMPLIGHT",  {255, 200, 90},  {255, 232, 120}, {255, 248, 200}, 1},
    {"MOTHLIGHT",  {150, 120, 230}, {190, 160, 250}, {236, 224, 255}, 1},
    {"EMBER",      {200, 70, 20},   {240, 130, 40},  {255, 200, 90},  1},
    {"FROSTLIGHT", {110, 180, 230}, {170, 220, 250}, {230, 248, 255}, 1},
    {"BANE",       {80, 170, 60},   {130, 220, 90},  {200, 250, 160}, 1},
    {"MOSS SKIN",  {60, 96, 52},    {104, 148, 84},  {150, 190, 120}, 0},
    {"ASH SKIN",   {90, 92, 100},   {146, 148, 156}, {196, 198, 204}, 0},
    {"DUSK SKIN",  {60, 64, 110},   {104, 112, 168}, {150, 160, 210}, 0},
    {"CLAY SKIN",  {130, 70, 50},   {184, 112, 80},  {222, 160, 120}, 0},
};
const char CAT_NAMES[KC_N][8] = {"BACK", "LEGS", "GARMENT", "OVER", "BELT", "FACE", "HAIR", "HAT", "RIGHT", "LEFT", "EXTRA"};
const char BUILD_NAMES[KB_N][8] = {"SLIGHT", "AVERAGE", "STOCKY", "TALL", "STOUT", "ELDER", "CHILD"};
#define B KC_BACK
#define LG KC_LEGS
#define G KC_GARMENT
#define O KC_OVER
#define BE KC_BELT
#define FA KC_FACE
#define HA KC_HAIR
#define HT KC_HAT
#define R KC_HELD_R
#define LF KC_HELD_L
#define X KC_EXTRA
const PartDef PARTS[P_N] = {
    {"NONE", 255},
    {"PACK", B}, {"QUIVER", B}, {"FIREWOOD", B}, {"MOTH WINGS", B}, {"CAPE", B},
    {"TROUSERS", LG}, {"SKIRT", LG}, {"HOSE", LG}, {"GREAVES", LG},
    {"TUNIC", G}, {"ROBE", G}, {"DRESS", G}, {"COAT", G}, {"SMOCK", G}, {"MAIL", G}, {"PLATE", G}, {"JERKIN", G}, {"RAG ROBE", G},
    {"APRON", O}, {"TABARD", O}, {"MANTLE", O}, {"SHAWL", O}, {"CLOAK", O}, {"SASH", O}, {"STOLE", O}, {"VEST", O},
    {"BELT", BE}, {"ROPE BELT", BE}, {"BELT POUCH", BE},
    {"STUBBLE", FA}, {"BEARD", FA}, {"LONG BEARD", FA}, {"FORK BEARD", FA}, {"MOUSTACHE", FA}, {"MASK", FA}, {"SPECTACLES", FA}, {"FRECKLES", FA},
    {"SHORT", HA}, {"LONG", HA}, {"BRAID", HA}, {"BUN", HA}, {"WILD", HA}, {"TAIL", HA}, {"BALDING", HA}, {"CURLS", HA},
    {"STRAW HAT", HT}, {"CAP", HT}, {"HOOD", HT}, {"KETTLE HELM", HT}, {"GREAT HELM", HT}, {"CANDLE HELM", HT}, {"WIZARD HAT", HT},
    {"KERCHIEF", HT}, {"COIF", HT}, {"WIDE HAT", HT}, {"FEATHER CAP", HT}, {"ANTENNAE", HT}, {"CIRCLET", HT},
    {"STAFF", R}, {"ORB STAFF", R}, {"SPEAR", R}, {"SWORD", R}, {"PITCHFORK", R}, {"PICK", R}, {"HAMMER", R}, {"WALK STICK", R},
    {"POLE", R}, {"KNIFE", R}, {"BOW", R}, {"MOTH NET", R}, {"QUILL", R}, {"BROOM", R}, {"SCYTHE", R}, {"LADLE", R},
    {"BASKET", LF}, {"LANTERN", LF}, {"SHIELD", LF}, {"BUCKET", LF}, {"BOOK", LF}, {"MUG", LF}, {"SCROLL", LF}, {"SACK", LF}, {"FLASK", LF}, {"POTS", LF},
    {"SATCHEL", X}, {"NECKLACE", X}, {"SCARF", X}, {"FLOWER", X}, {"KEYS", X}, {"POUCH", X},
};
#undef B
#undef LG
#undef G
#undef O
#undef BE
#undef FA
#undef HA
#undef HT
#undef R
#undef LF
#undef X

// ================================================================================================ painting a person
struct Pose {
    float cx, G, hy, hrx, hry, sy, hip, hem, rw0, rw1, spread, arm, belly, lean;
    bool act;
    float lhx, lhy, rhx, rhy;       // hands
    float lift[2], step[2];         // each foot (0 left, 1 right): raised off the ground, and moved out or in (a stride, seen from the front)
    float bust, hemSw, hair;        // the soft things, a beat behind the body: the bust's rise and fall, a long hem's swing, long hair's swing
};
// the frames a person has: standing, the gesture, and four of a walk
enum : uint8_t { FR_IDLE, FR_ACT, FR_WALK0, FR_N = FR_WALK0 + 8 };
static Pose poseFor(uint8_t build, uint8_t frame, uint8_t sex, uint8_t age) {
    const bool act = frame == FR_ACT;
    Pose p;
    p.lift[0] = p.lift[1] = p.step[0] = p.step[1] = 0.f; p.bust = p.hemSw = p.hair = 0.f;
    p.cx = 24; p.G = 63; p.hy = 15; p.hrx = 5.4f; p.hry = 6.1f; p.sy = 24; p.hip = 40; p.hem = 51;
    p.rw0 = 8; p.rw1 = 11; p.spread = 10; p.arm = 14; p.belly = 0; p.lean = 0;
    switch (build) {
        case KB_SLIGHT: p.rw0 = 7; p.rw1 = 9; p.spread = 8.5f; break;
        case KB_STOCKY: p.hy = 16; p.sy = 25; p.rw0 = 10; p.rw1 = 12; p.spread = 11.5f; p.hrx = 5.8f; break;
        case KB_TALL: p.hy = 13; p.sy = 22; p.hip = 38; p.hem = 49; p.arm = 15; break;
        case KB_STOUT: p.rw0 = 9; p.rw1 = 12; p.spread = 11.f; p.belly = 1; p.hrx = 5.8f; break;
        case KB_ELDER: p.hy = 18; p.sy = 26.5f; p.hip = 42; p.hem = 52; p.lean = 1.5f; p.arm = 13; break;
        case KB_CHILD: p.hy = 37; p.sy = 44; p.hip = 52; p.hem = 57; p.hrx = 4.2f; p.hry = 4.8f; p.rw0 = 5.5f; p.rw1 = 7; p.spread = 6.5f; p.arm = 9; break;
        default: break;
    }
    if (sex && build != KB_CHILD) {                       // a woman: narrower shoulders, a waist, a finer head on a longer neck
        p.rw0 -= 1.3f; p.spread -= 1.2f; p.hrx -= 0.35f; p.hry -= 0.25f; p.hy -= 0.2f;
        if (build == KB_STOCKY) { p.rw0 += 0.5f; p.spread += 0.4f; }
    }
    if (age == 2 && build != KB_ELDER) { p.hy += 1; p.sy += 1; p.lean += 0.8f; }
    p.act = act;
    p.lhx = p.cx - p.spread - 1 + p.lean; p.lhy = p.sy + p.arm - 1;
    if (act) { p.rhx = p.cx + p.spread + 5; p.rhy = p.sy - 6; }
    else { p.rhx = p.cx + p.spread + 1 + p.lean; p.rhy = p.sy + p.arm - 2; }
    if (frame >= FR_WALK0 && frame < FR_N) {                // the walk: one foot lifts while the other bears the weight; arms swing against the legs
        const float ph = (frame - FR_WALK0) / 8.f * 6.2832f, k = build == KB_CHILD ? 0.7f : 1.f;
        p.bust = 0.8f * sinf(2.f * ph - 1.3f) * k;           // a beat behind each step's rise and fall
        p.hemSw = 1.4f * sinf(ph - 0.75f) * k;                  // swung by the hips, lagging them
        p.hair = -1.4f * sinf(ph - 0.95f) * k;
        for (int i = 0; i < 2; i++) {
            float c = cosf(ph + i * 3.1416f);
            p.lift[i] = (c > 0.f ? c : 0.f) * 3.4f * k;         // the swinging foot, off the ground
            p.step[i] = -sinf(ph + i * 3.1416f) * 0.5f * k;     // and drawn in toward the line of the stride
        }
        float bob = -(1.f - fabsf(sinf(ph))) * 1.1f * k;        // highest as the legs pass (the lifted foot under the hip)
        p.hy += bob; p.sy += bob; p.hip += bob;
        float sw = sinf(ph) * 2.4f * k;                          // the arm against the leg: forward reads as up, from the front
        p.lean += sinf(ph) * 0.9f * k;                           // the weight shifting over the planted foot
        p.lhy += bob - (sw > 0.f ? sw : 0.f); p.rhy += bob - (sw < 0.f ? -sw : 0.f);
        p.lhx += sw * 0.45f; p.rhx += sw * 0.45f;
    }
    return p;
}

struct Ctx {
    Fig* f;
    int m[KS_N];
    int fixedOf[KM_N];
    int eye, boot, chemise;
    const Recipe* r;
    Pose p;
};
static int mk(Fig& f, uint8_t km) {
    const MatDef& d = MATS[km < KM_N ? km : 0];
    if (d.glow) return f.mat(solid(d.m[0], d.m[1], d.m[2]));
    return f.mat(tones3({d.d[0], d.d[1], d.d[2]}, {d.m[0], d.m[1], d.m[2]}, {d.l[0], d.l[1], d.l[2]}));
}
static int fx(Ctx& c, uint8_t km) { if (c.fixedOf[km] <= 0) c.fixedOf[km] = mk(*c.f, km); return c.fixedOf[km]; }
static int lit(Ctx& c, uint8_t km) {          // the bright tone of a glow, a single pixel of light
    const MatDef& d = MATS[km];
    return c.f->mat(solid(d.l[0], d.l[1], d.l[2]));
}

static void sweep(Fig& f, float x0, float y0, float x1, float y1, float r0, float r1, int mat);
static int variant(Fig& f, int mat, float k);
static void boots(Ctx& c) {
    Fig& f = *c.f; const Pose& p = c.p;
    const bool fem = c.r->sex && c.r->build != KB_CHILD;
    float w = fem ? 1.6f : 2.1f;
    for (int side = -1; side <= 1; side += 2) {
        const int i = side > 0 ? 1 : 0;
        float x = p.cx + side * (fem ? 2.2f : 2.8f) - side * p.step[i], y = p.G - p.lift[i];
        sweep(f, x, y - 4.5f, x, y - 1.2f, w, w + 0.2f, c.m[KS_LEATHER]);
        f.ellipse(x + side * 0.8f, y - 0.8f + p.lift[i] * 0.15f, w + 0.9f, 1.f - p.lift[i] * 0.15f, c.m[KS_LEATHER]);   // the toe (foreshortened as it lifts)
    }
}
static void bodyPoly(Fig& f, const Pose& p, float top, float bot, float w0, float w1, int mat) {
    float L = p.lean * 0.5f, sw = p.hemSw * fminf(1.f, fmaxf(0.f, (bot - p.hip) / (p.G - p.hip)));
    float q[8] = {p.cx - w0 + L, top, p.cx + w0 + 1 + L, top, p.cx + w1 + 1 + sw, bot, p.cx - w1 + sw, bot};
    f.poly(q, 4, mat);
}
// The body under the clothes: a man's chest and a straight waist; a woman's bust, waist and the curve of her hips.
// The body under the clothes. A man: chest, a straight waist. A woman: her bust (its own forms, so the light rounds
// each and finds the line between), the waist, the swell of her hips; and a neckline cut as the clothes of the period were.
static int variant(Fig& f, int mat, float k) {          // the same stuff, a hair different: its own shape to the light
    const Mat& M = f.mats[mat - 1];
    auto sc = [&](const RGB& c) { return RGB{(uint8_t)fminf(255.f, c.r * k), (uint8_t)fminf(255.f, c.g * k), (uint8_t)fminf(255.f, c.b * k)}; };
    Mat v = tones3(sc(M.t[0]), sc(M.t[1]), sc(M.t[2])); v.soft = M.soft;
    return f.mat(v);
}
static void torso(Ctx& c, float top, float bot, float hemW, int mat) {
    Fig& f = *c.f; const Pose& p = c.p;
    const Recipe& r = *c.r;
    float L = p.lean * 0.5f, cx = p.cx;
    const bool fem = r.sex && r.build != KB_CHILD;
    // the silhouette, neck to hem: a woman's shoulders slope from a slender neck; a man's are square on a thick one
    int bust = bodyBust(r), hipsN = bodyHips(r), wst = bodyWaist(r), neck = bodyNeck(r);
    float sh = p.rw0 + (fem ? 0.f : 1.f);                            // shoulder point
    float nb = fem ? 1.6f : 2.4f;                                     // neck base
    float arm = p.rw0 - (fem ? 0.9f : 0.4f);                          // under the arm
    float by = p.sy + 4.6f + bust * 0.25f, bw = fem ? p.rw0 - 0.6f + bust * 0.45f : p.rw0 + 0.3f + bust * 0.3f;
    float ub = by + 1.6f + bust * 0.3f, ubw = fem ? p.rw0 - 1.2f + bust * 0.2f : bw - 0.2f;
    float waist = p.hip - (fem ? 5.f : 3.f), ww = fem ? p.rw0 - 2.f - wst * 0.45f + p.belly * 1.5f : p.rw0 - 0.6f + p.belly * 2.f;
    float hips = p.hip + (fem ? 1.5f : 0.f), hw = fem ? p.rw0 + 0.4f + hipsN * 0.75f + p.belly : p.rw0 - 0.2f + p.belly;
    float hb = bot > hips ? fmaxf(hemW, hw) : ww + (hw - ww) * fmaxf(0.f, (bot - waist) / fmaxf(0.1f, hips - waist));
    float yTop = top - (top <= p.sy + 0.5f ? 1.2f : 0.f);
    float q[32]; int n = 0;
    auto P = [&](float x, float y) { q[n++] = x; q[n++] = y; };
    P(cx - nb + L, yTop); P(cx + nb + 1 + L, yTop);
    P(cx + sh + 1 + L, p.sy + 1.5f); P(cx + arm + 1 + L, p.sy + 4.f); P(cx + bw + 1 + L * 0.8f, by); P(cx + ubw + 1 + L * 0.7f, ub);
    P(cx + ww + 1 + L * 0.5f, fminf(waist, bot)); if (bot > waist) P(cx + hw + 1, fminf(hips, bot)); P(cx + hb + 1, bot);
    P(cx - hb, bot); if (bot > waist) P(cx - hw, fminf(hips, bot)); P(cx - ww + L * 0.5f, fminf(waist, bot));
    P(cx - ubw + L * 0.7f, ub); P(cx - bw + L * 0.8f, by); P(cx - arm + L, p.sy + 4.f); P(cx - sh + L, p.sy + 1.5f);
    f.poly(q, n / 2, mat);
    if (!(top <= p.sy + 1)) return;
    if (fem) {
        // the bust: two rounded forms of the same cloth (no seam: their shape is what the light finds)
        float br = 1.55f + bust * 0.4f, bx = 1.25f + bust * 0.28f, bcy0 = by - 0.4f, bcy = bcy0 + p.bust * (0.55f + bust * 0.25f);
        if (neck < 2) {
            for (int side = -1; side <= 1; side += 2) f.ellipse(cx + side * bx + L * 0.8f, bcy, br, br * 0.8f, mat);
        } else {
            // a low square neckline: the bodice presses her breasts up; their tops show above it, meeting at the centre
            int sk = c.m[KS_SKIN];
            float ny = bcy0 + br * 0.15f - (neck == 3 ? 0.5f : 0.f), nw = p.rw0 - 1.2f;
            f.rect(cx - nw + L, top, cx + nw + L, ny, sk);                                   // the chest above
            for (int side = -1; side <= 1; side += 2) {                                       // each breast: a round form, cut by the bodice
                float ex = cx + side * bx + L * 0.8f;
                for (float yy = bcy - br; yy <= ny; yy += 0.5f)
                    for (float xx = ex - br; xx <= ex + br; xx += 0.5f) {
                        float u = (xx - ex) / br, v = (yy - bcy) / (br * 0.8f);
                        if (u * u + v * v <= 1.f) { int ix = (int)floorf(xx * f.S + 0.5f), iy = (int)floorf(yy * f.S + 0.5f); f.rawN(ix, iy, sk, u * 0.9f, v * 0.9f); }
                    }
            }
            int deep = f.mat(detail((uint8_t)(MATS[r.mat[KS_SKIN]].d[0] * 0.95f), (uint8_t)(MATS[r.mat[KS_SKIN]].d[1] * 0.95f), (uint8_t)(MATS[r.mat[KS_SKIN]].d[2] * 0.95f)));
            float cxm = cx + L * 0.8f + 0.25f;
            for (float yy = ny; yy >= ny - br * 0.55f; yy -= 0.5f) f.hpx(cxm, yy, deep);    // the cleavage: a short shadow where they meet
            int edge = c.chemise ? c.chemise : c.m[KS_TRIM];
            for (float xx = cx - nw + L; xx <= cx + nw + L; xx += 0.5f) f.hpx(xx, ny + 0.5f + fabsf(xx - cx - L) * 0.06f, edge);   // the neckline
        }
    } else if (bust >= 2) {
        for (int side = -1; side <= 1; side += 2) f.ellipse(cx + side * 2.3f + L, by - 0.8f, 2.6f, 1.8f, mat);   // a broad chest
    }
}

// a limb: a swept round section from one radius to another
static void sweep(Fig& f, float x0, float y0, float x1, float y1, float r0, float r1, int mat) { f.capsule(x0, y0, x1, y1, r0, r1, mat); }

static void arms(Ctx& c, int sleeve) {
    Fig& f = *c.f; const Pose& p = c.p;
    const Recipe& r = *c.r;
    int skin = c.m[KS_SKIN];
    const bool fem = r.sex && r.build != KB_CHILD, puff = c.chemise != 0;
    float ru = (r.build == KB_CHILD ? 1.2f : fem ? 1.45f : 1.75f) + (puff ? 0.45f : 0.f) + (r.build == KB_STOCKY ? 0.3f : 0.f);
    float rf = (r.build == KB_CHILD ? 1.0f : fem ? 1.05f : 1.35f);
    for (int side = -1; side <= 1; side += 2) {
        bool raised = side > 0 && p.act;
        float shx = p.cx + side * (p.rw0 + (fem ? -0.2f : 0.6f) + ru * 0.35f) + p.lean * 0.5f, shy = p.sy + 1.8f;
        float hx = side < 0 ? p.lhx : p.rhx, hy = side < 0 ? p.lhy : p.rhy;
        if (!raised) { hx = shx + side * 0.8f; }
        float ex = raised ? shx + 3.5f : shx + side * 0.6f, ey = raised ? shy + 4.f : shy + p.arm * 0.47f;   // the elbow
        f.ellipse(shx, shy, ru + 0.4f, ru + 0.2f, sleeve);                                // the shoulder
        sweep(f, shx, shy, ex, ey, ru, ru * 0.85f, sleeve);                               // upper arm
        int fore = puff ? sleeve : sleeve;
        sweep(f, ex, ey, hx, hy - 0.5f, ru * 0.8f, rf, fore);                              // forearm
        if (puff) { int cuff = c.m[KS_TRIM]; f.ellipse(hx + (raised ? 0.f : -side * 0.f), hy - 1.2f, rf + 0.3f, 0.6f, cuff); }
        f.ellipse(hx, hy + (raised ? -0.6f : 0.6f), 1.35f, 1.5f, skin);                   // the hand
        f.hpx(hx - side * 1.1f, hy + (raised ? -1.f : 0.f), skin);                         // the thumb
    }
}

static void part(Ctx& c, uint8_t id, int phase);   // phase 0: behind the head, 1: in front

static void drawBack(Ctx& c, uint8_t id) {
    Fig& f = *c.f; const Pose& p = c.p;
    switch (id) {
        case P_PACK: {
            f.rect(p.cx - p.rw0 - 4, p.sy - 9, p.cx + p.rw0 + 4, p.hip + 1, c.m[KS_LEATHER]);
            f.ellipse(p.cx, p.sy - 10, p.rw0 + 3, 2.5f, c.m[KS_TRIM]);       // a bedroll
            break;
        }
        case P_QUIVER: {
            float q[8] = {p.cx + 3, p.sy - 8, p.cx + 7, p.sy - 10, p.cx + 1, p.hip, p.cx - 3, p.hip - 2}; f.poly(q, 4, c.m[KS_LEATHER]);
            for (int k = 0; k < 3; k++) f.line(p.cx + 4 + k, p.sy - 10 - k % 2, p.cx + 5 + k, p.sy - 14, c.m[KS_TRIM]);
            break;
        }
        case P_FIREWOOD:
            for (int k = 0; k < 5; k++) f.line(p.cx - 8 + k * 4, p.sy - 12 + (k % 2), p.cx - 6 + k * 4, p.hip, c.m[KS_WOOD], 2);
            f.rect(p.cx - 10, p.sy - 2, p.cx + 10, p.sy - 1, c.m[KS_LEATHER]);
            break;
        case P_MOTHWINGS: {
            int wing = c.f->mat(tones(214, 200, 150)), spot = fx(c, KM_LEATHER_DK);
            float a[8] = {p.cx - 3, p.sy, p.cx - 19, p.sy - 4, p.cx - 17, p.sy + 18, p.cx - 6, p.sy + 14}; f.poly(a, 4, wing);
            float b[8] = {p.cx + 3, p.sy, p.cx + 20, p.sy - 4, p.cx + 18, p.sy + 18, p.cx + 7, p.sy + 14}; f.poly(b, 4, wing);
            f.ellipse(p.cx - 13, p.sy + 4, 2, 2, spot); f.ellipse(p.cx + 14, p.sy + 4, 2, 2, spot);
            break;
        }
        case P_CAPE: bodyPoly(f, p, p.sy - 1, p.G - 5, p.rw0 + 2, p.rw1 + 4, c.m[KS_OVER]); break;
        default: break;
    }
}

static void drawLegs(Ctx& c, uint8_t id) {
    Fig& f = *c.f; const Pose& p = c.p;
    int m = c.m[KS_LEGS];
    switch (id) {
        case P_TROUSERS: {
            float hw = c.r->sex ? p.rw0 + 0.4f + bodyHips(*c.r) * 0.6f : p.rw0 - 0.4f;
            float q[8] = {p.cx - hw, p.hip - 1, p.cx + hw + 1, p.hip - 1, p.cx + 4.8f, p.hip + 6, p.cx - 3.8f, p.hip + 6}; f.poly(q, 4, m);
            int m2 = variant(f, m, 1.03f);
            sweep(f, p.cx - 2.6f, p.hip + 3, p.cx - 2.6f + p.step[0], p.G - 4 - p.lift[0], 2.4f, 1.9f, m); sweep(f, p.cx + 2.8f, p.hip + 3, p.cx + 2.8f - p.step[1], p.G - 4 - p.lift[1], 2.4f, 1.9f, m2);
            break;
        }
        case P_HOSE: { int m2 = variant(f, m, 1.03f); sweep(f, p.cx - 2.2f, p.hip, p.cx - 2.2f + p.step[0], p.G - 4 - p.lift[0], 1.9f, 1.4f, m); sweep(f, p.cx + 2.4f, p.hip, p.cx + 2.4f - p.step[1], p.G - 4 - p.lift[1], 1.9f, 1.4f, m2); break; }
        case P_SKIRT: bodyPoly(f, p, p.hip - 4, p.G - 3, c.r->sex ? p.rw0 + 0.4f + bodyHips(*c.r) * 0.7f : p.rw1 - 2, p.rw1 + 2.5f + bodyHips(*c.r) * 0.4f, m); break;
        case P_GREAVES: f.rect(p.cx - 6, p.hip + 2, p.cx - 2, p.G - 4 - p.lift[0], c.m[KS_METAL]); f.rect(p.cx + 2, p.hip + 2, p.cx + 6, p.G - 4 - p.lift[1], c.m[KS_METAL]); break;
        default: break;
    }
}

static void drawGarment(Ctx& c, uint8_t id) {
    Fig& f = *c.f; const Pose& p = c.p;
    int m = c.m[KS_MAIN];
    float L = p.lean * 0.5f;
    switch (id) {
        case P_TUNIC:
            if (c.r->sex) { bodyPoly(f, p, p.sy, p.hip - 3, p.rw0, p.rw0 - 1.5f, m); bodyPoly(f, p, p.hip - 3, p.hem, p.rw0 - 1.5f, p.rw1, m); }
            else bodyPoly(f, p, p.sy, p.hem, p.rw0, p.rw1, m);
            f.px(p.cx + L, p.sy, c.m[KS_SKIN]); f.px(p.cx + L, p.sy + 1, c.m[KS_SKIN]);
            break;
        case P_SMOCK: torso(c, p.sy, p.hem + 2, p.rw1 + 1.5f, m); f.line(p.cx - p.rw0 + 1, p.sy + 4, p.cx + p.rw0, p.sy + 4, c.m[KS_TRIM]); break;
        case P_DRESS:
            if (c.r->sex) {                                   // a fitted bodice, laced; the skirt falls from the hips and flares
                torso(c, p.sy, p.hip + 2, p.rw0 + 0.4f + bodyHips(*c.r) * 0.75f, m);
                {   // the skirt: it falls from the hips in a bell and ends in a curved hem
                    float t0 = p.hip + 1, hw0 = p.rw0 + 0.4f + bodyHips(*c.r) * 0.75f, hw1 = p.rw1 + 2.6f + bodyHips(*c.r) * 0.5f, bot = p.G - 3;
                    float q[24]; int n = 0;
                    for (int k = 0; k <= 5; k++) { float t = k / 5.f, w = hw0 + (hw1 - hw0) * sqrtf(t); q[n++] = p.cx + w + 1 + p.hemSw * t * sqrtf(t); q[n++] = t0 + (bot - t0) * t; }
                    for (int k = 5; k >= 0; k--) { float t = k / 5.f, w = hw0 + (hw1 - hw0) * sqrtf(t); q[n++] = p.cx - w + p.hemSw * t * sqrtf(t); q[n++] = t0 + (bot - t0) * t; }
                    f.poly(q, n / 2, m);
                    f.ellipse(p.cx + 0.5f + p.hemSw, bot - 0.4f, hw1, 1.4f, m);               // the hem's curve, toward you
                }
                float wy = p.hip - 5;
                f.line(p.cx - p.rw0 + 2.4f + L * 0.5f, wy, p.cx + p.rw0 - 2.4f + L * 0.5f, wy, c.m[KS_TRIM]);
                if (bodyNeck(*c.r) < 2) {
                    if (c.chemise) { f.ellipse(p.cx + 0.5f + L, p.sy + 0.4f, p.rw0 - 0.6f, 1.9f, c.chemise); f.ellipse(p.cx + 0.5f + L, p.sy - 0.2f, 2.6f, 1.2f, c.m[KS_SKIN]); }
                    else f.ellipse(p.cx + 0.5f + L, p.sy + 0.6f, 2.4f, 1.3f, c.m[KS_SKIN]);          // the neckline
                }
                for (int k = 0; k < 4; k++) {                                                  // cross-lacing down the front
                    float yy = p.sy + (bodyNeck(*c.r) >= 2 ? 7.5f + bodyBust(*c.r) * 0.5f : 3.f) + k * 2.f;
                    f.hpx(p.cx - 0.5f + L, yy, c.m[KS_TRIM]); f.hpx(p.cx + 1.f + L, yy + 1.f, c.m[KS_TRIM]);
                    f.hpx(p.cx + 1.f + L, yy, c.m[KS_TRIM]); f.hpx(p.cx - 0.5f + L, yy + 1.f, c.m[KS_TRIM]);
                }
            } else {
                bodyPoly(f, p, p.sy, p.hip - 4, p.rw0, p.rw0 - 1, m);
                bodyPoly(f, p, p.hip - 5, p.G - 3, p.rw0 - 1, p.rw1 + 3, m);
                f.line(p.cx - p.rw0 + 2, p.hip - 5, p.cx + p.rw0 - 1, p.hip - 5, c.m[KS_TRIM]);
            }
            break;
        case P_COAT:
            torso(c, p.sy, p.hem + 5, p.rw1 + 1, m);
            f.line(p.cx + 1 + L, p.sy + 3, p.cx + 1, p.hem + 5, c.m[KS_TRIM]);
            for (int k = 0; k < 3; k++) f.px(p.cx - 1 + L, p.sy + 5 + k * 4, c.m[KS_METAL]);
            f.line(p.cx - 4 + L, p.sy, p.cx + L, p.sy + 3, c.m[KS_TRIM]); f.line(p.cx + 5 + L, p.sy, p.cx + 1 + L, p.sy + 3, c.m[KS_TRIM]);
            break;
        case P_ROBE: {
            float q[16] = {p.cx - p.rw0 + L, p.sy, p.cx + p.rw0 + 1 + L, p.sy, p.cx + p.rw1 + 2, p.G - 7, p.cx + p.rw1 - 1, p.G - 4,
                           p.cx + 5, p.G - 6, p.cx - 1, p.G - 3, p.cx - 6, p.G - 6, p.cx - p.rw1 - 2, p.G - 5};
            f.poly(q, 8, m);
            break;
        }
        case P_RAGROBE: {
            float q[20] = {p.cx - p.rw0 + L, p.sy, p.cx + p.rw0 + 1 + L, p.sy, p.cx + p.rw1 + 3, p.G - 9, p.cx + p.rw1, p.G - 4, p.cx + 6, p.G - 8,
                           p.cx + 2, p.G - 3, p.cx - 2, p.G - 7, p.cx - 6, p.G - 3, p.cx - 9, p.G - 8, p.cx - p.rw1 - 3, p.G - 5};
            f.poly(q, 10, m);
            f.rect(p.cx - 5, p.hip + 3, p.cx - 2, p.hip + 6, c.m[KS_TRIM]);        // a patch
            break;
        }
        case P_MAIL: {
            torso(c, p.sy, p.hem - 1, p.rw1, c.m[KS_METAL]);
            int dark = fx(c, KM_IRON);
            for (int y = (int)p.sy + 2; y < (int)p.hem - 1; y += 2)
                for (int x = (int)(p.cx - p.rw1); x <= (int)(p.cx + p.rw1); x += 2) if (f.atU((float)(x + ((y >> 1) & 1)), (float)y) == c.m[KS_METAL]) f.px((float)(x + ((y >> 1) & 1)), (float)y, dark);
            break;
        }
        case P_PLATE:
            bodyPoly(f, p, p.sy, p.hip + 3, p.rw0 + 1, p.rw0 - 1, c.m[KS_METAL]);
            for (int k = 0; k < 3; k++) bodyPoly(f, p, p.hip + 3 + k * 3, p.hip + 5 + k * 3, p.rw0 - 1 + k, p.rw0 + k, c.m[KS_METAL]);
            f.ellipse(p.cx - p.spread + 1, p.sy + 1, 3.5f, 3, c.m[KS_METAL]); f.ellipse(p.cx + p.spread, p.sy + 1, 3.5f, 3, c.m[KS_METAL]);
            break;
        case P_JERKIN:
            torso(c, p.sy, p.hem - 3, p.rw1 - 1, m);
            for (int k = 0; k < 4; k++) f.px(p.cx + (k & 1 ? 1 : -1) + L, p.sy + 3 + k * 3, c.m[KS_TRIM]);
            break;
        default: break;
    }
    if (p.belly && id != P_PLATE && !c.r->sex) f.ellipse(p.cx + 1, p.hip - 3, p.rw0 + 1, 7, id == P_MAIL ? c.m[KS_METAL] : m);
}

static void drawOver(Ctx& c, uint8_t id) {
    Fig& f = *c.f; const Pose& p = c.p;
    int m = c.m[KS_OVER];
    float L = p.lean * 0.5f;
    switch (id) {
        case P_APRON:
            f.rect(p.cx - 5 - p.belly * 2, p.sy + 8, p.cx + 5 + p.belly * 2, p.hem - 1, m);
            f.line(p.cx - p.rw0, p.sy + 8, p.cx + p.rw0, p.sy + 8, c.m[KS_TRIM]);
            break;
        case P_TABARD: {
            f.rect(p.cx - 5 + L, p.sy + 2, p.cx + 6 + L, p.hem + 2, m);
            f.ellipse(p.cx + 0.5f + L, p.sy + 10, 2.2f, 2.2f, c.m[KS_TRIM]);
            break;
        }
        case P_MANTLE: {
            float q[14] = {p.cx - p.rw0 - 2, p.sy - 2, p.cx + p.rw0 + 3, p.sy - 2, p.cx + p.rw0 + 4, p.sy + 4, p.cx + 7, p.sy + 6,
                           p.cx + 2, p.sy + 4, p.cx - 4, p.sy + 7, p.cx - p.rw0 - 3, p.sy + 4};
            f.poly(q, 7, m);
            break;
        }
        case P_SHAWL: {
            float q[10] = {p.cx - p.rw0 - 1, p.sy - 1, p.cx + p.rw0 + 2, p.sy - 1, p.cx + p.rw0, p.sy + 6, p.cx + 0.5f, p.sy + 11, p.cx - p.rw0 + 1, p.sy + 6};
            f.poly(q, 5, m);
            for (int k = -2; k <= 2; k++) f.px(p.cx + k * 2, p.sy + 11 - abs(k) * 2 + 1, c.m[KS_TRIM]);
            break;
        }
        case P_CLOAK: {
            float a[8] = {p.cx - p.rw0 - 1, p.sy - 1, p.cx - p.rw0 + 3, p.sy - 1, p.cx - p.rw1 + 1, p.G - 4, p.cx - p.rw1 - 4, p.G - 5}; f.poly(a, 4, m);
            float b[8] = {p.cx + p.rw0 - 2, p.sy - 1, p.cx + p.rw0 + 2, p.sy - 1, p.cx + p.rw1 + 5, p.G - 5, p.cx + p.rw1, p.G - 4}; f.poly(b, 4, m);
            f.rect(p.cx - p.rw0, p.sy - 2, p.cx + p.rw0 + 1, p.sy, m);
            f.px(p.cx + L, p.sy, c.m[KS_METAL]);
            break;
        }
        case P_SASH: f.line(p.cx - p.rw0 + 1, p.sy + 1, p.cx + p.rw1 - 2, p.hip + 2, m, 3); break;
        case P_STOLE:
            f.rect(p.cx - 4 + L, p.sy, p.cx - 2 + L, p.hem + 1, m); f.rect(p.cx + 3 + L, p.sy, p.cx + 5 + L, p.hem + 1, m);
            f.rect(p.cx - 4 + L, p.hem, p.cx - 2 + L, p.hem + 1, c.m[KS_TRIM]); f.rect(p.cx + 3 + L, p.hem, p.cx + 5 + L, p.hem + 1, c.m[KS_TRIM]);
            break;
        case P_VEST:
            bodyPoly(f, p, p.sy, p.hip, p.rw0, p.rw0, m);
            f.line(p.cx + L, p.sy + 1, p.cx + 0.5f, p.hip, c.m[KS_MAIN]);
            break;
        default: break;
    }
}

static void drawBelt(Ctx& c, uint8_t id) {
    Fig& f = *c.f; const Pose& p = c.p;
    float w = p.rw0 + (p.rw1 - p.rw0) * 0.55f + p.belly * 2;
    switch (id) {
        case P_BELT: f.rect(p.cx - w, p.hip - 1, p.cx + w + 1, p.hip, c.m[KS_LEATHER]); f.rect(p.cx, p.hip - 1, p.cx + 1, p.hip, c.m[KS_METAL]); break;
        case P_ROPEBELT: f.rect(p.cx - w, p.hip - 1, p.cx + w + 1, p.hip - 1, c.m[KS_TRIM]); f.line(p.cx + 3, p.hip, p.cx + 4, p.hip + 8, c.m[KS_TRIM]); break;
        case P_BELTPOUCH: f.rect(p.cx - w, p.hip - 1, p.cx + w + 1, p.hip, c.m[KS_LEATHER]); f.rect(p.cx + 3, p.hip, p.cx + 6, p.hip + 5, c.m[KS_LEATHER]); f.px(p.cx + 4, p.hip + 1, c.m[KS_METAL]); break;
        default: break;
    }
}

// A face is a dozen pixels, so every one is placed on purpose.
static int toneOf(Ctx& c, uint8_t km, int which, float k = 1.f) {
    const MatDef& d = MATS[km];
    const uint8_t* t = which == 0 ? d.d : which == 1 ? d.m : d.l;
    auto cl = [](float v) { return (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : v); };
    return c.f->mat(detail(cl(t[0] * k), cl(t[1] * k), cl(t[2] * k)));
}
static int tint(Ctx& c, uint8_t km, int which, float r, float g, float b) {   // a tone of a material, nudged
    const MatDef& d = MATS[km]; const uint8_t* t = which == 0 ? d.d : which == 1 ? d.m : d.l;
    auto cl = [](float v) { return (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : v); };
    return c.f->mat(detail(cl(t[0] * r), cl(t[1] * g), cl(t[2] * b)));
}
static void drawHead(Ctx& c) {
    Fig& f = *c.f; const Pose& p = c.p;
    const Recipe& r = *c.r;
    const bool fem = r.sex && r.build != KB_CHILD, hi = f.S >= 2;
    float hx = p.cx + p.lean, y = p.hy;
    int skin = c.m[KS_SKIN];
    // the neck; the head: a woman's an oval tapering to a fine chin, a man's broader at the jaw
    f.rect(hx - (fem ? 1.3f : 2.2f), y + p.hry - 1.5f, hx + (fem ? 1.3f : 2.2f), p.sy + 1, skin);
    if (fem) {
        f.ellipse(hx, y - 0.4f, p.hrx, p.hry - 0.4f, skin);
        float q[6] = {hx - p.hrx + 0.6f, y + 0.8f, hx + p.hrx - 0.1f, y + 0.8f, hx + 0.3f, y + p.hry + 0.4f}; f.poly(q, 3, skin);
    } else {
        f.ellipse(hx, y, p.hrx, p.hry, skin);
        if (r.build != KB_CHILD) f.rect(hx - p.hrx + 1.2f, y + 1.5f, hx + p.hrx - 0.7f, y + p.hry - 0.7f, skin);
    }
    if (r.kin == 1) {                                                                                // the wild folk: long ears, swept back
        for (int side = -1; side <= 1; side += 2) { float e[6] = {hx + side * (p.hrx - 0.6f), y - 1.2f, hx + side * (p.hrx + 4.8f), y - 3.8f, hx + side * (p.hrx - 0.3f), y + 1.8f}; f.poly(e, 3, skin); }
    } else { f.px(hx - p.hrx - 0.1f, y + 0.5f, skin); f.px(hx + p.hrx + 0.1f, y + 0.5f, skin); }              // ears
    const MatDef& sk = MATS[r.mat[KS_SKIN]];
    int eye = c.eye, white = f.mat(detail(232, 228, 220));
    uint8_t irisKm = r.mat[KS_HAIR] <= KM_HAIR_BROWN ? KM_OAK : r.mat[KS_HAIR] == KM_HAIR_FLAX ? KM_WOAD : r.mat[KS_HAIR] == KM_HAIR_AUBURN ? KM_MOSS : r.mat[KS_HAIR] >= KM_HAIR_GREY ? KM_SLATE : KM_LEATHER;
    if ((r.marks & KF_SHEEN) && r.mat[KS_HAIR] == KM_HAIR_BLACK && fem) irisKm = KM_LEATHER_DK;
    int iris = tint(c, irisKm, 1, 0.9f, 0.9f, 0.9f);
    int shade = tint(c, r.mat[KS_SKIN], 0, 1.f, 1.f, 1.f), deep = tint(c, r.mat[KS_SKIN], 0, 0.82f, 0.8f, 0.8f), glow = tint(c, r.mat[KS_SKIN], 2, 1.04f, 1.02f, 1.0f);
    int brow = (r.marks & KF_BROWS) || fem ? tint(c, r.mat[KS_HAIR], 0, 0.9f, 0.9f, 0.9f) : deep;
    if (!hi) {
        // the far frame: a few true marks
        if (r.build != KB_CHILD) { f.px(hx - 3, y, white); f.px(hx + 3, y, white); }
        f.px(hx - 2, y, eye); f.px(hx + 2, y, eye);
        if (fem) {
            f.px(hx - 3, y - 1, eye); f.px(hx + 3, y - 1, eye);                                     // the lash line
            f.px(hx, y + 3, tint(c, KM_ROSE, (r.marks & KF_ROUGE) ? 1 : 0, 1.f, 1.f, 1.f));
        } else {
            if (r.build != KB_CHILD) { f.px(hx - 2, y - 1.6f, brow); f.px(hx + 2, y - 1.6f, brow); f.px(hx - 3, y - 1.6f, brow); f.px(hx + 3, y - 1.6f, brow); }
            f.px(hx + 1, y + 1.6f, shade);
            if (r.build != KB_CHILD) f.px(hx, y + 3.4f, deep);
        }
    } else {
        // the near frame: a portrait. Eyes are white, iris and lid; brows have a shape; a nose casts its shadow;
        // lips are two tones and catch the light; cheekbones lift; age shows at the eyes and mouth.
        for (int side = -1; side <= 1; side += 2) {
            float ex = hx + side * (fem ? 2.4f : 2.3f), ey = y + 0.5f;
            float inner = ex - side * 0.5f, outer = ex + side * 0.5f;
            f.hpx(inner, ey, white); f.hpx(ex, ey, iris); f.hpx(outer, ey, white);
            if (fem) {
                f.hpx(inner, ey, iris);                                                                 // a wider iris: eyes that look back
                f.hpx(inner, ey - 0.5f, eye); f.hpx(ex, ey - 0.5f, eye); f.hpx(outer, ey - 0.5f, eye);
                f.hpx(outer + side * 0.5f, ey - 1.f, eye);                                              // the flick of the lash
                f.hpx(ex, ey + 0.5f, shade);                                                            // the soft lower lid
                f.hpx(inner, ey - 1.5f, brow); f.hpx(ex, ey - 2.f, brow); f.hpx(outer, ey - 2.f, brow); f.hpx(outer + side * 0.5f, ey - 1.5f, brow);
                f.hpx(ex, ey - 1.f, glow);                                                              // light on the lid
            } else {
                f.hpx(inner, ey - 0.5f, deep); f.hpx(ex, ey - 0.5f, deep); f.hpx(outer, ey - 0.5f, deep);
                for (float k = -0.5f; k <= 1.0f; k += 0.5f) f.hpx(ex + side * k, ey - 1.5f, brow);
                if (r.marks & KF_BROWS) for (float k = -0.5f; k <= 0.5f; k += 0.5f) f.hpx(ex + side * k, ey - 2.f, brow);
                if (r.age >= 1) f.hpx(ex, ey + 0.5f, shade);
            }
            if (r.age == 2 || (r.marks & KF_WEARY)) { f.hpx(outer + side * 0.5f, ey + 0.5f, shade); f.hpx(ex, ey + 1.f, shade); }
            f.hpx(hx + side * (fem ? 3.f : 3.3f), y + 1.5f, fem ? glow : shade);                       // the cheekbone: lit on her, shadowed under his
        }
        // volume: light from the upper left, so the far cheek and the jaw's turn sit in a soft shadow
        int half = f.mat(detail((uint8_t)((sk.d[0] + sk.m[0] * 3) / 4), (uint8_t)((sk.d[1] + sk.m[1] * 3) / 4), (uint8_t)((sk.d[2] + sk.m[2] * 3) / 4)));
        for (float yy = y - 2.f; yy <= y + p.hry - 0.5f; yy += 0.5f)
            for (float xx = hx + 2.5f + fmaxf(0.f, (yy - y) * 0.15f); xx <= hx + p.hrx; xx += 0.5f)
                if (f.atU(xx, yy) == skin) f.hpx(xx, yy, half);
        // the nose
        f.hpx(hx + 0.5f, y + 0.5f, shade); f.hpx(hx + 0.5f, y + 1.f, shade);
        if (!fem) { f.hpx(hx + 0.5f, y, shade); f.hpx(hx + 1.f, y + 1.5f, deep); }
        f.hpx(hx, y + 1.5f, deep); f.hpx(hx - 0.5f, y + 1.5f, shade);
        f.hpx(hx - 0.5f, y + 0.5f, glow);                                                              // light down the bridge
        // the mouth
        if (fem) {
            int lipD = tint(c, KM_ROSE, (r.marks & KF_ROUGE) ? 1 : 0, 1.0f, 0.92f, 0.95f), lipL = tint(c, KM_ROSE, (r.marks & KF_ROUGE) ? 2 : 1, 1.f, 0.95f, 0.98f);
            f.hpx(hx - 1.f, y + 2.5f, lipD); f.hpx(hx - 0.5f, y + 2.5f, lipD); f.hpx(hx, y + 2.5f, lipD); f.hpx(hx + 0.5f, y + 2.5f, lipD); f.hpx(hx + 1.f, y + 2.5f, shade);
            f.hpx(hx - 0.5f, y + 3.f, lipL); f.hpx(hx, y + 3.f, lipL); f.hpx(hx + 0.5f, y + 3.f, lipD);
            f.hpx(hx - 0.5f, y + 3.f, tint(c, KM_ROSE, 2, 1.06f, 1.04f, 1.04f));                       // the light on the lower lip
            f.hpx(hx, y + 3.5f, shade);
            if (r.age < 2) { int rose = f.mat(detail((uint8_t)fminf(255.f, sk.m[0] * 1.06f + 4), (uint8_t)(sk.m[1] * 0.9f), (uint8_t)(sk.m[2] * 0.9f)));
                             f.hpx(hx - 2.5f, y + 1.5f, rose); f.hpx(hx + 2.5f, y + 1.5f, rose); f.hpx(hx - 2.5f, y + 2.f, rose); }
            f.hpx(hx, y + 4.f, glow);                                                                   // the chin catches light
        } else {
            f.hpx(hx - 1.f, y + 3.f, deep); f.hpx(hx - 0.5f, y + 3.f, deep); f.hpx(hx, y + 3.f, deep); f.hpx(hx + 0.5f, y + 3.f, deep); f.hpx(hx + 1.f, y + 3.f, shade);
            f.hpx(hx, y + 3.5f, shade); f.hpx(hx - 0.5f, y + 3.5f, glow);
            if (r.age >= 1) { f.hpx(hx - 2.f, y + 2.5f, shade); f.hpx(hx + 2.f, y + 2.5f, shade); }    // the lines from nose to mouth
            f.hpx(hx + p.hrx - 1.f, y + 3.f, shade); f.hpx(hx + p.hrx - 1.5f, y + 3.5f, shade);        // the jaw turning into shadow
        }
        if (r.age == 2) { f.hpx(hx - 1.f, y - 3.f, shade); f.hpx(hx, y - 3.f, shade); f.hpx(hx + 1.f, y - 3.f, shade); f.hpx(hx - 2.5f, y + 3.f, shade); f.hpx(hx + 2.5f, y + 3.f, shade); }
    }
    if (r.kin == 1) {                                                                                 // their eyes catch the light like an animal's
        int glowE = c.m[KS_GLOW];
        f.hpx(hx - 2.f, y + 0.5f, glowE); f.hpx(hx + 2.f, y + 0.5f, glowE); if (hi) { f.hpx(hx - 2.5f, y + 0.5f, glowE); f.hpx(hx + 1.5f, y + 0.5f, glowE); }
    }
    if (r.kin == 2) {                                                                                 // a brute: a heavy brow, tusks
        int bone = f.mat(tones(226, 216, 190));
        f.capsule(hx - 1.6f, y + 3.6f, hx - 1.8f, y + 1.8f, 0.45f, 0.25f, bone); f.capsule(hx + 1.6f, y + 3.6f, hx + 1.8f, y + 1.8f, 0.45f, 0.25f, bone);
        int brow = tint(c, r.mat[KS_SKIN], 0, 0.9f, 0.9f, 0.9f); for (float k = -3.f; k <= 3.f; k += 0.5f) f.hpx(hx + k, y - 1.5f, brow);
    }
    if (r.marks & KF_SCAR) { int sc = tint(c, KM_ROSE, 2, 0.95f, 0.9f, 0.9f); if (hi) { f.hpx(hx - 2.5f, y - 2.f, sc); f.hpx(hx - 3.f, y - 1.f, sc); f.hpx(hx - 3.f, y + 0.5f, sc); f.hpx(hx - 3.5f, y + 1.5f, sc); } else { f.px(hx - 3, y + 1, sc); f.px(hx - 3, y - 2, sc); } }
    if (r.marks & KF_MOLE) f.hpx(hx + (fem ? 2.f : -2.f), y + 2.5f, eye);
    if (r.marks & KF_EARRING) { int ear = c.m[KS_METAL]; f.hpx(hx - p.hrx - 0.2f, y + 2, ear); f.hpx(hx + p.hrx + 0.2f, y + 2, ear); if (hi && fem) { f.hpx(hx - p.hrx - 0.2f, y + 2.5f, c.m[KS_GLOW]); f.hpx(hx + p.hrx + 0.2f, y + 2.5f, c.m[KS_GLOW]); } }
    if (r.marks & KF_FRECKLES) { int fr = tint(c, r.mat[KS_SKIN], 0, 1.05f, 1.f, 1.f); f.hpx(hx - 3, y + 1.5f, fr); f.hpx(hx - 2, y + 1, fr); f.hpx(hx + 2, y + 1, fr); f.hpx(hx + 3, y + 1.5f, fr); if (hi) { f.hpx(hx - 2.5f, y + 2, fr); f.hpx(hx + 1.5f, y + 1.5f, fr); } }
}

// The near frame's finish: hair falls in strands, cloth in folds, a hem is stitched.
static void finish(Ctx& c) {
    Fig& f = *c.f;
    if (f.S < 2) return;
    const Recipe& r = *c.r;
    int hair = c.m[KS_HAIR];
    int hd = tint(c, r.mat[KS_HAIR], 0, 0.85f, 0.85f, 0.85f), hl = tint(c, r.mat[KS_HAIR], 2, 1.05f, 1.05f, 1.05f);
    uint32_t seed = (uint32_t)r.mat[KS_HAIR] * 131u + r.part[KC_HAIR] * 7u;
    for (int y = 0; y < f.h; y++)
        for (int x = 0; x < f.w; x++) {
            if (f.at(x, y) != hair) continue;
            int up = f.at(x, y - 1) == hair, dn = f.at(x, y + 1) == hair;
            uint32_t h = (uint32_t)(x * 7 + ((y / 3) & 1)) ^ seed;
            if (up && dn && (h % 4u) == 0 && r.mat[KS_HAIR] < KM_HAIR_GREY) f.raw(x, y, hd);   // strands (grey and white hair keep their sheen)
            else if (up && dn && (h % 9u) == 3 && y < c.p.hy * f.S && r.mat[KS_HAIR] < KM_HAIR_FLAX) f.raw(x, y, hl);   // light caught on top (dark hair only: pale hair would turn to gold)
        }
    // folds: from the waist, a few lines that fall with the cloth; and the hem's stitched edge
    const int garments[2] = {c.m[KS_MAIN], c.m[KS_OVER]};
    for (int g = 0; g < 2; g++) {
        int m = garments[g];
        const Mat& M = f.mats[m - 1];
        int fd = f.mat(detail((uint8_t)(M.t[0].r * 0.95f), (uint8_t)(M.t[0].g * 0.95f), (uint8_t)(M.t[0].b * 0.95f)));
        int fl = f.mat(detail(M.t[2].r, M.t[2].g, M.t[2].b));
        float top = c.p.hip - 4.f, bot = c.p.G - 2.f;
        for (int k = -2; k <= 2; k++) {
            if (!k) continue;
            float x0 = c.p.cx + k * 2.2f, x1 = c.p.cx + k * 3.3f;
            int n = (int)((bot - top) * f.S);
            for (int i = 0; i < n; i++) {
                float t = (float)i / n, xx = x0 + (x1 - x0) * t + sinf(t * 5.f + k) * 0.3f, yy = top + (bot - top) * t;
                int rx = (int)floorf(xx * f.S + 0.5f), ry = (int)floorf(yy * f.S + 0.5f);
                if (f.at(rx, ry) == m && f.at(rx + 1, ry) == m && f.at(rx - 1, ry) == m && t > 0.08f) { f.raw(rx, ry, fd); if (t > 0.5f) f.raw(rx - 1, ry, fl); }
            }
        }
        // the hem: wherever the cloth ends above nothing, a line of trim
        int trim = c.m[KS_TRIM];
        for (int x = 0; x < f.w; x++) {                     // the hem: the lowest cloth in each column
            int low = -1;
            for (int y = (int)(c.p.hip * f.S); y < f.h; y++) { int q = f.at(x, y); if (q == m || q == fd || q == fl) low = y; }
            if (low > 0 && f.at(x, low) == m && f.at(x - 1, low) != 0 && f.at(x + 1, low) != 0) f.raw(x, low, trim);
        }
    }
}

static void drawFace(Ctx& c, uint8_t id) {
    Fig& f = *c.f; const Pose& p = c.p;
    float hx = p.cx + p.lean, y = p.hy;
    int h = c.m[KS_HAIR];
    switch (id) {
        case P_STUBBLE: for (int x = -3; x <= 3; x++) for (int k = 2; k <= 4; k++) if ((x + k) & 1) f.px(hx + x, y + k, h); break;
        case P_BEARD: { float q[8] = {hx - 4, y + 2, hx + 5, y + 2, hx + 3, y + 7, hx - 2, y + 7}; f.poly(q, 4, h); f.px(hx, y + 3, c.m[KS_SKIN]); break; }
        case P_LONGBEARD: {
            f.rect(hx - 6, y - 3, hx - 5, y + 8, h); f.rect(hx + 5, y - 3, hx + 6, y + 7, h);
            float q[10] = {hx - 4, y + 2, hx + 5, y + 2, hx + 4, y + 11, hx + 1, y + 16, hx - 3, y + 11}; f.poly(q, 5, h);
            break;
        }
        case P_FORKBEARD: { float a[6] = {hx - 4, y + 2, hx, y + 3, hx - 3, y + 10}; f.poly(a, 3, h); float b[6] = {hx + 1, y + 3, hx + 5, y + 2, hx + 4, y + 10}; f.poly(b, 3, h); break; }
        case P_MOUSTACHE: f.rect(hx - 3, y + 2, hx + 3, y + 2, h); f.px(hx - 4, y + 3, h); f.px(hx + 4, y + 3, h); break;
        case P_MASK: f.rect(hx - 4, y + 1, hx + 4, y + 4, c.m[KS_TRIM]); break;
        case P_SPECTACLES: { int m = c.m[KS_METAL]; f.px(hx - 3, y, m); f.px(hx - 1, y, m); f.px(hx + 1, y, m); f.px(hx + 3, y, m); f.px(hx, y - 1, m); break; }
        case P_FRECKLES: { int m = c.f->mat(solid(MATS[c.r->mat[KS_SKIN]].d[0], MATS[c.r->mat[KS_SKIN]].d[1], MATS[c.r->mat[KS_SKIN]].d[2])); f.px(hx - 3, y + 2, m); f.px(hx - 2, y + 1, m); f.px(hx + 2, y + 2, m); f.px(hx + 3, y + 1, m); break; }
        default: break;
    }
}

static void sheen(Ctx& c, float x0, float y0, float x1, float y1) {     // light caught in hair: a soft run of the bright tone
    if (c.r->mat[KS_HAIR] >= KM_HAIR_FLAX) return;
    int sh = toneOf(c, c.r->mat[KS_HAIR], 2, 1.06f);
    int n = (int)fmaxf(fabsf(x1 - x0), fabsf(y1 - y0)) + 1;
    for (int i = 0; i <= n; i += 2) { float t = (float)i / n; int x = (int)lroundf(x0 + (x1 - x0) * t), y = (int)lroundf(y0 + (y1 - y0) * t); if (c.f->atU((float)x, (float)y) == c.m[KS_HAIR]) c.f->px((float)x, (float)y, sh); }
}
// the crown of the head: a dome with some volume, sitting on the skull and stopping at the hairline
static void crown(Fig& f, float hx, float y, float rx, float ry, float hairline, int h) {
    float cy = y - ry * 0.25f, Rx = rx + 0.8f, Ry = ry * 0.95f + 0.6f;
    for (float yy = cy - Ry; yy <= hairline; yy += 0.5f)
        for (float xx = hx - Rx; xx <= hx + Rx; xx += 0.5f) {
            float u = (xx - hx) / Rx, v = (yy - cy) / Ry;
            if (u * u + v * v <= 1.f) f.rawN((int)floorf(xx * f.S + 0.5f), (int)floorf(yy * f.S + 0.5f), h, u * 0.9f, v * 0.9f);
        }
}
static void drawHair(Ctx& c, uint8_t id, int phase) {
    Fig& f = *c.f; const Pose& p = c.p;
    const bool fem = c.r->sex;
    float hx = p.cx + p.lean, y = p.hy, rx = p.hrx, ry = p.hry;
    int h = c.m[KS_HAIR];
    if (phase == 0) {                                    // what falls behind the head
        switch (id) {
            case P_LONGHAIR:
                if (fem) {                                // it falls past the shoulders and moves: wider at the ends, a wave in it
                    const float hs = p.hair;
                    float q[12] = {hx - rx - 1, y - 2, hx + rx + 1, y - 2, hx + rx + 2.5f + hs * 0.5f, p.sy + 6, hx + rx + 1 + hs, p.sy + 11, hx - rx - 1.5f + hs, p.sy + 12, hx - rx - 3 + hs * 0.5f, p.sy + 6};
                    f.poly(q, 6, h);
                } else f.rect(hx - rx - 1, y - 2, hx + rx + 1, p.sy + 7, h);
                break;
            case P_BRAID:
                if (fem) { for (int k = 0; k < 7; k++) f.ellipse(hx + rx - 0.5f - k * 0.3f + p.hair * k / 6.f, y + 3 + k * 3, 1.5f, 1.6f, h); f.px(hx + rx - 2.5f, y + 24, c.m[KS_TRIM]); }
                else { for (int k = 0; k < 6; k++) f.ellipse(hx - rx + 0.5f, y + 2 + k * 3, 1.3f, 1.5f, h); f.px(hx - rx + 0.5f, y + 20, c.m[KS_TRIM]); }
                break;
            case P_TAIL: f.line(hx + rx - 1, y - 2, hx + rx + 3 + p.hair, y + (fem ? 14 : 10), h, 2); break;
            case P_WILDHAIR: f.ellipse(hx, y - 1, rx + 2.5f, ry + 1.5f, h); break;
            case P_CURLS: if (fem) { for (int k = 0; k < 9; k++) f.ellipse(hx - rx - 1 + (k % 3) * (rx + 1), y + (k / 3) * 4.f, 2.f, 2.2f, h); } else f.ellipse(hx, y - 1, rx + 2.f, ry + 1.f, h); break;
            case P_BUN: if (fem) { f.line(hx - rx, y - 1, hx - rx - 1, y + 5, h); f.line(hx + rx, y - 1, hx + rx + 1, y + 5, h); } break;   // loose strands at the temples
            default: break;
        }
        return;
    }
    switch (id) {                                         // what sits on top
        case P_SHORTHAIR: case P_LONGHAIR: case P_BRAID: case P_TAIL:
            crown(f, hx, y, rx, ry, y - ry + 2.6f, h);                                 // the crown: the hairline sits above the brow
            if (fem) {                                    // a side-swept fringe, a part on the left
                float q[8] = {hx - rx - 0.5f, y - ry + 1.5f, hx + rx + 0.8f, y - ry + 1, hx + rx + 0.8f, y - ry + 2.8f, hx - 0.5f, y - ry + 2.4f}; f.poly(q, 4, h);
                f.rect(hx - rx - 0.8f, y - ry + 2, hx - rx + 0.2f, y + 2.5f, h);
                f.rect(hx + rx - 0.2f, y - ry + 2, hx + rx + 0.8f, y + 3.5f, h);
                sheen(c, hx - rx + 1, y - ry + 0.8f, hx + 1, y - ry + 0.3f);
                if (id == P_LONGHAIR) sheen(c, hx + rx + 1.5f, y + 1, hx + rx + 1, p.sy + 9);
            } else {
                f.rect(hx - rx - 0.5f, y - ry + 2, hx - rx + 0.5f, y + (id == P_SHORTHAIR ? 0 : 3), h);
                f.rect(hx + rx - 0.5f, y - ry + 2, hx + rx + 0.5f, y + (id == P_SHORTHAIR ? 0 : 3), h);
                if (c.r->marks & KF_SHEEN) sheen(c, hx - rx + 1, y - ry + 0.8f, hx + 1, y - ry + 0.3f);
            }
            break;
        case P_BUN:
            crown(f, hx, y, rx, ry, y - ry + 2.6f, h);
            if (fem) { f.ellipse(hx + 0.5f, y - ry - 1.2f, 3.f, 2.6f, h); f.px(hx - 1, y - ry - 1, c.m[KS_TRIM]); f.px(hx + 2, y - ry - 2, c.m[KS_TRIM]); sheen(c, hx - 1.5f, y - ry - 2.5f, hx + 2, y - ry - 2.5f); }
            else f.ellipse(hx + 1, y - ry - 1, 2.6f, 2.4f, h);
            break;
        case P_WILDHAIR:
            f.ellipse(hx, y - ry + 2, rx + 1.f, 3.f, h);
            for (int k = -2; k <= 2; k++) f.line(hx + k * 2, y - ry + 1, hx + k * 3, y - ry - 2 - (k & 1), h);
            break;
        case P_BALDING: f.rect(hx - rx - 0.5f, y - 2, hx - rx + 0.5f, y + 1, h); f.rect(hx + rx - 0.5f, y - 2, hx + rx + 0.5f, y + 1, h); break;
        case P_CURLS:
            for (int k = 0; k < 7; k++) f.ellipse(hx - rx + 1 + k * (rx * 2 - 2) / 6.f, y - ry + 1.5f + (k & 1), 1.5f, 1.5f, h);
            if (fem) sheen(c, hx - rx + 1, y - ry + 0.5f, hx + rx - 1, y - ry + 0.5f);
            break;
        default: break;
    }
}

static void drawHat(Ctx& c, uint8_t id, int phase) {
    Fig& f = *c.f; const Pose& p = c.p;
    float hx = p.cx + p.lean, y = p.hy, rx = p.hrx, ry = p.hry;
    int m = c.m[KS_HAT];
    if (phase == 0) {
        if (id == P_HOOD) f.ellipse(hx, y - 1, rx + 2.5f, ry + 2.f, m);
        if (id == P_COIF) f.ellipse(hx, y, rx + 2.f, ry + 2.5f, c.m[KS_METAL]);
        return;
    }
    switch (id) {
        case P_STRAWHAT: { float q[8] = {hx - 11, y - ry + 1, hx + 12, y - ry + 1, hx + 5, y - ry - 4, hx - 4, y - ry - 4}; f.poly(q, 4, m); f.rect(hx - 4, y - ry - 6, hx + 4, y - ry - 3, m); f.line(hx - 4, y - ry - 2, hx + 4, y - ry - 2, c.m[KS_TRIM]); break; }
        case P_CAP: f.ellipse(hx, y - ry - 0.2f, rx + 1, 2.6f, m); f.rect(hx - rx - 1, y - ry + 0.5f, hx + rx + 2, y - ry + 1.2f, m); break;
        case P_HOOD: f.ellipse(hx, y - ry + 0.5f, rx + 1.5f, 2.5f, m); f.px(hx - rx - 1, y, m); f.px(hx + rx + 1, y, m); break;
        case P_KETTLEHELM: f.ellipse(hx, y - ry + 0.4f, rx + 1, 3.4f, c.m[KS_METAL]); f.rect(hx - rx - 2, y - ry + 1.4f, hx + rx + 2, y - ry + 2.2f, c.m[KS_METAL]); break;
        case P_GREATHELM: {
            f.ellipse(hx, y - 0.5f, rx + 1, ry + 1, c.m[KS_METAL]);
            int vis = c.eye;
            f.rect(hx - 4, y - 1, hx + 4, y, vis); f.rect(hx - 1, y + 1, hx + 1, y + 4, vis);
            f.line(hx, y - ry - 1, hx - 6, y - ry - 7, c.m[KS_TRIM], 2); f.line(hx, y - ry - 1, hx - 3, y - ry - 8, c.m[KS_TRIM], 2);
            break;
        }
        case P_CANDLEHELM: f.ellipse(hx, y - ry + 0.5f, rx + 1.5f, 3.5f, m); f.rect(hx - rx - 2, y - ry + 1, hx + rx + 2, y - ry + 2, m); f.rect(hx - 1, y - ry - 5, hx + 1, y - ry - 3, c.m[KS_GLOW]); break;
        case P_WIZARDHAT: {
            f.ellipse(hx, y - ry, 12.f, 2.2f, m);
            float q[10] = {hx - 6, y - ry - 1, hx + 7, y - ry - 1, hx + 4, y - ry - 9, hx + 9, y - ry - 14, hx + 1, y - ry - 11};
            f.poly(q, 5, m);
            f.rect(hx - 6, y - ry - 3, hx + 6, y - ry - 2, c.m[KS_TRIM]);
            break;
        }
        case P_KERCHIEF: f.ellipse(hx, y - ry + 0.6f, rx + 1, 2.6f, m); f.line(hx + rx, y - ry + 2, hx + rx + 3, y - ry + 5, m, 2); break;
        case P_COIF: f.ellipse(hx, y - ry + 1, rx + 1.5f, 2.5f, c.m[KS_METAL]); break;
        case P_WIDEHAT: { float q[8] = {hx - 13, y - ry, hx + 14, y - ry, hx + 4, y - ry - 6, hx - 3, y - ry - 6}; f.poly(q, 4, m); f.rect(hx - 3, y - ry - 8, hx + 3, y - ry - 5, m); break; }
        case P_FEATHERCAP: f.ellipse(hx, y - ry - 0.2f, rx + 1, 2.6f, m); f.rect(hx - rx - 1, y - ry + 0.5f, hx + rx + 2, y - ry + 1.2f, m); f.line(hx + 3, y - ry, hx + 9, y - ry - 7, c.m[KS_TRIM], 2); break;
        case P_ANTENNAE: { int g = c.m[KS_GLOW]; f.line(hx - 2, y - ry, hx - 6, y - ry - 6, m); f.line(hx + 2, y - ry, hx + 6, y - ry - 6, m); f.px(hx - 6, y - ry - 6, g); f.px(hx + 6, y - ry - 6, g); break; }
        case P_CIRCLET: f.rect(hx - rx, y - ry + 2, hx + rx + 1, y - ry + 2, c.m[KS_METAL]); f.px(hx, y - ry + 2, c.m[KS_GLOW]); break;
        default: break;
    }
}

static void drawHeldR(Ctx& c, uint8_t id) {
    Fig& f = *c.f; const Pose& p = c.p;
    float x = p.rhx, y = p.rhy;
    int wd = c.m[KS_WOOD], mt = c.m[KS_METAL], gl = c.m[KS_GLOW];
    bool a = p.act;
    switch (id) {
        case P_STAFF: case P_ORBSTAFF: {
            float tx = a ? x + 3 : x + 1, ty = a ? y - 20 : p.hy - 14;
            f.line(tx, ty, a ? x - 2 : x + 1, p.G, wd, 2);
            if (id == P_ORBSTAFF) {
                f.ellipse(tx, ty - 1, a ? 2.6f : 2.2f, a ? 2.6f : 2.2f, gl);
                int sp = lit(c, c.r->mat[KS_GLOW]);
                f.px(tx - 1, ty - 2, sp);
                if (a) for (int k = 0; k < 6; k++) f.px(tx + (k % 3) * 2 - 2, ty - 5 - (k / 3) * 2 + (k & 1), sp);
            }
            break;
        }
        case P_SPEAR:
            if (!a) { f.line(x + 1, 2, x + 1, p.G, wd, 2); float q[6] = {x - 1, 4, x + 3, 4, x + 1, -2}; f.poly(q, 3, mt); }
            else { f.line(x - 18, y + 8, x + 8, y - 2, wd, 2); float q[6] = {x + 7, y - 4, x + 9, y, x + 14, y - 4}; f.poly(q, 3, mt); }
            break;
        case P_SWORD:
            if (!a) { f.line(x + 1, y + 3, x + 1, p.G - 2, mt, 2); f.rect(x - 2, y + 2, x + 4, y + 3, c.m[KS_TRIM]); }
            else { f.line(x + 1, y, x + 5, y - 20, mt, 2); f.rect(x - 2, y, x + 4, y + 1, c.m[KS_TRIM]); }
            break;
        case P_PITCHFORK: {
            float tx = a ? x + 4 : x + 1, ty = a ? y - 18 : p.hy - 12;
            f.line(tx, ty, a ? x - 2 : x + 1, p.G, wd, 2);
            f.rect(tx - 3, ty, tx + 3, ty, mt); for (int k = -3; k <= 3; k += 3) f.line(tx + k, ty, tx + k, ty - 5, mt);
            break;
        }
        case P_PICK:
            if (!a) { f.line(x + 1, y + 2, x + 1, p.G - 6, wd, 2); f.line(x - 4, y + 2, x + 6, y - 1, mt, 2); }
            else { f.line(x, y + 2, x + 4, y - 15, wd, 2); f.line(x - 2, y - 15, x + 10, y - 13, mt, 2); }
            break;
        case P_HAMMER:
            if (!a) { f.line(x + 1, y, x + 1, y + 12, wd, 2); f.rect(x - 2, y + 11, x + 4, y + 15, mt); }
            else { f.line(x, y + 2, x + 3, y - 10, wd, 2); f.rect(x, y - 15, x + 7, y - 10, mt); }
            break;
        case P_WALKSTICK: f.line(x + 1, y, x + 2, p.G, wd, 2); f.line(x + 1, y, x - 1, y - 2, wd, 2); break;
        case P_POLE: f.line(x - 6 + (a ? 3 : 0), 0, x + 4 + (a ? 2 : 0), p.G, wd, 2); break;
        case P_KNIFE: { float kx = a ? x + 2 : x, ky = a ? y : y + 1; f.line(kx, ky, kx + 2, ky - 6, mt, 2); break; }
        case P_BOW: {
            float bx = x + 2, by0 = y - 14, by1 = y + 14;
            for (int k = 0; k <= 12; k++) { float t = k / 12.f; f.px(bx + sinf(t * 3.14159f) * 4, by0 + (by1 - by0) * t, wd); f.px(bx + sinf(t * 3.14159f) * 4 + 1, by0 + (by1 - by0) * t, wd); }
            f.line(bx, by0, bx, by1, c.m[KS_TRIM]);
            break;
        }
        case P_MOTHNET: {
            float ny = a ? y - 2 : y + 8;
            f.line(x, ny, x + 6, ny - 18, wd); int net = fx(c, KM_LINEN);
            f.ellipse(x + 7, ny - 22, 4, 4.5f, net);
            for (int k = -3; k < 4; k += 2) f.px(x + 7 + k, ny - 22, wd);
            break;
        }
        case P_QUILL: { int fe = fx(c, KM_SNOW); f.line(x, y, x + 3, y - 6, fe, 2); f.px(x, y + 1, c.eye); break; }
        case P_BROOM: f.line(x + 1, p.hy - 6, x - 1, p.G - 6, wd, 2); { float q[8] = {x - 4, p.G - 7, x + 2, p.G - 7, x + 4, p.G, x - 6, p.G}; f.poly(q, 4, fx(c, KM_STRAW)); } break;
        case P_SCYTHE: {
            float tx = x + 1, ty = a ? y - 20 : p.hy - 12;
            f.line(tx, ty, x, p.G, wd, 2);
            for (int k = 0; k < 12; k++) f.px(tx - k, ty + 1 + k * k * 0.04f, mt);
            break;
        }
        case P_LADLE: f.line(x, y, x + 3, y - 8, wd); f.ellipse(x + 3, y - 9, 1.6f, 1.2f, mt); break;
        default: break;
    }
}

static void drawHeldL(Ctx& c, uint8_t id) {
    Fig& f = *c.f; const Pose& p = c.p;
    float x = p.lhx, y = p.lhy;
    int wd = c.m[KS_WOOD], mt = c.m[KS_METAL], gl = c.m[KS_GLOW];
    switch (id) {
        case P_BASKET: {
            int st = fx(c, KM_STRAW);
            f.ellipse(x, y + 4, 4, 3, st); f.line(x - 4, y + 3, x, y - 2, st); f.line(x + 4, y + 3, x, y - 2, st);
            f.px(x - 1, y + 2, c.m[KS_TRIM]); f.px(x + 1, y + 2, c.m[KS_TRIM]); f.px(x, y + 1, c.m[KS_TRIM]);
            break;
        }
        case P_LANTERN: f.line(x, y + 1, x, y + 3, mt); f.rect(x - 2, y + 3, x + 2, y + 8, mt); f.rect(x - 1, y + 4, x + 1, y + 7, gl); break;
        case P_SHIELD: f.ellipse(x - 1, y - 2, 5, 6, wd); f.ellipse(x - 1, y - 2, 1.5f, 1.5f, mt); for (int k = 0; k < 16; k++) { float t = k / 16.f * 6.2832f; f.px(x - 1 + cosf(t) * 5, y - 2 + sinf(t) * 6, mt); } break;
        case P_BUCKET: f.rect(x - 3, y + 3, x + 3, y + 8, wd); f.rect(x - 3, y + 4, x + 3, y + 4, mt); f.rect(x - 3, y + 7, x + 3, y + 7, mt); f.line(x - 3, y + 3, x, y, mt); f.line(x + 3, y + 3, x, y, mt); break;
        case P_BOOK: f.rect(x - 4, y - 3, x + 1, y + 3, c.m[KS_TRIM]); f.rect(x - 3, y - 2, x, y + 2, fx(c, KM_PARCHMENT)); break;
        case P_MUG: f.rect(x - 2, y - 2, x + 2, y + 3, wd); f.rect(x - 2, y - 3, x + 2, y - 2, fx(c, KM_LINEN)); f.px(x - 3, y, wd); break;
        case P_SCROLL: { int pa = fx(c, KM_PARCHMENT); f.rect(x - 1, y - 6, x + 1, y + 6, pa); f.px(x, y - 6, c.m[KS_TRIM]); f.px(x, y + 6, c.m[KS_TRIM]); break; }
        case P_SACK: { int s = fx(c, KM_UNDYED); f.ellipse(x - 1, y + 5, 5, 5.5f, s); f.rect(x - 2, y - 1, x, y, c.m[KS_TRIM]); break; }
        case P_FLASK: { int g2 = fx(c, KM_GLASS); f.ellipse(x, y + 3, 2.5f, 2.5f, g2); f.rect(x - 1, y - 1, x, y, g2); f.ellipse(x, y + 4, 1.5f, 1.2f, gl); break; }
        case P_POTS: f.ellipse(x - 3, y + 2, 3, 3, mt); f.rect(x + 1, y + 3, x + 4, y + 8, mt); f.line(x - 3, y - 1, x + 2, y - 2, c.m[KS_LEATHER]); break;
        default: break;
    }
}

static void drawExtra(Ctx& c, uint8_t id) {
    Fig& f = *c.f; const Pose& p = c.p;
    float L = p.lean * 0.5f;
    switch (id) {
        case P_SATCHEL: f.line(p.cx + p.rw0 - 1 + L, p.sy, p.cx - p.rw0 + 1, p.hip - 1, c.m[KS_LEATHER], 2); f.rect(p.cx - p.rw1, p.hip - 1, p.cx - p.rw1 + 5, p.hip + 4, c.m[KS_LEATHER]); break;
        case P_NECKLACE: for (int k = -3; k <= 3; k++) f.px(p.cx + k + L, p.sy + 1 + (3 - abs(k)) * 0.6f, c.m[KS_METAL]); f.px(p.cx + L, p.sy + 3, c.m[KS_GLOW]); break;
        case P_SCARF: f.rect(p.cx - 5 + L, p.sy - 2, p.cx + 6 + L, p.sy + 1, c.m[KS_TRIM]); f.line(p.cx + 3 + L, p.sy + 1, p.cx + 5, p.sy + 8, c.m[KS_TRIM], 2); break;
        case P_FLOWER: { int fl = fx(c, KM_ROSE); f.px(p.cx + p.lean - p.hrx, p.hy - p.hry + 2, fl); f.px(p.cx + p.lean - p.hrx - 1, p.hy - p.hry + 3, fl); f.px(p.cx + p.lean - p.hrx + 1, p.hy - p.hry + 3, fl); break; }
        case P_KEYS: f.hpx(p.cx - 4, p.hip + 1.5f, c.m[KS_METAL]); f.hpx(p.cx - 4.5f, p.hip + 2, c.m[KS_METAL]); f.hpx(p.cx - 3.5f, p.hip + 2, c.m[KS_METAL]); f.hpx(p.cx - 4, p.hip + 3, c.m[KS_METAL]); f.hpx(p.cx - 3.5f, p.hip + 3.5f, c.m[KS_METAL]); break;
        case P_POUCH: f.rect(p.cx - 7, p.hip, p.cx - 4, p.hip + 4, c.m[KS_LEATHER]); break;
        default: break;
    }
}

static void paintTurned(const Recipe& r, uint8_t frame, bool hi, Ctx& c);
void setSculpted(bool) {}
// a canvas made ready for a recipe: its materials, in the same order every time (so every canvas numbers them alike)
static void setupCtx(Ctx& c, Fig& f, const Recipe& r, uint8_t frame, int scale, bool clear = true) {   // (clear false: carry on with a canvas begun)
    if (clear) f.init(48, 64, scale);
    memset(&c, 0, sizeof c);
    c.f = &f; c.r = &r;
    c.p = poseFor(r.build, (uint8_t)(frame & 15), r.sex, r.age);
    for (int s = 0; s < KS_N; s++) {
        if (s == KS_SKIN) { Mat sk = tones3({MATS[r.mat[s]].d[0], MATS[r.mat[s]].d[1], MATS[r.mat[s]].d[2]}, {MATS[r.mat[s]].m[0], MATS[r.mat[s]].m[1], MATS[r.mat[s]].m[2]}, {MATS[r.mat[s]].l[0], MATS[r.mat[s]].l[1], MATS[r.mat[s]].l[2]}); sk.soft = true; c.m[s] = f.mat(sk); }
        else c.m[s] = mk(f, r.mat[s]);
    }
    c.eye = f.mat(detail(20, 16, 22));
    c.chemise = (r.sex && r.part[KC_GARMENT] == P_DRESS && (r.marks & KF_SHEEN) && ((r.mat[KS_MAIN] + r.mat[KS_HAIR]) % 5u) != 0) ? mk(f, KM_LINEN) : 0;
}
// the approved front, in two halves (stage -1: both): the body, then the head and what's held
static const int FRONT_STAGES = 3;
static void paintApproved(Ctx& c, int stage) {
    const uint8_t* P = c.r->part;
    if (stage < 0 || stage == 1) {
        drawBack(c, P[KC_BACK]);
        drawHair(c, P[KC_HAIR], 0);
        drawHat(c, P[KC_HAT], 0);
        boots(c);
        drawLegs(c, P[KC_LEGS]);
        drawGarment(c, P[KC_GARMENT]);
        drawOver(c, P[KC_OVER]);
        drawBelt(c, P[KC_BELT]);
        int sleeve = P[KC_GARMENT] == P_PLATE || P[KC_GARMENT] == P_MAIL ? c.m[KS_METAL] : P[KC_OVER] == P_CLOAK ? c.m[KS_OVER] : c.chemise ? c.chemise : c.m[KS_MAIN];
        arms(c, sleeve);
        drawExtra(c, P[KC_EXTRA]);
    }
    if (stage < 0 || stage == 2) {
        drawHead(c);
        drawFace(c, P[KC_FACE]);
        drawHair(c, P[KC_HAIR], 1);
        drawHat(c, P[KC_HAT], 1);
        drawHeldR(c, P[KC_HELD_R]);
        drawHeldL(c, P[KC_HELD_L]);
        finish(c);
    }
}
static void paintTurned(const Recipe& r, uint8_t frame, bool hi, Ctx& c, int stage, int16_t* zb);
void paintFigure(const Recipe& r, uint8_t frame, bool hi) {
    Fig* F = canvas();
    if (!F) return;
    Ctx c;
    setupCtx(c, *F, r, frame, hi ? 2 : 1);
    if ((frame >> 4) != 0 || ((frame & 15) >= FR_WALK0 && (frame & 15) < FR_N)) { paintTurned(r, frame, hi, c, -1, nullptr); return; }   // turned, or walking
    paintApproved(c, -1);
}
#include "kit_turn.inc"

// ================================================================================================ the cache
// Far frames (48 x 64) for everyone in sight; near frames (96 x 128) only for the few within a few paces.
struct Slot { uint32_t key; uint32_t used; uint8_t act; ActorFrame fr; uint8_t px[48 * 64]; };
struct HSlot { uint32_t key; uint32_t used; uint8_t act; ActorFrame fr; uint8_t px[96 * 128]; uint16_t rgb[96 * 128]; };
constexpr int CACHE_N = 128, HCACHE_N = 32;                // (each person has six frames now: stand, gesture, four of a walk)
static Slot* s_cache = nullptr;
static HSlot* s_hcache = nullptr;
static uint32_t s_tick = 0;
static uint32_t recipeHash(const Recipe& r) { uint32_t h = 2166136261u; const uint8_t* b = (const uint8_t*)&r; for (unsigned i = 0; i < sizeof r; i++) { h ^= b[i]; h *= 16777619u; } return h; }
static uint32_t keyOf(uint32_t key, const Recipe& r) { uint32_t k = (key * 2654435761u) ^ recipeHash(r); return k ? k : 1u; }
template <typename S, int N> static S* find(S* c, uint32_t k, uint8_t act) { for (int i = 0; i < N; i++) if (c[i].key == k && c[i].act == act) return &c[i]; return nullptr; }
template <typename S> static uint16_t* rgbOf(S&) { return nullptr; }
template <> uint16_t* rgbOf<HSlot>(HSlot& s) { return s.rgb; }
template <typename S, int N> static const ActorFrame* fetch(S*& c, uint32_t k, const Recipe& r, uint8_t act, bool hi) {
    if (!c) { c = (S*)memSlow(sizeof(S) * N); if (!c) return nullptr; memset(c, 0, sizeof(S) * N); }
    s_tick++;
    if (S* s = find<S, N>(c, k, act)) { s->used = s_tick; return &s->fr; }
    int lru = 0; for (int i = 1; i < N; i++) if (c[i].used < c[lru].used) lru = i;
    S& s = c[lru];
    paintFigure(r, act, hi);
    if (!bakeTo(*canvas(), hi ? 52.f : 26.f, s.fr, s.px, rgbOf(s))) return nullptr;
    s.key = k; s.act = act; s.used = s_tick;
    return &s.fr;
}
const ActorFrame* figure(uint32_t key, const Recipe& r, uint8_t act, bool hi) {
    if (!ready()) return nullptr;
    uint32_t k = keyOf(key, r);
    return hi ? fetch<HSlot, HCACHE_N>(s_hcache, k, r, act, true) : fetch<Slot, CACHE_N>(s_cache, k, r, act, false);
}
bool figureReady(uint32_t key, const Recipe& r, uint8_t act, bool hi) {
    uint32_t k = keyOf(key, r);
    return hi ? (s_hcache && find<HSlot, HCACHE_N>(s_hcache, k, act)) : (s_cache && find<Slot, CACHE_N>(s_cache, k, act));
}

// ask ahead: a little ring of recipes waiting to be painted, one frame a call to pump()
// What's wanted, most urgent first. prio 0: someone can't be seen at all until this is made; 1: the one walking with
// you, or someone close; 2: the frame on screen now; 3: ahead of need (the rest of a stride). The game asks again every
// frame for what it still needs; what nobody has asked for in a second (they walked off, turned round) is dropped.
struct Want { uint32_t key; Recipe r; uint8_t hi, frame, prio; uint32_t asked; };
static Want s_want[64];
static int s_wantN = 0;
static uint32_t s_askTick = 0;                                      // (frames, counted by the pump)
static bool jobMaking(uint32_t k, bool hi, uint8_t frame);
void warmFrame(uint32_t key, const Recipe& r, uint8_t frame, bool hi, uint8_t prio) {
    if (figureReady(key, r, frame, hi)) return;
    if (jobMaking(keyOf(key, r), hi, frame)) return;
    for (int i = 0; i < s_wantN; i++) if (s_want[i].key == key && s_want[i].hi == (uint8_t)hi && s_want[i].frame == frame) {
        s_want[i].asked = s_askTick; if (prio < s_want[i].prio) s_want[i].prio = prio; return;
    }
    int at = s_wantN < 64 ? s_wantN++ : -1;
    if (at < 0) {                                                   // full: it takes the place of the least urgent, if it's more so
        int worst = 0; for (int i = 1; i < 64; i++) if (s_want[i].prio > s_want[worst].prio || (s_want[i].prio == s_want[worst].prio && s_want[i].asked < s_want[worst].asked)) worst = i;
        if (s_want[worst].prio <= prio) return;
        at = worst;
    }
    s_want[at] = {key, r, (uint8_t)hi, frame, prio, s_askTick};
}
static void dropWant(int i) { for (int j = i + 1; j < s_wantN; j++) s_want[j - 1] = s_want[j]; s_wantN--; }
static int nextWant() {                                             // the most urgent still wanted (stale ones dropped on the way)
    int best = -1;
    for (int i = 0; i < s_wantN;) {
        if (s_askTick - s_want[i].asked > 30) { dropWant(i); continue; }
        if (best < 0 || s_want[i].prio < s_want[best].prio) best = i;
        i++;
    }
    return best;
}
void warm(uint32_t key, const Recipe& r, bool hi) { warmFrame(key, r, FR_IDLE, hi, 2); warmFrame(key, r, FR_ACT, hi, 3); }
#ifdef HOST
#include <time.h>
uint32_t nowUs() { return (uint32_t)((double)clock() * (1000000.0 / CLOCKS_PER_SEC)); }
#else
#include <esp_timer.h>
uint32_t nowUs() { return (uint32_t)esp_timer_get_time(); }
#endif
static bool turnedFrame(uint8_t frame) { return (frame >> 4) != 0 || ((frame & 15) >= FR_WALK0 && (frame & 15) < FR_N); }
static bool piecesStep(const Recipe& r, int scale);               // (kit_turn.inc) one more piece of a person; true when they're all built
// A frame in the making: its own canvas and depth, so it can be put down a part at a time over several ticks (and nothing
// painted meanwhile disturbs it). Parts: the canvas set up, the drawing's stages, then the bake a band of rows at a time
// straight into the cache slot it will live in (the slot only counts once the last band is in).
struct Job { bool on; uint32_t k; Recipe r; uint8_t frame, hi; int stage, nPaint, y; Fig* F; int16_t* zb; Ctx c; ActorFrame* fr; uint8_t* px; uint16_t* rgb; uint32_t* slotKey; uint8_t* slotAct; uint32_t* slotUsed; };
static Job s_job;
static bool jobMaking(uint32_t k, bool hi, uint8_t frame) { return s_job.on && s_job.k == k && s_job.hi == (uint8_t)hi && s_job.frame == frame; }
template <typename S, int N> static S* claimSlot(S*& c) {
    if (!c) { c = (S*)memSlow(sizeof(S) * N); if (!c) return nullptr; memset(c, 0, sizeof(S) * N); }
    s_tick++;
    int lru = 0; for (int i = 1; i < N; i++) if (c[i].used < c[lru].used) lru = i;
    S& s = c[lru]; s.key = 0; s.act = 0xFF; s.used = s_tick;
    return &s;
}
static bool jobStart(const Want& w) {
    Job& J = s_job;
    if (!J.F) J.F = (Fig*)memSlow(sizeof(Fig));
    if (!J.zb) J.zb = (int16_t*)memSlow(sizeof(int16_t) * 128 * 128);
    if (!J.F || !J.zb) return false;
    J.k = keyOf(w.key, w.r); J.r = w.r; J.frame = w.frame; J.hi = w.hi; J.stage = 0; J.y = 0;
    J.nPaint = turnedFrame(w.frame) ? TURN_STAGES : FRONT_STAGES;
    J.fr = nullptr;
    J.on = true;
    return true;
}
static void jobStep() {                                             // one part of the frame in the making
    Job& J = s_job;
    const bool hi = J.hi != 0;
    if (J.stage < J.nPaint) {
        if (J.stage == 0) setupCtx(J.c, *J.F, J.r, J.frame, hi ? 2 : 1);
        J.c.r = &J.r; J.c.f = J.F;
        if (turnedFrame(J.frame)) paintTurned(J.r, J.frame, hi, J.c, J.stage, J.zb);
        else if (J.stage > 0) paintApproved(J.c, J.stage);
        J.stage++;
        return;
    }
    if (!J.fr) {                                                     // the bake begins: claim the slot it goes in
        if (hi) { HSlot* s = claimSlot<HSlot, HCACHE_N>(s_hcache); if (!s) { J.on = false; return; } J.fr = &s->fr; J.px = s->px; J.rgb = s->rgb; J.slotKey = &s->key; J.slotAct = &s->act; J.slotUsed = &s->used; }
        else { Slot* s = claimSlot<Slot, CACHE_N>(s_cache); if (!s) { J.on = false; return; } J.fr = &s->fr; J.px = s->px; J.rgb = nullptr; J.slotKey = &s->key; J.slotAct = &s->act; J.slotUsed = &s->used; }
    }
    J.y = bakeRows(*J.F, J.px, J.rgb, J.y, J.y + (hi ? 12 : 24), 24);     // (a band ends early once it has matched 24 new colours)
    *J.slotUsed = ++s_tick;
    if (J.y >= J.F->h) {
        *J.fr = {(uint8_t)J.F->w, (uint8_t)J.F->h, hi ? 52.f : 26.f, J.px, J.rgb};
        *J.slotAct = J.frame; *J.slotKey = J.k;
        J.on = false;
    }
}
// Work through the queue for at most budgetUs, one small part at a time (a piece of a person, a stage of a frame, a band
// of its bake). A part that won't fit in what's left of the slice waits for the next tick: a crowd takes more ticks,
// never a longer one.
void pump() { pumpFor(0xFFFFFFFFu, false); }
#ifdef HOST
uint32_t g_dbgParts = 0;                                            // (host tests: parts done)
#define COUNT_PART() g_dbgParts++
#else
#define COUNT_PART()
#endif
void frameTick() { s_askTick++; }
// strict: no part is started unless the time left covers what that kind of part has been costing (the caller keeps an
// allowance that fills each frame, so the builder's share of the frame is bounded on average, whatever a part costs).
// Not strict: the first part goes regardless (the allowance is full: the queue must not stall behind a costly part).
uint32_t pumpFor(uint32_t budgetUs, bool strict) {
    static uint32_t costPiece = 150, costStage = 100, costBand = 60;  // what each kind of part has been costing (running estimates)
    const uint32_t t0 = nowUs();
    if (!ready()) return 0;
    bool did = strict;
    for (;;) {
        const uint32_t used = nowUs() - t0;
        if (s_job.on) {
            const bool baking = s_job.stage >= s_job.nPaint;
            if (did && used + (baking ? costBand : costStage) > budgetUs) break;
            did = true;
            const uint32_t ta = nowUs();
            COUNT_PART();
            jobStep();
            uint32_t& est = baking ? costBand : costStage;
            est = (est * 3 + (nowUs() - ta)) / 4;
            continue;
        }
        const int wi = nextWant();
        if (wi < 0) break;
        Want& w = s_want[wi];
        const bool hi = w.hi != 0;
        if (figureReady(w.key, w.r, w.frame, hi)) { dropWant(wi); continue; }
        if (turnedFrame(w.frame) && !piecesStep(w.r, (hi ? 2 : 1) | 0x100)) {
            if (did && used + costPiece > budgetUs) break;
            did = true;
            const uint32_t ta = nowUs();
            COUNT_PART();
            if (!piecesStep(w.r, hi ? 2 : 1) && !findPieces(recipeKey(w.r), hi ? 2 : 1, false)) break;   // (out of memory: leave it)
            costPiece = (costPiece * 3 + (nowUs() - ta)) / 4;
            continue;
        }
        if (!jobStart(w)) break;
        dropWant(wi);
    }
    return nowUs() - t0;
}
uint8_t walkFrame(float stride, bool fine) { int f = (int)floorf(stride * 8.f); if (!fine) f &= ~1; return (uint8_t)(2 + (f & 7)); }   // (far: four strides, the even ones)

// ================================================================================================ wardrobes
static uint32_t hx(uint32_t a, uint32_t b) { uint32_t h = a * 2654435761u ^ (b + 0x9E3779B9u + (a << 6) + (a >> 2)); h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12; return h; }
static uint8_t pick(uint32_t& h, const uint8_t* opts, int n) { h = hx(h, 0x51u); return opts[h % (uint32_t)n]; }
#define PICK(h, ...) ([&]() { static const uint8_t o_[] = {__VA_ARGS__}; return pick(h, o_, (int)sizeof o_); }())
static bool chance(uint32_t& h, int pct) { h = hx(h, 0x77u); return (int)(h % 100u) < pct; }

// roles (rpg RO_*): FARMER MILLER SMITH INNKEEPER GUARD PRIEST HUNTER MINER SCHOLAR MERCHANT WEAVER ELDER THIEF
// traits (rpg TR_*): KIND 1 GREEDY 2 BRAVE 4 PIOUS 8 CURIOUS 16 GRUFF 32 ANXIOUS 64 MERRY 128
Recipe wardrobe(uint32_t seed, uint8_t role, uint8_t traits) {
    uint32_t h = hx(seed, 0xA6Eu);
    Look w = {seed, role, traits, (uint8_t)(h & 1u), (uint8_t)(role == 11 ? 2 : (h >> 3) % 5u == 0 ? 0 : (h >> 3) % 7u == 1 ? 2 : 1), (uint8_t)((h >> 7) & 3u), 0};
    return wardrobe(w);
}
Recipe wardrobe(const Look& who) {
    const uint32_t seed = who.seed; const uint8_t role = who.role, traits = who.traits;
    const bool fem = who.sex == 1;
    Recipe r;
    memset(&r, 0, sizeof r);
    r.sex = who.sex; r.age = who.age; r.marks = who.marks;
    uint32_t h = hx(seed, role * 131u + 7u);
    r.build = fem ? PICK(h, KB_SLIGHT, KB_SLIGHT, KB_AVERAGE, KB_AVERAGE, KB_TALL, KB_STOUT) : PICK(h, KB_SLIGHT, KB_AVERAGE, KB_AVERAGE, KB_AVERAGE, KB_STOCKY, KB_TALL, KB_STOUT);
    // the region's look: every people has every colouring, but not in the same measure
    switch (who.culture) {
        case 1:  r.mat[KS_SKIN] = PICK(h, KM_SKIN_FAIR, KM_SKIN_FAIR, KM_SKIN_ROSY, KM_SKIN_ROSY, KM_SKIN_OLIVE);
                 r.mat[KS_HAIR] = PICK(h, KM_HAIR_FLAX, KM_HAIR_FLAX, KM_HAIR_AUBURN, KM_HAIR_CHESTNUT, KM_HAIR_BROWN, KM_HAIR_WHITE); break;
        case 2:  r.mat[KS_SKIN] = PICK(h, KM_SKIN_ROSY, KM_SKIN_OLIVE, KM_SKIN_TAWNY, KM_SKIN_DEEP, KM_SKIN_FAIR);
                 r.mat[KS_HAIR] = PICK(h, KM_HAIR_BLACK, KM_HAIR_AUBURN, KM_HAIR_CHESTNUT, KM_HAIR_BROWN, KM_HAIR_BLACK); break;
        case 3:  r.mat[KS_SKIN] = PICK(h, KM_SKIN_FAIR, KM_SKIN_OLIVE, KM_SKIN_OLIVE, KM_SKIN_TAWNY, KM_SKIN_ROSY);
                 r.mat[KS_HAIR] = PICK(h, KM_HAIR_BLACK, KM_HAIR_BLACK, KM_HAIR_BLACK, KM_HAIR_BROWN); break;
        default: r.mat[KS_SKIN] = PICK(h, KM_SKIN_FAIR, KM_SKIN_ROSY, KM_SKIN_OLIVE, KM_SKIN_TAWNY, KM_SKIN_DEEP, KM_SKIN_ROSY, KM_SKIN_OLIVE);
                 r.mat[KS_HAIR] = PICK(h, KM_HAIR_BLACK, KM_HAIR_BROWN, KM_HAIR_BROWN, KM_HAIR_CHESTNUT, KM_HAIR_AUBURN, KM_HAIR_FLAX); break;
    }
    r.mat[KS_LEATHER] = PICK(h, KM_LEATHER, KM_LEATHER, KM_LEATHER_DK);
    r.mat[KS_METAL] = PICK(h, KM_IRON, KM_STEEL, KM_BRASS);
    r.mat[KS_WOOD] = PICK(h, KM_OAK, KM_ASH, KM_OAK);
    r.mat[KS_GLOW] = KM_LAMPLIGHT;
    r.mat[KS_LEGS] = PICK(h, KM_UNDYED, KM_CHARCOAL, KM_RUSSET, KM_SLATE, KM_LEATHER);
    r.mat[KS_HAT] = PICK(h, KM_STRAW, KM_UNDYED, KM_RUSSET, KM_CHARCOAL);
    // temperament dyes the cloth: merry folk wear colour, gruff folk wear dark, anxious folk wear nothing anyone would look at
    uint8_t dye, dye2;
    if (traits & 128) { dye = PICK(h, KM_SAFFRON, KM_ROSE, KM_WELD, KM_MADDER, KM_TEAL); dye2 = PICK(h, KM_WELD, KM_LINEN, KM_ROSE, KM_SAFFRON); }
    else if (traits & 32) { dye = PICK(h, KM_CHARCOAL, KM_SLATE, KM_RUSSET, KM_MOSS); dye2 = PICK(h, KM_LEATHER_DK, KM_CHARCOAL, KM_UNDYED); }
    else if (traits & 64) { dye = PICK(h, KM_UNDYED, KM_LINEN, KM_SLATE, KM_HEATHER); dye2 = PICK(h, KM_UNDYED, KM_LINEN); }
    else if (traits & 8) { dye = PICK(h, KM_SNOW, KM_LINEN, KM_HEATHER, KM_UNDYED); dye2 = PICK(h, KM_SAFFRON, KM_HEATHER, KM_SNOW); }
    else { dye = PICK(h, KM_MOSS, KM_WOAD, KM_OCHRE, KM_RUSSET, KM_MADDER, KM_TEAL, KM_UNDYED); dye2 = PICK(h, KM_LINEN, KM_UNDYED, KM_OCHRE, KM_WELD); }
    r.mat[KS_MAIN] = dye; r.mat[KS_OVER] = dye2; r.mat[KS_TRIM] = PICK(h, KM_MADDER, KM_WOAD, KM_WELD, KM_LEATHER, KM_SAFFRON, KM_TEAL);
    uint8_t* P = r.part;
    P[KC_LEGS] = PICK(h, P_TROUSERS, P_TROUSERS, P_SKIRT, P_HOSE);
    P[KC_GARMENT] = PICK(h, P_TUNIC, P_TUNIC, P_SMOCK, P_DRESS);
    P[KC_BELT] = PICK(h, P_BELT, P_NONE, P_BELT, P_ROPEBELT);
    P[KC_HAIR] = PICK(h, P_SHORTHAIR, P_SHORTHAIR, P_LONGHAIR, P_BRAID, P_BUN, P_TAIL, P_CURLS, P_WILDHAIR);
    P[KC_FACE] = chance(h, 30) ? PICK(h, P_STUBBLE, P_BEARD, P_BEARD, P_MOUSTACHE, P_FORKBEARD) : chance(h, 15) ? P_FRECKLES : P_NONE;
    if (P[KC_FACE] && (P[KC_FACE] != P_FRECKLES) && (P[KC_HAIR] == P_BUN || P[KC_HAIR] == P_BRAID)) P[KC_FACE] = P_NONE;
    switch (role) {
        case 0:   // farmer
            P[KC_HAT] = chance(h, 55) ? P_STRAWHAT : chance(h, 40) ? P_KERCHIEF : P_NONE;
            if (chance(h, 40)) { P[KC_OVER] = P_APRON; r.mat[KS_OVER] = PICK(h, KM_UNDYED, KM_LINEN, KM_LEATHER); }
            P[KC_HELD_R] = PICK(h, P_PITCHFORK, P_SCYTHE, P_NONE, P_PITCHFORK);
            P[KC_HELD_L] = PICK(h, P_BASKET, P_BUCKET, P_SACK, P_NONE);
            if (P[KC_HELD_L] == P_BASKET) r.mat[KS_TRIM] = PICK(h, KM_MADDER, KM_WELD, KM_MOSS);   // apples, pears, greens
            break;
        case 1:   // miller
            P[KC_GARMENT] = P_SMOCK; r.mat[KS_MAIN] = PICK(h, KM_LINEN, KM_SNOW, KM_UNDYED);
            P[KC_HAT] = P_CAP; r.mat[KS_HAT] = KM_LINEN; P[KC_OVER] = P_APRON; r.mat[KS_OVER] = KM_SNOW;
            P[KC_HELD_L] = P_SACK; P[KC_HELD_R] = P_NONE;
            break;
        case 2:   // smith
            r.build = PICK(h, KB_STOCKY, KB_STOCKY, KB_AVERAGE, KB_STOUT);
            P[KC_GARMENT] = P_TUNIC; r.mat[KS_MAIN] = PICK(h, KM_CHARCOAL, KM_RUSSET, KM_SLATE);
            P[KC_OVER] = P_APRON; r.mat[KS_OVER] = KM_LEATHER_DK; P[KC_LEGS] = P_TROUSERS;
            P[KC_HAIR] = PICK(h, P_SHORTHAIR, P_BALDING, P_TAIL); if (!P[KC_FACE] || P[KC_FACE] == P_FRECKLES) P[KC_FACE] = PICK(h, P_BEARD, P_STUBBLE, P_FORKBEARD);
            P[KC_HELD_R] = P_HAMMER; r.mat[KS_METAL] = KM_IRON; P[KC_HAT] = P_NONE;
            break;
        case 3:   // innkeeper
            r.build = PICK(h, KB_STOUT, KB_STOUT, KB_AVERAGE, KB_STOCKY);
            P[KC_OVER] = P_APRON; r.mat[KS_OVER] = PICK(h, KM_LINEN, KM_SNOW);
            P[KC_HELD_L] = P_MUG; P[KC_HELD_R] = PICK(h, P_LADLE, P_NONE);
            P[KC_HAT] = chance(h, 35) ? P_KERCHIEF : P_NONE; P[KC_EXTRA] = P_KEYS;
            break;
        case 4:   // guard
            P[KC_GARMENT] = P_MAIL; r.mat[KS_METAL] = PICK(h, KM_STEEL, KM_IRON);
            P[KC_OVER] = P_TABARD; r.mat[KS_OVER] = PICK(h, KM_WOAD, KM_MADDER, KM_WOAD); r.mat[KS_TRIM] = KM_GOLD;
            P[KC_HAT] = PICK(h, P_KETTLEHELM, P_KETTLEHELM, P_COIF); P[KC_LEGS] = P_TROUSERS;
            P[KC_HELD_R] = P_SPEAR; P[KC_HELD_L] = chance(h, 40) ? P_SHIELD : P_NONE; P[KC_BELT] = P_BELT;
            if (P[KC_HAIR] == P_LONGHAIR || P[KC_HAIR] == P_WILDHAIR) P[KC_HAIR] = P_SHORTHAIR;
            break;
        case 5:   // priest
            P[KC_GARMENT] = P_ROBE; r.mat[KS_MAIN] = PICK(h, KM_SNOW, KM_UNDYED, KM_HEATHER, KM_SLATE);
            P[KC_OVER] = P_STOLE; r.mat[KS_OVER] = PICK(h, KM_SAFFRON, KM_HEATHER, KM_MADDER); r.mat[KS_TRIM] = KM_GOLD;
            P[KC_BELT] = P_ROPEBELT; r.mat[KS_TRIM] = KM_STRAW;
            P[KC_HAT] = chance(h, 45) ? P_HOOD : P_NONE; r.mat[KS_HAT] = r.mat[KS_MAIN];
            P[KC_HELD_R] = PICK(h, P_WALKSTICK, P_STAFF); P[KC_HELD_L] = PICK(h, P_BOOK, P_LANTERN, P_BOOK);
            P[KC_EXTRA] = P_NECKLACE; r.mat[KS_METAL] = KM_SILVER; r.mat[KS_GLOW] = KM_MOTHLIGHT;
            break;
        case 6:   // hunter
            P[KC_GARMENT] = P_JERKIN; r.mat[KS_MAIN] = PICK(h, KM_LEATHER, KM_FUR, KM_MOSS);
            P[KC_OVER] = P_CLOAK; r.mat[KS_OVER] = PICK(h, KM_MOSS, KM_CHARCOAL, KM_RUSSET); P[KC_LEGS] = P_TROUSERS;
            P[KC_HAT] = PICK(h, P_HOOD, P_FEATHERCAP, P_NONE); r.mat[KS_HAT] = r.mat[KS_OVER];
            P[KC_HELD_R] = P_BOW; P[KC_BACK] = P_QUIVER; P[KC_HELD_L] = P_NONE; r.mat[KS_TRIM] = PICK(h, KM_SNOW, KM_MADDER);
            break;
        case 7:   // miner
            r.build = PICK(h, KB_STOCKY, KB_AVERAGE, KB_STOCKY, KB_SLIGHT);
            P[KC_GARMENT] = P_TUNIC; r.mat[KS_MAIN] = PICK(h, KM_CHARCOAL, KM_RUSSET, KM_UNDYED);
            P[KC_HAT] = P_CANDLEHELM; r.mat[KS_HAT] = KM_OCHRE; P[KC_LEGS] = P_TROUSERS;
            P[KC_HELD_R] = P_PICK; P[KC_HELD_L] = chance(h, 30) ? P_LANTERN : P_NONE; P[KC_BELT] = P_BELT;
            break;
        case 8:   // scholar
            P[KC_GARMENT] = PICK(h, P_ROBE, P_COAT); r.mat[KS_MAIN] = PICK(h, KM_PLUM, KM_WOAD, KM_TEAL, KM_SLATE);
            P[KC_FACE] = chance(h, 55) ? P_SPECTACLES : P[KC_FACE]; r.mat[KS_METAL] = KM_BRASS;
            P[KC_HAT] = chance(h, 40) ? P_CAP : P_NONE; r.mat[KS_HAT] = r.mat[KS_MAIN];
            P[KC_HELD_R] = P_QUILL; P[KC_HELD_L] = PICK(h, P_BOOK, P_SCROLL); P[KC_EXTRA] = P_SATCHEL;
            r.mat[KS_TRIM] = PICK(h, KM_MADDER, KM_WOAD, KM_MOSS);
            break;
        case 9:   // merchant
            r.build = PICK(h, KB_STOUT, KB_AVERAGE, KB_TALL);
            P[KC_GARMENT] = P_COAT; r.mat[KS_MAIN] = PICK(h, KM_MADDER, KM_TEAL, KM_PLUM, KM_SAFFRON); r.mat[KS_TRIM] = KM_GOLD;
            P[KC_HAT] = PICK(h, P_FEATHERCAP, P_WIDEHAT, P_CAP); r.mat[KS_HAT] = PICK(h, KM_CHARCOAL, KM_MADDER, KM_PLUM);
            P[KC_BELT] = P_BELTPOUCH; P[KC_EXTRA] = P_NECKLACE; r.mat[KS_METAL] = KM_GOLD; r.mat[KS_GLOW] = KM_MOTHLIGHT;
            P[KC_HELD_L] = PICK(h, P_SCROLL, P_POTS, P_NONE); P[KC_BACK] = chance(h, 30) ? P_PACK : P_NONE; P[KC_HELD_R] = P_NONE;
            break;
        case 10:  // weaver
            P[KC_GARMENT] = PICK(h, P_DRESS, P_TUNIC, P_DRESS); P[KC_OVER] = P_SHAWL;
            r.mat[KS_OVER] = PICK(h, KM_HEATHER, KM_ROSE, KM_TEAL, KM_SAFFRON, KM_WOAD);
            P[KC_HAT] = chance(h, 40) ? P_KERCHIEF : P_NONE; P[KC_HELD_L] = P_BASKET; r.mat[KS_TRIM] = PICK(h, KM_ROSE, KM_WOAD, KM_WELD);
            P[KC_EXTRA] = chance(h, 40) ? P_FLOWER : P_SCARF; P[KC_HELD_R] = P_NONE;
            break;
        case 11:  // elder
            r.build = KB_ELDER;
            r.mat[KS_HAIR] = PICK(h, KM_HAIR_GREY, KM_HAIR_WHITE, KM_HAIR_WHITE);
            P[KC_GARMENT] = PICK(h, P_ROBE, P_COAT, P_DRESS); r.mat[KS_MAIN] = PICK(h, KM_UNDYED, KM_SLATE, KM_MOSS, KM_HEATHER, KM_RUSSET);
            P[KC_OVER] = chance(h, 45) ? P_SHAWL : P_NONE;
            P[KC_HAIR] = PICK(h, P_BALDING, P_BUN, P_LONGHAIR, P_SHORTHAIR);
            if (P[KC_HAIR] != P_BUN && chance(h, 55)) P[KC_FACE] = PICK(h, P_LONGBEARD, P_BEARD, P_MOUSTACHE);
            P[KC_HELD_R] = P_WALKSTICK; P[KC_HELD_L] = P_NONE; P[KC_HAT] = chance(h, 25) ? P_HOOD : P_NONE; r.mat[KS_HAT] = r.mat[KS_MAIN];
            break;
        case 12:  // thief / fence
            P[KC_GARMENT] = P_JERKIN; r.mat[KS_MAIN] = PICK(h, KM_CHARCOAL, KM_LEATHER_DK, KM_SLATE);
            P[KC_OVER] = P_CLOAK; r.mat[KS_OVER] = PICK(h, KM_CHARCOAL, KM_SLATE, KM_MOSS);
            P[KC_HAT] = P_HOOD; r.mat[KS_HAT] = r.mat[KS_OVER]; P[KC_FACE] = chance(h, 40) ? P_MASK : P[KC_FACE]; r.mat[KS_TRIM] = KM_MADDER;
            P[KC_HELD_R] = P_KNIFE; P[KC_HELD_L] = P_NONE; P[KC_BELT] = P_BELTPOUCH; r.mat[KS_METAL] = KM_STEEL;
            break;
        default: break;
    }
    // a few touches of person over role
    if ((traits & 16) && !P[KC_EXTRA]) P[KC_EXTRA] = PICK(h, P_SATCHEL, P_POUCH);
    if ((traits & 2) && !P[KC_EXTRA]) { P[KC_EXTRA] = P_NECKLACE; r.mat[KS_METAL] = KM_GOLD; }
    if ((traits & 128) && !P[KC_EXTRA]) P[KC_EXTRA] = PICK(h, P_FLOWER, P_SCARF);
    // age
    if (who.age == 2) { if (r.build != KB_STOUT) r.build = KB_ELDER; r.mat[KS_HAIR] = (h >> 3) & 1u ? KM_HAIR_WHITE : KM_HAIR_GREY; }
    else if (who.age == 0 && r.build == KB_STOUT) r.build = KB_SLIGHT;
    if (r.build == KB_ELDER && r.mat[KS_HAIR] < KM_HAIR_GREY) r.mat[KS_HAIR] = KM_HAIR_GREY;
    // a woman of the dream: long hair kept with care, the dress cut to her, a little jewellery, never a beard
    if (fem) {
        uint8_t f0 = P[KC_FACE];
        P[KC_FACE] = f0 == P_FRECKLES || f0 == P_SPECTACLES || f0 == P_MASK ? f0 : P_NONE;
        uint8_t hair = P[KC_HAIR];
        if (hair == P_SHORTHAIR || hair == P_BALDING || hair == P_WILDHAIR || hair == P_NONE)
            P[KC_HAIR] = who.age == 2 ? P_BUN : PICK(h, P_LONGHAIR, P_LONGHAIR, P_BRAID, P_BUN, P_CURLS, P_TAIL);
        bool fighting = role == 4 || role == 6 || role == 12 || role == 2 || role == 7;
        if (!fighting && (P[KC_GARMENT] == P_TUNIC || P[KC_GARMENT] == P_SMOCK) && chance(h, 70)) P[KC_GARMENT] = P_DRESS;
        if (fighting && (P[KC_HAIR] == P_LONGHAIR || P[KC_HAIR] == P_CURLS)) P[KC_HAIR] = PICK(h, P_BRAID, P_TAIL);
        if (P[KC_GARMENT] == P_DRESS && (P[KC_OVER] == P_APRON) && chance(h, 40)) P[KC_OVER] = P_NONE;
        if (P[KC_HAT] == P_STRAWHAT && chance(h, 50)) P[KC_HAT] = P_NONE;           // so the hair shows
        r.marks |= KF_SHEEN;
        if (who.age < 2 && chance(h, 55)) r.marks |= KF_EARRING;
        if (who.age < 2 && ((traits & 128) || chance(h, 25))) r.marks |= KF_ROUGE;
        if (!P[KC_EXTRA] && chance(h, 45)) P[KC_EXTRA] = PICK(h, P_NECKLACE, P_FLOWER, P_NECKLACE, P_SCARF);
        if (P[KC_EXTRA] == P_NECKLACE && r.mat[KS_METAL] == KM_IRON) r.mat[KS_METAL] = PICK(h, KM_SILVER, KM_GOLD, KM_BRASS);
        if (P[KC_HAIR] == P_BRAID || P[KC_HAIR] == P_BUN) r.mat[KS_TRIM] = PICK(h, KM_MADDER, KM_WOAD, KM_SAFFRON, KM_ROSE, KM_TEAL);
        if (r.build == KB_STOCKY) r.build = KB_AVERAGE;
    } else {
        if (who.age >= 1 && !P[KC_FACE] && chance(h, who.age == 2 ? 60 : 35)) P[KC_FACE] = PICK(h, P_BEARD, P_STUBBLE, P_MOUSTACHE, P_FORKBEARD, P_LONGBEARD);
        if (who.age == 0 && (P[KC_FACE] == P_LONGBEARD || P[KC_FACE] == P_FORKBEARD)) P[KC_FACE] = P_STUBBLE;
        if (chance(h, 45)) r.marks |= KF_BROWS;
        if ((role == 4 || role == 6 || role == 12 || role == 2) && chance(h, 35)) r.marks |= KF_SCAR;
        if (chance(h, 25)) r.marks |= KF_SHEEN;
    }
    // the body: everyone's own. A woman's bust, hips, waist and neckline; a man's chest.
    {
        uint32_t b = hx(seed, 0xB0D7u);
        int bust = fem ? (int)PICK(b, 0, 1, 1, 2, 2, 3) : (role == 2 || role == 4 || r.build == KB_STOCKY ? 2 : (int)PICK(b, 0, 1, 1, 2));
        int hips = fem ? (int)PICK(b, 0, 1, 1, 2, 2, 3) : 0;
        int wst = fem ? (who.age == 2 || r.build == KB_STOUT ? 0 : (int)PICK(b, 0, 1, 2, 2, 3)) : 0;
        int neck = 0;
        if (fem && who.age < 2) {
            bool modest = role == 5 || role == 8 || role == 11 || (traits & 8) || (traits & 64);
            bool bold = role == 3 || role == 10 || role == 9 || (traits & 128) || (traits & 2);
            neck = modest ? (int)PICK(b, 0, 1) : bold ? (int)PICK(b, 1, 2, 2, 3) : (int)PICK(b, 0, 1, 1, 2);
            if (P[KC_GARMENT] != P_DRESS && P[KC_GARMENT] != P_TUNIC) neck = neck > 1 ? 1 : neck;
        }
        r.body = (uint8_t)(bust | (hips << 2) | (wst << 4) | (neck << 6));
    }
    if ((traits & 64) || (traits & 32)) { if (chance(h, 40)) r.marks |= KF_WEARY; }
    if (chance(h, 12)) r.marks |= KF_MOLE;
    if (P[KC_FACE] == P_FRECKLES) { P[KC_FACE] = P_NONE; r.marks |= KF_FRECKLES; }
    r.marks |= who.marks;
    if (P[KC_GARMENT] == P_ROBE || P[KC_GARMENT] == P_DRESS) P[KC_LEGS] = P_NONE;
    return r;
}

static Recipe R(uint8_t build, std::initializer_list<uint8_t> parts, std::initializer_list<uint8_t> mats, uint8_t sex = 0, uint8_t age = 1, uint8_t marks = 0) {
    Recipe r; memset(&r, 0, sizeof r); r.build = build; r.sex = sex; r.age = age; r.marks = marks; r.body = (uint8_t)(sex ? (2 | (2 << 2) | (2 << 4) | (1 << 6)) : 1);
    int i = 0; for (uint8_t p : parts) if (i < KC_N) r.part[i++] = p;
    i = 0; for (uint8_t m : mats) if (i < KS_N) r.mat[i++] = m;
    return r;
}
//                 build       BACK         LEGS        GARMENT    OVER        BELT          FACE          HAIR          HAT            RIGHT         LEFT          EXTRA
//                             SKIN            HAIR             MAIN         OVER         TRIM         LEGS         HAT          LEATHER        METAL      WOOD     GLOW
Recipe named(uint8_t who) {
    switch (who) {
        case NK_ORRIN: return R(KB_TALL, {P_NONE, P_NONE, P_ROBE, P_MANTLE, P_BELTPOUCH, P_LONGBEARD, P_LONGHAIR, P_WIZARDHAT, P_ORBSTAFF, P_NONE, P_NONE},
                                {KM_SKIN_ROSY, KM_HAIR_GREY, KM_PLUM, KM_MOSS, KM_MOSS, KM_CHARCOAL, KM_PLUM, KM_LEATHER, KM_BRASS, KM_OAK, KM_MOTHLIGHT}, 0, 2, KF_BROWS);
        case NK_THISTLE: return R(KB_AVERAGE, {P_NONE, P_NONE, P_ROBE, P_NONE, P_ROPEBELT, P_BEARD, P_BALDING, P_HOOD, P_STAFF, P_LANTERN, P_NONE},
                                {KM_SKIN_OLIVE, KM_HAIR_WHITE, KM_RUSSET, KM_RUSSET, KM_STRAW, KM_UNDYED, KM_LEATHER, KM_LEATHER, KM_IRON, KM_OAK, KM_LAMPLIGHT}, 0, 2, KF_WEARY);
        case NK_MAUDLIN: return R(KB_SLIGHT, {P_NONE, P_NONE, P_DRESS, P_CLOAK, P_NONE, P_NONE, P_LONGHAIR, P_WIDEHAT, P_POLE, P_NONE, P_SCARF},
                                {KM_SKIN_FAIR, KM_HAIR_BLACK, KM_SLATE, KM_SLATE, KM_MADDER, KM_SLATE, KM_STRAW, KM_LEATHER_DK, KM_IRON, KM_ASH, KM_LAMPLIGHT}, 1, 1, KF_SHEEN | KF_MOLE | KF_ROUGE);
        case NK_TOBIAS: return R(KB_STOUT, {P_PACK, P_TROUSERS, P_TUNIC, P_NONE, P_BELTPOUCH, P_BEARD, P_SHORTHAIR, P_CAP, P_NONE, P_POTS, P_NONE},
                                {KM_SKIN_ROSY, KM_HAIR_CHESTNUT, KM_MOSS, KM_MOSS, KM_OCHRE, KM_RUSSET, KM_RUSSET, KM_LEATHER, KM_IRON, KM_OAK, KM_LAMPLIGHT}, 0, 1, KF_BROWS);
        case NK_GALLOWMERE: return R(KB_TALL, {P_CAPE, P_GREAVES, P_PLATE, P_TABARD, P_BELT, P_NONE, P_NONE, P_GREATHELM, P_SWORD, P_NONE, P_NONE},
                                {KM_SKIN_FAIR, KM_HAIR_BROWN, KM_STEEL, KM_MADDER, KM_SNOW, KM_STEEL, KM_STEEL, KM_LEATHER_DK, KM_STEEL, KM_OAK, KM_LAMPLIGHT});
        case NK_ILSABET: return R(KB_SLIGHT, {P_MOTHWINGS, P_NONE, P_DRESS, P_SHAWL, P_NONE, P_NONE, P_BUN, P_ANTENNAE, P_MOTHNET, P_NONE, P_NONE},
                                {KM_SKIN_FAIR, KM_HAIR_WHITE, KM_HEATHER, KM_PLUM, KM_SNOW, KM_HEATHER, KM_OAK, KM_LEATHER, KM_SILVER, KM_OAK, KM_LAMPLIGHT}, 1, 1, KF_SHEEN | KF_EARRING);
        case NK_WREN: return R(KB_SLIGHT, {P_NONE, P_HOSE, P_TUNIC, P_SASH, P_BELT, P_NONE, P_TAIL, P_NONE, P_NONE, P_BOOK, P_SATCHEL},
                                {KM_SKIN_ROSY, KM_HAIR_AUBURN, KM_WOAD, KM_SAFFRON, KM_MADDER, KM_CHARCOAL, KM_WOAD, KM_LEATHER, KM_BRASS, KM_OAK, KM_MOTHLIGHT}, 1, 0, KF_SHEEN | KF_FRECKLES);
        case NK_MINER: return wardrobe(0x31u, 7, 0);
        case NK_GUARD: return wardrobe(0x47u, 4, 4);
        case NK_CUTPURSE: { Recipe r = wardrobe(0x5Cu, 12, 2); r.part[KC_FACE] = P_MASK; return r; }
        case NK_FOLK0: return wardrobe(0xF0u, 0, 1);
        case NK_FOLK1: return wardrobe(0xF1u, 10, 128);
        case NK_FOLK2: return wardrobe(0xF2u, 3, 1);
        default: return wardrobe(0xF3u, 11, 8);
    }
}

// ================================================================================================ props
//                     name           w   h   ppm   radius solid light            materials (wood, metal, cloth, glass/glow)
const PropDef PROPS[PR_N] = {
    {"BOOKSHELF",    40, 58, 26.f, 0.75f, true,  0,              {KM_OAK, KM_BRASS, KM_MADDER, KM_GLASS}},
    {"DESK",         46, 34, 26.f, 0.85f, true,  KM_LAMPLIGHT,   {KM_OAK, KM_BRASS, KM_MOSS, KM_LAMPLIGHT}},
    {"CHAIR",        18, 30, 26.f, 0.35f, false, 0,              {KM_OAK, KM_BRASS, KM_MADDER, KM_GLASS}},
    {"STOOL",        14, 16, 26.f, 0.25f, false, 0,              {KM_ASH, KM_IRON, KM_UNDYED, KM_GLASS}},
    {"TABLE",        46, 24, 26.f, 0.8f,  true,  0,              {KM_OAK, KM_IRON, KM_LINEN, KM_GLASS}},
    {"BED",          58, 28, 26.f, 0.9f,  true,  0,              {KM_EBONY, KM_BRASS, KM_PLUM, KM_LINEN}},
    {"CHEST",        28, 20, 26.f, 0.45f, true,  0,              {KM_OAK, KM_IRON, KM_MADDER, KM_GOLD}},
    {"BARREL",       18, 24, 26.f, 0.35f, true,  0,              {KM_OAK, KM_IRON, KM_UNDYED, KM_GLASS}},
    {"CRATE",        20, 18, 26.f, 0.35f, true,  0,              {KM_ASH, KM_IRON, KM_UNDYED, KM_GLASS}},
    {"CAULDRON",     32, 32, 26.f, 0.6f,  true,  KM_BANE,        {KM_IRON, KM_IRON, KM_EMBER, KM_BANE}},
    {"ALCHEMY",      50, 36, 26.f, 0.85f, true,  KM_MOTHLIGHT,   {KM_OAK, KM_BRASS, KM_UNDYED, KM_GLASS}},
    {"HERB RACK",    42, 44, 26.f, 0.5f,  false, 0,              {KM_ASH, KM_IRON, KM_STRAW, KM_GLASS}},
    {"JAR SHELF",    38, 48, 26.f, 0.6f,  true,  0,              {KM_OAK, KM_BRASS, KM_UNDYED, KM_GLASS}},
    {"TELESCOPE",    42, 56, 26.f, 0.55f, true,  0,              {KM_OAK, KM_BRASS, KM_UNDYED, KM_GLASS}},
    {"ORRERY",       32, 42, 26.f, 0.45f, true,  KM_LAMPLIGHT,   {KM_EBONY, KM_BRASS, KM_UNDYED, KM_LAMPLIGHT}},
    {"CRYSTAL",      20, 32, 26.f, 0.3f,  true,  KM_MOTHLIGHT,   {KM_STONE, KM_SILVER, KM_PLUM, KM_MOTHLIGHT}},
    {"STAIR",        40, 64, 26.f, 0.9f,  true,  0,              {KM_OAK, KM_IRON, KM_STONE, KM_GLASS}},
    {"LECTERN",      22, 38, 26.f, 0.35f, true,  0,              {KM_EBONY, KM_BRASS, KM_MADDER, KM_GLASS}},
    {"CANDELABRA",   18, 46, 26.f, 0.25f, true,  KM_LAMPLIGHT,   {KM_IRON, KM_IRON, KM_SNOW, KM_LAMPLIGHT}},
    {"BRAZIER",      24, 28, 26.f, 0.4f,  true,  KM_EMBER,       {KM_IRON, KM_IRON, KM_EMBER, KM_LAMPLIGHT}},
    {"EASEL",        28, 46, 26.f, 0.4f,  true,  0,              {KM_ASH, KM_BRASS, KM_PARCHMENT, KM_WOAD}},
    {"PLANT",        18, 26, 26.f, 0.25f, false, 0,              {KM_RUSSET, KM_IRON, KM_MOSS, KM_GLASS}},
    {"OWL PERCH",    18, 42, 26.f, 0.25f, true,  0,              {KM_OAK, KM_BRASS, KM_FUR, KM_GLASS}},
    {"WEAPON RACK",  34, 44, 26.f, 0.5f,  true,  0,              {KM_OAK, KM_STEEL, KM_LEATHER, KM_GLASS}},
    {"LOOM",         44, 44, 26.f, 0.7f,  true,  0,              {KM_ASH, KM_IRON, KM_MADDER, KM_GLASS}},
    {"ANVIL",        28, 20, 26.f, 0.45f, true,  0,              {KM_OAK, KM_IRON, KM_LEATHER, KM_EMBER}},
};

static void paintProp(uint8_t id, uint32_t seed) {
    Fig* F = canvas();
    Fig& f = *F;
    const PropDef& d = PROPS[id];
    f.init(d.w, d.h);
    Ctx c; memset(&c, 0, sizeof c); c.f = F;
    int wd = mk(f, d.mat[0]), mt = mk(f, d.mat[1]), cl = mk(f, d.mat[2]), gl = mk(f, d.mat[3]);
    int dark = f.mat(solid(20, 16, 22));
    uint32_t h = hx(seed, id);
    const int W = d.w, H = d.h, Gd = d.h - 1;
    static const uint8_t SPINES[10] = {KM_MADDER, KM_WOAD, KM_MOSS, KM_OCHRE, KM_PLUM, KM_TEAL, KM_RUSSET, KM_LEATHER_DK, KM_SAFFRON, KM_SLATE};
    switch (id) {
        case PR_BOOKSHELF: {
            f.rect(0, 0, W - 1, Gd, wd);
            int back = f.mat(tones(40, 28, 20));
            for (int s = 0; s < 4; s++) {
                int y0 = 3 + s * 14, y1 = y0 + 11;
                f.rect(3, y0, W - 4, y1, back);
                int x = 4;
                int mats[6]; for (int k = 0; k < 6; k++) { h = hx(h, k); mats[k] = mk(f, SPINES[h % 10u]); }
                while (x < W - 5) {
                    h = hx(h, x * 7 + s);
                    int bw = 2 + (int)(h % 3u), bh = 7 + (int)((h >> 4) % 4u);
                    if ((h >> 9) % 11u == 0 && x < W - 9) { f.line((float)x, (float)y1, (float)x + 4, (float)(y1 - bh + 1), mats[(h >> 12) % 6u], 2); x += 6; continue; }   // one leaning
                    if ((h >> 13) % 17u == 0) { f.ellipse((float)x + 2, (float)y1 - 2, 2, 2.5f, mk(f, KM_GLASS)); x += 6; continue; }       // a jar
                    f.rect((float)x, (float)(y1 - bh + 1), (float)(x + bw - 1), (float)y1, mats[(h >> 12) % 6u]);
                    if (bw > 2) f.px((float)x + 1, (float)(y1 - bh + 3), mt);
                    x += bw + ((h >> 15) % 5u == 0 ? 1 : 0);
                }
                f.rect(1, y1 + 1, W - 2, y1 + 2, wd);
            }
            break;
        }
        case PR_DESK: {
            f.rect(1, 16, W - 2, 18, wd); f.rect(2, 19, 5, Gd, wd); f.rect(W - 6, 19, W - 3, Gd, wd);
            f.rect(W - 18, 19, W - 6, 27, wd); f.px((float)W - 12, 23, mt);
            int pa = mk(f, KM_PARCHMENT), ink = f.mat(solid(60, 50, 60));
            f.rect(8, 13, 23, 15, pa); f.line(15.5f, 13, 15.5f, 15, ink);
            for (int k = 0; k < 3; k++) { f.line(9, 13.5f + k, 14, 13.5f + k, ink); }
            f.rect(28, 12, 30, 15, dark); int fe = mk(f, KM_SNOW); f.line(29, 12, 33, 5, fe, 2);              // inkpot and quill
            f.rect(38, 8, 39, 15, mk(f, KM_SNOW)); f.rect(36, 15, 41, 15, mt); f.px(38.5f, 6, gl); f.px(38.5f, 5, lit(c, KM_LAMPLIGHT));   // the candle
            f.rect(3, 11, 7, 15, mk(f, SPINES[h % 10u])); f.rect(3, 8, 7, 10, mk(f, SPINES[(h >> 5) % 10u]));
            break;
        }
        case PR_CHAIR: f.rect(2, 0, 4, Gd, wd); f.rect(2, 0, 14, 2, wd); f.rect(2, 16, 15, 18, wd); f.rect(13, 19, 15, Gd, wd); f.rect(4, 13, 15, 15, cl); f.rect(5, 3, 12, 12, cl); break;
        case PR_STOOL: f.ellipse(7, 3, 6, 2, wd); f.line(3, 4, 1, Gd, wd, 2); f.line(11, 4, 13, Gd, wd, 2); f.line(7, 4, 7, Gd, wd, 2); break;
        case PR_TABLE: f.rect(0, 6, W - 1, 9, wd); f.rect(2, 10, 5, Gd, wd); f.rect(W - 6, 10, W - 3, Gd, wd); f.rect(4, 4, 16, 5, cl); f.ellipse(30, 4, 4, 2, mk(f, KM_STONE)); f.rect(38, 1, 41, 5, mk(f, KM_OAK)); break;
        case PR_BED: {
            f.rect(0, 2, 5, Gd, wd); f.rect(W - 4, 10, W - 1, Gd, wd);
            for (int k = 0; k < 3; k++) f.ellipse(2.5f, 2, 2.5f, 2, mt);
            f.rect(5, 14, W - 4, 18, wd);
            f.rect(5, 8, W - 4, 13, mk(f, KM_LINEN));
            f.rect(18, 6, W - 4, 16, cl);                                                   // the blanket, and its pattern
            int tr = mk(f, KM_SAFFRON); for (int x = 20; x < W - 5; x += 4) f.px((float)x, 9, tr);
            f.ellipse(11, 8, 5, 2.5f, mk(f, KM_SNOW));
            break;
        }
        case PR_CHEST: f.rect(1, 5, W - 2, Gd, wd); f.ellipse(W / 2.f, 5, W / 2.f - 1, 4, wd); f.rect(1, 5, W - 2, 6, mt); f.rect(5, 0, 6, Gd, mt); f.rect(W - 7, 0, W - 6, Gd, mt); f.rect(W / 2.f - 1, 7, W / 2.f + 1, 10, gl); break;
        case PR_BARREL: f.ellipse(9, 12, 8, 11.5f, wd); f.rect(1, 4, 16, 5, mt); f.rect(1, 18, 16, 19, mt); for (int x = 4; x < 16; x += 4) f.line((float)x, 2, (float)x, 21, mk(f, KM_LEATHER_DK)); break;
        case PR_CRATE: f.rect(0, 0, W - 1, Gd, wd); f.line(0, 0, W - 1, Gd, mk(f, KM_LEATHER_DK), 2); f.rect(0, 0, W - 1, 1, mt); break;
        case PR_CAULDRON: {
            int em = mk(f, KM_EMBER);
            for (int k = 0; k < 5; k++) f.px(10.f + k * 3, (float)Gd - 1 - (k & 1), em);
            f.line(6, 18, 3, Gd, mt, 2); f.line(26, 18, 29, Gd, mt, 2);
            f.ellipse(16, 17, 13, 10, mt);
            f.ellipse(16, 9, 12, 3, gl);
            int b = lit(c, d.mat[3]); f.px(12, 8, b); f.px(19, 9, b); f.px(16, 4, b); f.px(14, 1, b);
            f.rect(3, 8, 29, 8, mt);
            break;
        }
        case PR_ALCHEMY: {
            f.rect(0, 20, W - 1, 22, wd); f.rect(2, 23, 5, Gd, wd); f.rect(W - 6, 23, W - 3, Gd, wd); f.rect(6, 30, W - 7, 31, wd);
            static const uint8_t LIQ[5] = {KM_BANE, KM_MOTHLIGHT, KM_EMBER, KM_FROSTLIGHT, KM_LAMPLIGHT};
            int gs = mk(f, KM_GLASS);
            for (int k = 0; k < 5; k++) {
                h = hx(h, k);
                float x = 5.f + k * 9, hh = 4.f + (h % 5u);
                f.ellipse(x, 19 - hh / 2, 2.5f, hh / 2, gs);
                f.rect(x - 0.5f, 19 - hh - 2, x + 0.5f, 19 - hh, gs);
                f.ellipse(x, 19 - hh / 3, 2.f, hh / 3, mk(f, LIQ[(h >> 4) % 5u]));
            }
            f.line(W - 10, 12, W - 3, 6, gs, 2); f.ellipse(W - 12.f, 15, 3, 3, gs);           // a retort
            f.ellipse(W - 6.f, 18, 3, 2, mk(f, KM_STONE));                                     // mortar
            break;
        }
        case PR_HERBRACK: {
            f.rect(0, 2, W - 1, 3, wd); f.line(2, 0, 2, Gd, wd, 2); f.line(W - 3, 0, W - 3, Gd, wd, 2);
            static const uint8_t HERB[6] = {KM_MOSS, KM_HEATHER, KM_SAFFRON, KM_STRAW, KM_ROSE, KM_MOSS};
            for (int k = 0; k < 6; k++) {
                h = hx(h, k + 30);
                float x = 6.f + k * 6, len = 8.f + (h % 7u);
                int m = mk(f, HERB[(h >> 3) % 6u]);
                f.line(x, 4, x, 7, mk(f, KM_STRAW));
                float q[8] = {x - 2.5f, 7, x + 2.5f, 7, x + 1, 7 + len, x - 1, 7 + len}; f.poly(q, 4, m);
            }
            break;
        }
        case PR_JARSHELF: {
            f.rect(0, 0, 2, Gd, wd); f.rect(W - 3, 0, W - 1, Gd, wd);
            static const uint8_t FILL[6] = {KM_BANE, KM_MADDER, KM_WELD, KM_MOSS, KM_MOTHLIGHT, KM_OCHRE};
            (void)FILL;
            for (int s = 0; s < 3; s++) {
                int y1 = 14 + s * 15;
                f.rect(0, y1, W - 1, y1 + 1, wd);
                for (int k = 0; k < 4; k++) {
                    h = hx(h, k + s * 9);
                    float x = 6.f + k * 8, hh = 6.f + (h % 5u);
                    f.rect(x - 2.5f, y1 - hh, x + 2.5f, y1 - 1, mk(f, KM_GLASS));
                    static const uint8_t FL[5] = {KM_BANE, KM_MADDER, KM_WELD, KM_MOSS, KM_OCHRE};
                    f.rect(x - 1.5f, y1 - hh * 0.6f, x + 1.5f, y1 - 1, mk(f, FL[(h >> 5) % 5u]));
                    f.rect(x - 2, y1 - hh - 1, x + 2, y1 - hh, mk(f, KM_LEATHER));
                }
            }
            break;
        }
        case PR_TELESCOPE: {
            f.line(21, 34, 10, Gd, wd, 2); f.line(21, 34, 32, Gd, wd, 2); f.line(21, 34, 21, Gd, wd, 2);
            f.line(10, 40, 36, 8, mt, 4); f.line(34, 10, 40, 3, mt, 5);                     // the tube, the objective
            f.line(10, 40, 7, 43, mk(f, KM_IRON), 2);                                          // the eyepiece
            f.rect(19, 30, 23, 35, mt);
            break;
        }
        case PR_ORRERY: {
            f.rect(13, Gd - 3, 19, Gd, wd); f.line(16, 18, 16, Gd - 3, mt, 2);
            for (int k = 0; k < 28; k++) { float t = k / 28.f * 6.2832f; f.px(16 + cosf(t) * 13, 14 + sinf(t) * 4, mt); f.px(16 + cosf(t + 0.5f) * 8, 14 + sinf(t + 0.5f) * 8, mt); }
            f.ellipse(16, 14, 3, 3, gl);
            f.ellipse(3, 14, 1.6f, 1.6f, mk(f, KM_WOAD)); f.ellipse(22, 8, 1.4f, 1.4f, mk(f, KM_MADDER)); f.ellipse(27, 16, 1.2f, 1.2f, mk(f, KM_MOSS));
            break;
        }
        case PR_CRYSTAL: {
            f.rect(5, Gd - 2, 14, Gd, wd); f.rect(7, 14, 12, Gd - 3, wd); f.rect(5, 12, 14, 14, mt);
            f.ellipse(9.5f, 6, 6, 6, gl);
            int sw = lit(c, d.mat[3]); f.px(7, 4, sw); f.px(8, 3, sw); f.px(11, 7, sw); f.px(10, 8, cl);
            break;
        }
        case PR_STAIR: {
            int st = mk(f, KM_STONE);
            for (int k = 0; k < 9; k++) {                                                      // steps winding up and away
                float y = (float)Gd - k * 7, x0 = 2.f + k * 1.5f, x1 = W - 3.f - (k & 1) * 4.f - k;
                f.rect(x0, y - 6, x1, y, st);
                f.rect(x0, y - 6, x1, y - 6, wd);
            }
            f.line(4, Gd, 4, 0, wd, 3);                                                        // the newel
            f.line(4, 10, W - 6, 2, wd, 2);
            break;
        }
        case PR_LECTERN: {
            f.rect(7, Gd - 2, 15, Gd, wd); f.rect(9, 14, 12, Gd - 2, wd);
            float q[8] = {2, 12, 20, 6, 20, 9, 2, 15}; f.poly(q, 4, wd);
            int pa = mk(f, KM_PARCHMENT); float p2[8] = {3, 10, 19, 4, 19, 7, 3, 13}; f.poly(p2, 4, pa);
            f.line(11, 7, 11, 11, mk(f, KM_LEATHER_DK)); f.line(14, 11, 14, 17, cl, 1);         // the spine, a ribbon
            break;
        }
        case PR_CANDELABRA: {
            f.rect(5, Gd - 2, 12, Gd, mt); f.line(8.5f, 10, 8.5f, Gd - 2, mt, 2);
            f.line(2, 10, 15, 10, mt); f.line(2, 10, 2, 7, mt); f.line(15, 10, 15, 7, mt);
            int cn = mk(f, KM_SNOW), b = lit(c, KM_LAMPLIGHT);
            for (int k = 0; k < 3; k++) { float x = 2.f + k * 6.5f; f.rect(x - 0.5f, 3 + (k == 1 ? -2 : 0), x + 0.5f, 7, cn); f.px(x, 1.f + (k == 1 ? -2 : 0), gl); f.px(x, 0.f + (k == 1 ? -2 : 0), b); }
            break;
        }
        case PR_BRAZIER: {
            f.line(5, 14, 2, Gd, mt, 2); f.line(18, 14, 21, Gd, mt, 2); f.line(11.5f, 14, 11.5f, Gd, mt, 2);
            f.ellipse(11.5f, 12, 10, 4, mt);
            int em = mk(f, KM_EMBER), b = lit(c, KM_EMBER);
            f.ellipse(11.5f, 9, 8, 2, em);
            for (int k = 0; k < 5; k++) { h = hx(h, k); float x = 6.f + k * 3; float q[6] = {x - 1.5f, 9, x + 1.5f, 9, x + ((h & 1) ? 1.f : -1.f), 9 - 3.f - (h % 5u)}; f.poly(q, 3, k & 1 ? gl : em); }
            f.px(10, 3, b); f.px(13, 2, b);
            break;
        }
        case PR_EASEL: {
            f.line(14, 0, 4, Gd, wd, 2); f.line(14, 0, 24, Gd, wd, 2); f.line(14, 0, 14, Gd, wd);
            f.rect(2, 4, 26, 30, cl);
            int ink = mk(f, KM_WOAD), star = lit(c, KM_LAMPLIGHT);
            float sx[7], sy[7];
            for (int k = 0; k < 7; k++) { h = hx(h, k + 50); sx[k] = 5.f + (h % 19u); sy[k] = 7.f + ((h >> 6) % 20u); }
            for (int k = 0; k + 1 < 7; k++) if ((h >> k) & 1u) f.line(sx[k], sy[k], sx[k + 1], sy[k + 1], ink);
            for (int k = 0; k < 7; k++) f.px(sx[k], sy[k], star);
            for (int k = 0; k < 40; k++) { float t = k / 40.f * 6.2832f; f.px(14 + cosf(t) * 11, 17 + sinf(t) * 11, ink); }
            f.rect(1, 30, 27, 31, wd);
            break;
        }
        case PR_PLANT: {
            float q[8] = {4, 16, 14, 16, 12, (float)Gd, 6, (float)Gd}; f.poly(q, 4, wd);
            for (int k = 0; k < 7; k++) { h = hx(h, k + 70); float a = -1.4f + k * 0.47f; f.line(9, 16, 9 + cosf(a - 1.57f) * (8 + (h % 5u)), 16 + sinf(a - 1.57f) * (10 + (h % 6u)), cl, 2); }
            break;
        }
        case PR_OWLPERCH: {
            f.rect(5, Gd - 2, 12, Gd, wd); f.line(8.5f, 14, 8.5f, Gd - 2, wd, 2); f.rect(2, 13, 15, 14, wd);
            int feather = cl, belly = mk(f, KM_UNDYED), eyes = mk(f, KM_GOLD), beak = mk(f, KM_OCHRE);
            f.ellipse(8.5f, 6, 5.5f, 7, feather); f.ellipse(8.5f, 8, 3.5f, 4.5f, belly);
            f.px(4, 0, feather); f.px(13, 0, feather);                                     // ear tufts
            f.ellipse(6.5f, 4, 1.6f, 1.6f, eyes); f.ellipse(10.5f, 4, 1.6f, 1.6f, eyes);
            f.px(6.5f, 4, dark); f.px(10.5f, 4, dark); f.px(8.5f, 6, beak);
            for (int k = 0; k < 4; k++) f.px(7.f + k, 9.f + (k & 1) * 2, feather);
            break;
        }
        case PR_WEAPONRACK: {
            f.rect(0, 6, W - 1, 8, wd); f.rect(0, Gd - 6, W - 1, Gd - 5, wd); f.rect(1, 6, 3, Gd, wd); f.rect(W - 4, 6, W - 2, Gd, wd);
            for (int k = 0; k < 4; k++) { float x = 7.f + k * 6.5f; f.line(x, 0, x, Gd - 6, k & 1 ? mt : wd, 2); if (!(k & 1)) { float q[6] = {x - 2, 3, x + 2, 3, x, -2}; f.poly(q, 3, mt); } }
            break;
        }
        case PR_LOOM: {
            f.rect(0, 0, 2, Gd, wd); f.rect(W - 3, 0, W - 1, Gd, wd); f.rect(0, 2, W - 1, 4, wd); f.rect(0, 34, W - 1, 36, wd);
            for (int x = 4; x < W - 4; x += 2) f.line((float)x, 5, (float)x, 33, mk(f, KM_LINEN));
            f.rect(4, 20, W - 5, 33, cl); for (int x = 4; x < W - 4; x += 4) f.rect((float)x, 24, (float)x + 1, 27, mk(f, KM_WELD));
            break;
        }
        case PR_ANVIL: { float q[10] = {0, 2, (float)(W - 1), 2, (float)(W - 5), 7, 6, 7, 1, 4}; f.poly(q, 5, mt); f.rect(9, 7, 19, 12, mt); f.rect(5, 13, 23, Gd, wd); break; }
        default: break;
    }
    (void)H;
}

struct PSlot { uint32_t key; uint32_t used; ActorFrame fr; uint8_t px[64 * 64]; };
constexpr int PCACHE_N = 28;
static PSlot* s_pc = nullptr;
const ActorFrame* prop(uint8_t id, uint32_t seed) {
    if (id >= PR_N) return nullptr;
    if (!s_pc) { s_pc = (PSlot*)memSlow(sizeof(PSlot) * PCACHE_N); if (!s_pc) return nullptr; memset(s_pc, 0, sizeof(PSlot) * PCACHE_N); }
    if (!ready()) return nullptr;
    uint32_t key = hx(seed, id + 1u) | 1u;
    s_tick++;
    int lru = 0;
    for (int i = 0; i < PCACHE_N; i++) {
        if (s_pc[i].key == key) { s_pc[i].used = s_tick; return &s_pc[i].fr; }
        if (s_pc[i].used < s_pc[lru].used) lru = i;
    }
    PSlot& s = s_pc[lru];
    paintProp(id, seed);
    if (!bakeTo(*canvas(), PROPS[id].ppm, s.fr, s.px)) return nullptr;
    s.key = key; s.used = s_tick;
    return &s.fr;
}

}   // namespace kit
}   // namespace mantis
