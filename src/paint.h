#pragma once
// Rogue Mantis: the painter's canvas. Shared by the cast (actorgen.cpp), the parts kit (kit.cpp) and its props.
//
// A Canvas is a grid of material indices; each material is three tones (shadow, body, light). bake() lights it the way
// the reference wizard sheet is lit (rim light upper-left, core shadow right and below, a selective dark outline
// against empty space) and matches every pixel to the nearest "virtual colour" the engine can show (actorgen.h).
#include <stdint.h>
#include <string.h>
#include <math.h>
#include "actorgen.h"
namespace mantis {
namespace paint {

struct RGB { uint8_t r, g, b; };
struct Mat { RGB t[3]; uint8_t n; bool flat; bool detail; bool soft; bool merge; };   // merge: lit like any form, but shades into its neighbours with no seam (a pale belly, a dark saddle, stripes)   // soft: outlined in its own shadow (skin), not near-black   // detail: painted on a form without breaking it (an eye, a lip, a glint)
inline RGB T(RGB c, float k) { auto f = [&](uint8_t v) { float x = v * k; return (uint8_t)(x > 255.f ? 255 : x < 0.f ? 0 : x); }; return {f(c.r), f(c.g), f(c.b)}; }
inline Mat tones(uint8_t r, uint8_t g, uint8_t b) { RGB c = {r, g, b}; Mat m; m.t[0] = T(c, 0.62f); m.t[1] = c; m.t[2] = T(c, 1.25f); m.n = 3; m.flat = false; m.detail = false; m.soft = false; m.merge = false; return m; }
inline Mat tones3(RGB d, RGB c, RGB l) { Mat m; m.t[0] = d; m.t[1] = c; m.t[2] = l; m.n = 3; m.flat = false; m.detail = false; m.soft = false; m.merge = false; return m; }
inline Mat solid(uint8_t r, uint8_t g, uint8_t b) { Mat m; m.t[0] = m.t[1] = m.t[2] = {r, g, b}; m.n = 1; m.flat = true; m.detail = false; m.soft = false; m.merge = false; return m; }
inline Mat detail(uint8_t r, uint8_t g, uint8_t b) { Mat m = solid(r, g, b); m.detail = true; return m; }
inline Mat merged(Mat m) { m.merge = true; return m; }

// A canvas painted in "figure units" (a person is 48 x 64 of them) at a scale S: 1 for the far frame, 2 for the near
// one. Every primitive scales, so a recipe paints the same figure at either size; and hpx() places a single raw pixel at
// a half-unit, which is how the near frame's faces, strands and stitches get drawn where the far frame has no room.
struct Fig {
    int w, h;                      // raw pixels
    int S;                         // raw pixels per figure unit
    uint8_t m[128 * 128];          // 0 empty, else material + 1
    int8_t nx[128 * 128], ny[128 * 128];   // the form's surface normal where it was painted (x, y scaled by 127; z implied); 0,0 facing you
    Mat mats[48];
    int nm;
    RGB outline;
    int16_t* zb; int16_t zcur;     // when zb is set, every shape is depth-tested at zcur (a limb drawn at its depth)
    bool mute;                     // nothing is put down (a staged frame re-running its drawing past a part already made)
    void init(int W, int H, int scale = 1) { S = scale; w = W * scale; h = H * scale; const size_t used = (size_t)(h < 128 ? h : 128) * 128; memset(m, 0, used); memset(nx, 0, used); memset(ny, 0, used); nm = 0; outline = {14, 10, 22}; zb = nullptr; zcur = 0; mute = false; }
    int mat(const Mat& x) {                                   // the same material twice is one material
        for (int i = 0; i < nm; i++) if (!memcmp(&mats[i], &x, sizeof x)) return i + 1;
        if (nm >= 48) return nm;
        mats[nm] = x; return ++nm;
    }
    // every shape writes what it is: its material, and (unless it's a detail painted on a form) the form's normal
    void rawN(int ix, int iy, int k, float fx, float fy) {
        if (mute || ix < 0 || ix >= w || iy < 0 || iy >= h) return;
        if (zb) { int16_t& z = zb[iy * 128 + ix]; if (zcur < z) return; z = zcur; }
        m[iy * 128 + ix] = (uint8_t)k;
        if (k && mats[k - 1].detail) return;
        nx[iy * 128 + ix] = (int8_t)(fx < -1.f ? -127 : fx > 1.f ? 127 : fx * 127.f); ny[iy * 128 + ix] = (int8_t)(fy < -1.f ? -127 : fy > 1.f ? 127 : fy * 127.f);
    }
    void raw(int ix, int iy, int k) { rawN(ix, iy, k, 0.f, 0.f); }
    void px(float x, float y, int k) {                       // a figure unit: an S x S block
        int ix = (int)floorf(x + 0.5f) * S, iy = (int)floorf(y + 0.5f) * S;
        for (int j = 0; j < S; j++) for (int i = 0; i < S; i++) raw(ix + i, iy + j, k);
    }
    void hpx(float x, float y, int k) { raw((int)floorf(x * S + 0.5f), (int)floorf(y * S + 0.5f), k); }   // one raw pixel, placed to the half-unit
    void rect(float x0, float y0, float x1, float y1, int k) {
        int ax = (int)x0 * S, ay = (int)y0 * S, bx = ((int)x1 + 1) * S - 1, by = ((int)y1 + 1) * S - 1;
        for (int y = ay; y <= by; y++) for (int x = ax; x <= bx; x++) raw(x, y, k);
    }
    void ellipse(float cx, float cy, float rx, float ry, int k) {
        float Cx = (cx + 0.5f) * S - 0.5f, Cy = (cy + 0.5f) * S - 0.5f, Rx = (rx + 0.35f) * S, Ry = (ry + 0.35f) * S;
        for (int y = (int)(Cy - Ry - 1); y <= (int)(Cy + Ry + 1); y++)
            for (int x = (int)(Cx - Rx - 1); x <= (int)(Cx + Rx + 1); x++) {
                float u = (x - Cx) / Rx, v = (y - Cy) / Ry;
                if (u * u + v * v <= 1.f) rawN(x, y, k, u * 0.95f, v * 0.95f);
            }
    }
    void poly(const float* p, int n, int k) {           // p: x0,y0,x1,y1,... in figure units; scanline even-odd fill
        float q[32]; if (n > 16) n = 16;
        for (int i = 0; i < n; i++) { q[i * 2] = (p[i * 2] + 0.5f) * S - 0.5f; q[i * 2 + 1] = (p[i * 2 + 1] + 0.5f) * S - 0.5f; }
        float ymin = 1e9f, ymax = -1e9f;
        for (int i = 0; i < n; i++) { ymin = fminf(ymin, q[i * 2 + 1]); ymax = fmaxf(ymax, q[i * 2 + 1]); }
        for (int y = (int)ymin; y <= (int)ymax; y++) {
            float yc = y + 0.5f, xs[16]; int nx = 0;
            for (int i = 0; i < n && nx < 16; i++) {
                float x0 = q[i * 2], y0 = q[i * 2 + 1], x1 = q[((i + 1) % n) * 2], y1 = q[((i + 1) % n) * 2 + 1];
                if ((y0 <= yc && yc < y1) || (y1 <= yc && yc < y0)) xs[nx++] = x0 + (yc - y0) * (x1 - x0) / (y1 - y0);
            }
            for (int a = 0; a < nx; a++) for (int b = a + 1; b < nx; b++) if (xs[b] < xs[a]) { float t = xs[a]; xs[a] = xs[b]; xs[b] = t; }
            for (int a = 0; a + 1 < nx; a += 2) {
                int xa = (int)floorf(xs[a] + 0.5f), xb = (int)floorf(xs[a + 1] + 0.5f);
                float mid = (xa + xb - 1) * 0.5f, hw = fmaxf(1.f, (xb - xa) * 0.5f);
                float vy = ymax > ymin ? ((float)y - ymin) / (ymax - ymin) : 0.5f;
                for (int x = xa; x < xb; x++) rawN(x, y, k, (x - mid) / hw * 0.9f, vy < 0.12f ? -0.5f + vy * 3.f : vy * 0.15f);
            }
        }
    }
    void line(float x0, float y0, float x1, float y1, int k, int wd = 1) {
        float X0 = (x0 + 0.5f) * S - 0.5f, Y0 = (y0 + 0.5f) * S - 0.5f, X1 = (x1 + 0.5f) * S - 0.5f, Y1 = (y1 + 0.5f) * S - 0.5f;
        int W = wd * S;
        int n = (int)(fmaxf(fabsf(X1 - X0), fabsf(Y1 - Y0)) * 2.f) + 1;
        for (int i = 0; i <= n; i++) {
            float t = (float)i / n, x = X0 + (X1 - X0) * t, y = Y0 + (Y1 - Y0) * t;
            for (int q = 0; q < W; q++) raw((int)floorf(x + q - (W - 1) / 2.f + 0.5f), (int)floorf(y + 0.5f), k);
        }
    }
    void capsule(float x0, float y0, float x1, float y1, float r0, float r1, int k) {   // a limb: round, tapering, along its bone
        float X0 = (x0 + 0.5f) * S - 0.5f, Y0 = (y0 + 0.5f) * S - 0.5f, X1 = (x1 + 0.5f) * S - 0.5f, Y1 = (y1 + 0.5f) * S - 0.5f;
        float R0 = (r0 + 0.3f) * S, R1 = (r1 + 0.3f) * S, rm = R0 > R1 ? R0 : R1;
        float vx = X1 - X0, vy = Y1 - Y0, l2 = vx * vx + vy * vy;
        int xa = (int)(fminf(X0, X1) - rm - 1), xb = (int)(fmaxf(X0, X1) + rm + 1), ya = (int)(fminf(Y0, Y1) - rm - 1), yb = (int)(fmaxf(Y0, Y1) + rm + 1);
        for (int y = ya; y <= yb; y++)
            for (int x = xa; x <= xb; x++) {
                float t = l2 > 1e-4f ? ((x - X0) * vx + (y - Y0) * vy) / l2 : 0.f; t = t < 0.f ? 0.f : t > 1.f ? 1.f : t;
                float px = X0 + vx * t, py = Y0 + vy * t, ddx = x - px, ddy = y - py, r = R0 + (R1 - R0) * t;
                float d2 = ddx * ddx + ddy * ddy;
                if (d2 <= r * r) rawN(x, y, k, ddx / r * 0.95f, ddy / r * 0.95f);
            }
    }
    void hline(float x0, float y0, float x1, float y1, int k) {   // a hair-thin line in raw pixels (the near frame's strokes)
        float X0 = x0 * S, Y0 = y0 * S, X1 = x1 * S, Y1 = y1 * S;
        int n = (int)(fmaxf(fabsf(X1 - X0), fabsf(Y1 - Y0))) + 1;
        for (int i = 0; i <= n; i++) { float t = (float)i / n; raw((int)floorf(X0 + (X1 - X0) * t + 0.5f), (int)floorf(Y0 + (Y1 - Y0) * t + 0.5f), k); }
    }
    int at(int x, int y) const { return (x >= 0 && x < w && y >= 0 && y < h) ? m[y * 128 + x] : 0; }
    int atU(float x, float y) const { return at((int)floorf(x * S + 0.5f), (int)floorf(y * S + 0.5f)); }   // what's at a figure-unit point
};
typedef Fig Canvas;

bool   ready();                                        // the colour matcher and palette are up
Fig*   canvas();                                       // the shared scratch canvas (PSRAM)
int    bakeRows(const Fig& f, uint8_t* buf, uint16_t* rgb, int y0, int y1, int maxNew);   // a band of rows of the same bake; returns the row it got to
bool   bakeTo(const Fig& f, float ppm, ActorFrame& out, uint8_t* buf, uint16_t* rgb = nullptr);   // rgb: also keep the true colours   // buf: f.w*f.h bytes; out points at it
uint8_t vcol(int r, int g, int b);

}   // namespace paint
}   // namespace mantis
