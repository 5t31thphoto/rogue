// Rogue Mantis: everything drawn over the world, and all of it is a thing in the world or in your hands.
//
//   the journal (button C)    a leather book: MAP (your own hand-drawn map; ink marks with the quill), DEEDS, SELF,
//                             GEAR, FOLK. Its ribbons are the tabs.
//   a dialogue scroll         who is speaking, what they say, the answers you could give
//   a trader's ledger         wares and prices
//   the dream                 sleep at a hearth; level up by choosing what you wake with
//   the brass compass         stand still a moment with somewhere to go, and you look at it
//   wounds                    the edges of sight darken and redden; the motor carries a heartbeat
//   the dark                  walking into (or out of) a delve: the light closes to your lantern and goes out
//   targets                   tap something: corner brackets, its name and state, and the verbs it offers
//
// The overlay is 320x240 RGB565 over the doubled world (0 = see-through). Modal pages are only repainted when what
// they show changes; brackets, compass, wounds and slips are small and repainted each frame.
#include "rpg_int.h"
#include "render.h"
#include "display.h"
#include "ui.h"
#include "universe.h"
#include "journey.h"
#include "wall.h"
#include "haptics.h"
#include "audio.h"
#include <math.h>
#include <stdlib.h>
#include <stdio.h>

namespace mantis {
namespace rpg {

void folkName(uint32_t seed, char* out, int n);

static const int OW = 320, OH = 240;
static uint16_t* O = nullptr;
static int s_dirty0 = OH, s_dirty1 = -1;      // rows painted last frame (to clear)
static uint32_t s_sig = 0;
static bool s_modalUp = false;
static bool s_owned = false;

// ------------------------------------------------------------------------------------------------ painting
static inline void mark(int y0, int y1) { if (y0 < s_dirty0) s_dirty0 = y0 < 0 ? 0 : y0; if (y1 > s_dirty1) s_dirty1 = y1 >= OH ? OH - 1 : y1; }
static inline void P(int x, int y, uint16_t c) { if ((unsigned)x < (unsigned)OW && (unsigned)y < (unsigned)OH) O[y * OW + x] = c; }
static void fill(int x0, int y0, int x1, int y1, uint16_t c) {
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 >= OW) x1 = OW - 1;
    if (y1 >= OH) y1 = OH - 1;
    if (x0 > x1 || y0 > y1) return;
    mark(y0, y1);
    for (int y = y0; y <= y1; y++) { uint16_t* r = O + y * OW; for (int x = x0; x <= x1; x++) r[x] = c; }
}
static void hline(int x0, int x1, int y, uint16_t c) { for (int x = x0; x <= x1; x++) P(x, y, c); mark(y, y); }
static void vline(int x, int y0, int y1, uint16_t c) { for (int y = y0; y <= y1; y++) P(x, y, c); mark(y0, y1); }
static void rect(int x0, int y0, int x1, int y1, uint16_t c) { hline(x0, x1, y0, c); hline(x0, x1, y1, c); vline(x0, y0, y1, c); vline(x1, y0, y1, c); }
static void seg(int x0, int y0, int x1, int y1, uint16_t c, int dash = 0) {
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1, err = dx + dy, n = 0;
    mark(y0 < y1 ? y0 : y1, y0 > y1 ? y0 : y1);
    for (int k = 0; k < 2000; k++) {
        if (!dash || ((n++ / dash) & 1) == 0) P(x0, y0, c);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}
static void disc(int cx, int cy, int r, uint16_t c) { for (int y = -r; y <= r; y++) { int w = (int)sqrtf((float)(r * r - y * y)); hline(cx - w, cx + w, cy + y, c); } }
static void ring(int cx, int cy, int r, uint16_t c) { for (int a = 0; a < 64; a++) { float t = a * kTau / 64.f; P(cx + (int)lroundf(cosf(t) * r), cy + (int)lroundf(sinf(t) * r), c); } mark(cy - r, cy + r); }
static void text(int x, int y, const char* s, uint16_t c, int scale = 1, bool shadow = false) { uiText(O, OW, OH, x, y, s, c, scale, shadow); mark(y, y + 8 * scale); }
static void textC(int cx, int y, const char* s, uint16_t c, int scale = 1, bool shadow = false) { text(cx - uiTextWidth(s, scale) / 2, y, s, c, scale, shadow); }
static uint16_t mix565(int r0, int g0, int b0, int r1, int g1, int b1, float t) { return rgb565((int)(r0 + (r1 - r0) * t), (int)(g0 + (g1 - g0) * t), (int)(b0 + (b1 - b0) * t)); }

// the materials
#define INK      rgb565(56, 38, 26)
#define INK_SOFT rgb565(120, 92, 64)
#define INK_RED  rgb565(150, 34, 30)
#define BRASS    rgb565(206, 166, 80)
#define BRASS_D  rgb565(120, 88, 36)
static void parchment(int x0, int y0, int x1, int y1, uint32_t seed) {
    mark(y0, y1);
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++) {
            uint32_t h = hash32((uint32_t)x * 73856093u ^ (uint32_t)y * 19349663u ^ seed);
            int e = x - x0 < y - y0 ? x - x0 : y - y0;
            if (x1 - x < e) e = x1 - x;
            if (y1 - y < e) e = y1 - y;
            float burn = e < 7 ? (7 - e) / 7.f : 0.f;
            int n = (int)(h & 15u) - 8;
            int r = 232 + n - (int)(burn * 70.f), g = 214 + n - (int)(burn * 80.f), b = 170 + n / 2 - (int)(burn * 80.f);
            P(x, y, rgb565(r, g, b));
        }
}
static void leather(int x0, int y0, int x1, int y1) {
    mark(y0, y1);
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++) {
            uint32_t h = hash32((uint32_t)(x * 31) ^ (uint32_t)(y * 977));
            int n = (int)(h & 7u);
            P(x, y, rgb565(84 + n, 48 + n / 2, 28));
        }
    for (int x = x0 + 4; x <= x1 - 4; x += 4) { P(x, y0 + 3, rgb565(190, 160, 110)); P(x, y1 - 3, rgb565(190, 160, 110)); }   // stitching
    for (int y = y0 + 4; y <= y1 - 4; y += 4) { P(x0 + 3, y, rgb565(190, 160, 110)); P(x1 - 3, y, rgb565(190, 160, 110)); }
}
static const uint16_t SUB_EDGE = 0x0841, SUB_TEXT = 0xFFBB;   // (near-black; a warm off-white)
static void textE(int x, int y, const char* s, uint16_t c) {
    static const int8_t OFF[8][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}, {-1, -1}, {1, -1}, {-1, 1}, {1, 1}};
    for (int i = 0; i < 8; i++) text(x + OFF[i][0], y + OFF[i][1], s, SUB_EDGE);
    text(x, y, s, c);
}
static int wrapText(int x, int y, int cols, int maxLines, int lh, const char* s, uint16_t c) {
    char line[64];
    if (cols > 63) cols = 63;
    int ln = 0;
    while (s && *s && ln < maxLines) {
        int n = (int)strlen(s), cut = n;
        if (n > cols) { cut = cols; while (cut > cols / 3 && s[cut] != ' ') cut--; if (s[cut] != ' ') cut = cols; }
        memcpy(line, s, (size_t)cut); line[cut] = 0;
        text(x, y + ln * lh, line, c);
        s += cut; while (*s == ' ') s++;
        ln++;
    }
    return ln;
}

// ------------------------------------------------------------------------------------------------ slips of paper
// what just happened: a line of edged words at the top, sliding in and fading out; no paper
static void drawNotes() {
    int y = 5;
    for (int i = 0; i < 3; i++) {
        const Note& n = L->notes[i];
        if (n.t <= 0.f) continue;
        int slide = n.t > 2.9f ? (int)((n.t - 2.9f) * 120.f) : n.t < 0.35f ? (int)((0.35f - n.t) * 200.f) : 0;
        textE(8 - slide, y, n.text, i == 0 ? rgb565(250, 226, 176) : SUB_TEXT);
        y += 11;
    }
}

// ------------------------------------------------------------------------------------------------ wounds and the dark
static void drawVignette(float w) {
    if (w <= 0.01f) return;
    float beat = 0.75f + 0.25f * sinf(L->t * (5.f + 4.f * w));
    int band = 10 + (int)(w * 46.f);
    for (int y = 0; y < OH; y++) {
        int ey = y < OH - 1 - y ? y : OH - 1 - y;
        if (ey >= band) {
            for (int x = 0; x < band; x++) {
                float d = 1.f - (float)x / band;
                if (((x * 7 + y * 13 + (int)(L->t * 30.f)) & 15) < (int)(d * d * 16.f * w * beat)) { P(x, y, rgb565(70, 6, 8)); P(OW - 1 - x, y, rgb565(70, 6, 8)); }
            }
            continue;
        }
        for (int x = 0; x < OW; x++) {
            int ex = x < OW - 1 - x ? x : OW - 1 - x;
            int e = ex < ey ? ex : ey;
            float d = 1.f - (float)e / band;
            if (((x * 7 + y * 13 + (int)(L->t * 30.f)) & 15) < (int)(d * d * 16.f * w * beat)) P(x, y, rgb565(70, 6, 8));
        }
    }
    mark(0, OH - 1);
}
// a door's threshold: the door swings open on lamplight, the doorway widens until the light is all there is, and
// then whatever is on the other side comes up out of it (a stair is the same, briefer: a warm breath)
static void drawThreshold(float f) {
    float flick = 1.f + 0.05f * sinf(L->t * 17.f) + 0.03f * sinf(L->t * 29.f);
    float open = L->fadeWarm == 2 ? 1.f : fminf(1.f, f * 1.6f);            // how far the door has swung
    float hw = (L->fadeWarm == 2 ? 170.f * f : 26.f + 150.f * f * f) * flick, top = 30.f - 40.f * f;
    float cx = OW * 0.5f;
    for (int y = 0; y < OH; y++)
        for (int x = 0; x < OW; x++) {
            float dx = fabsf(x - cx);
            float archY = top + (hw > 1.f ? (dx < hw ? (1.f - sqrtf(fmaxf(0.f, 1.f - (dx / hw) * (dx / hw)))) * hw * 0.5f : 999.f) : 999.f);
            bool inDoor = dx < hw && y > archY;
            float glow = inDoor ? 1.f : fmaxf(0.f, 1.f - (dx - hw) / 40.f) * f;
            if (inDoor) {
                float k = 0.75f + 0.25f * (1.f - (float)y / OH);
                P(x, y, rgb565((int)(255 * k), (int)(214 * k), (int)(150 * k)));
            } else if (f > 0.02f) {
                float a = fminf(1.f, f * 1.3f) * open;
                if (((x + y) & 1) && a < 0.9f) continue;
                int r = (int)(36 + 90 * glow), g = (int)(22 + 56 * glow), b = (int)(12 + 22 * glow);
                if (a > 0.35f || ((x ^ y) & 2)) P(x, y, rgb565(r, g, b));
            }
        }
    mark(0, OH - 1);
}

static void drawDark(float f) {
    if (f <= 0.001f) return;
    if (L->fadeWarm) { drawThreshold(f); return; }
    float r = (1.f - f) * 230.f;                      // the lantern's circle closing (or opening)
    float cx = OW * 0.5f, cy = OH * 0.58f;
    float flick = 1.f + 0.04f * sinf(L->t * 23.f) + 0.03f * sinf(L->t * 37.f);
    r *= flick;
    for (int y = 0; y < OH; y++)
        for (int x = 0; x < OW; x++) {
            float dx = x - cx, dy = (y - cy) * 1.15f, d = sqrtf(dx * dx + dy * dy);
            if (d > r + 10.f) P(x, y, rgb565(2, 2, 3));
            else if (d > r) { if (((x + y) & 1) == 0) P(x, y, rgb565(2, 2, 3)); else P(x, y, rgb565(60, 36, 10)); }
        }
    mark(0, OH - 1);
}

