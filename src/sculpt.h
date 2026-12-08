#pragma once
// Rogue Mantis: sculpting. A creature is not stuck together from flat shapes; it's one surface.
//
// Every form is a solid with depth: an ellipsoid, or a "round cone" (a limb or a neck: a capsule whose radius and depth
// change along its bone). Within a LAYER the forms melt into each other: each one is a smooth bump of height, and the
// bumps are summed softly (a log-sum-exp "smooth max"), so where a leg meets a shoulder, or a muzzle meets a skull, the
// silhouette fills in with a fillet and the surface flows across the join with no crease. Layers do not melt into each
// other (the far legs stay apart from the near ones; horns stay crisp on the skull); depth decides which is in front.
//
// The result is a height field of the creature's real surface, and its slope gives every pixel the form's true normal,
// which the canvas lights. Nothing is derived from the silhouette: the shape you see is the shape that's lit.
#include "paint.h"
#include "mem.h"
#include <math.h>
#include <string.h>

namespace mantis {
namespace paint {

struct Sculpt {
    enum { MAXP = 128, MAXL = 6 };
    struct P { float ax, ay, az, ar, bx, by, bz, br, rx, ry, zs; uint8_t ell, layer, tag; int mat; };
    P p[MAXP];
    int n;
    float K[MAXL];                  // each layer's melt: lower melts wider; 40+ is a hard join
    void reset() { n = 0; K[0] = 5.f; K[1] = 5.f; K[2] = 9.f; K[3] = 40.f; K[4] = 7.f; K[5] = 6.f; }
    // a limb: from (a) to (b) in figure units, radius ar..br, centre depth az..bz (+ toward you); zs flattens it
    void cap(int layer, int mat, float ax, float ay, float az, float ar, float bx, float by, float bz, float br, float zs = 1.f, int tag = 0) {
        if (n >= MAXP) return;
        P& q = p[n++]; q = P{ax, ay, az, ar, bx, by, bz, br, 0, 0, zs, 0, (uint8_t)layer, (uint8_t)tag, mat};
    }
    void ell(int layer, int mat, float x, float y, float z, float rx, float ry, float rz, int tag = 0) {
        if (n >= MAXP) return;
        P& q = p[n++]; q = P{x, y, z, rz, x, y, z, rz, rx, ry, 1.f, 1, (uint8_t)layer, (uint8_t)tag, mat};
    }
    // tip the whole body over about a pivot (a fall), then let it settle so its lowest point rests on the ground
    void topple(float a, float px, float py, float ground) {
        float lo = -1e9f;
        for (int i = 0; i < n; i++) {
            P& q = p[i];
            float x0 = q.ax - px, y0 = q.ay - py, x1 = q.bx - px, y1 = q.by - py;
            q.ax = px + x0 * cosf(a) - y0 * sinf(a); q.ay = py + x0 * sinf(a) + y0 * cosf(a);
            q.bx = px + x1 * cosf(a) - y1 * sinf(a); q.by = py + x1 * sinf(a) + y1 * cosf(a);
            if (q.ell && fabsf(sinf(a)) > 0.7f) { float t = q.rx; q.rx = q.ry; q.ry = t; }
            float r = q.ell ? q.ry : fmaxf(q.ar, q.br);
            lo = fmaxf(lo, fmaxf(q.ay, q.by) + r);
        }
        float dy = ground - lo;
        for (int i = 0; i < n; i++) { p[i].ay += dy; p[i].by += dy; }
    }
    // slide the whole body sideways so it's centred on x (a fallen body is wider than a standing one)
    float centre(float x) {
        float a = 1e9f, b = -1e9f;
        for (int i = 0; i < n; i++) { const P& q = p[i]; float r = q.ell ? q.rx : fmaxf(q.ar, q.br); a = fminf(a, fminf(q.ax, q.bx) - r); b = fmaxf(b, fmaxf(q.ax, q.bx) + r); }
        float dx = x - (a + b) * 0.5f;
        for (int i = 0; i < n; i++) { p[i].ax += dx; p[i].bx += dx; }
        return dx;
    }
    // carve it into the canvas. tagOut (128 x 128, optional) learns which form's tag won each pixel.
    bool bake(Fig& f, uint8_t* tagOut = nullptr) {
        static int16_t* hb = nullptr; static uint8_t *win = nullptr, *wm = nullptr, *wt = nullptr;
        if (!hb) {
            hb = (int16_t*)memSlow(sizeof(int16_t) * MAXL * 128 * 128);
            win = (uint8_t*)memSlow(128 * 128 * 3);
            if (!hb || !win) { hb = nullptr; return false; }
            wm = win + 128 * 128; wt = wm + 128 * 128;
        }
        const float S = (float)f.S, HQ = 32.f;                      // heights stored at 1/32 raw pixel
        const int16_t NONE = -32768;
        for (int i = 0; i < MAXL * 128 * 128; i++) hb[i] = NONE;
        memset(win, 255, 128 * 128);
        // each form's raw-pixel box (where it can still pull on its neighbours)
        float bx0[MAXP], by0[MAXP], bx1[MAXP], by1[MAXP];
        for (int i = 0; i < n; i++) {
            const P& q = p[i];
            float r = q.ell ? fmaxf(q.rx, q.ry) : fmaxf(q.ar, q.br), m = r * 1.7f + 0.6f;
            bx0[i] = (fminf(q.ax, q.bx) - m) * S; bx1[i] = (fmaxf(q.ax, q.bx) + m) * S;
            by0[i] = (fminf(q.ay, q.by) - m) * S; by1[i] = (fmaxf(q.ay, q.by) + m) * S;
        }
        for (int y = 0; y < f.h; y++)
            for (int x = 0; x < f.w; x++) {
                const float ux = (x + 0.5f) / S - 0.5f, uy = (y + 0.5f) / S - 0.5f;   // figure units, matching Fig's primitives
                float sum[MAXL] = {0}, sz[MAXL] = {0}, sr[MAXL] = {0}, best[MAXL]; int bm[MAXL], bt[MAXL];
                for (int l = 0; l < MAXL; l++) { best[l] = -1e9f; bm[l] = 0; bt[l] = 0; }
                for (int i = 0; i < n; i++) {
                    if (x < bx0[i] || x > bx1[i] || y < by0[i] || y > by1[i]) continue;
                    const P& q = p[i];
                    float v, zc, rz;
                    if (q.ell) {
                        float u = (ux - q.ax) / q.rx, w = (uy - q.ay) / q.ry;
                        v = 1.f - u * u - w * w; zc = q.az; rz = q.ar;
                    } else {
                        float vx = q.bx - q.ax, vy = q.by - q.ay, l2 = vx * vx + vy * vy;
                        float t = l2 > 1e-5f ? ((ux - q.ax) * vx + (uy - q.ay) * vy) / l2 : 0.f; t = t < 0.f ? 0.f : t > 1.f ? 1.f : t;
                        float cx = q.ax + vx * t, cy = q.ay + vy * t, r = q.ar + (q.br - q.ar) * t + 0.15f;
                        float dx = ux - cx, dy = uy - cy;
                        v = 1.f - (dx * dx + dy * dy) / (r * r); zc = q.az + (q.bz - q.az) * t; rz = r * q.zs;
                    }
                    if (v < -2.5f) continue;
                    const int l = q.layer;
                    float e = expf(K[l] * v);
                    sum[l] += e; sz[l] += e * zc; sr[l] += e * rz;
                    if (v > best[l]) { best[l] = v; bm[l] = q.mat; bt[l] = q.tag; }
                }
                float top = -1e9f; int tl = -1;
                for (int l = 0; l < MAXL; l++) {
                    if (sum[l] <= 0.f) continue;
                    float V = logf(sum[l]) / K[l];
                    if (V <= 0.f) continue;
                    float h = sz[l] / sum[l] + (sr[l] / sum[l]) * sqrtf(V);   // blended centre depth + blended depth radius
                    float hp = h * S * HQ; hp = hp < -32000.f ? -32000.f : hp > 32000.f ? 32000.f : hp;
                    hb[l * 16384 + y * 128 + x] = (int16_t)hp;
                    if (h > top) { top = h; tl = l; wm[y * 128 + x] = (uint8_t)bm[l]; wt[y * 128 + x] = (uint8_t)bt[l]; }
                }
                if (tl >= 0) win[y * 128 + x] = (uint8_t)tl;
            }
        // the surface's slope is its normal
        for (int y = 0; y < f.h; y++)
            for (int x = 0; x < f.w; x++) {
                int l = win[y * 128 + x];
                if (l == 255) continue;
                const int16_t* H = hb + l * 16384;
                float h = H[y * 128 + x] / HQ;
                auto at = [&](int xx, int yy, bool& ok) -> float {
                    if (xx < 0 || yy < 0 || xx >= f.w || yy >= f.h || H[yy * 128 + xx] == NONE) { ok = false; return h - 2.5f; }
                    ok = true; return H[yy * 128 + xx] / HQ;
                };
                bool okL, okR, okU, okD;
                float hl = at(x - 1, y, okL), hr = at(x + 1, y, okR), hu = at(x, y - 1, okU), hd = at(x, y + 1, okD);
                float dx = (hr - hl) * 0.5f, dy = (hd - hu) * 0.5f;
                float nx = -dx, ny = -dy, nz = 1.f, len = sqrtf(nx * nx + ny * ny + nz * nz);
                f.rawN(x, y, wm[y * 128 + x], nx / len, ny / len);
                if (tagOut) tagOut[y * 128 + x] = wt[y * 128 + x];
            }
        return true;
    }
};

}   // namespace paint
}   // namespace mantis
