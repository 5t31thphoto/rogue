#include <time.h>
// The parts kit on a sheet: tools/host/snaps/kit_people.ppm (villagers of every role, women and men, young to old, four
// regions), kit_named.ppm (the cast as recipes), kit_props.ppm (furniture and things). Engine palette, 3x.
//   kitsheet [seed]
#include "../../src/actorgen.h"
#include "../../src/kit.h"
#include "../../src/rpg_int.h"
#include <stdio.h>
#include <stdlib.h>
#include <vector>
using namespace mantis;
static const int BAY[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
struct Img { int W, H; std::vector<uint8_t> p; Img(int w, int h, uint8_t bg) : W(w), H(h), p((size_t)w * h * 3, bg) {} };
static void blit(Img& im, const ActorFrame* fr, int ox, int oy, int S) {
    if (!fr) return;
    for (int y = 0; y < fr->h * S; y++)
        for (int x = 0; x < fr->w * S; x++) {
            uint8_t v = fr->px[(y / S) * fr->w + x / S];
            if (v == 255) continue;
            int X = ox + x, Y = oy + y;
            if (X < 0 || Y < 0 || X >= im.W || Y >= im.H) continue;
            const ActorVCol& c = actorVPal()[v];
            float thr = (BAY[((Y / S) & 3) * 4 + ((X / S) & 3)] + 0.5f) / 16.f;
            int k = thr < c.mix / 4.f ? c.b : c.a;
            uint8_t* o = &im.p[((size_t)Y * im.W + X) * 3];
            o[0] = ACTOR_BASE_RGB[k][0]; o[1] = ACTOR_BASE_RGB[k][1]; o[2] = ACTOR_BASE_RGB[k][2];
        }
}
static void blitRGB(Img& im, const ActorFrame* fr, int ox, int oy, int S) {   // the near frame, in true colour
    if (!fr || !fr->rgb) return;
    for (int y = 0; y < fr->h * S; y++)
        for (int x = 0; x < fr->w * S; x++) {
            uint16_t c = fr->rgb[(y / S) * fr->w + x / S];
            if (!c) continue;
            int X = ox + x, Y = oy + y;
            if (X < 0 || Y < 0 || X >= im.W || Y >= im.H) continue;
            uint8_t* o = &im.p[((size_t)Y * im.W + X) * 3];
            o[0] = (uint8_t)(((c >> 11) & 31) * 255 / 31); o[1] = (uint8_t)(((c >> 5) & 63) * 255 / 63); o[2] = (uint8_t)((c & 31) * 255 / 31);
        }
}
static void save(const Img& im, const char* path) { FILE* f = fopen(path, "wb"); if (!f) return; fprintf(f, "P6 %d %d 255\n", im.W, im.H); fwrite(im.p.data(), 1, im.p.size(), f); fclose(f); }

int main(int argc, char** argv) {
    uint32_t base = argc > 1 ? (uint32_t)strtoul(argv[1], 0, 0) : 1u;
    actorsGenerate();
    system("mkdir -p snaps");
    const int S = 3, CW = getenv("FAR") ? 50 * S : 100, CH = getenv("FAR") ? 66 * S : 134;
    // people: 13 roles across, 6 rows (women and men, young, grown, old, regions cycling)
    {
        const int COLS = 13, ROWS = 6;
        Img im(COLS * CW, ROWS * CH, 0);
        for (int y = 0; y < im.H; y++) for (int x = 0; x < im.W; x++) { uint8_t* o = &im.p[((size_t)y * im.W + x) * 3]; o[0] = 62; o[1] = 70; o[2] = 64; }
        static const uint8_t TR[6] = {1, 128, 32, 64, 8, 18};
        for (int row = 0; row < ROWS; row++)
            for (int role = 0; role < COLS; role++) {
                kit::Look w = {base * 7919u + (uint32_t)(row * 31 + role) * 104729u, (uint8_t)role, TR[(row + role) % 6], (uint8_t)(row % 2 == 0 ? 1 : 0),
                               (uint8_t)(row < 2 ? 0 : row < 4 ? 1 : 2), (uint8_t)((role + row) % 4), 0};
                if (role == 11) w.age = 2;
                kit::Recipe r = kit::wardrobe(w);
                if (getenv("FAR")) blit(im, kit::figure(w.seed, r, (row + role) % 5 == 0), role * CW + (CW - 48 * S) / 2, row * CH + CH - 64 * S - 3, S);
                else blitRGB(im, kit::figure(w.seed, r, (row + role) % 5 == 0, true), role * CW + (CW - 96) / 2 + 0, row * CH + CH - 128 - 3, 1);
            }
        save(im, "snaps/kit_people.ppm");
    }
    {
        const int N = kit::NK_N;
        Img im(N * CW / 2 + CW, 2 * CH, 0);
        for (size_t i = 0; i < im.p.size(); i += 3) { im.p[i] = 62; im.p[i + 1] = 70; im.p[i + 2] = 64; }
        for (int k = 0; k < N; k++) for (int a = 0; a < 2; a++) {
            kit::Recipe r = kit::named((uint8_t)k);
            blit(im, kit::figure(0x4E00u + k, r, a == 1), (k % 8) * CW + (CW - 48 * S) / 2, (k / 8) * CH + CH - 64 * S - 3 + 0 * a, S);
            if (a == 0) continue;
        }
        save(im, "snaps/kit_named.ppm");
    }
    {
        const int COLS = 7;
        int rows = (kit::PR_N + COLS - 1) / COLS;
        Img im(COLS * 70 * S, rows * 70 * S, 0);
        for (size_t i = 0; i < im.p.size(); i += 3) { im.p[i] = 52; im.p[i + 1] = 42; im.p[i + 2] = 40; }
        for (int k = 0; k < kit::PR_N; k++) {
            const ActorFrame* fr = kit::prop((uint8_t)k, base * 31u + k);
            if (fr) blit(im, fr, (k % COLS) * 70 * S + (70 * S - fr->w * S) / 2, (k / COLS) * 70 * S + 68 * S - fr->h * S, S);
        }
        save(im, "snaps/kit_props.ppm");
    }
    {   // the near frames: eight people at the size you'd meet them
        const int N = 8, S2 = 3;
        Img im(N * 100 * S2, 130 * S2, 0);
        for (size_t i = 0; i < im.p.size(); i += 3) { im.p[i] = 62; im.p[i + 1] = 70; im.p[i + 2] = 64; }
        static const uint8_t ROLE[8] = {10, 0, 3, 5, 2, 6, 8, 11};
        for (int k = 0; k < N; k++) {
            kit::Look w = {base * 977u + (uint32_t)k * 7919u, ROLE[k], (uint8_t)(k & 1 ? 128 : 1), (uint8_t)(k < 4 ? 1 : 0), (uint8_t)(k == 7 ? 2 : k == 0 || k == 4 ? 0 : 1), (uint8_t)(k % 4), 0};
            kit::Recipe r = kit::wardrobe(w);
            blit(im, kit::figure(w.seed, r, false, true), k * 100 * S2 + 2 * S2, 1 * S2, S2);
        }
        save(im, "snaps/kit_near.ppm");
    }
    if (getenv("PWALK")) {   // people: every view, standing and the eight of a walk
        int nk = atoi(getenv("PWALK")); if (nk < 1) nk = 4;
        for (int k = 0; k < nk; k++) {
            kit::Look w = {base * 7919u + (uint32_t)k * 104729u, (uint8_t)(k * 3 % 16), (uint8_t)(1u << (k % 8)), (uint8_t)((k + 1) & 1), 1, (uint8_t)(k % 4), 0};
            kit::Recipe r = kit::wardrobe(w);
            for (int view = 0; view < 5; view++)
                for (int pose = 0; pose < 11; pose++) {
                    Img im(100, 132, 0);
                    for (size_t i = 0; i < im.p.size(); i += 3) { im.p[i] = 62; im.p[i + 1] = 70; im.p[i + 2] = 64; }
                    blitRGB(im, kit::figure(w.seed, r, kit::frameOf((uint8_t)view, (uint8_t)pose), true), 2, 2, 1);
                    char path[64]; snprintf(path, sizeof path, "snaps/pw_%d_%d_%d.ppm", k, view, pose); save(im, path);
                }
        }
        printf("people frames in snaps/\n");
        return 0;
    }
    if (getenv("TIMEIT")) {   // what a frame costs to paint
        mantis::rpg::bestiaryRoll(base * 0x9E3779B1u + 7u);
        clock_t t0 = clock(); int n = 0;
        for (int sp = 0; sp < 48; sp++) for (int fi = 0; fi < 4; fi++) { mantis::rpg::beastFrameA(sp, mantis::rpg::CL_WALK, (uint8_t)fi, true, true); mantis::rpg::beastFrameA(sp, mantis::rpg::CL_WALK, (uint8_t)fi, false, true); n += 2; }
        printf("paint (rig + sculpt + light): %d frames, %.3f ms each\n", n, (clock() - t0) * 1000.0 / CLOCKS_PER_SEC / n);
        {   // draw an already-painted frame: a scaled, transparent blit into the 160x120 world buffer, like the renderer does
            static uint8_t fb[160 * 120];
            const ActorFrame* fr = mantis::rpg::beastFrameA(1, mantis::rpg::CL_WALK, 1, false, true);
            int reps = 200000; volatile uint32_t sink = 0; clock_t t1 = clock();
            for (int r = 0; r < reps; r++) {
                int dw = 30 + (r & 15), dh = dw * fr->h / fr->w, x0 = 40 + (r & 7), y0 = 50;
                for (int y = 0; y < dh; y++) { int sy = y * fr->h / dh; const uint8_t* row = fr->px + sy * fr->w;
                    for (int x = 0; x < dw; x++) { uint8_t c = row[x * fr->w / dw]; if (c) fb[(y0 + y) * 160 + x0 + x] = c; } }
                sink += fb[r % (160 * 120)];
            }
            printf("blit a painted frame (~38x28 px on screen): %.4f ms each\n", (clock() - t1) * 1000.0 / CLOCKS_PER_SEC / reps);
        }
        return 0;
    }
    if (getenv("ANIM")) {   // every clip of a few species, frame by frame (for the animation previews)
        mantis::rpg::bestiaryRoll(base * 0x9E3779B1u + 7u);
        const char* list = getenv("ANIM");
        int sps[16], ns = 0;
        for (const char* c = list; *c && ns < 16; ) { sps[ns++] = atoi(c); while (*c && *c != ',') c++; if (*c == ',') c++; }
        for (int k = 0; k < ns; k++)
            for (int clip = 0; clip < mantis::rpg::CL_N; clip++)
                for (int fi = 0; fi < mantis::rpg::clipFrames((uint8_t)clip); fi++) {
                    const ActorFrame* fr = mantis::rpg::beastFrameA(sps[k], (uint8_t)clip, (uint8_t)fi, true, true);
                    Img im(136, 136, 0);
                    for (size_t i = 0; i < im.p.size(); i += 3) { im.p[i] = 62; im.p[i + 1] = 70; im.p[i + 2] = 64; }
                    if (fr) blitRGB(im, fr, (136 - fr->w) / 2, 136 - fr->h - 2, 1);
                    char path[64]; snprintf(path, sizeof path, "snaps/anim_%d_%d_%d.ppm", sps[k], clip, fi);
                    save(im, path);
                }
        printf("anim frames in snaps/\n");
        return 0;
    }
    {   // this world's bestiary: 8 lands x 6 niches, near frames in true colour
        mantis::rpg::bestiaryRoll(base * 0x9E3779B1u + 7u);
        const int CWB = 136, CHB = 136;
        Img im(6 * CWB, 8 * CHB, 0);
        for (size_t i = 0; i < im.p.size(); i += 3) { im.p[i] = 62; im.p[i + 1] = 70; im.p[i + 2] = 64; }
        for (int sp = 0; sp < 48; sp++) {
            const ActorFrame* fr = mantis::rpg::beastFrame(sp, getenv("BACT") != nullptr, getenv("BFAR") == nullptr);
            if (fr) { int z = getenv("BFAR") ? 2 : 1; if (z == 2) blit(im, fr, (sp % 6) * CWB + (CWB - fr->w * z) / 2, (sp / 6) * CHB + CHB - fr->h * z - 2, z); else blitRGB(im, fr, (sp % 6) * CWB + (CWB - fr->w * z) / 2, (sp / 6) * CHB + CHB - fr->h * z - 2, z); }
            printf("%-20s %s\n", mantis::rpg::speciesName(sp), sp % 6 == 5 ? "\n" : "");
        }
        save(im, "snaps/bestiary.ppm");
    }
    printf("kit sheets in snaps/\n");
    return 0;
}