// ------------------------------------------------------------------------------------------------ the compass
// A brass compass you look at when you stop. The card turns so N always points north; the lubber mark at the top is
// the way you face. Around the bezel sit waypoint pins for everything whose whereabouts you know: the tower (from the
// very start), your errands' places (or whoever is waiting to hear you're done), your inked marks, the way out of a
// delve, your lost glimmer. The most pressing one gets the big pin and its name and distance on a slip beside it.
struct Goal { float x, y; uint16_t col; const char* label; uint8_t glyph; int8_t slot; };   // glyph: 0 pin, 1 tower, 2 mark, 3 glimmer, 4 flag; slot: the deed's (-1: none)
static int compassGoals(Goal* g, int max) {
    const Save& s = L->s;
    int n = 0;
    int8_t curSlot = -1;
    auto add = [&](float x, float y, uint16_t c, const char* l, uint8_t gl) { if (n < max) g[n++] = {x, y, c, l, gl, curSlot}; };
    if (L->under) add(L->delveX, L->delveY, BRASS, "THE WAY OUT", 0);
    const int tr = s.track ? s.track - 1 : -1;                 // the quest you chose to follow goes first (the big pin and its slip)
    for (int pass = 0; pass < 2; pass++)
    for (int i = 0; i < MAX_QUESTS; i++) {                     // your quests' next steps, where you know them
        if ((pass == 0) != (i == tr)) continue;
        const QuestRun& q = s.quests[i];
        if (!(q.flags & QF_ACTIVE)) continue;
        const QNode& nd = QUESTS[q.def].nodes[q.node];
        curSlot = (int8_t)i;
        bool toGiver = nd.obj == O_TALK && (nd.who == W_GIVER || nd.who == W_ORRIN || nd.who == W_ILSABET);
        const bool mothNight = q.def == QD_MOTH && (nd.obj == O_TALK || nd.obj == O_WITNESS);   // (she's found by night, where you met her)
        if ((toGiver || mothNight) && (q.gx || q.gy)) add(q.gx, q.gy, INK_RED, q.def == QD_MOTH ? "ILSABET, AFTER DARK" : q.giverName, nd.who == W_ORRIN ? 1 : 4);
        else if (q.tx != 0x7fff && (q.def < QD_F_WEST || nd.obj == O_VISIT || nd.obj == O_CLEAR || nd.obj == O_SEARCH || nd.who == W_KIN))
            add(q.tx, q.ty, INK_RED, q.place, 4);                 // (a companion's story points somewhere only when it's about getting there)
        curSlot = -1;
    }
    if (s.thread[0] == 0) add(113.f, -113.f, rgb565(150, 110, 210), "THE TOWER", 1);   // at the start: the tower
    if (s.shadeGlimmer && !L->under) add(s.shadeX, s.shadeY, rgb565(240, 205, 90), "YOUR LOST GLIMMER", 3);
    for (int i = 0; i < s.nKnown && n < max; i++)               // rumours you haven't run down yet
        if ((s.known[i].flags & KN_RUMOUR) && !(s.known[i].flags & KN_VISITED) && distTo(s.known[i].x, s.known[i].y) < 400.f)
            { float rx, ry; rumourCentre(s.known[i], rx, ry); add(rx, ry, INK, "A RUMOUR", 2); }
    return n;
}
static int firstQuestSlot() { for (int i = 0; i < MAX_QUESTS; i++) if (L->s.quests[i].flags & QF_ACTIVE) return i; return -1; }
// what the compass's big pin points at (for tests): its name, or null
const char* compassPrimary(float& x, float& y) { Goal g[8]; int n = compassGoals(g, 8); if (!n) return nullptr; x = g[0].x; y = g[0].y; return g[0].label; }
// the slip beside the compass, tapped: follow the next quest in hand
static void compassNextQuest() {
    int cur = L->s.track ? L->s.track - 1 : firstQuestSlot();
    for (int k = 1; k <= MAX_QUESTS; k++) {
        int i = (cur + k + MAX_QUESTS) % MAX_QUESTS;
        if (L->s.quests[i].flags & QF_ACTIVE) { L->s.track = (uint8_t)(i + 1); dirty(); return; }
    }
}
static void drawCompass() {
    Goal goals[8];
    int ng = compassGoals(goals, 8);
    const bool still = L->ui == UI_NONE && L->target < 0 && L->stillFor > 0.6f && L->combat < 0;   // (a target's verbs need the corner)
    if (!still) L->compassOut = false;                                    // walk on and it goes back in your pocket
    if (still && !L->compassOut && L->compassA <= 0.f) {                  // the button: a small brass case, only while you stand
        int bx = 302, by = 222;
        disc(bx, by, 9, BRASS_D); disc(bx, by, 8, BRASS); disc(bx, by, 6, rgb565(240, 228, 196));
        seg(bx, by, bx + 3, by - 4, INK_RED); seg(bx, by, bx - 3, by + 4, INK);
        P(bx, by - 9, BRASS_D); P(bx, by - 10, BRASS_D);
    }
    bool want = still && L->compassOut;
    L->compassA += (want ? 1.f : -1.f) * L->dt * 3.f;
    L->compassA = L->compassA < 0.f ? 0.f : L->compassA > 1.f ? 1.f : L->compassA;
    if (L->compassA <= 0.f) return;
    int cx = 274, cy = 194 + (int)((1.f - L->compassA) * 70.f), R = 32;
    disc(cx, cy, R + 4, BRASS_D); disc(cx, cy, R + 2, BRASS); ring(cx, cy, R + 1, BRASS_D);
    disc(cx, cy, R - 4, rgb565(230, 214, 176)); ring(cx, cy, R - 4, BRASS_D);
    // screen-up is where you face; a world bearing b sits at angle (b - yaw) - 90 deg on the dial
    auto dial = [&](float bearing) { return bearing - L->yaw - 1.5707963f; };
    // the card: ticks and the four winds, turning with the world
    for (int k = 0; k < 16; k++) {
        float a = dial(-1.5707963f + k * 0.3926991f);
        int r0 = (k % 4 == 0) ? R - 11 : (k % 2 == 0) ? R - 9 : R - 7;
        seg(cx + (int)(cosf(a) * r0), cy + (int)(sinf(a) * r0), cx + (int)(cosf(a) * (R - 5)), cy + (int)(sinf(a) * (R - 5)), k % 4 ? INK_SOFT : INK);
    }
    static const char* const WIND[4] = {"N", "E", "S", "W"};
    for (int k = 0; k < 4; k++) {
        float a = dial(-1.5707963f + k * 1.5707963f);
        textC(cx + (int)(cosf(a) * (R - 17)), cy + (int)(sinf(a) * (R - 17)) - 3, WIND[k], k == 0 ? INK_RED : INK);
    }
    // the needle: north, red-tipped
    {
        float a = dial(-1.5707963f);
        int hx = cx + (int)(cosf(a) * (R - 13)), hy = cy + (int)(sinf(a) * (R - 13));
        int tx = cx - (int)(cosf(a) * (R - 15)), ty = cy - (int)(sinf(a) * (R - 15));
        seg(cx, cy, hx, hy, INK_RED); seg(cx + 1, cy, hx + 1, hy, INK_RED);
        seg(cx, cy, tx, ty, INK); seg(cx + 1, cy, tx + 1, ty, INK);
        disc(cx, cy, 2, BRASS_D);
    }
    // the lubber mark: the way you face
    fill(cx - 1, cy - R - 5, cx + 1, cy - R + 1, INK);
    // the deed you chose to follow, when it has no place to point at (catch moths: anywhere will do)
    const int trk = L->s.track ? L->s.track - 1 : -1;
    const bool placeless = trk >= 0 && trk < MAX_QUESTS && (L->s.quests[trk].flags & QF_ACTIVE) && (!ng || goals[0].slot != trk);
    // waypoint pins on the bezel, the most pressing drawn last (on top)
    for (int i = ng - 1; i >= 0; i--) {
        const Goal& g = goals[i];
        float a = dial(atan2f(g.y - L->s.py, g.x - L->s.px));
        bool primary = i == 0 && !placeless;
        int rr = R + 1;
        int px = cx + (int)lroundf(cosf(a) * rr), py = cy + (int)lroundf(sinf(a) * rr);
        int ix = cx + (int)lroundf(cosf(a) * (R - 6)), iy = cy + (int)lroundf(sinf(a) * (R - 6));
        int size = primary ? 5 : 3;
        // a pin: a coloured head on the rim, pointing in
        seg(px, py, ix, iy, g.col);
        disc(px, py, size, BRASS_D);
        disc(px, py, size - 1, g.col);
        if (g.glyph == 1) { vline(px, py - 2, py + 2, rgb565(240, 230, 255)); P(px - 1, py - 1, rgb565(240, 230, 255)); P(px + 1, py - 1, rgb565(240, 230, 255)); }
        else if (g.glyph == 2) { P(px - 1, py - 1, rgb565(240, 230, 210)); P(px + 1, py + 1, rgb565(240, 230, 210)); P(px + 1, py - 1, rgb565(240, 230, 210)); P(px - 1, py + 1, rgb565(240, 230, 210)); }
        else if (g.glyph == 3) P(px, py, rgb565(255, 250, 220));
    }
    if (placeless && L->compassA > 0.9f) {
        char lab[24]; snprintf(lab, sizeof lab, "%.18s", questTitle(L->s.quests[trk]));
        const QuestRun& tq = L->s.quests[trk];
        const QNode& tn = QUESTS[tq.def].nodes[tq.node];
        const char* p = tn.obj == O_TALK && tn.who == W_FOLLOWER ? "TALK TO THEM" : "ANYWHERE WILL DO";
        int w = uiTextWidth(lab, 1) > uiTextWidth(p, 1) ? uiTextWidth(lab, 1) : uiTextWidth(p, 1);
        int lx = cx - R - 12 - w;
        parchment(lx - 5, cy - 13, cx - R - 7, cy + 10, 991u);
        disc(lx - 1, cy - 6, 2, INK_RED);
        text(lx + 3, cy - 9, lab, INK); text(lx + 3, cy + 1, p, INK_SOFT);
    } else if (ng && L->compassA > 0.9f) {
        const Goal& g = goals[0];
        char lab[24]; snprintf(lab, sizeof lab, "%.18s", g.label);
        char p[24]; pacesText(p, sizeof p, distTo(g.x, g.y));
        int w = uiTextWidth(lab, 1) > uiTextWidth(p, 1) ? uiTextWidth(lab, 1) : uiTextWidth(p, 1);
        int lx = cx - R - 12 - w;
        parchment(lx - 5, cy - 13, cx - R - 7, cy + 10, 991u);
        disc(lx - 1, cy - 6, 2, g.col);
        text(lx + 3, cy - 9, lab, INK); text(lx + 3, cy + 1, p, INK_SOFT);
    }
}

