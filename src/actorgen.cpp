// Rogue Mantis: the cast, painted at boot. See actorgen.h.
//
// Each figure is a paper doll on a small grid of materials. shade() turns flat materials into pixel art the way the
// reference wizard sheet is lit: a rim light where a material meets something on its upper-left, a core shadow where it
// meets something on its right or below, and a selective outline (the material's own shadow pulled toward near-black)
// against the empty background. Then every colour is matched to the nearest "virtual colour" the engine can show.
#include "actorgen.h"
#include "paint.h"
#include "kit.h"
#include "mem.h"
#include <math.h>
#include <string.h>
#include <stdlib.h>

namespace mantis {

// the unlit accent ramp (render.cpp ACCENT_DEF) followed by the fauna ramp (FAUNA_DEF)
const uint8_t ACTOR_BASE_RGB[32][3] = {
    {14, 10, 22}, {70, 40, 22}, {130, 78, 40}, {195, 145, 95}, {120, 110, 100}, {190, 180, 165},
    {170, 40, 100}, {240, 90, 160}, {255, 175, 215}, {50, 60, 170}, {95, 135, 250}, {175, 135, 245},
    {240, 170, 40}, {255, 232, 120}, {240, 240, 235}, {30, 28, 40},
    {22, 18, 16}, {58, 38, 26}, {96, 62, 38}, {154, 104, 70}, {212, 166, 132}, {240, 218, 196},
    {56, 58, 64}, {110, 112, 118}, {176, 178, 184}, {170, 72, 40}, {228, 132, 52}, {196, 40, 38},
    {38, 94, 50}, {112, 190, 72}, {40, 70, 160}, {92, 172, 222}};

struct Cast { ActorVCol vpal[255]; ActorFrame frames[AFR_N]; uint32_t cacheKey[1024]; uint8_t cacheVal[1024]; };    // in PSRAM: the ESP32's static RAM is spoken for
static Cast* C = nullptr;
static int s_nv = 0;
static const uint8_t s_empty[1] = {255};
#define s_vpal (C->vpal)
#define s_frames (C->frames)
static bool castReady() { if (!C) C = (Cast*)memSlow(sizeof(Cast)); return C != nullptr; }

const ActorFrame& actorFrame(int id) { static const ActorFrame none = {1, 1, 26.f, s_empty, nullptr}; return (C && id >= 0 && id < AFR_N && s_frames[id].px) ? s_frames[id] : none; }
const ActorVCol* actorVPal() { static const ActorVCol z = {0, 0, 0}; return C ? s_vpal : &z; }
int actorVPalCount() { return s_nv; }

// ------------------------------------------------------------------------------------------------ colour matching
struct Lin { float r, g, b; };
static Lin* s_base = nullptr;
struct Cand { uint8_t a, b, mix; Lin c; };
static Cand* s_cand = nullptr;
static int s_nc = 0;

static inline float lin1(int v) { return powf(v / 255.f, 2.2f); }
static inline float cdist(const Lin& a, const Lin& b) {
    float dr = a.r - b.r, dg = a.g - b.g, db = a.b - b.b;
    return 0.30f * dr * dr + 0.55f * dg * dg + 0.15f * db * db + 0.08f * ((dr - dg) * (dr - dg) + (db - dg) * (db - dg));
}
static void buildCandidates() {
    if (!s_base) s_base = (Lin*)memSlow(sizeof(Lin) * 32);
    for (int i = 0; i < 32; i++) s_base[i] = {lin1(ACTOR_BASE_RGB[i][0]), lin1(ACTOR_BASE_RGB[i][1]), lin1(ACTOR_BASE_RGB[i][2])};
    if (!s_cand) s_cand = (Cand*)memSlow(sizeof(Cand) * 1600);
    s_nc = 0;
    for (int i = 0; i < 32; i++) s_cand[s_nc++] = {(uint8_t)i, (uint8_t)i, 0, s_base[i]};
    for (int i = 0; i < 32; i++)
        for (int j = i + 1; j < 32; j++) {
            bool plum = (i == 0 || i == 15 || j == 15) && (i == 6 || i == 11 || j == 6 || j == 11);   // the wizard's plum: navy-black lifted by magenta or lavender
            if (cdist(s_base[i], s_base[j]) > 0.06f && !plum) continue;  // far-apart pairs dither into mush
            for (int m = 1; m <= 3 && s_nc < 1600; m++) {
                if (plum && cdist(s_base[i], s_base[j]) > 0.06f && m != (i == 0 || i == 15 ? 1 : 3)) continue;
                float f = m / 4.f;
                Lin c = {s_base[i].r * (1 - f) + s_base[j].r * f, s_base[i].g * (1 - f) + s_base[j].g * f, s_base[i].b * (1 - f) + s_base[j].b * f};
                s_cand[s_nc++] = {(uint8_t)i, (uint8_t)j, (uint8_t)m, c};
            }
        }
}
static int s_searches = 0;                                          // how many colours have been matched the long way
static uint8_t vcolFor(int r, int g, int b) {
    uint32_t key = 0x1000000u | (uint32_t)(r << 16 | g << 8 | b);          // most figures use a few dozen colours: remember them
    uint32_t slot = (key * 2654435761u) >> 22;
    if (C && C->cacheKey[slot] == key) return C->cacheVal[slot];
    uint8_t v = 0;
    {
    Lin L = {lin1(r), lin1(g), lin1(b)};
    int best = 0; float bd = 1e9f;
    s_searches++;
    for (int i = 0; i < s_nc; i++) {
        float d = cdist(L, s_cand[i].c);
        if (s_cand[i].mix == 2) d = d * 1.35f + 0.002f;                  // a solid when it's nearly as good: cleaner pixels
        else if (s_cand[i].mix) d = d * 1.6f + 0.003f;
        if (d < bd) { bd = d; best = i; }
    }
    const Cand& c = s_cand[best];
    int found = -1;
    for (int i = 0; i < s_nv; i++) if (s_vpal[i].a == c.a && s_vpal[i].b == c.b && s_vpal[i].mix == c.mix) { found = i; break; }
    if (found < 0 && s_nv < 254) { s_vpal[s_nv] = {c.a, c.b, c.mix}; found = s_nv++; }
    v = (uint8_t)(found < 0 ? 0 : found);
    }
    if (C) { C->cacheKey[slot] = key; C->cacheVal[slot] = v; }
    return v;
}

using namespace paint;
static Fig* F = nullptr;

namespace paint {
bool ready() { if (!castReady()) return false; if (!s_nc) buildCandidates(); return true; }
Fig* canvas() { if (!F) F = (Fig*)memSlow(sizeof(Fig)); return F; }
uint8_t vcol(int r, int g, int b) { return vcolFor(r, g, b); }
// Form: every shape painted its own surface normal as it went (paint.h): a head or a bust is an ellipsoid, a limb a
// capsule along its bone, a torso a cylinder the width of the body, a skirt a cone. The bake lights those normals from
// the upper left (with a little bounce from below), so the light follows the body that's there, not the outline of the
// drawing. Details painted on a form (an eye, a stitch) keep their own colour. Then a dark outline against empty space,
// and a softer one where one material meets another.
// A material's colours are worked out once, not per pixel: its lit ramp (32 steps from shadow to light), the same ramp
// darkened at a seam, and its outline. Each step is matched to the palette the first time it's used and remembered for
// every frame after (a person's materials are the same in all their frames), so the bake itself is a light per pixel
// and a table read.
struct Ramp { uint32_t key; uint32_t have[2]; uint8_t vi[2][32]; uint16_t rgb[2][32]; uint8_t outV, flatV; uint16_t outRgb, flatRgb; bool haveOut, haveFlat; };
static Ramp* s_ramps = nullptr;
static const int RAMP_N = 256;
static uint32_t matKey(const Mat& M, const RGB& ol) {
    uint32_t h = 2166136261u;
    auto mix = [&](uint32_t v) { h = (h ^ v) * 16777619u; };
    for (int i = 0; i < 3; i++) { mix(M.t[i].r); mix(M.t[i].g); mix(M.t[i].b); }
    mix(M.n); mix(M.flat); mix(M.soft); mix(ol.r); mix(ol.g); mix(ol.b);
    return h | 1u;
}
static inline uint16_t to565(const RGB& c) { uint16_t v = (uint16_t)(((c.r & 0xF8) << 8) | ((c.g & 0xFC) << 3) | (c.b >> 3)); return v ? v : 0x0821; }
static inline RGB lerpC(const RGB& p, const RGB& r, float t) { return RGB{(uint8_t)(p.r + (r.r - p.r) * t), (uint8_t)(p.g + (r.g - p.g) * t), (uint8_t)(p.b + (r.b - p.b) * t)}; }
// found by its key (a few slots probed); a new one goes in an empty slot, else one no material of this figure is using:
// two materials never share a ramp (they'd bleed into each other's colours)
static Ramp* rampOf(const Mat& M, const RGB& ol, Ramp* const* taken, int nTaken) {
    if (!s_ramps) { s_ramps = (Ramp*)memSlow(sizeof(Ramp) * RAMP_N); if (!s_ramps) return nullptr; memset(s_ramps, 0, sizeof(Ramp) * RAMP_N); }
    const uint32_t key = matKey(M, ol), h = (key * 2654435761u) >> 24;
    Ramp* empty = nullptr; Ramp* spare = nullptr;
    for (int i = 0; i < 8; i++) {
        Ramp& R = s_ramps[(h + i) & (RAMP_N - 1)];
        if (R.key == key) return &R;
        if (!R.key) { if (!empty) empty = &R; continue; }
        if (!spare) { bool used = false; for (int t = 0; t < nTaken; t++) used |= taken[t] == &R; if (!used) spare = &R; }
    }
    Ramp* R = empty ? empty : spare;
    if (!R) return nullptr;
    memset(R, 0, sizeof *R); R->key = key;
    return R;
}
bool bakeTo(const Fig& f, float ppm, ActorFrame& fr, uint8_t* out, uint16_t* rgb) {
    if (!out) return false;
    bakeRows(f, out, rgb, 0, f.h, 1 << 30);
    fr = {(uint8_t)f.w, (uint8_t)f.h, ppm, out, rgb};
    return true;
}
// rows y0..y1-1 of the bake (a frame can be baked a band at a time, over several ticks); the band ends early, at the end of
// a row, once maxNew colours have had to be matched for the first time. Returns the row it got to.
int bakeRows(const Fig& f, uint8_t* out, uint16_t* rgb, int y0, int y1, int maxNew) {
    const int s0 = s_searches;
    const int W = f.w, H = f.h;
    if (y1 > H) y1 = H;
    const float Lx = -0.5f, Ly = -0.6f, Lz = 0.62f;
    Ramp* rp[48]; bool blends[48];                                     // (a detail or a merged material never draws a seam)
    for (int i = 0; i < f.nm && i < 48; i++) { rp[i] = rampOf(f.mats[i], f.outline, rp, i); if (!rp[i]) return y1; blends[i] = f.mats[i].detail || f.mats[i].merge; }
    for (int y = y0; y < y1; y++) {
        if (y > y0 && s_searches - s0 >= maxNew) return y;               // (the band ends at a row's end)
        for (int x = 0; x < W; x++) {
            int k = f.at(x, y);
            if (!k) { out[y * W + x] = 255; if (rgb) rgb[y * W + x] = 0; continue; }
            const Mat& M = f.mats[k - 1];
            Ramp* R = rp[k - 1];
            uint8_t v; uint16_t c565;
            const bool inner = x > 0 && y > 0 && x < W - 1 && y < H - 1;         // (away from the border, neighbours are read directly)
            const uint8_t* mp = f.m + y * 128 + x;
            const int nR = inner ? mp[1] : f.at(x + 1, y), nL = inner ? mp[-1] : f.at(x - 1, y), nD = inner ? mp[128] : f.at(x, y + 1), nU = inner ? mp[-128] : f.at(x, y - 1);
            const bool edge = !M.flat && (!nR || !nL || !nD || !nU);
            if (edge) {                                                     // against the empty: the outline
                if (!R->haveOut) {
                    const RGB& d = M.t[0]; float k2 = M.soft ? 0.5f : 0.66f;
                    RGB c = {(uint8_t)(d.r * (1 - k2) + f.outline.r * k2), (uint8_t)(d.g * (1 - k2) + f.outline.g * k2), (uint8_t)(d.b * (1 - k2) + f.outline.b * k2)};
                    R->outV = vcolFor(c.r, c.g, c.b); R->outRgb = to565(c); R->haveOut = true;
                }
                v = R->outV; c565 = R->outRgb;
            } else if (M.n == 1 || M.flat) {
                if (!R->haveFlat) { R->flatV = vcolFor(M.t[1].r, M.t[1].g, M.t[1].b); R->flatRgb = to565(M.t[1]); R->haveFlat = true; }
                v = R->flatV; c565 = R->flatRgb;
            } else {
                float nx = f.nx[y * 128 + x] / 127.f, ny = f.ny[y * 128 + x] / 127.f;
                float nz2 = 1.f - nx * nx - ny * ny, nz = nz2 > 0.f ? sqrtf(nz2) : 0.f;
                float dif = nx * Lx + ny * Ly + nz * Lz;
                float sh = fminf(1.f, fmaxf(0.f, 0.22f + dif * 0.85f + fmaxf(0.f, ny) * 0.1f));
                if (M.soft) sh = 0.25f + sh * 0.75f;
                int lv = (int)(sh * 31.f + 0.5f);
                auto other = [&](int q) { return q && q != k && !blends[q - 1] && !M.merge; };
                int seam = (other(nR) || other(nD)) ? 1 : 0;
                if (!(R->have[seam] >> lv & 1u)) {
                    float s2 = lv / 31.f;
                    RGB c = s2 < 0.55f ? lerpC(M.t[0], M.t[1], s2 / 0.55f) : lerpC(M.t[1], M.t[2], (s2 - 0.55f) / 0.45f);
                    if (seam) c = lerpC(c, M.t[0], 0.5f);
                    R->vi[seam][lv] = vcolFor(c.r, c.g, c.b); R->rgb[seam][lv] = to565(c); R->have[seam] |= 1u << lv;
                }
                v = R->vi[seam][lv]; c565 = R->rgb[seam][lv];
            }
            out[y * W + x] = v;
            if (rgb) rgb[y * W + x] = c565;
        }
    }
    return y1;
}
}   // namespace paint

static void bake(int id, float ppm) {
    uint8_t* out = (uint8_t*)memSlow((size_t)F->w * F->h);
    if (out) paint::bakeTo(*F, ppm, s_frames[id], out);
}

// ------------------------------------------------------------------------------------------------ body parts
static int mSkin, mSkinPale, mSkinDark, mBoot, mEye;
static void basics() {
    mSkin = F->mat(tones(196, 146, 104)); mSkinPale = F->mat(tones(214, 188, 160)); mSkinDark = F->mat(tones(140, 92, 60));
    mBoot = F->mat(tones(70, 44, 28)); mEye = F->mat(solid(20, 16, 22));
}
static void arms(float cx, float sy, int mat, int hand, float lx, float ly, float rx, float ry, float length, float spread) {
    Fig& f = *F;
    for (int side = -1; side <= 1; side += 2) {
        float lfx = side < 0 ? lx : rx, lfy = side < 0 ? ly : ry;
        float x0 = cx + side * (spread - 1), y0 = sy + 1;
        float x1 = cx + side * (spread + 1) + lfx * 3, y1 = sy + length + lfy;
        f.line(x0, y0, x1, y1, mat, 3);
        f.ellipse(x1, y1 + 1, 1.4f, 1.4f, hand);
    }
}

// ------------------------------------------------------------------------------------------------ the cast










static void hollow(bool act) {
    Fig& f = *F; f.init(48, 62); basics(); f.outline = {4, 2, 8};
    float cx = 24;
    int shade = f.mat(tones3({26, 22, 34}, {40, 34, 52}, {62, 52, 80})), rag = f.mat(tones3({22, 18, 26}, {34, 28, 42}, {50, 42, 60}));
    int eye = f.mat(solid(255, 232, 120)), claw = f.mat(tones(176, 178, 184));
    { float p[16] = {cx - 6, 18, cx + 7, 18, cx + 14, 58, cx + 7, 54, cx + 3, 60, cx - 2, 53, cx - 8, 60, cx - 13, 56}; f.poly(p, 8, rag); }
    { float p[8] = {cx - 7, 18, cx + 8, 18, cx + 9, 40, cx - 8, 40}; f.poly(p, 4, shade); }
    f.ellipse(cx, 11, 6, 8, shade); f.rect(cx - 3, 10, cx - 2, 11, eye); f.rect(cx + 2, 10, cx + 3, 11, eye);
    float lift = act ? -16.f : 0.f;
    for (int side = -1; side <= 1; side += 2) {
        float hy = 38 + lift * (side > 0 ? 1.f : 0.3f), hx = cx + side * 16;
        f.line(cx + side * 7, 20, hx, hy, shade, 2);
        for (int k = -2; k <= 2; k += 2) f.line(hx, hy, hx + side * 2 + k * 0.5f, hy + 5, claw);
    }
    bake(AFR_HOLLOW_IDLE + (act ? 1 : 0), 26.f);
}

static void thornwolf(bool act) {
    Fig& f = *F; f.init(60, 40); basics(); f.outline = {10, 8, 6};
    int fur = f.mat(tones(58, 52, 46)), belly = f.mat(tones(96, 84, 70)), thorn = f.mat(tones(38, 94, 50));
    int eye = f.mat(solid(240, 60, 40)), fang = f.mat(solid(240, 240, 235));
    float g = 39;
    f.ellipse(30, 22, 15, 7, fur); f.ellipse(30, 25, 11, 4, belly);
    const float legs[4][2] = {{19, act ? -2.f : 0.f}, {23, 2}, {37, -1}, {41, act ? 2.f : 0.f}};
    for (int i = 0; i < 4; i++) f.line(legs[i][0], 26, legs[i][0] + legs[i][1], g - 1, fur, 3);
    { float p[10] = {14, 16, 8, 13, act ? 0.f : 2.f, act ? 16.f : 18.f, 4, 22, 13, 25}; f.poly(p, 5, fur); }
    f.px(9, 16, eye); f.px(4, 21, fang); f.px(6, 21, fang);
    { float p[6] = {11, 12, 13, 6, 15, 13}; f.poly(p, 3, fur); }
    f.line(44, 18, 56, act ? 8.f : 12.f, fur, 3);
    for (int k = 0; k < 7; k++) { float x = 18 + k * 4; float p[6] = {x - 2, 16, x + 1, 7.f - (k % 2) * 2, x + 2, 16}; f.poly(p, 3, thorn); }
    bake(AFR_THORNWOLF_IDLE + (act ? 1 : 0), 30.f);
}

static void mothwraith(bool act) {
    Fig& f = *F; f.init(60, 60); basics(); f.outline = {20, 14, 30};
    float cx = 30;
    int wing = f.mat(tones3({110, 90, 150}, {160, 140, 200}, {214, 200, 240})), body = f.mat(tones(60, 50, 70));
    int eye = f.mat(solid(255, 232, 120)), vein = f.mat(solid(70, 56, 100)), dust = f.mat(solid(240, 240, 235));
    float up = act ? -6.f : 0.f;
    for (int side = -1; side <= 1; side += 2) {
        float p1[8] = {cx + side * 3, 22, cx + side * 27, 6 + up, cx + side * 26, 28 + up / 2, cx + side * 6, 32}; f.poly(p1, 4, wing);
        float p2[8] = {cx + side * 4, 32, cx + side * 20, 36, cx + side * 16, 50, cx + side * 5, 40}; f.poly(p2, 4, wing);
        f.line(cx + side * 4, 24, cx + side * 22, 12 + up, vein); f.line(cx + side * 5, 34, cx + side * 16, 44, vein);
        f.ellipse(cx + side * 17, 18 + up / 2, 3, 3, vein); f.px(cx + side * 17, 18 + up / 2, eye);
    }
    f.ellipse(cx, 30, 4, 14, body); f.ellipse(cx, 14, 4, 4, body);
    f.px(cx - 2, 14, eye); f.px(cx + 2, 14, eye);
    f.line(cx - 2, 10, cx - 7, 2, body); f.line(cx + 2, 10, cx + 7, 2, body);
    for (int k = 0; k < 10; k++) f.px(cx - 18 + (k * 37) % 36, 50 + (k * 7) % 9, dust);
    bake(AFR_MOTHWRAITH_IDLE + (act ? 1 : 0), 24.f);
}

static void mireknight(bool act) {
    Fig& f = *F; f.init(54, 62); basics(); f.outline = {6, 8, 6};
    float cx = 26;
    int iron = f.mat(tones3({40, 44, 40}, {64, 70, 62}, {96, 104, 90})), moss = f.mat(tones(50, 84, 44)), glow = f.mat(solid(112, 190, 72));
    int blade = f.mat(tones3({80, 86, 92}, {120, 126, 134}, {170, 176, 184})), boot = f.mat(tones(40, 36, 30));
    f.rect(cx - 7, 54, cx - 2, 61, boot); f.rect(cx + 2, 54, cx + 7, 61, boot);
    f.rect(cx - 6, 44, cx - 2, 54, iron); f.rect(cx + 2, 44, cx + 6, 54, iron);
    { float p[8] = {cx - 11, 20, cx + 12, 20, cx + 9, 46, cx - 8, 46}; f.poly(p, 4, iron); }
    f.ellipse(cx - 11, 21, 4.5f, 4, iron); f.ellipse(cx + 12, 21, 4.5f, 4, iron);
    f.ellipse(cx, 12, 6, 7.5f, iron); f.rect(cx - 4, 11, cx + 4, 12, glow);
    for (int k = 0; k < 8; k++) f.px(cx - 9 + (k * 5) % 18, 26 + (k * 11) % 18, moss);
    { float p[8] = {cx - 8, 40, cx + 9, 40, cx + 6, 47, cx - 5, 47}; f.poly(p, 4, moss); }
    arms(cx, 20, iron, iron, 0, -2, act ? 1.f : 0.f, act ? -16.f : -4.f, 16, 12);
    if (!act) f.line(cx + 15, 34, cx + 15, 61, blade, 3); else f.line(cx + 16, 19, cx + 20, 0, blade, 3);
    bake(AFR_MIREKNIGHT_IDLE + (act ? 1 : 0), 24.f);
}

static void palestag(bool act) {
    Fig& f = *F; f.init(60, 60); basics(); f.outline = {90, 90, 110};
    int coat = f.mat(tones3({176, 178, 184}, {220, 222, 226}, {250, 250, 248})), antler = f.mat(tones(238, 224, 194));
    int eye = f.mat(solid(40, 70, 160)), glow = f.mat(solid(175, 135, 245));
    f.ellipse(32, 36, 15, 8, coat);
    const float lx[4] = {21, 25, 39, 43};
    for (int i = 0; i < 4; i++) f.line(lx[i], 40, lx[i] + (act ? 1.f : 0.f), 59, coat, 2);
    { float p[10] = {21, 30, 13, 17, 8, 18, 9, 25, 19, 41}; f.poly(p, 5, coat); }
    f.ellipse(10, 20, 3.5f, 3, coat); f.px(10, 19, eye);
    for (int side = -1; side <= 1; side += 2) {
        f.line(12, 15, 12 + side * 8, 2, antler); f.line(12 + side * 4, 9, 12 + side * 10, 7, antler); f.line(12 + side * 6, 5, 12 + side * 4, 0, antler);
    }
    for (int k = 0; k < 8; k++) f.px(20 + (k * 13) % 26, 26 + (k * 5) % 22, glow);
    bake(AFR_PALESTAG_IDLE + (act ? 1 : 0), 24.f);
}

void actorsGenerate() {
    if (!F) F = (Fig*)memSlow(sizeof(Fig));
    if (!F || !castReady()) return;
    buildCandidates();
    for (int a = 0; a < 2; a++) {
        bool act = a == 1;
        // people come from the parts kit (kit.cpp): the named wear their own recipes
        static const uint8_t WHO[][2] = {{kit::NK_ORRIN, AFR_WIZARD_IDLE}, {kit::NK_THISTLE, AFR_HERMIT_IDLE}, {kit::NK_MAUDLIN, AFR_FERRY_IDLE},
            {kit::NK_TOBIAS, AFR_PEDDLER_IDLE}, {kit::NK_GALLOWMERE, AFR_KNIGHT_IDLE}, {kit::NK_ILSABET, AFR_MOTHWIFE_IDLE}, {kit::NK_FOLK0, AFR_FOLK0_IDLE},
            {kit::NK_FOLK1, AFR_FOLK1_IDLE}, {kit::NK_FOLK2, AFR_FOLK2_IDLE}, {kit::NK_FOLK3, AFR_FOLK3_IDLE}, {kit::NK_CUTPURSE, AFR_CUTPURSE_IDLE},
            {kit::NK_MINER, AFR_MINER_IDLE}, {kit::NK_GUARD, AFR_GUARD_IDLE}, {kit::NK_WREN, AFR_WREN_IDLE}};
        for (unsigned w = 0; w < sizeof WHO / sizeof WHO[0]; w++) {
            kit::paintFigure(kit::named(WHO[w][0]), act);
            bake(WHO[w][1] + (act ? 1 : 0), 26.f);
        }
        hollow(act); thornwolf(act); mothwraith(act); mireknight(act); palestag(act);
    }
}

// ------------------------------------------------------------------------------------------------ SD packs
// Packs carry their own little colour table rather than engine indices, so a pack made today still matches if the
// engine's palette changes: per pixel 0 = clear, else a 1-based index into the pack's colours, re-matched on load.
//   header: 'R','M','A','1', u8 nColours, nColours * {r,g,b}, u8 nFrames
//   frame:  u8 id, u8 w, u8 h, u8 ppm*4, w*h bytes
bool actorsLoadPack(const uint8_t* d, int n) {
    if (!castReady()) return false;
    if (!d || n < 6 || d[0] != 'R' || d[1] != 'M' || d[2] != 'A' || d[3] != '1') return false;
    if (!s_nc) buildCandidates();
    int nc = d[4], p = 5;
    if (p + nc * 3 + 1 > n) return false;
    uint8_t map[256];
    for (int i = 0; i < nc; i++) map[i + 1] = vcolFor(d[p + i * 3], d[p + i * 3 + 1], d[p + i * 3 + 2]);
    map[0] = 255;
    p += nc * 3;
    int nf = d[p++], took = 0;
    for (int k = 0; k < nf; k++) {
        if (p + 4 > n) break;
        int id = d[p], w = d[p + 1], h = d[p + 2]; float ppm = d[p + 3] / 4.f;
        p += 4;
        if (p + w * h > n) break;
        if (id < AFR_N && w > 0 && h > 0 && w <= 96 && h <= 96 && ppm > 4.f) {
            uint8_t* out = (uint8_t*)memSlow((size_t)w * h);
            if (out) {
                bool ok = true;
                for (int i = 0; i < w * h; i++) { uint8_t c = d[p + i]; if (c > nc) { ok = false; break; } out[i] = map[c]; }
                if (ok) { s_frames[id] = {(uint8_t)w, (uint8_t)h, ppm, out, nullptr}; took++; }
                else free(out);
            }
        }
        p += w * h;
    }
    return took > 0;
}

}   // namespace mantis
