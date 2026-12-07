// The painted cast on one sheet: tools/host/snaps/actors.ppm (render.py / mg2png turn it into a PNG).
// Optional: actorsheet <pack.rma> to preview a pack over the painted frames. Also writes every frame as its own
// PPM into tools/art/cast/ (the forge packs edited PNGs of these back into an SD pack).
#include "../../src/actorgen.h"
#include <stdio.h>
#include <stdlib.h>
#include <vector>
using namespace mantis;
static const int BAY[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
static void rgbOf(uint8_t v, int x, int y, int S, uint8_t* o) {
    const ActorVCol& c = actorVPal()[v];
    float thr = (BAY[((y / S) & 3) * 4 + ((x / S) & 3)] + 0.5f) / 16.f;
    int k = thr < c.mix / 4.f ? c.b : c.a;
    o[0] = ACTOR_BASE_RGB[k][0]; o[1] = ACTOR_BASE_RGB[k][1]; o[2] = ACTOR_BASE_RGB[k][2];
}
int main(int argc, char** argv) {
    actorsGenerate();
    if (argc > 1) {
        FILE* f = fopen(argv[1], "rb");
        if (f) { std::vector<uint8_t> b(1 << 20); int n = (int)fread(b.data(), 1, b.size(), f); fclose(f); printf("pack: %s\n", actorsLoadPack(b.data(), n) ? "loaded" : "rejected"); }
    }
    const int S = 4, CW = 64 * S, CH = 66 * S, COLS = 8;
    int rows = (AFR_N + COLS - 1) / COLS, W = COLS * CW, H = rows * CH;
    std::vector<uint8_t> img((size_t)W * H * 3);
    for (size_t i = 0; i < img.size(); i += 3) { img[i] = 58; img[i + 1] = 64; img[i + 2] = 60; }
    system("mkdir -p ../art/cast");
    for (int id = 0; id < AFR_N; id++) {
        const ActorFrame& fr = actorFrame(id);
        int ox = (id % COLS) * CW + (CW - fr.w * S) / 2, oy = (id / COLS) * CH + (CH - fr.h * S) - 6;
        for (int y = 0; y < fr.h * S; y++)
            for (int x = 0; x < fr.w * S; x++) {
                uint8_t v = fr.px[(y / S) * fr.w + x / S];
                if (v == 255) continue;
                rgbOf(v, x, y, S, &img[((size_t)(oy + y) * W + ox + x) * 3]);
            }
        char p[64]; snprintf(p, sizeof p, "../art/cast/%02d.ppm", id);
        FILE* o = fopen(p, "wb");
        if (o) {   // 1:1, magenta = clear
            fprintf(o, "P6 %d %d 255\n", fr.w, fr.h);
            for (int y = 0; y < fr.h; y++) for (int x = 0; x < fr.w; x++) { uint8_t v = fr.px[y * fr.w + x], c[3] = {255, 0, 255}; if (v != 255) rgbOf(v, x, y, 1, c); fwrite(c, 1, 3, o); }
            fclose(o);
        }
    }
    system("mkdir -p snaps");
    FILE* o = fopen("snaps/actors.ppm", "wb");
    fprintf(o, "P6 %d %d 255\n", W, H); fwrite(img.data(), 1, img.size(), o); fclose(o);
    printf("cast: %d frames, %d virtual colours\n", AFR_N, actorVPalCount());
    return 0;
}