// ------------------------------------------------------------------------------------------------ targets (Space Mantis style)
static void drawTarget() {
    L->nChips = 0;
    if (L->target < 0 || L->ui != UI_NONE) return;
    float rx, ry, hgt; const char* name; char info[40]; bool hostile = false;
    if (L->target < 100) {
        const Actor& a = L->actors[L->target];
        if (!a.on || a.deathT > 0.f) { L->target = -1; return; }
        const KindDef& k = kindOf(a);
        rx = a.x - L->s.px; ry = a.y - L->s.py; hgt = k.height + (k.flies ? 1.2f : 0.f);
        name = a.name; hostile = a.hostile;
        if (a.hostile) snprintf(info, sizeof info, "%s", conditionWord(a.hp / a.hpMax));
        else if (a.kind == AK_MINER) snprintf(info, sizeof info, "MINER");
        else if (a.kind == AK_GUARD) snprintf(info, sizeof info, "TOWN WATCH");
        else if (a.kind == AK_FOLK) snprintf(info, sizeof info, "%s", (a.seed & 3u) == 0 ? "FARMER" : (a.seed & 3u) == 1 ? "WEAVER" : (a.seed & 3u) == 2 ? "CARTER" : "ELDER");
        else info[0] = 0;
    } else if (L->target == 200) {
        if (!rpgShadeView(rx, ry)) { L->target = -1; return; }
        hgt = 1.4f; name = "YOUR LOST GLIMMER"; snprintf(info, sizeof info, "%u", (unsigned)L->s.shadeGlimmer);
    } else if (L->target == 300) {                              // a building: its name, and whose it is
        Building b; if (!buildingPicked(b)) { L->target = -1; return; }
        static char bn[28];
        buildingName(b, bn, sizeof bn, info, sizeof info);
        rx = b.x - L->s.px; ry = b.y - L->s.py; hgt = b.height; name = bn;
    } else {
        int si = L->target - 100;
        if (si >= L->nNear) { L->target = -1; return; }
        const Site& st = L->near[si];
        rx = st.x - L->s.px; ry = st.y - L->s.py;
        hgt = st.kind == ST_TOWER ? 9.f : st.kind == ST_HEARTH ? 1.2f : isSettlement(st.kind) ? 4.f : 3.f;
        name = st.name; snprintf(info, sizeof info, "%s", SITE_DEFS[st.kind].word);
    }
    float sx, by, ty;
    if (!renderProject(rx, ry, hgt, sx, by, ty)) return;
    int x0c = (int)(sx * 2.f), y0 = (int)(ty * 2.f), y1 = (int)(by * 2.f);
    int hh = (y1 - y0) / 2, cy = (y0 + y1) / 2, hw = hh / 2 > 9 ? hh / 2 : 9;
    if (hw > 60) hw = 60;
    int bx0 = x0c - hw - 3, bx1 = x0c + hw + 3, by0 = cy - hh - 3, by1 = cy + hh + 3, Lb = 5;
    uint16_t bc = hostile ? rgb565(255, 90, 80) : rgb565(230, 235, 245);
    seg(bx0, by0, bx0 + Lb, by0, bc); seg(bx0, by0, bx0, by0 + Lb, bc); seg(bx1, by0, bx1 - Lb, by0, bc); seg(bx1, by0, bx1, by0 + Lb, bc);
    seg(bx0, by1, bx0 + Lb, by1, bc); seg(bx0, by1, bx0, by1 - Lb, bc); seg(bx1, by1, bx1 - Lb, by1, bc); seg(bx1, by1, bx1, by1 - Lb, bc);
    char line[48];
    snprintf(line, sizeof line, "%s", name);
    int ly = by1 + 3 > OH - 20 ? by0 - 20 : by1 + 3;
    int lx = x0c - uiTextWidth(line, 1) / 2;
    if (lx < 2) lx = 2;
    if (lx + uiTextWidth(line, 1) > 316) lx = 316 - uiTextWidth(line, 1);
    text(lx, ly, line, bc, 1, true);
    if (info[0]) text(x0c - uiTextWidth(info, 1) / 2 < 2 ? 2 : x0c - uiTextWidth(info, 1) / 2, ly + 9, info, hostile ? rgb565(255, 170, 150) : rgb565(170, 190, 200), 1, true);
    buildChips();
    // the verbs: what would hurt (attack, a bolt) to the target's left, everything else to its right, so a friendly
    // tap never lands on a blow by mistake
    const int w = 74, h = 19;
    int nL = 0, nR = 0;
    for (int i = 0; i < L->nChips; i++) { const uint8_t v = L->chips[i].verb; if (v == V_ATTACK || v == V_CAST) nL++; else nR++; }
    int xR = bx1 + 6, xL = bx0 - 6 - w;
    if (xR + w > OW - 4) xR = OW - 4 - w;
    if (xL < 4) xL = 4;
    if (!nL && xR + w > OW - 4 - 1) xR = xL;                       // (nothing on the left: the right column may move over if it must)
    auto colY = [&](int n) { int y = cy - (n * (h + 3)) / 2; if (y < 30) y = 30; if (y + n * (h + 3) > OH - 6) y = OH - 6 - n * (h + 3); return y; };
    const int yL = colY(nL), yR = colY(nR);
    int iL = 0, iR = 0;
    for (int i = 0; i < L->nChips; i++) {
        Chip& c = L->chips[i];
        const bool left = c.verb == V_ATTACK || c.verb == V_CAST;
        c.x = left ? xL : xR; c.y = left ? yL + (iL++) * (h + 3) : yR + (iR++) * (h + 3); c.w = w; c.h = h;
        uint16_t col = c.col;
        int r = ((col >> 11) & 31) << 3, g = ((col >> 5) & 63) << 2, b = (col & 31) << 3;
        fill(c.x + 1, c.y + 1, c.x + c.w - 2, c.y + c.h - 2, c.enabled ? rgb565(r * 35 / 100, g * 35 / 100, b * 35 / 100) : rgb565(22, 24, 30));
        rect(c.x, c.y, c.x + c.w - 1, c.y + c.h - 1, c.enabled ? col : rgb565(70, 72, 80));
        const char* lab = c.enabled ? c.label : c.note;
        textC(c.x + c.w / 2, c.y + 6, lab, c.enabled ? rgb565(245, 250, 245) : rgb565(120, 124, 132));
    }
}

// ------------------------------------------------------------------------------------------------ dialogue
// what's said, as words over the scene: no box, no paper. Light, warm letters with a dark edge so they read over
// sky, snow or shadow; the speaker stays in view above them. Your answers sit along the bottom edge.
static int wrapLines(const char* s, int cols, char out[][64], int maxLines) {
    int ln = 0;
    if (cols > 63) cols = 63;
    while (s && *s && ln < maxLines) {
        int n = (int)strlen(s), cut = n;
        if (n > cols) { cut = cols; while (cut > cols / 3 && s[cut] != ' ') cut--; if (s[cut] != ' ') cut = cols; }
        memcpy(out[ln], s, (size_t)cut); out[ln][cut] = 0;
        s += cut; while (*s == ' ') s++;
        ln++;
    }
    return ln;
}
// your answers sit two to a row, unless one of them wouldn't fit in half the width: then one to a row, whole
static bool talkWide() {
    const Talk& t = L->talk;
    if (t.nOpt < 2) return true;
    for (int i = 0; i < t.nOpt; i++) if (t.opt[i] && (int)strlen(t.opt[i]) > (148 - 12) / 6) return true;
    return false;
}
static int talkRows() { const Talk& t = L->talk; return (t.nOpt == 1 && t.opt[0] && !strcmp(t.opt[0], "...")) ? 0 : talkWide() ? t.nOpt : (t.nOpt + 1) / 2; }
static void drawTalk() {
    const Talk& t = L->talk;
    const int rowsN = talkRows(), optTop = 238 - rowsN * 13;
    char lines[10][64];
    int n = wrapLines(t.text, 50, lines, 10);
    int y = (rowsN ? optTop - 4 : 226) - n * 10;
    textE(10, y - 12, t.speaker, rgb565(236, 190, 120));                 // who's speaking, in their own small colour
    for (int i = 0; i < n; i++) textE(10, y + i * 10, lines[i], SUB_TEXT);
    if (!rowsN) return;                                                    // (a tap anywhere goes on)
    const bool wide = talkWide();
    for (int i = 0; i < t.nOpt; i++) {                                     // your answers: two to a row, or one if they're long
        int col = wide ? 0 : i % 2, row = wide ? i : i / 2;
        int x = 10 + col * 154, yy = optTop + row * 13 + 2, w = wide ? 300 : 148;
        char lab[40]; snprintf(lab, sizeof lab, "%s", t.opt[i]);
        int maxc = (w - 12) / 6;
        if ((int)strlen(lab) > maxc && maxc > 3) lab[maxc] = 0;
        textE(x, yy, ">", rgb565(214, 120, 90));
        textE(x + 9, yy, lab, rgb565(250, 226, 176));
    }
}

// ------------------------------------------------------------------------------------------------ trade
static const uint8_t STOCK_PEDDLER[] = {IT_KNIFE, IT_THORNBLADE, IT_SLING, IT_ASHBOW, IT_LEATHER, IT_SCALE, IT_HAREFOOT, IT_RIVERSTONE, IT_HONEY, IT_SMOKEDFISH};
static const uint8_t STOCK_HERMIT[] = {IT_HONEY, IT_ASHSTAFF, IT_SMOKEDFISH};
static const uint8_t STOCK_MOTH[] = {IT_HONEY, IT_HAREFOOT};
static int s_tradeKind = AK_PEDDLER;
static uint32_t s_tradeSeed = 0, s_boughtKey = 0;
static uint8_t s_boughtMask = 0;
static bool s_selling = false;
static void stock(const uint8_t*& st, int& n) {
    if (s_tradeKind == AK_HERMIT) { st = STOCK_HERMIT; n = sizeof STOCK_HERMIT; }
    else if (s_tradeKind == AK_MOTHWIFE) { st = STOCK_MOTH; n = sizeof STOCK_MOTH; }
    else { st = STOCK_PEDDLER; n = sizeof STOCK_PEDDLER; }
}
// a trader's rolled pieces: theirs for the day
static int rolledN() { return s_tradeKind == AK_MOTHWIFE ? 2 : 3; }
static Gear rolledRaw(int k);
static Gear rolledAt(int k) {
    Gear g = rolledRaw(k);
    if (g.qual == GQ_CRUDE && gearKind(g) != IK_GOODS) g.qual = GQ_PLAIN;          // a trader doesn't carry junk
    return g;
}
static Gear rolledRaw(int k) {
    int what = s_tradeKind == AK_HERMIT ? (k == 0 ? 4 : 3) : s_tradeKind == AK_MOTHWIFE ? (k == 0 ? 4 : 3) : (k == 0 ? 1 : k == 1 ? 2 : 0);
    return rollGear(s_tradeSeed ^ (L->s.nights * 0x9E37u) ^ (uint32_t)k * 0x51u, 1 + (int)(L->s.nights / 6u > 2 ? 2 : L->s.nights / 6u), what);
}
static int buyPrice(const Gear& g) { return (int)(gearValue(g) * (1.35f - mastery(SK_MERCANTILE) * 0.06f - attr(AT_PER) * 0.002f)) + 1; }
static uint32_t boughtKey() { return s_tradeSeed ^ (L->s.nights * 0x9E37u); }
void tradeOpen(int actor) {
    if (actor < 0 || !L->actors[actor].on) return;
    s_tradeKind = L->actors[actor].kind;
    s_tradeSeed = L->actors[actor].seed;
    if (s_boughtKey != boughtKey()) { s_boughtKey = boughtKey(); s_boughtMask = 0; }
    s_selling = false;
    L->tradeSel = -1;
    L->ui = UI_TRADE;
}
static void fitText(char* b, int maxw) { while (*b && uiTextWidth(b, 1) > maxw) b[strlen(b) - 1] = 0; }
static void drawTrade() {
    leather(20, 12, 300, 230);
    parchment(28, 20, 292, 222, 7071u);
    char h[48]; snprintf(h, sizeof h, s_selling ? "%s BUYS" : "%s'S WARES", KINDS[s_tradeKind].name);
    textC(160, 26, h, INK);
    // the two tabs
    text(36, 26, "BUY", s_selling ? INK_SOFT : INK_RED);
    text(258, 26, "SELL", s_selling ? INK_RED : INK_SOFT);
    hline(40, 280, 36, INK_SOFT);
    const char* note = nullptr;
    char nb[44];
    if (!s_selling) {
        const uint8_t* st; int n; stock(st, n);
        for (int i = 0; i < n + rolledN(); i++) {
            int y = 41 + i * 11;
            char nm[40]; int price; bool gone;
            if (i < n) { uint8_t it = st[i]; gone = ITEMS[it].kind != IK_DRAUGHT && ((L->s.owned >> it) & 1u); snprintf(nm, sizeof nm, "%s", ITEMS[it].name); price = priceOf(it);
                         if (i == L->tradeSel) note = ITEMS[it].note; }
            else { Gear g = rolledAt(i - n); gone = (s_boughtMask >> (i - n)) & 1u; gearName(g, nm, sizeof nm); price = buyPrice(g);
                   if (i == L->tradeSel) { gearName(g, nb, sizeof nb); note = nb; } }
            if (i == L->tradeSel) fill(34, y - 2, 286, y + 8, rgb565(214, 190, 140));
            fitText(nm, 196);
            text(40, y, nm, gone ? INK_SOFT : INK);
            char p[16]; snprintf(p, sizeof p, gone ? (i < n ? "YOURS" : "SOLD") : "%d", price);
            text(280 - uiTextWidth(p, 1), y, p, gone ? INK_SOFT : INK_RED);
        }
        if (L->tradeSel >= 0) { if (note) textC(160, 188, note, INK_SOFT); textC(160, 198, "TAP AGAIN TO BUY", INK); }
    } else {
        int rows = 0;
        for (int i = 0; i < BAG_N; i++) {
            const Gear& g = L->s.bag[i];
            if (!g.base) continue;
            int y = 41 + rows * 11;
            char nm[40]; gearName(g, nm, sizeof nm);
            if (gearKind(g) == IK_DRAUGHT && g.seed > 1) { int l = (int)strlen(nm); snprintf(nm + l, sizeof nm - l, " X%u", (unsigned)g.seed); }
            uint8_t ref = (uint8_t)(BAG_REF + i);
            bool worn = L->s.equipW == ref || L->s.equipA == ref || L->s.equipC == ref;
            if (i == L->tradeSel) { fill(34, y - 2, 286, y + 8, rgb565(214, 190, 140)); gearName(g, nb, sizeof nb); note = nb; }
            fitText(nm, 196);
            text(40, y, nm, worn ? INK_SOFT : INK);
            char p[16]; snprintf(p, sizeof p, "%d", bagPrice(i));
            text(280 - uiTextWidth(p, 1), y, p, INK_RED);
            rows++;
        }
        if (!rows) textC(160, 80, "YOU HAVE NOTHING THEY WANT", INK_SOFT);
        if (L->tradeSel >= 0 && note) { textC(160, 188, note, INK_SOFT); textC(160, 198, "TAP AGAIN TO SELL", INK); }
    }
    if (L->tradeSel < 0) {                                           // the trader's answer: the newest note, inside the page
        int best = -1; float bt = 0.f;
        for (int i = 0; i < 3; i++) if (L->notes[i].t > bt) { bt = L->notes[i].t; best = i; }
        if (best >= 0) textC(160, 194, L->notes[best].text, INK_RED);
    }
    char g[32]; snprintf(g, sizeof g, "YOUR PURSE: %u GLIMMER", (unsigned)L->s.glimmer);
    text(40, 210, g, INK);
    fill(258, 206, 284, 218, INK_RED); textC(271, 209, "X", rgb565(245, 230, 200));
}
static void tradeTap(int x, int y) {
    if (x >= 254 && y >= 202 && y <= 222) { L->ui = UI_NONE; return; }
    if (y < 37) { bool sell = x >= 160; if (sell != s_selling) { s_selling = sell; L->tradeSel = -1; hx::fishTick(0.15f); } return; }
    int row = (y - 39) / 11;
    if (y < 39 || row < 0) return;
    if (s_selling) {
        int idx = -1, rows = 0;
        for (int i = 0; i < BAG_N; i++) { if (!L->s.bag[i].base) continue; if (rows++ == row) { idx = i; break; } }
        if (idx < 0) return;
        if (idx != L->tradeSel) { L->tradeSel = idx; hx::fishTick(0.15f); return; }
        bagSell(idx);
        L->tradeSel = -1;
        sfxFish(FISH_BUG, 0.f);
        rpgSave();
        return;
    }
    const uint8_t* st; int n; stock(st, n);
    if (row >= n + rolledN()) return;
    if (row != L->tradeSel) { L->tradeSel = row; hx::fishTick(0.15f); return; }
    if (row >= n) {                                                   // one of their rolled pieces
        int k = row - n;
        if ((s_boughtMask >> k) & 1u) { note("ALREADY SOLD"); return; }
        Gear g = rolledAt(k);
        if (bagCount() >= BAG_N && gearKind(g) != IK_DRAUGHT) { note("YOUR BAG IS FULL"); return; }
        if (!spendGlimmer(buyPrice(g))) { note("NOT ENOUGH GLIMMER"); return; }
        bagAdd(g, true);
        s_boughtMask |= (uint8_t)(1u << k);
        practice(SK_MERCANTILE, 2.f + buyPrice(g) * 0.03f);
        sfxFish(FISH_BUG, 0.f);
        rpgSave();
        return;
    }
    uint8_t it = st[row];
    if (ITEMS[it].kind != IK_DRAUGHT && ((L->s.owned >> it) & 1u)) { note("YOU ALREADY HAVE ONE"); return; }
    if (!spendGlimmer(priceOf(it))) { note("NOT ENOUGH GLIMMER"); return; }
    giveItem(it);
    practice(SK_MERCANTILE, 2.f + ITEMS[it].price * 0.05f);
    sfxFish(FISH_BUG, 0.f);
    rpgSave();
}

// ------------------------------------------------------------------------------------------------ the dream
static void drawDream() {
    const Dream& d = L->dream;
    for (int y = 0; y < OH; y++) {
        uint16_t c = mix565(4, 4, 14, 26, 14, 40, (float)y / OH);
        uint16_t* r = O + y * OW;
        for (int x = 0; x < OW; x++) r[x] = c;
    }
    mark(0, OH - 1);
    for (int k = 0; k < 90; k++) {
        uint32_t h = hash32((uint32_t)k * 2654435761u ^ L->s.worlds);
        int x = (int)(h % 320u), y = (int)((h >> 9) % 240u);
        if (((int)(d.t * 3.f) + k) % 7) P(x, y, rgb565(200, 200, 240));
    }
    textC(160, 22, d.kind == 1 ? "YOU FALL" : d.kind == 2 ? "THE UNDERDREAM" : "YOU SLEEP", rgb565(230, 220, 255), 2, true);
    textC(160, 46, d.line1, rgb565(220, 210, 240), 1, true);
    textC(160, 58, d.line2, rgb565(170, 160, 210), 1, true);
    if (d.kind == 0 && L->s.rises >= 10) {
        // every attribute, with what your recent life earned it; choose three
        for (int a = 0; a < AT_N; a++) {
            int y = 76 + a * 19;
            bool on = (d.picked >> a) & 1u;
            parchment(40, y, 280, y + 15, 31u + a);
            if (on) rect(40, y, 280, y + 15, INK_RED);
            char ln[40]; snprintf(ln, sizeof ln, "%s  %d", ATTRS[a].name, L->s.attr[a]);
            text(50, y + 4, ln, INK);
            char b[8]; snprintf(b, sizeof b, "+%d", dreamBonus((uint8_t)a));
            text(232, y + 4, b, on ? INK_RED : INK_SOFT);
            if (on) disc(270, y + 7, 4, INK_RED);
        }
        int n = 0; for (int a = 0; a < AT_N; a++) if ((d.picked >> a) & 1u) n++;
        textC(160, 216, n == 3 ? "TAP HERE TO WAKE" : "CHOOSE THREE", rgb565(220, 210, 240), 1, true);
    } else if (d.kind == 2) {
        parchment(22, 112, 154, 200, 41u); rect(22, 112, 154, 200, (d.picked & 1) ? INK_RED : BRASS);
        textC(88, 126, "WAKE THE WORLD", INK); wrapText(32, 146, 20, 4, 10, "STEADIER WORLDS. MORE HEARTHS, FARMS AND TOWNS.", INK_SOFT);
        parchment(166, 112, 298, 200, 42u); rect(166, 112, 298, 200, (d.picked & 2) ? INK_RED : BRASS);
        textC(232, 126, "DEEPEN THE DREAM", INK); wrapText(176, 146, 20, 4, 10, "WILDER WORLDS. MORE SHRINES, CAVES AND LAIRS.", INK_SOFT);
    } else textC(160, 214, "TAP TO WAKE", rgb565(220, 210, 240), 1, true);
}
static void dreamTap(int x, int y) {
    Dream& d = L->dream;
    if (d.t < 0.8f) return;                           // don't wake by accident
    if (d.kind == 0 && L->s.rises >= 10) {
        if (y >= 76 && y < 76 + AT_N * 19) { dreamPick((y - 76) / 19); return; }
        if (y >= 206) dreamWake();
        return;
    }
    if (d.kind == 2) {
        if (y >= 112 && y <= 200) {
            d.picked = x < 160 ? 1 : 2;
            L->s.sflags |= 1u << (x < 160 ? SF_WAKE_DREAM : SF_DEEP_DREAM);
            note(x < 160 ? "THE WORLDS WILL STEADY" : "THE DREAM WILL DEEPEN");
            d.picked = 0;
            sleepAtHearth(L->s.px, L->s.py);             // then it's an ordinary sleep: grow, if you've earned it
            L->dream.t = 1.f;
            if (L->s.rises < 10) dreamWake();
        }
        return;
    }
    dreamWake();
}

// ------------------------------------------------------------------------------------------------ the journal
static const char* const PAGES[PG_N] = {"MAP", "DEEDS", "SELF", "GEAR", "FOLK"};

static void siteGlyph(int x, int y, uint8_t kind, uint16_t c) {
    switch (kind) {
        case ST_HEARTH: seg(x - 3, y + 2, x, y - 3, c); seg(x, y - 3, x + 3, y + 2, c); hline(x - 3, x + 3, y + 2, c); break;
        case ST_VILLAGE: case ST_FARM: rect(x - 3, y - 1, x + 3, y + 3, c); seg(x - 4, y - 1, x, y - 4, c); seg(x, y - 4, x + 4, y - 1, c);
            if (kind == ST_FARM) { for (int k = 0; k < 3; k++) hline(x + 6, x + 12, y + k * 2, c); }
            break;
        case ST_TOWN: for (int k = -1; k <= 1; k++) { rect(x + k * 6 - 2, y - 1, x + k * 6 + 2, y + 3, c); seg(x + k * 6 - 3, y - 1, x + k * 6, y - 4 - (k == 0 ? 2 : 0), c); seg(x + k * 6, y - 4 - (k == 0 ? 2 : 0), x + k * 6 + 3, y - 1, c); } break;
        case ST_SHRINE: hline(x - 4, x + 4, y - 3, c); hline(x - 3, x + 3, y - 1, c); vline(x - 2, y - 3, y + 3, c); vline(x + 2, y - 3, y + 3, c); break;
        case ST_RUIN: case ST_DUNGEON: vline(x - 3, y - 3, y + 3, c); vline(x, y - 1, y + 3, c); vline(x + 3, y - 2, y + 3, c); hline(x - 3, x + 3, y + 3, c);
            if (kind == ST_DUNGEON) { for (int k = 0; k < 3; k++) hline(x + 5 + k, x + 9, y + 1 + k, c); }
            break;
        case ST_STONE: for (int k = -1; k <= 1; k++) vline(x + k * 3, y - 3 + (k == 0 ? -1 : 0), y + 3, c); break;
        case ST_LAIR: ring(x, y, 4, c); P(x - 1, y - 1, c); P(x + 1, y - 1, c); hline(x - 1, x + 1, y + 2, c); break;
        case ST_TOWER: rect(x - 2, y - 6, x + 2, y + 3, c); seg(x - 3, y - 6, x, y - 9, c); seg(x, y - 9, x + 3, y - 6, c); break;
        case ST_MINE: seg(x - 4, y - 4, x + 4, y + 4, c); seg(x + 4, y - 4, x - 4, y + 4, c); hline(x - 5, x - 2, y - 4, c); hline(x + 2, x + 5, y - 4, c); break;
        case ST_CAVE: for (int a = 0; a <= 8; a++) { float t = 3.14159f * a / 8.f; P(x + (int)(cosf(t) * 5), y + 3 - (int)(sinf(t) * 5), c); } hline(x - 5, x + 5, y + 3, c); break;
        default: P(x, y, c); break;
    }
}

// The map is drawn the way a cartographer would: the land in washes, then the ways between the places you know (a road
// wide, a lane, a path, a footpath dotted), then the places, then their names, placed so no name lies on another, on a
// place, or on you. Which names show depends on the scale: from far off only towns, villages and the tower; closer,
// everything. The deed you're following is red, and if it's off the edge, a red mark on the edge points to it.
constexpr int MAP_X0 = 18, MAP_X1 = 258, MAP_Y0 = 18, MAP_Y1 = 191, MAP_CX = 138, MAP_CY = 104;
#define PAPER rgb565(232, 214, 170)
static void mapToScreen(float wx, float wy, int& sx, int& sy) {
    sx = MAP_CX + (int)lroundf((wx - L->mapCx) * L->mapScale);
    sy = MAP_CY + (int)lroundf((wy - L->mapCy) * L->mapScale);
}
static bool onMap(int x, int y) { return x >= MAP_X0 + 2 && x <= MAP_X1 - 2 && y >= MAP_Y0 + 2 && y <= MAP_Y1 - 2; }
static void Pm(int x, int y, uint16_t c) { if (x >= MAP_X0 && x <= MAP_X1 && y >= MAP_Y0 && y <= MAP_Y1) P(x, y, c); }
static void segm(float ax, float ay, float bx, float by, uint16_t c, int dash, int width) {   // a world segment, clipped to the map
    int x0, y0, x1, y1; mapToScreen(ax, ay, x0, y0); mapToScreen(bx, by, x1, y1);
    if ((x0 < MAP_X0 && x1 < MAP_X0) || (x0 > MAP_X1 && x1 > MAP_X1) || (y0 < MAP_Y0 && y1 < MAP_Y0) || (y0 > MAP_Y1 && y1 > MAP_Y1)) return;
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1, err = dx + dy, n = 0;
    const bool steep = -dy > dx;
    for (int k = 0; k < 4000; k++) {
        if (!dash || (n / dash) % 2 == 0) {
            Pm(x0, y0, c);
            if (width > 1) { if (steep) Pm(x0 + 1, y0, c); else Pm(x0, y0 + 1, c); }
        }
        n++;
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}
static void haloText(int x, int y, const char* t, uint16_t c) {   // a name knocked out of the land, as engraved maps do
    for (int k = 0; k < 4; k++) text(x + (k == 0) - (k == 1), y + (k == 2) - (k == 3), t, PAPER);
    text(x, y, t, c);
}

struct MapBox { int16_t x0, y0, x1, y1; };
static MapBox s_mbox[96]; static int s_mboxN = 0;
static bool mapFree(int x0, int y0, int x1, int y1) {
    if (x0 < MAP_X0 + 2 || x1 > MAP_X1 - 2 || y0 < MAP_Y0 + 2 || y1 > MAP_Y1 - 2) return false;
    for (int i = 0; i < s_mboxN; i++) { const MapBox& b = s_mbox[i]; if (x0 <= b.x1 && x1 >= b.x0 && y0 <= b.y1 && y1 >= b.y0) return false; }
    return true;
}
static void mapClaim(int x0, int y0, int x1, int y1) { if (s_mboxN < 96) s_mbox[s_mboxN++] = {(int16_t)x0, (int16_t)y0, (int16_t)x1, (int16_t)y1}; }
static bool mapLabel(int x, int y, int gw, const char* t, uint16_t c) {   // beside a mark: right, left, above, below; or not at all
    const int w = uiTextWidth(t, 1);
    const int cand[8][2] = {{x + gw + 3, y - 3}, {x - gw - 3 - w, y - 3}, {x - w / 2, y - gw - 10}, {x - w / 2, y + gw + 3},
                            {x - gw, y - gw - 10}, {x - gw, y + gw + 3}, {x + gw - w, y - gw - 10}, {x + gw - w, y + gw + 3}};
    for (int k = 0; k < 8; k++) {
        const int lx = cand[k][0], ly = cand[k][1];
        if (!mapFree(lx - 1, ly - 1, lx + w + 1, ly + 8)) continue;
        haloText(lx, ly, t, c); mapClaim(lx - 2, ly - 2, lx + w + 2, ly + 9);
        return true;
    }
    return false;
}

static void drawMapLand() {
    // the land in washes: near the first hearth, bare paper; farther out, each bearing leans toward its own country.
    // Sampled every 8 px and blended between (the octants too), so the colours run into each other like wet ink.
    static const uint8_t SPECIAL[8] = {B_JAPAN, B_KARST, B_RAINFOREST, B_CANYON, B_COAST, B_REDWOODS, B_TUNDRA, B_GROVE};
    constexpr int G = 8, NX = (MAP_X1 - MAP_X0) / G + 2, NY = (MAP_Y1 - MAP_Y0) / G + 2;
    static uint8_t rgb[NY][NX][3];
    for (int j = 0; j < NY; j++)
        for (int i = 0; i < NX; i++) {
            const float wx = L->mapCx + (MAP_X0 + i * G - MAP_CX) / L->mapScale, wy = L->mapCy + (MAP_Y0 + j * G - MAP_CY) / L->mapScale;
            const float d = sqrtf(wx * wx + wy * wy);
            const float o = atan2f(wy, wx) / 0.7853982f;
            const int o0 = (((int)floorf(o)) % 8 + 8) % 8, o1 = (o0 + 1) % 8;
            const float of = o - floorf(o);
            float* g0 = journeyRampSlot(SPECIAL[o0], "grass", 2);
            float* g1 = journeyRampSlot(SPECIAL[o1], "grass", 2);
            float k = d < 80.f ? 0.f : fminf(0.42f, (d - 80.f) / 900.f);
            k = fmaxf(0.f, k + vnoiseP(wx * 0.01f, wy * 0.01f, 4096, 0x3A9u) * 0.18f - 0.06f);
            float r = 228, gg = 210, b = 166;
            if (g0 && g1) {
                const float gr = g0[0] + (g1[0] - g0[0]) * of, ggr = g0[1] + (g1[1] - g0[1]) * of, gb = g0[2] + (g1[2] - g0[2]) * of;
                r += (gr - r) * k; gg += (ggr - gg) * k; b += (gb - b) * k;
            }
            rgb[j][i][0] = (uint8_t)fminf(255.f, r); rgb[j][i][1] = (uint8_t)fminf(255.f, gg); rgb[j][i][2] = (uint8_t)fminf(255.f, b);
        }
    mark(MAP_Y0, MAP_Y1);
    for (int y = MAP_Y0; y <= MAP_Y1; y++) {
        const int j = (y - MAP_Y0) / G, fy = (y - MAP_Y0) % G;
        uint16_t* row = O + y * OW;
        for (int x = MAP_X0; x <= MAP_X1; x++) {
            const int i = (x - MAP_X0) / G, fx = (x - MAP_X0) % G;
            const uint8_t* c00 = rgb[j][i]; const uint8_t* c10 = rgb[j][i + 1]; const uint8_t* c01 = rgb[j + 1][i]; const uint8_t* c11 = rgb[j + 1][i + 1];
            const int w00 = (G - fx) * (G - fy), w10 = fx * (G - fy), w01 = (G - fx) * fy, w11 = fx * fy;
            const int jit = (int)(hash32((uint32_t)x * 73856093u ^ (uint32_t)y * 19349663u ^ 0x51u) & 7u) - 3;   // the paper's tooth
            const int r = (c00[0] * w00 + c10[0] * w10 + c01[0] * w01 + c11[0] * w11) / (G * G) + jit;
            const int g = (c00[1] * w00 + c10[1] * w10 + c01[1] * w01 + c11[1] * w11) / (G * G) + jit;
            const int bb = (c00[2] * w00 + c10[2] * w10 + c01[2] * w01 + c11[2] * w11) / (G * G) + jit / 2;
            row[x] = rgb565(r, g, bb);
        }
    }
    // chain-lines: every 100 m, or 500 m from far off, never closer than a finger's width
    const float step = 100.f * L->mapScale >= 28.f ? 100.f : 500.f * L->mapScale >= 28.f ? 500.f : 1000.f;
    const uint16_t cl = rgb565(204, 184, 144);
    for (int k = -12; k <= 12; k++) {
        int sx, sy; mapToScreen(floorf(L->mapCx / step) * step + k * step, floorf(L->mapCy / step) * step + k * step, sx, sy);
        if (sx > MAP_X0 && sx < MAP_X1) for (int y = MAP_Y0; y <= MAP_Y1; y += 3) P(sx, y, cl);
        if (sy > MAP_Y0 && sy < MAP_Y1) for (int x = MAP_X0; x <= MAP_X1; x += 3) P(x, sy, cl);
    }
}

static int trackedSlot() {
    const Save& s = L->s;
    int tr = s.track ? s.track - 1 : firstQuestSlot();
    if (tr < 0 || tr >= MAX_QUESTS || !(s.quests[tr].flags & QF_ACTIVE)) tr = firstQuestSlot();
    return tr;
}

static void drawMapPage() {
    const Save& s = L->s;
    s_mboxN = 0;
    if (L->inside || L->under) {
        parchment(MAP_X0, MAP_Y0, MAP_X1, 220, 4242u);
        if (L->inside) {
            textC(MAP_CX, 86, "ORRIN'S TOWER", INK, 2);
            char ln[40]; snprintf(ln, sizeof ln, "%s, FLOOR %d OF 4", roomName(), L->room + 1);
            textC(MAP_CX, 110, ln, INK_SOFT, 1);
            textC(MAP_CX, 130, "THE MAP IS OF OUTSIDE.", INK_SOFT, 1);
        } else {
            textC(MAP_CX, 92, "NO MAP DOWN HERE", INK, 1);
            textC(MAP_CX, 112, "THE WAY OUT IS THE WAY YOU CAME.", INK_SOFT, 1);
        }
        return;
    }
    drawMapLand();

    // the ways
    static float wv[(MAX_KNOWN + 1) * 4]; static uint8_t wc[MAX_KNOWN + 1];
    const int nw = rpgMapWays(wv, wc, MAX_KNOWN + 1);
    for (int i = 0; i < nw; i++) {
        const float* w = wv + i * 4;
        switch (wc[i]) {
            case 3: segm(w[0], w[1], w[2], w[3], rgb565(98, 72, 50), 0, 2); break;                       // a road
            case 2: segm(w[0], w[1], w[2], w[3], INK_SOFT, 0, 1); break;                       // a lane
            case 1: segm(w[0], w[1], w[2], w[3], INK_SOFT, 4, 1); break;                       // a path
            default: segm(w[0], w[1], w[2], w[3], INK_SOFT, 1, 1); break;                      // a footpath, dotted
        }
    }
    for (int i = 0; i < s.trailN; i++) {                      // where you've walked: a faint red thread
        int k = (s.trailHead - 1 - i + 96) % 96;
        int x, y; mapToScreen(s.trail[k][0], s.trail[k][1], x, y);
        if (onMap(x, y)) P(x, y, rgb565(176, 104, 84));
    }

    // you, and the corner the compass rose keeps: nothing is named on top of them
    int px, py; mapToScreen(s.px, s.py, px, py);
    mapClaim(px - 8, py - 8, px + 8, py + 8);
    mapClaim(222, MAP_Y0, MAP_X1, 58);

    // the places. Rumours are a dotted ring of where it might be, and a question mark; known places are inked.
    struct Lab { int16_t x, y, gw; uint8_t rank; uint8_t rumour; int8_t i; };
    static Lab lab[MAX_KNOWN]; int nl = 0;
    for (int i = 0; i < s.nKnown; i++) {
        const Known& kn = s.known[i];
        const bool rumour = (kn.flags & KN_RUMOUR) && !(kn.flags & KN_VISITED);
        int x, y;
        if (rumour) {
            float rx, ry; rumourCentre(kn, rx, ry); mapToScreen(rx, ry, x, y);
            if (!onMap(x, y)) continue;
            const int r = (int)(kn.err * 2 * L->mapScale);
            if (r >= 7) for (int a = 0; a < 48; a += 2) { float t = a * kTau / 48.f; Pm(x + (int)(cosf(t) * r), y + (int)(sinf(t) * r), rgb565(170, 142, 106)); }
            textC(x + 1, y - 3, "?", INK_SOFT);
            mapClaim(x - 2, y - 3, x + 2, y + 4);
            if (nl < MAX_KNOWN) lab[nl++] = {(int16_t)x, (int16_t)y, (int16_t)(r >= 7 ? 3 : 4), 5, 1, (int8_t)i};
            continue;
        }
        mapToScreen(kn.x, kn.y, x, y);
        if (!onMap(x, y)) continue;
        const bool spent = (kn.flags & KN_CLEARED) && (kn.kind == ST_LAIR || kn.kind == ST_RUIN || isDelve(kn.kind));
        const uint16_t c = spent ? INK_SOFT : INK;
        for (int dy = -5; dy <= 4; dy++) for (int dx = -5; dx <= 5; dx++) if (dx * dx + dy * dy <= 22) Pm(x + dx, y + dy, PAPER);   // a clearing to ink on
        siteGlyph(x, y, kn.kind, c);
        const int gw = kn.kind == ST_TOWN ? 10 : (kn.kind == ST_FARM || kn.kind == ST_DUNGEON) ? 7 : 5;
        mapClaim(x - gw, y - (kn.kind == ST_TOWER ? 10 : 6), x + gw + (kn.kind == ST_FARM ? 7 : kn.kind == ST_DUNGEON ? 4 : 0), y + 4);
        uint8_t rank = kn.kind == ST_TOWN || kn.kind == ST_TOWER ? 1 : kn.kind == ST_VILLAGE ? 2 : (kn.kind == ST_FARM || kn.kind == ST_HEARTH) ? 4 : 3;
        if (nl < MAX_KNOWN) lab[nl++] = {(int16_t)x, (int16_t)y, (int16_t)gw, rank, 0, (int8_t)i};
    }

    // the deeds' flags: the one you're following in red, with its place named before any other
    const int tr = trackedSlot();
    int tqx = 0, tqy = 0; bool tqOn = false;
    for (int i = 0; i < MAX_QUESTS; i++) {
        const QuestRun& q = s.quests[i];
        if (!(q.flags & QF_ACTIVE) || q.tx == 0x7fff) continue;
        int x, y; mapToScreen(q.tx, q.ty, x, y);
        if (i == tr) { tqx = x; tqy = y; tqOn = onMap(x, y); }
        if (!onMap(x, y)) continue;
        const bool t = i == tr;
        vline(x, y - (t ? 12 : 9), y, INK);
        fill(x + 1, y - (t ? 12 : 9), x + (t ? 7 : 5), y - (t ? 8 : 6), t ? INK_RED : INK_SOFT);
        if (t) ring(x, y, 3, INK_RED);
        mapClaim(x - 2, y - (t ? 13 : 10), x + (t ? 8 : 6), y + 1);
    }
    if (tqOn) {
        const QuestRun& q = s.quests[tr];
        char nm[32]; snprintf(nm, sizeof nm, "%s", q.place[0] ? q.place : questTitle(q));
        mapLabel(tqx + 4, tqy - 6, 5, nm, INK_RED);
    }
    if (s.shadeGlimmer) { int x, y; mapToScreen(s.shadeX, s.shadeY, x, y); if (onMap(x, y)) { ring(x, y, 4, BRASS_D); disc(x, y, 2, BRASS); mapLabel(x, y, 5, "YOUR LOST GLIMMER", BRASS_D); } }

    // names, most important first; from far off, only the great ones
    const uint8_t maxRank = L->mapScale < 0.2f ? 2 : L->mapScale < 0.45f ? 4 : 5;
    for (uint8_t r = 1; r <= maxRank; r++)
        for (int k = 0; k < nl; k++) {
            if (lab[k].rank != r) continue;
            const Known& kn = s.known[lab[k].i];
            Site st = siteFromKnown(lab[k].i);
            if (tqOn && abs(lab[k].x - tqx) < 6 && abs(lab[k].y - tqy) < 6 && s.quests[tr].place[0] && !strcmp(st.name, s.quests[tr].place)) continue;   // (named already, in red)
            const bool spent = (kn.flags & KN_CLEARED) && (kn.kind == ST_LAIR || kn.kind == ST_RUIN || isDelve(kn.kind));
            mapLabel(lab[k].x, lab[k].y, lab[k].gw, st.name, lab[k].rumour || spent || r >= 4 ? INK_SOFT : INK);
        }

    // you: a red arrowhead, the way you face, on a clearing of its own
    {
        disc(px, py, 6, PAPER);
        const float a = L->yaw;
        const int tx = px + (int)lroundf(cosf(a) * 6), ty = py + (int)lroundf(sinf(a) * 6);
        const int lx = px + (int)lroundf(cosf(a + 2.5f) * 5), lyy = py + (int)lroundf(sinf(a + 2.5f) * 5);
        const int rx = px + (int)lroundf(cosf(a - 2.5f) * 5), ry = py + (int)lroundf(sinf(a - 2.5f) * 5);
        for (int k = 0; k <= 8; k++) { seg(tx, ty, lx + (px - lx) * k / 8, lyy + (py - lyy) * k / 8, INK_RED); seg(tx, ty, rx + (px - rx) * k / 8, ry + (py - ry) * k / 8, INK_RED); }
    }

    // the deed you follow, if it's off the edge: a red mark on the edge, pointing, with how far
    if (tr >= 0 && s.quests[tr].tx != 0x7fff && !tqOn) {
        const float dx = (float)(tqx - MAP_CX), dy = (float)(tqy - MAP_CY);
        const float sx = dx != 0.f ? (dx > 0 ? (MAP_X1 - 10 - MAP_CX) / dx : (MAP_X0 + 10 - MAP_CX) / dx) : 1e9f;
        const float sy = dy != 0.f ? (dy > 0 ? (MAP_Y1 - 10 - MAP_CY) / dy : (MAP_Y0 + 10 - MAP_CY) / dy) : 1e9f;
        const float t = fminf(sx, sy);
        const int ex = MAP_CX + (int)(dx * t), ey = MAP_CY + (int)(dy * t);
        const float a = atan2f(dy, dx);
        const int hx0 = ex + (int)lroundf(cosf(a) * 7), hy0 = ey + (int)lroundf(sinf(a) * 7);
        const int bx0 = ex + (int)lroundf(cosf(a + 2.2f) * 6), by0 = ey + (int)lroundf(sinf(a + 2.2f) * 6);
        const int bx1 = ex + (int)lroundf(cosf(a - 2.2f) * 6), by1 = ey + (int)lroundf(sinf(a - 2.2f) * 6);
        for (int k = 0; k <= 8; k++) seg(hx0, hy0, bx0 + (bx1 - bx0) * k / 8, by0 + (by1 - by0) * k / 8, INK_RED);
        const float m = sqrtf((s.quests[tr].tx - s.px) * (s.quests[tr].tx - s.px) + (s.quests[tr].ty - s.py) * (s.quests[tr].ty - s.py));
        char ln[16]; snprintf(ln, sizeof ln, "%d M", (int)(m / 10.f + 0.5f) * 10);
        const int w = uiTextWidth(ln, 1);
        int lx = ex - (int)(cosf(a) * 10) - w / 2, ly = ey - (int)(sinf(a) * 12) - 3;
        if (lx < MAP_X0 + 3) lx = MAP_X0 + 3;
        if (lx + w > MAP_X1 - 3) lx = MAP_X1 - 3 - w;
        haloText(lx, ly, ln, INK_RED);
    }

    // the rose
    const int cx = 240, cy = 40;
    seg(cx, cy - 12, cx, cy + 12, INK_SOFT); seg(cx - 12, cy, cx + 12, cy, INK_SOFT);
    for (int k = 0; k < 4; k++) { seg(cx, cy - 12, cx - 3 + k * 2, cy - 4, INK); }
    haloText(cx - 2, cy - 23, "N", INK);
    rect(MAP_X0, MAP_Y0, MAP_X1, MAP_Y1, INK_SOFT);                  // the neat-line

    // the margin under the map: the quill's three buttons, and the scale
    for (int k = 0; k < 3; k++) { int x = 30 + k * 26; disc(x, 206, 9, BRASS_D); disc(x, 206, 7, BRASS); }
    textC(31, 203, "+", INK); textC(57, 203, "-", INK);
    ring(82, 206, 3, INK); P(82, 206, INK);                           // (back to you)
    static const int NICE[] = {10, 20, 50, 100, 200, 500, 1000, 2000, 5000};
    int metres = NICE[0];
    for (int k = 0; k < 9; k++) if (NICE[k] * L->mapScale <= 64.f) metres = NICE[k];
    const int bw = (int)(metres * L->mapScale + 0.5f), bx = 104, by = 208;
    for (int k = 0; k < 4; k++) fill(bx + bw * k / 4, by - 1, bx + bw * (k + 1) / 4 - 1, by + 1, (k & 1) ? PAPER : INK);
    rect(bx, by - 2, bx + bw, by + 2, INK);
    char ln[24];
    if (metres >= 1000) snprintf(ln, sizeof ln, "%d KM", metres / 1000); else snprintf(ln, sizeof ln, "%d M", metres);
    text(bx + bw + 5, by - 3, ln, INK_SOFT);
    if (s.worlds > 1) { snprintf(ln, sizeof ln, "WORLD %u", (unsigned)s.worlds); text(MAP_X1 - uiTextWidth(ln, 1), by - 3, ln, INK_SOFT); }
}

static int16_t s_deedY0[MAX_QUESTS], s_deedY1[MAX_QUESTS]; static uint8_t s_deedSlot[MAX_QUESTS]; static int s_deedN = 0;   // (where each deed sits on the page)
static void drawDeedsPage() {
    const Save& s = L->s;
    textC(138, 22, "DEEDS", INK, 2);
    int y = 42;
    char ln[96];
    s_deedN = 0;
    const int tr = trackedSlot();
    for (int i = 0; i < MAX_QUESTS; i++) {
        const QuestRun& q = s.quests[i];
        if (!(q.flags & QF_ACTIVE)) continue;
        const int y0 = y;
        if (i == tr) { disc(16, y + 3, 3, INK_RED); text(200, y, "TRACKED", INK_RED); }   // the one the compass follows
        else ring(16, y + 3, 3, INK_SOFT);
        text(22, y, questTitle(q), q.def <= QD_COURT ? INK_RED : INK);
        y += 10;
        questLine(q, ln, sizeof ln);
        y += 9 * wrapText(30, y, 36, 2, 9, ln, INK_SOFT) + 4;
        if (s_deedN < MAX_QUESTS) { s_deedY0[s_deedN] = (int16_t)y0; s_deedY1[s_deedN] = (int16_t)(y - 2); s_deedSlot[s_deedN] = (uint8_t)i; s_deedN++; }
        if (y > 196) break;
    }
    if (y == 42) { text(26, y, "NOTHING OWED TO ANYONE. ASK FOR WORK.", INK_SOFT); y += 14; }
    else if (y < 190) { text(22, y, "TAP A DEED: THE COMPASS FOLLOWS IT", INK_SOFT); y += 12; }
    // the threads you've finished
    int done = 0;
    for (int t = 0; t < 4; t++) if (s.thread[t] == 255) done++;
    if (done && y < 200) {
        hline(24, 252, y, INK_SOFT); y += 5;
        static const char* const T[4] = {"THE CARTOGRAPHER'S SLEEP", "THE KNIGHT WHO FORGOT", "THE MOTH CHOIR", "THE HOLLOW COURT"};
        for (int t = 0; t < 4 && y < 210; t++) if (s.thread[t] == 255) { snprintf(ln, sizeof ln, "DONE: %s", T[t]); text(26, y, ln, INK_SOFT); y += 10; }
    }
}

static void drawSelfPage() {
    const Save& s = L->s;
    char t[48], ln[64];
    textC(138, 18, title(t, sizeof t), INK, 1);
    snprintf(ln, sizeof ln, "LEVEL %d  GLIMMER %u  %s", s.level, (unsigned)s.glimmer, s.rises >= 10 ? "READY TO DREAM" : "");
    textC(138, 28, ln, s.rises >= 10 ? INK_RED : INK_SOFT);
    snprintf(ln, sizeof ln, "HEALTH %d/%d  STAM %d/%d  MAGICKA %d/%d", (int)s.hp, (int)hpMax(), (int)s.stamina, (int)staminaMax(), (int)s.magicka, (int)magickaMax());
    textC(138, 38, ln, s.hp < hpMax() * 0.4f ? INK_RED : INK);
    for (int a = 0; a < AT_N; a++) {                          // attributes along the top
        int x = 18 + a * 34;
        snprintf(ln, sizeof ln, "%s", ATTRS[a].abbr); text(x + 4, 50, ln, INK_SOFT);
        snprintf(ln, sizeof ln, "%d", s.attr[a]); text(x + 4, 59, ln, INK);
    }
    hline(18, 256, 69, INK_SOFT);
    for (int i = 0; i < SK_N; i++) {                          // skills, two columns, each with its mastery and progress
        int col = i % 2, row = i / 2;
        int x = 18 + col * 120, y = 73 + row * 15;
        int m = mastery(i);
        snprintf(ln, sizeof ln, "%-11s %3d", SKILLS[i].name, s.skill[i]);
        text(x, y, ln, m >= 2 ? INK_RED : INK);
        float need = 10.f + s.skill[i] * 0.9f, f = (s.xp[i] / 10.f) / need;
        hline(x, x + 96, y + 9, rgb565(200, 180, 140));
        hline(x, x + (int)(f * 96.f), y + 9, INK_SOFT);
        for (int k = 0; k < m; k++) disc(x + 104 + k * 4, y + 3, 1, INK_RED);   // mastery pips
    }
}

// what I carry: the named things, the honey and the fish, then the bag. A bag thing taps once to look, twice to use.
enum { GR_HONEY = 200, GR_FISH = 201, GR_BAG = 300, GR_MORE = 999 };
static int s_gearRows[40], s_nGear = 0, s_gearOff = 0, s_bagSel = -1;
constexpr int GEAR_ROWS = 11;
static int gearList(int* rows) {
    const Save& s = L->s;
    int n = 0;
    for (int it = 0; it < IT_N; it++) if (ITEMS[it].kind != IK_DRAUGHT && ((s.owned >> it) & 1u)) rows[n++] = it;
    if (s.draughts[0]) rows[n++] = GR_HONEY;
    if (s.draughts[1]) rows[n++] = GR_FISH;
    for (int i = 0; i < BAG_N; i++) if (s.bag[i].base) rows[n++] = GR_BAG + i;
    return n;
}
static void drawGearPage() {
    const Save& s = L->s;
    int all[40]; int total = gearList(all);
    if (s_gearOff >= total) s_gearOff = 0;
    if (s_bagSel >= 0 && !s.bag[s_bagSel].base) s_bagSel = -1;
    char ln[48];
    if (s_bagSel >= 0) {
        const char* nt = gearNote(s.bag[s_bagSel]);
        snprintf(ln, sizeof ln, "%s", *nt ? nt : "TAP AGAIN TO USE"); fitText(ln, 196);
        textC(124, 18, ln, INK_RED);
        fill(226, 15, 254, 26, rgb565(66, 44, 30)); textC(240, 18, "DROP", rgb565(245, 230, 200));
    } else {
        snprintf(ln, sizeof ln, "WHAT I CARRY  %d/%d", bagCount(), BAG_N);
        textC(138, 18, ln, INK, 1);
    }
    s_nGear = 0;
    int shown = total - s_gearOff > GEAR_ROWS ? GEAR_ROWS - 1 : total - s_gearOff;
    for (int k = 0; k < shown; k++) s_gearRows[s_nGear++] = all[s_gearOff + k];
    if (total > GEAR_ROWS) s_gearRows[s_nGear++] = GR_MORE;
    for (int k = 0; k < s_nGear; k++) {
        int y = 31 + k * 11, r = s_gearRows[k];
        const char* tag = ""; uint16_t col = INK_SOFT; char nm[48];
        if (r == GR_MORE) { snprintf(nm, sizeof nm, s_gearOff + shown >= total ? "... BACK TO THE TOP" : "... MORE (%d)", total - s_gearOff - shown); text(24, y, nm, INK_SOFT); continue; }
        if (r == GR_HONEY) { snprintf(nm, sizeof nm, "HONEY DRAUGHT X%d", s.draughts[0]); tag = "DRINK"; col = INK; }
        else if (r == GR_FISH) { snprintf(nm, sizeof nm, "SMOKED FISH X%d", s.draughts[1]); tag = "EAT"; col = INK; }
        else if (r >= GR_BAG) {
            int i = r - GR_BAG; const Gear& g = s.bag[i]; uint8_t ref = (uint8_t)(BAG_REF + i), kd = gearKind(g);
            gearName(g, nm, sizeof nm);
            if (kd == IK_DRAUGHT && g.seed > 1) { int l = (int)strlen(nm); snprintf(nm + l, sizeof nm - l, " X%u", (unsigned)g.seed); }
            tag = ref == s.equipW ? "HAND" : ref == s.equipA ? "WORN" : ref == s.equipC ? "NECK" : "";
            col = *tag ? INK : INK_SOFT;
            if (i == s_bagSel) { fill(20, y - 2, 256, y + 8, rgb565(214, 190, 140)); col = INK; }
            else if (!*tag) tag = kd == IK_DRAUGHT ? "" : kd == IK_GOODS ? "" : "";
        } else {
            snprintf(nm, sizeof nm, "%s", ITEMS[r].name);
            bool worn = r == s.equipW || r == s.equipA || r == s.equipC;
            col = worn ? INK : INK_SOFT;
            tag = r == s.equipW ? "HAND" : r == s.equipA ? "WORN" : r == s.equipC ? "NECK" : "";
        }
        int tw = *tag ? uiTextWidth(tag, 1) + 6 : 0;
        fitText(nm, 228 - tw);
        text(24, y, nm, col);
        if (*tag) text(252 - uiTextWidth(tag, 1), y, tag, INK_RED);
    }
    hline(20, 256, 154, INK_SOFT);
    text(24, 158, "SPELLS (TAP: READY OR CAST)", INK_SOFT);
    int sx = 24, sy = 169, n = 0;
    for (int sp = 0; sp < SP_N; sp++) {
        if (!knowsSpell(sp)) continue;
        int col = n % 2, row = n / 2;
        sx = 24 + col * 116; sy = 169 + row * 11;
        snprintf(ln, sizeof ln, "%s %d", SPELLS[sp].name, SPELLS[sp].cost);
        text(sx, sy, ln, sp == L->spellSel ? INK_RED : INK);
        n++;
    }
    fill(170, 212, 252, 224, rgb565(66, 44, 30)); rect(170, 212, 252, 224, BRASS);
    textC(211, 215, "CATCH WALL", rgb565(245, 230, 200));
}
static void gearTap(int x, int y) {
    Save& s = L->s;
    if (x >= 170 && x <= 252 && y >= 212 && y <= 224) { rpgOpenTrophies(); return; }
    if (s_bagSel >= 0 && x >= 222 && y >= 12 && y <= 28) { bagDrop(s_bagSel); note("LEFT BEHIND"); s_bagSel = -1; hx::fishTick(0.2f); return; }
    float heal = mastery(SK_ALCHEMY) >= 4 ? hpMax() : 25.f * (mastery(SK_ALCHEMY) >= 1 ? 1.4f : 1.f);
    if (y >= 167 && y < 210) {                                 // a spell: ready it (bolts) or cast it now (on yourself, on the world)
        int idx = ((y - 167) / 11) * 2 + (x >= 140 ? 1 : 0), n = 0;
        for (int sp = 0; sp < SP_N; sp++) {
            if (!knowsSpell(sp)) continue;
            if (n++ != idx) continue;
            if (SPELLS[sp].kind == 0) { L->spellSel = (uint8_t)sp; note("%s READIED", SPELLS[sp].name); }
            else { L->ui = UI_NONE; castSpell((uint8_t)sp, -1); }
            return;
        }
        return;
    }
    int row = (y - 29) / 11;
    if (y < 29 || row < 0 || row >= s_nGear) return;
    int r = s_gearRows[row];
    hx::fishTick(0.2f);
    if (r == GR_MORE) { int all[40]; int total = gearList(all); s_gearOff += GEAR_ROWS - 1; if (s_gearOff >= total) s_gearOff = 0; s_bagSel = -1; return; }
    if (r == GR_HONEY && s.draughts[0]) { s.draughts[0]--; healPlayer(heal); if (mastery(SK_ALCHEMY) >= 3) s.magicka = magickaMax(); note("THE HONEY WARMS YOU"); practice(SK_ALCHEMY, 2.f); dirty(); return; }
    if (r == GR_FISH && s.draughts[1]) { s.draughts[1]--; healPlayer(12.f * (mastery(SK_ALCHEMY) >= 2 ? 2.f : 1.f)); note("SMOKY AND GOOD"); practice(SK_ALCHEMY, 1.f); dirty(); return; }
    if (r >= GR_BAG) {
        int i = r - GR_BAG;
        if (s_bagSel != i) { s_bagSel = i; return; }
        bagUse(i);
        if (!s.bag[i].base) s_bagSel = -1;
        return;
    }
    s_bagSel = -1;
    if (r >= IT_N) return;
    uint8_t it = (uint8_t)r;
    switch (ITEMS[it].kind) {
        case IK_WEAPON: s.equipW = it; break;
        case IK_ARMOR: s.equipA = it; break;
        case IK_CHARM: s.equipC = s.equipC == it ? 255 : it; break;
    }
    dirty();
}

static void drawFolkPage() {
    const Save& s = L->s;
    textC(138, 18, "FOLK AND FACTIONS", INK, 1);
    int y = 32;
    char ln[64];
    for (int f = 1; f < FA_N; f++) {                          // where you stand with each
        snprintf(ln, sizeof ln, "%-16s %4d  %s", FACTIONS[f].name, s.rep[f], rankOf(f));
        text(22, y, ln, s.rep[f] < 0 ? INK_RED : INK);
        y += 10;
    }
    hline(20, 256, y + 1, INK_SOFT); y += 5;
    static const uint8_t WHO[] = {AK_WIZARD, AK_WREN, AK_HERMIT, AK_FERRY, AK_PEDDLER, AK_KNIGHT, AK_MOTHWIFE};
    for (unsigned i = 0; i < sizeof WHO && y < 214; i++) {
        uint8_t k = WHO[i];
        if (!s.met[k]) continue;
        text(22, y, KINDS[k].name, INK); y += 10;
    }
    {   // the bestiary: how much of this world's life you've seen
        int seen = 0, last = -1; for (int i = 0; i < 48; i++) if (s.seenSp[i >> 5] & (1u << (i & 31))) { seen++; last = i; }
        snprintf(ln, sizeof ln, "CREATURES OF THIS WORLD: %d OF 48", seen);
        text(22, y, ln, INK_SOFT); y += 10;
        if (last >= 0 && y < 214) { snprintf(ln, sizeof ln, "LAST: %s", speciesName(last)); text(28, y, ln, INK_SOFT); y += 10; }
    }
    for (int i = s.nPeople - 1; i >= 0 && y < 214; i--) {    // the people you've met, the most recent first
        const PersonMem& m = s.people[i];
        const char* how = (m.flags & PM_WRONGED) ? "WRONGED" : (m.flags & PM_DEAD) ? "DEAD" : (m.flags & PM_HELPED) ? "HELPED" : m.disp > 30 ? "FRIENDLY" : m.disp < -10 ? "COOL" : "MET";
        snprintf(ln, sizeof ln, "%.17s, %s  %s", m.name, ROLES[m.role % RO_N].name, how);
        text(22, y, ln, (m.flags & (PM_WRONGED | PM_DEAD)) ? INK_RED : INK_SOFT);
        y += 10;
    }
}

static void drawJournal() {
    leather(0, 0, OW - 1, OH - 1);
    parchment(12, 12, 262, 226, 4242u + L->page);
    vline(262, 12, 226, rgb565(150, 120, 80));
    // ribbons down the fore-edge
    static const uint16_t RIB[PG_N] = {0};
    (void)RIB;
    for (int i = 0; i < PG_N; i++) {
        int y = 16 + i * 36;
        bool on = i == L->page;
        uint16_t c = on ? rgb565(232, 214, 170) : rgb565(118, 30, 34);
        fill(on ? 262 : 266, y, 314, y + 30, c);
        for (int k = 0; k < 5; k++) { P(314 - k, y + 30 - k, 0); }
        textC(290, y + 12, PAGES[i], on ? INK : rgb565(245, 226, 190));
    }
    fill(270, 202, 314, 230, rgb565(66, 44, 30)); rect(270, 202, 314, 230, BRASS);
    textC(292, 212, "CLOSE", rgb565(245, 230, 200));
    switch (L->page) {
        case PG_MAP: drawMapPage(); break;
        case PG_DEEDS: drawDeedsPage(); break;
        case PG_SELF: drawSelfPage(); break;
        case PG_GEAR: drawGearPage(); break;
        default: drawFolkPage(); break;
    }
}

static void journalTap(int x, int y) {
    if (x >= 264) {
        if (y >= 200) { L->ui = UI_NONE; hx::fishTick(0.2f); return; }
        int pg = (y - 16) / 36;
        if (pg >= 0 && pg < PG_N) { L->page = (uint8_t)pg; hx::fishTick(0.15f); if (pg == PG_MAP) { L->mapCx = L->s.px; L->mapCy = L->s.py; } }
        return;
    }
    if (L->page == PG_GEAR) { gearTap(x, y); return; }
    if (L->page == PG_DEEDS) {                                       // a deed tapped: the compass follows it
        for (int i = 0; i < s_deedN; i++) if (y >= s_deedY0[i] - 2 && y <= s_deedY1[i]) { L->s.track = (uint8_t)(s_deedSlot[i] + 1); dirty(); hx::fishTick(0.15f); return; }
        return;
    }
    if (L->page != PG_MAP || L->under) return;
    if (y >= 194 && y <= 222 && x < 94) {
        if (x < 43) L->mapScale = fminf(L->mapScale * 1.5f, 2.f);
        else if (x < 69) L->mapScale = fmaxf(L->mapScale / 1.5f, 0.08f);
        else { L->mapCx = L->s.px; L->mapCy = L->s.py; }
        hx::fishTick(0.15f);
    }
}

void uiTouch(bool down, int x, int y) {
    if (!down) { L->touchDown = false; return; }
    if (!L->touchDown) { L->touchDown = true; L->touchX = L->touchX0 = x; L->touchY = L->touchY0 = y; L->dragged = false; return; }
    if (L->ui == UI_JOURNAL && L->page == PG_MAP && L->touchX0 < 262) {
        int dx = x - L->touchX, dy = y - L->touchY;
        if (abs(x - L->touchX0) + abs(y - L->touchY0) > 8) L->dragged = true;
        if (L->dragged) { L->mapCx -= dx / L->mapScale; L->mapCy -= dy / L->mapScale; }
    }
    L->touchX = x; L->touchY = y;
}

bool uiTap(int x, int y) {
    if (L->fadeDir != 0.f) return true;
    switch (L->ui) {
        case UI_DREAM: dreamTap(x, y); return true;
        case UI_TALK: {
            const Talk& t = L->talk;
            if (t.nOpt == 1 && t.opt[0] && !strcmp(t.opt[0], "...")) { talkChoose(0); return true; }
            int rowsN = talkRows(), top = 238 - rowsN * 13;
            if (y >= top - 2) {
                const bool wide = talkWide();
                int row = (y - top + 2) / 13, col = wide ? 0 : (x >= 160 ? 1 : 0);
                int i = wide ? row : row * 2 + col;
                if (i >= 0 && i < t.nOpt) talkChoose(i);
            }
            return true;
        }
        case UI_TRADE: tradeTap(x, y); return true;
        case UI_JOURNAL: if (L->dragged) { L->dragged = false; return true; } journalTap(x, y); return true;
        default: break;
    }
    if (L->ui == UI_NONE && L->target < 0 && L->combat < 0 && L->stillFor > 0.6f) {   // the compass's button, or the compass itself
        if (!L->compassOut && (x - 302) * (x - 302) + (y - 222) * (y - 222) <= 14 * 14) { L->compassOut = true; hx::fishTick(0.12f); return true; }
        if (L->compassOut && L->compassA > 0.5f && x >= 150 && x < 238 && y >= 178 && y <= 210) { compassNextQuest(); hx::fishTick(0.12f); return true; }   // the slip: the next quest
        if (L->compassOut && L->compassA > 0.5f && (x - 274) * (x - 274) + (y - 194) * (y - 194) <= 40 * 40) { L->compassOut = false; hx::fishTick(0.12f); return true; }
    }
    for (int i = 0; i < L->nChips; i++) {
        const Chip& c = L->chips[i];
        if (x >= c.x && x < c.x + c.w && y >= c.y && y < c.y + c.h) {
            if (c.enabled) runVerb(c.verb);
            else { hx::fishTick(0.12f); size_t n = strlen(c.note); note(n && c.note[n - 1] == 'M' ? "TOO FAR - WALK CLOSER" : "%s", c.note); }
            return true;
        }
    }
    int before = L->target;
    targetPick(x, y);
    return L->target >= 0 && (L->target != before || before >= 0);
}

// ------------------------------------------------------------------------------------------------ near people
// Whoever is within a few paces is painted again here, over the world, at the screen's full resolution and in true
// colour, lit by the scene's light, and only where the world still shows them (the renderer stamps their pixels).
static void drawPortraits() {
    const Portrait* P = nullptr;
    int n = renderPortraits(&P);
    if (!n) return;
    float lt[3]; renderPortraitLight(lt);
    static const uint8_t BAY[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
    for (int i = 0; i < n; i++) {
        const Portrait& p = P[i];
        const ActorFrame& fr = *p.fr;
        if (!fr.rgb) continue;
        int X0 = (int)p.x0, Y0 = (int)p.y0, X1 = X0 + (int)ceilf(fr.w * p.k), Y1 = Y0 + (int)ceilf(fr.h * p.k);
        int ya = Y0 < 0 ? 0 : Y0, yb = Y1 >= OH ? OH - 1 : Y1, xa = X0 < 0 ? 0 : X0, xb = X1 >= OW ? OW - 1 : X1;
        for (int Y = ya; Y <= yb; Y++) {
            int fy = (int)((Y - Y0) / p.k);
            if (fy < 0 || fy >= fr.h) continue;
            for (int X = xa; X <= xb; X++) {
                int fx = (int)((X - X0) / p.k);
                if (fx < 0 || fx >= fr.w) continue;
                if (p.flip) fx = fr.w - 1 - fx;
                uint16_t c = fr.rgb[fy * fr.w + fx];
                if (!c) continue;
                if (p.alpha < 1.f && (BAY[(Y & 3) * 4 + (X & 3)] + 0.5f) / 16.f >= p.alpha) continue;
                if (!renderPortraitShows(i, X >> 1, Y >> 1)) continue;
                int r = (int)(((c >> 11) & 31) * 8 * lt[0]), g = (int)(((c >> 5) & 63) * 4 * lt[1]), b = (int)((c & 31) * 8 * lt[2]);
                uint16_t v = rgb565(r > 255 ? 255 : r, g > 255 ? 255 : g, b > 255 ? 255 : b);
                O[Y * OW + X] = v ? v : 0x0821;
            }
        }
        mark(ya, yb);
    }
}

// ------------------------------------------------------------------------------------------------ the frame
void uiDraw(uint16_t* ov, bool allowed) {
    O = ov;
    if (!allowed) { s_owned = false; s_modalUp = false; return; }
    if (!s_owned) { overlayClear(); s_dirty0 = OH; s_dirty1 = -1; s_owned = true; s_sig = 0; }
    bool modal = L->ui == UI_JOURNAL || L->ui == UI_TALK || L->ui == UI_TRADE || L->ui == UI_DREAM;
    // a modal page is only repainted when something on it changes
    uint32_t sig = 0;
    if (modal) {
        sig = hash32((uint32_t)L->ui * 7919u + L->page * 131u + (uint32_t)(L->tradeSel + 1) * 31u);
        sig = h32(sig, (uint32_t)(L->mapCx * 4.f) ^ ((uint32_t)(L->mapCy * 4.f) << 12) ^ (uint32_t)(L->mapScale * 1000.f));
        sig = h32(sig, L->s.glimmer ^ (uint32_t)L->s.equipW << 20 ^ (uint32_t)L->s.equipA << 24 ^ (uint32_t)L->s.draughts[0] << 8 ^ (uint32_t)L->s.equipC << 16);
        sig = h32(sig, hash32((uint32_t)(unsigned char)L->talk.text[0] + (uint32_t)strlen(L->talk.text) * 977u + (uint32_t)(unsigned char)L->talk.text[20] + (uint32_t)L->talk.nOpt * 131u));
        for (int i = 0; i < MAX_QUESTS; i++) sig = h32(sig, (uint32_t)L->s.quests[i].def << 16 ^ (uint32_t)L->s.quests[i].node << 8 ^ L->s.quests[i].have ^ (uint32_t)L->s.quests[i].flags << 24);
        for (int i = 0; i < L->talk.nOpt; i++) if (L->talk.opt[i]) sig = h32(sig, (uint32_t)(unsigned char)L->talk.opt[i][0] * 131u + (uint32_t)strlen(L->talk.opt[i]));
        sig = h32(sig, (uint32_t)L->s.nKnown * 977u + L->s.sflags + (uint32_t)L->spellSel * 31u + (uint32_t)L->dream.picked * 7u + (uint32_t)L->s.rises + (uint32_t)L->s.track * 7919u);
        if (L->ui == UI_TALK || L->ui == UI_TRADE) for (int i = 0; i < 3; i++) sig = h32(sig, L->notes[i].t > 0.f ? (uint32_t)(L->notes[i].t * 8.f) + 1u : 0u);
        if (L->ui == UI_DREAM) sig = h32(sig, (uint32_t)(L->dream.t * 4.f));
        sig = h32(sig, (L->compassOut ? 7u : 0u) + (L->stillFor > 0.6f ? 13u : 0u));
        sig = h32(sig, hash32((uint32_t)(s_bagSel + 1) * 131u + (uint32_t)s_gearOff * 7u + (s_selling ? 977u : 0u) + (uint32_t)L->s.draughts[1] * 31u + s_boughtMask));
        for (int i = 0; i < BAG_N; i++) { const Gear& g = L->s.bag[i]; sig = h32(sig, (uint32_t)g.base | (uint32_t)g.mat << 8 | (uint32_t)g.aff << 16 | (uint32_t)g.seed << 20); }
        if (L->ui == UI_JOURNAL && L->page == PG_MAP) sig = h32(sig, (uint32_t)(L->yaw * 20.f) ^ (uint32_t)(L->s.px * 2.f) ^ (uint32_t)(L->s.py * 2.f) << 8);
        if (L->fade > 0.f) sig = h32(sig, (uint32_t)(L->fade * 100.f));
        if (s_modalUp && sig == s_sig) return;
    }
    // clear what was painted last time
    if (s_dirty1 >= s_dirty0) memset(O + s_dirty0 * OW, 0, (size_t)(s_dirty1 - s_dirty0 + 1) * OW * sizeof(uint16_t));
    s_dirty0 = OH; s_dirty1 = -1;
    switch (L->ui) {
        case UI_JOURNAL: drawJournal(); break;
        case UI_TALK: drawPortraits(); drawTalk(); break;
        case UI_TRADE: drawTrade(); break;
        case UI_DREAM: drawDream(); break;
        default:
            drawPortraits();
            drawVignette(rpgWound());
            drawTarget();
            if (!L->inside) drawCompass();               // indoors the needle only spins
            break;
    }
    if (L->ui != UI_JOURNAL && L->ui != UI_DREAM && L->ui != UI_TRADE) drawNotes();   // the journal and the dream fill the view: notes wait for you (trade says its own)
    drawDark(L->fade);
    s_modalUp = modal;
    s_sig = sig;
    overlayEnable(s_dirty1 >= s_dirty0);
}

}   // namespace rpg

using namespace rpg;

bool rpgTap(int x, int y) { bool r = L ? uiTap(x, y) : false;
#ifdef HOST
    if (getenv("RM_DEBUG")) fprintf(stderr, "rpgTap %d,%d -> %d target %d ui %d combat %d\n", x, y, r, L->target, L->ui, L->combat);
#endif
    return r; }
void rpgTouch(bool down, int x, int y) { if (L) uiTouch(down, x, y); }
bool rpgCapturesTouch() { return L && (L->ui != UI_NONE || L->fadeDir != 0.f); }
void rpgButtonC() {
    if (!L || L->fadeDir != 0.f) return;
    if (L->ui == UI_JOURNAL) { L->ui = UI_NONE; hx::fishTick(0.2f); return; }
    if (L->ui == UI_TALK || L->ui == UI_TRADE || L->ui == UI_DREAM) return;
    L->ui = UI_JOURNAL;
    if (L->page == PG_MAP) { L->mapCx = L->s.px; L->mapCy = L->s.py; }
    hx::fishTick(0.25f);
}
void rpgOpenTrophies() { if (!L) return; L->ui = UI_NONE; overlayClear(); overlayEnable(false); wallOpen(); }
void rpgDrawOverlay(bool allowed) {
    if (!L) return;
    uint16_t* ov = overlayBuffer();
    if (!ov) return;
    uiDraw(ov, allowed);
}

}   // namespace mantis
