// Rogue Mantis drawing, included into render.cpp so it shares the renderer's palette ramps, dithering, lighting and
// projection: everything here paints palette indices into the same 160x120 frame the world uses, so it lights, fogs
// and turns to night with everything else. No second draw system.
//
//   roads           world-space footpaths and roads: laid along a seeded meander, then bent around the trees and rocks
//                   actually standing in the near field (they spawn first; the road routes, it never clears them)
//   site pieces     cottages, longhouses, inns and barns; hearth fires; standing stones; fences; wells; crop rows;
//                   mine adits; cave mouths
//   actors          the painted cast (actorgen.*), depth-sorted with trees and critters
//   shots, shade    sling stones, arrows, moth bolts, foe dust; your dropped glimmer

// ------------------------------------------------------------------------------------------------ projection
bool renderProject(float relX, float relY, float heightM, float& sx, float& by, float& ty) {
    float ex = relX - g_camX, ey = relY - g_camY;
    float rng = sqrtf(ex * ex + ey * ey);
    if (rng < 0.5f) return false;
    float rel = wrapPi(atan2f(ey, ex) - g_yaw);
    if (fabsf(rel) > FOV * 0.5f + 0.15f) return false;
    sx = W * 0.5f + rel * PXR;
    by = HOR + ZK / rng;
    ty = by - heightM * PXR / rng;
    return true;
}

// ------------------------------------------------------------------------------------------------ roads
struct RoadPoly { float ax, ay, bx, by; int n; bool used; uint32_t age; float x[97], y[97], hw[97]; };
static RoadPoly* s_roads = nullptr;
static uint32_t s_roadClock = 0;
static constexpr int ROAD_CACHE = 4;

// the long shape of a road, in absolute metres: a seeded meander that leans away from dense forest and rock fields
static const RoadPoly& roadShape(float ax, float ay, float bx, float by, float baseHalf) {
    if (!s_roads) s_roads = (RoadPoly*)allocScratch(sizeof(RoadPoly) * ROAD_CACHE);
    s_roadClock++;
    int lru = 0;
    for (int i = 0; i < ROAD_CACHE; i++) {
        RoadPoly& r = s_roads[i];
        if (r.used && r.ax == ax && r.ay == ay && r.bx == bx && r.by == by) { r.age = s_roadClock; return r; }
        if (!r.used || r.age < s_roads[lru].age) lru = i;
    }
    RoadPoly& r = s_roads[lru];
    r.used = true; r.age = s_roadClock; r.ax = ax; r.ay = ay; r.bx = bx; r.by = by;
    float dx = bx - ax, dy = by - ay, len = sqrtf(dx * dx + dy * dy);
    int n = (int)(len / 3.f);
    if (n < 4) n = 4;
    if (n > 96) n = 96;
    r.n = n;
    float ux = len > 0.01f ? dx / len : 1.f, uy = len > 0.01f ? dy / len : 0.f, px_ = -uy, py_ = ux;
    uint32_t salt = worldSeed() ^ hash32((uint32_t)(ax * 7.f) * 2654435761u ^ (uint32_t)(by * 13.f));
    float lat = 0.f;
    auto dens = [&](float wx, float wy) {
        float ang = atan2f(wy, wx), D = sqrtf(wx * wx + wy * wy);
        float rr = fbmP(angU(ang, 5), D * 0.015f, 5, 2, 0x50C4u);
        return forestField(ang, D) * 0.75f + clampf((rr - 0.38f) * 3.f, 0.f, 1.f) * 0.55f;
    };
    float amp = fminf(14.f, len * 0.08f);
    for (int i = 0; i <= n; i++) {
        float t = (float)i / n, ease = sinf(t * PI_F);
        float n1 = vnoiseP(t * 1.7f, 0.11f, 8, salt) * 2.f - 1.f;
        float n2 = vnoiseP(t * 4.3f * (len / 160.f + 0.5f), 0.33f, 16, salt ^ 0x55u) * 2.f - 1.f;
        float want = ease * amp * (0.62f * n1 + 0.38f * n2);
        float cxw = ax + dx * t + lat * px_, cyw = ay + dy * t + lat * py_;
        float dC = dens(cxw, cyw), dL = dens(cxw - 5.f * px_, cyw - 5.f * py_), dR = dens(cxw + 5.f * px_, cyw + 5.f * py_);
        if (dC > 0.3f) want += (dL < dR ? -1.f : 1.f) * 4.f * (dC - fminf(dL, dR));
        lat += (want - lat) * 0.35f;
        float lim = 4.f + amp * 1.2f * ease;
        lat = clampf(lat, -lim, lim);
        r.x[i] = ax + dx * t + lat * px_;
        r.y[i] = ay + dy * t + lat * py_;
        r.hw[i] = baseHalf * (0.85f + 0.35f * vnoiseP(t * 5.5f, 0.9f, 12, salt ^ 0xABu));
    }
    return r;
}

// the near stretch of a road, bent around whatever is standing in the way. Kept in absolute metres and re-routed twice
// a second (and whenever the roads change): between times it just rides along with the world as you walk.
static constexpr int NEAR_PTS = 48, MAX_DRAWN = 3;
struct NearRoad { int n; float x[NEAR_PTS], y[NEAR_PTS], hw[NEAR_PTS]; float key[4]; };
static void routeNear(const RoadPoly& r, float px, float py, NearRoad& out) {
    out.n = 0;
    int i0 = -1, i1 = -1;
    for (int i = 0; i <= r.n; i++) {
        float ex = r.x[i] - px, ey = r.y[i] - py;
        if (ex * ex + ey * ey < 54.f * 54.f) { if (i0 < 0) i0 = i; i1 = i; }
    }
    if (i0 < 0) return;
    if (i0 > 0) i0--;
    if (i1 < r.n) i1++;
    int n = 0;                                               // resample at ~1.5 m so bends around trunks are smooth
    for (int i = i0; i < i1 && n < NEAR_PTS - 1; i++)
        for (int k = 0; k < 2 && n < NEAR_PTS - 1; k++) {
            float t = k * 0.5f;
            out.x[n] = r.x[i] + (r.x[i + 1] - r.x[i]) * t - px;
            out.y[n] = r.y[i] + (r.y[i + 1] - r.y[i]) * t - py;
            out.hw[n] = r.hw[i] + (r.hw[i + 1] - r.hw[i]) * t;
            n++;
        }
    out.x[n] = r.x[i1] - px; out.y[n] = r.y[i1] - py; out.hw[n] = r.hw[i1]; n++;
    out.n = n;
    // what stands near the line (solid things only; the near field is relative to you, like these points)
    static uint16_t* near = nullptr;
    if (!near) near = (uint16_t*)allocScratch(sizeof(uint16_t) * FIELD_N);
    if (!near) return;
    int nn = 0;
    const FieldObj* o = fieldObjects();
    for (int k = 0; k < FIELD_N; k++) if (o[k].solid && !o[k].wet && o[k].type != OBJ_NONE) near[nn++] = (uint16_t)k;
    bool pinEnd0 = i0 == 0, pinEnd1 = i1 == r.n;         // the ends meet their places: they don't move
    for (int pass = 0; pass < 3; pass++) {
        for (int i = 0; i < n; i++) {
            if ((pinEnd0 && i == 0) || (pinEnd1 && i == n - 1)) continue;
            int a = i > 0 ? i - 1 : i, b = i < n - 1 ? i + 1 : i;
            float tx = out.x[b] - out.x[a], ty = out.y[b] - out.y[a], tl = sqrtf(tx * tx + ty * ty);
            if (tl < 1e-3f) continue;
            float nx = -ty / tl, ny = tx / tl;
            for (int j = 0; j < nn; j++) {
                const FieldObj& q = o[near[j]];
                float ddx = out.x[i] - q.x, ddy = out.y[i] - q.y;
                float need = q.radius + out.hw[i] + 0.35f;
                if (fabsf(ddx) > need || fabsf(ddy) > need) continue;
                if (ddx * ddx + ddy * ddy >= need * need) continue;
                float side = ddx * nx + ddy * ny;            // push toward the side the road is on already
                float sgn = side >= 0.f ? 1.f : -1.f;
                float along = ddx * (tx / tl) + ddy * (ty / tl);
                float lat = sqrtf(fmaxf(need * need - along * along, 0.f));
                float push = lat - fabsf(side);
                if (push > 0.f) { out.x[i] += nx * sgn * push; out.y[i] += ny * sgn * push; }
            }
        }
        if (pass < 2)                                        // relax: a footpath bends, it doesn't kink
            for (int i = 1; i < n - 1; i++) {
                out.x[i] = out.x[i] * 0.6f + (out.x[i - 1] + out.x[i + 1]) * 0.2f;
                out.y[i] = out.y[i] * 0.6f + (out.y[i - 1] + out.y[i + 1]) * 0.2f;
            }
    }
    for (int i = 0; i < n; i++) { out.x[i] += px; out.y[i] += py; }   // keep it in world metres
}

static NearRoad* s_near = nullptr;
static int s_nearN = 0;
static float s_routeT = -9.f;
static void drawRoads() {
    float ab[4 * 6], ppx, ppy, hw0[6];
    int nr = rpgRoadsNear(ab, 6, ppx, ppy, hw0);
    if (nr > MAX_DRAWN) nr = MAX_DRAWN;                      // the nearest three are all you can see at once
    if (!nr) { s_nearN = 0; return; }
    if (!s_near) s_near = (NearRoad*)allocScratch(sizeof(NearRoad) * MAX_DRAWN);
    if (!s_near) return;
    bool changed = nr != s_nearN;
    for (int k = 0; k < nr && !changed; k++) for (int q = 0; q < 4; q++) if (s_near[k].key[q] != ab[k * 4 + q]) changed = true;
    if (changed || g_t - s_routeT > 0.5f || g_t < s_routeT) {
        for (int k = 0; k < nr; k++) {
            routeNear(roadShape(ab[k * 4], ab[k * 4 + 1], ab[k * 4 + 2], ab[k * 4 + 3], hw0[k]), ppx, ppy, s_near[k]);
            for (int q = 0; q < 4; q++) s_near[k].key[q] = ab[k * 4 + q];
        }
        s_nearN = nr; s_routeT = g_t;
    }
    // per row: only the segments whose distance from the eye can reach that row's depth
    struct SegRef { float ax, ay, vx, vy, h0, h1; };
    SegRef cand[64];
    float ox = ppx + g_camX, oy = ppy + g_camY;              // the eye, in world metres
    for (int by = HOR + 1; by < H; by++) {
        float z = ZK / (by - HOR + 0.5f);
        if (z < 0.9f || z > 50.f) continue;
        int nc = 0;
        for (int k = 0; k < s_nearN; k++) {
            const NearRoad& R = s_near[k];
            for (int i = 0; i + 1 < R.n && nc < 64; i++) {
                float ax = R.x[i] - ox, ay = R.y[i] - oy, bx = R.x[i + 1] - ox, byy = R.y[i + 1] - oy;
                float da = sqrtf(ax * ax + ay * ay), db = sqrtf(bx * bx + byy * byy);
                float hm = fmaxf(R.hw[i], R.hw[i + 1]) + 1.6f;   // (1.6: half a resampled step)
                if (z < fminf(da, db) - hm || z > fmaxf(da, db) + hm) continue;
                cand[nc++] = {ax, ay, bx - ax, byy - ay, R.hw[i], R.hw[i + 1]};
            }
        }
        if (!nc) continue;
        float fadeA = z < 22.f ? 1.f : clampf(1.f - (z - 22.f) / 30.f, 0.25f, 1.f);
        int depth = z < 6.f ? 0 : z < 14.f ? 1 : 2;      // farther: darker, quieter detail
        for (int x = 0; x < W; x++) {
            uint8_t p = fb[by * W + x];
            const bool water = isWater(p);
            if (!isGround(p) && !water) continue;
            float a = g_yaw + ((x + 0.5f) - W * 0.5f) / (float)PXR;
            float wx = z * cosf(a), wy = z * sinf(a);
            float best = 1e9f, bh = 1.f, bvx = 1.f, bvy = 0.f;
            for (int c = 0; c < nc; c++) {
                const SegRef& S2 = cand[c];
                float ddx = wx - S2.ax, ddy = wy - S2.ay;
                float l2 = S2.vx * S2.vx + S2.vy * S2.vy;
                float t = l2 > 1e-6f ? clampf((ddx * S2.vx + ddy * S2.vy) / l2, 0.f, 1.f) : 0.f;
                float qx = ddx - S2.vx * t, qy = ddy - S2.vy * t, d2 = qx * qx + qy * qy;
                if (d2 < best) { best = d2; bh = S2.h0 + (S2.h1 - S2.h0) * t; bvx = S2.vx; bvy = S2.vy; }
            }
            if (water) {                                     // the way meets water: a plank bridge carries it over
                const float dh = rpgDeckHalf(bh);
                if (best > dh * dh) continue;
                if (!rpgDeckAt(wx + ox, wy + oy, 0.3f)) continue;               // (wide water: only the docks)
                if (fadeA < 1.f && dith(x, by) > fadeA) continue;
                const float vl = sqrtf(bvx * bvx + bvy * bvy) + 1e-6f;
                const float along = ((wx + ox) * bvx + (wy + oy) * bvy) / vl;           // metres along the way, fixed in the world
                const float side = sqrtf(best) / dh;                                  // 0 at the middle, 1 at the rail
                const float plank = along * 4.f;                                      // planks a hand's breadth wide
                const int pk = (int)floorf(plank);
                uint8_t c;
                if (side > 0.86f) c = (uint8_t)(R_BARK + 1 + (depth == 0 && (((int)floorf(along * 0.5f)) & 1) ? 1 : 0));   // the rail, and its posts every two metres
                else if (plank - pk < 0.14f && depth < 2) c = (uint8_t)(R_BARK + 1);  // the gap between planks
                else c = (uint8_t)(R_BARK + 5 - depth + (hash32((uint32_t)pk * 2654435761u) & 1u));   // weathered boards, no two alike
                fb[by * W + x] = c;
                continue;
            }
            float r2 = bh * bh;
            if (best > r2) continue;
            if (fadeA < 1.f && dith(x, by) > fadeA) continue;
            float fall = 1.f - best / r2;
            uint32_t h = hash32((uint32_t)(int)((wx + ox) * 3.f) * 73856093u ^ (uint32_t)(int)((wy + oy) * 3.f) * 19349663u);
            if (fall > 0.42f) {                              // packed dirt down the middle
                uint8_t c = (h & 7u) == 0 ? (uint8_t)(R_ACCENT + A_DEER) : (uint8_t)(R_BARK + 5 - depth + ((h >> 3) & 1u));
                if ((h & 63u) == 1 && depth == 0) c = stoneI(5, false);     // a pebble
                fb[by * W + x] = c;
            } else if (fall > 0.16f) {                       // worn shoulders: dirt and trodden grass
                fb[by * W + x] = (h & 3u) ? (uint8_t)(R_BARK + 4 - depth) : groundShade(p, 0);
            } else if ((h & 7u) == 0) fb[by * W + x] = (uint8_t)(R_BARK + 3 - (depth > 1 ? 1 : 0));   // boot-scuffed edge
        }
    }
}

// ------------------------------------------------------------------------------------------------ site pieces
static void drawHut(float sx, float baseY, float s, float halfW, float hgt, const Lighting& L, uint32_t seed, uint8_t var) {
    int cx = (int)lroundf(sx), by = (int)lroundf(baseY);
    int hw = (int)(halfW * s), ht = (int)(hgt * s);
    if (hw < 1 || ht < 2) { put(cx, by - 1, barkI(2, L.far)); return; }
    const bool town = var == 2, barn = var == 3;
    int wallH = (int)(ht * (town ? 0.62f : 0.5f));
    bool right = L.side >= 0.f;
    bool dusk = S.night > 0.15f || g_scene.tod > 0.72f || g_scene.tod < 0.24f;
    // walls: limewash (or barn timber) with a lit half and a shaded half, and a dark plinth
    for (int y = by - wallH; y <= by; y++) {
        for (int x = cx - hw; x <= cx + hw; x++) {
            bool lit = (x > cx) == right;
            uint8_t c;
            if (barn) c = barkI(lit ? 4 : 2, L.far);
            else c = lit ? (uint8_t)(R_ACCENT + A_RAB_L) : (uint8_t)(R_ACCENT + A_RAB);
            if (y > by - 2) c = stoneI(lit ? 3 : 1, L.far);
            put(x, y, c);
        }
    }
    // timber framing
    if (!barn && hw > 4) {
        uint8_t tb = barkI(1, L.far);
        for (int x = cx - hw; x <= cx + hw; x += (hw > 10 ? hw / 3 : hw)) for (int y = by - wallH; y <= by; y++) put(x, y, tb);
        for (int x = cx - hw; x <= cx + hw; x++) { put(x, by - wallH, tb); if (town) put(x, by - wallH / 2, tb); }
        if (hw > 8) line(cx - hw, by - wallH, cx - hw / 3, by - wallH / 2, tb);
    } else if (barn) for (int x = cx - hw + 2; x < cx + hw; x += 3) for (int y = by - wallH; y <= by; y++) if (((y + x) & 7) == 0) put(x, y, barkI(1, L.far));
    // door and windows: dark by day, lamplit at dusk
    int dw = (int)fmaxf(1.f, s * 0.45f), dh = (int)fmaxf(2.f, s * (barn ? 1.6f : 1.1f));
    int doorX = barn ? cx : cx - hw / 3;
    for (int y = by - dh; y <= by - 1; y++) hspan(doorX - dw, doorX + dw, y, barkI(0, L.far));
    if (hw > 5 && !barn) {
        int ww = (int)fmaxf(1.f, s * 0.3f), wy = by - wallH * 2 / 3;
        int wxs[2] = {cx + hw / 2, town ? cx - hw * 2 / 3 : cx + hw / 2};
        for (int k = 0; k < (town ? 2 : 1); k++)
            for (int y = wy - ww; y <= wy + ww; y++) hspan(wxs[k] - ww, wxs[k] + ww, y, dusk ? (uint8_t)(R_ACCENT + A_YEL_L) : barkI(0, L.far));
        if (town) for (int k = 0; k < 2; k++) for (int y = by - wallH + 3; y <= by - wallH + 3 + ww * 2; y++) hspan(wxs[k] - ww, wxs[k] + ww, y - (int)(s * 0.9f), dusk ? (uint8_t)(R_ACCENT + A_YEL) : barkI(0, L.far));
    }
    // roof: a gable with eaves; thatch for cottages and barns, slate for the town
    int top = by - ht, eave = by - wallH, ov = (int)fmaxf(1.f, s * 0.35f);
    for (int y = top; y <= eave; y++) {
        float u = (float)(y - top) / fmaxf(1.f, (float)(eave - top));
        int rw = (int)((hw + ov) * u);
        for (int x = cx - rw; x <= cx + rw; x++) {
            bool lit = (x > cx) == right;
            uint32_t hh = hash32((uint32_t)(x * 31 + (y >> 1) * 977) ^ seed);
            uint8_t c;
            if (town) c = stoneI(lit ? 3 + (int)(hh & 1u) : 1 + (int)(hh & 1u), L.far);
            else c = (uint8_t)(R_ACCENT + ((hh & 7u) == 0 ? A_DEER_D : lit ? A_DEER_L : A_DEER));
            if (y == eave || x == cx - rw || x == cx + rw) c = town ? stoneI(0, L.far) : (uint8_t)(R_ACCENT + A_DEER_D);
            put(x, y, c);
        }
    }
    if (!barn && hw > 6) {                                    // a chimney, smoking in the evening
        int chx = cx + hw / 2, cw = (int)fmaxf(1.f, s * 0.25f), ch0 = top + (ht - wallH) / 3;
        for (int y = ch0 - (int)(s * 0.6f); y <= ch0 + (int)(s * 0.4f); y++) hspan(chx - cw, chx + cw, y, stoneI(2, L.far));
        if (dusk) for (int k = 0; k < 6; k++) {
            float t = fmodf(g_t * 0.4f + k / 6.f, 1.f);
            int smx = chx + (int)(sinf(t * 6.f + k) * 2.f + t * 5.f * g_windLat), smy = ch0 - (int)(s * 0.6f) - (int)(t * s * 2.5f);
            if (dith(smx, smy) < 0.6f - t * 0.5f) put(smx, smy, R_CLOUD + 6);
        }
    }
}

static void drawCampfire(float sx, float baseY, float s, uint32_t seed) {
    int cx = (int)lroundf(sx), by = (int)lroundf(baseY);
    float r = 0.7f * s;
    if (r < 1.5f) { put(cx, by - 1, R_ACCENT + A_YEL); return; }
    bool dark = S.night > 0.2f || g_scene.tod > 0.74f || g_scene.tod < 0.23f;
    if (dark) {                                               // firelight on the ground
        int gr = (int)(r * 3.2f);
        for (int y = by - gr / 3; y <= by + gr / 4; y++)
            for (int x = cx - gr; x <= cx + gr; x++) {
                if ((unsigned)x >= (unsigned)W || (unsigned)y >= (unsigned)H) continue;
                float u = (float)(x - cx) / gr, v = (float)(y - by) / (gr * 0.3f);
                float d = u * u + v * v;
                if (d > 1.f || !isGround(fb[y * W + x])) continue;
                if (dith(x, y) < (1.f - d) * 0.55f) fb[y * W + x] = (d < 0.3f) ? (uint8_t)(R_ACCENT + A_YEL) : (uint8_t)(R_ACCENT + A_DEER_L);
            }
    }
    for (int k = 0; k < 9; k++) {                             // a ring of stones
        float a = k * 0.698f;
        int x = cx + (int)(cosf(a) * r), y = by + (int)(sinf(a) * r * 0.3f);
        splat(x, y, (int)fmaxf(0.f, r * 0.18f), stoneI(3 + (k & 1), false));
    }
    line(cx - (int)(r * 0.7f), by, cx + (int)(r * 0.6f), by - (int)(r * 0.25f), barkI(1, false));   // crossed logs
    line(cx - (int)(r * 0.6f), by - (int)(r * 0.25f), cx + (int)(r * 0.7f), by, barkI(2, false));
    int fh = (int)(r * 1.6f);                                 // flames: tongues that lick up and fall back
    for (int k = 0; k < 5; k++) {
        float ph = g_t * (5.f + k) + (seed & 15) + k * 1.7f;
        int tx = cx + (int)((k - 2) * r * 0.22f + sinf(ph) * r * 0.08f);
        int th = (int)(fh * (0.55f + 0.45f * fabsf(sinf(ph * 0.7f))) * (k == 2 ? 1.f : 0.7f));
        for (int y = 0; y < th; y++) {
            float t = (float)y / th;
            int w = (int)((1.f - t) * r * 0.16f);
            uint8_t c = t < 0.3f ? (uint8_t)(R_ACCENT + A_YEL_L) : t < 0.65f ? (uint8_t)(R_ACCENT + A_YEL) : (uint8_t)(R_FAUNA + 10);
            hspan(tx - w + (int)(sinf(ph + y * 0.5f) * t * 1.5f), tx + w + (int)(sinf(ph + y * 0.5f) * t * 1.5f), by - 1 - y, c);
        }
    }
    for (int k = 0; k < 4; k++) {                             // sparks
        float t = fmodf(g_t * 0.7f + k * 0.25f + (seed & 7) * 0.1f, 1.f);
        int x = cx + (int)(sinf(k * 2.1f + g_t) * r * 0.5f), y = by - fh - (int)(t * r * 3.f);
        if (t < 0.8f) put(x, y, R_ACCENT + (t < 0.4f ? A_YEL_L : A_YEL));
    }
}

static void drawMenhir(float sx, float baseY, float s, float halfW, float hgt, const Lighting& L, uint32_t seed) {
    int cx = (int)lroundf(sx), by = (int)lroundf(baseY), hw = (int)(halfW * s), ht = (int)(hgt * s);
    if (ht < 3) { put(cx, by - 1, stoneI(3, L.far)); put(cx, by - 2, stoneI(4, L.far)); return; }
    bool right = L.side >= 0.f;
    float lean = ((seed & 255) / 255.f - 0.5f) * 0.25f;
    for (int y = 0; y <= ht; y++) {
        float t = (float)y / ht;
        int w = (int)(hw * (1.f - 0.45f * t * t) + 0.5f);
        int ox = (int)(lean * y);
        for (int x = -w; x <= w; x++) {
            bool lit = (x > 0) == right;
            uint32_t hh = hash32((uint32_t)((x + ox) * 13 + y * 7) ^ seed);
            int sh = lit ? 4 + (int)(hh & 1u) : 2 + (int)(hh % 2u);
            if (x == -w || x == w || y == ht) sh = 1;
            put(cx + x + ox, by - y, stoneI(sh, L.far));
        }
    }
    if (hw >= 2 && ht > 10) {                                 // carved runes: faint by day, lit after dark
        bool glow = S.night > 0.25f;
        uint8_t c = glow ? (uint8_t)(R_ACCENT + A_LAV) : stoneI(1, L.far);
        for (int k = 0; k < 3; k++) {
            int y0 = by - ht * (25 + k * 22) / 100, x0 = cx + (int)(lean * (by - y0));
            uint32_t g = hash32(seed + k);
            line(x0 - hw / 3, y0, x0 + hw / 3, y0 - (int)(g & 3u), c);
            line(x0, y0 - 2, x0 + (int)((g >> 2) & 1u) * 2 - 1, y0 + 2, c);
        }
    }
    hspan(cx - hw - 1, cx + hw + 1, by, stoneI(0, L.far));
}

static void drawFence(float sx, float baseY, float s, float halfLen, const Lighting& L) {
    int cx = (int)lroundf(sx), by = (int)lroundf(baseY), hl = (int)(halfLen * s), ph = (int)(1.1f * s);
    if (ph < 2) return;
    uint8_t post = barkI(2, L.far), rail = barkI(3, L.far);
    int step = (int)fmaxf(3.f, s * 1.4f);
    for (int x = cx - hl; x <= cx + hl; x += step) for (int y = by - ph; y <= by; y++) { put(x, y, post); if (s > 14.f) put(x + 1, y, barkI(1, L.far)); }
    for (int k = 1; k <= 2; k++) { int y = by - ph * k / 3; for (int x = cx - hl; x <= cx + hl; x++) put(x, y, rail); }
}

static void drawWell(float sx, float baseY, float s, const Lighting& L) {
    int cx = (int)lroundf(sx), by = (int)lroundf(baseY), r = (int)(0.8f * s), h = (int)(0.8f * s);
    if (r < 2) { put(cx, by - 1, stoneI(3, L.far)); return; }
    bool right = L.side >= 0.f;
    for (int y = by - h; y <= by; y++) for (int x = cx - r; x <= cx + r; x++) put(x, y, stoneI(((x > cx) == right ? 4 : 2) + (((x + y * 3) & 3) == 0 ? -1 : 0), L.far));
    for (int x = cx - r + 1; x <= cx + r - 1; x++) put(x, by - h, R_ACCENT + A_SIL);
    int ph = (int)(2.0f * s);
    for (int y = by - h - ph; y < by - h; y++) { put(cx - r, y, barkI(2, L.far)); put(cx + r, y, barkI(2, L.far)); }
    for (int y = by - h - ph - (int)(0.5f * s); y <= by - h - ph; y++) {
        float u = (float)(y - (by - h - ph - (int)(0.5f * s))) / fmaxf(1.f, 0.5f * s);
        int rw = (int)((r + 2) * u);
        hspan(cx - rw, cx + rw, y, (uint8_t)(R_ACCENT + A_DEER));
    }
    line(cx - r, by - h - ph / 2, cx + r, by - h - ph / 2, barkI(1, L.far));
}

static void drawCrops(float sx, float baseY, float s, float halfW, uint32_t seed, float sway) {
    int cx = (int)lroundf(sx), by = (int)lroundf(baseY), hw = (int)(halfW * s);
    if (hw < 2) return;
    bool wheat = (seed & 1u) != 0;
    int step = (int)fmaxf(1.f, s * 0.35f), hh = (int)fmaxf(1.f, s * (wheat ? 0.8f : 0.35f));
    for (int x = cx - hw; x <= cx + hw; x += step) {
        uint32_t h = hash32((uint32_t)x * 2654435761u ^ seed);
        int top = by - hh - (int)(h & 1u);
        int sw = (int)(sway * 0.3f * ((h >> 3) & 1u));
        if (wheat) { line(x, by, x + sw, top, (uint8_t)(R_ACCENT + ((h >> 1) & 1u ? A_YEL : A_DEER_L))); put(x + sw, top - 1, R_ACCENT + A_YEL_L); }
        else splat(x, by - hh / 2, (int)fmaxf(0.f, hh / 2.f), leafI(3 + (int)((h >> 2) & 1u), false));
    }
    for (int x = cx - hw; x <= cx + hw; x++) if (dith(x, by + 1) < 0.5f) put(x, by + 1, barkI(2, false));   // the furrow
}

static void drawAdit(float sx, float baseY, float s, float halfW, float hgt, const Lighting& L) {   // a mine's timbered mouth
    int cx = (int)lroundf(sx), by = (int)lroundf(baseY), hw = (int)(halfW * s), ht = (int)(hgt * s);
    if (hw < 1 || ht < 2) return;
    for (int y = by - ht; y <= by; y++) for (int x = cx - hw; x <= cx + hw; x++) {
        float d = (float)(by - y) / ht;
        put(x, y, d > 0.85f ? (uint8_t)(R_ACCENT + A_SIL) : (dith(x, y) < 0.3f ? (uint8_t)(R_ACCENT + A_SIL) : (uint8_t)(R_ACCENT + A_BIRD)));
    }
    int pw = (int)fmaxf(1.f, s * 0.22f);
    for (int y = by - ht; y <= by; y++) { hspan(cx - hw - pw, cx - hw, y, barkI(2, L.far)); hspan(cx + hw, cx + hw + pw, y, barkI(L.side >= 0.f ? 4 : 2, L.far)); }
    for (int y = by - ht - pw; y <= by - ht; y++) hspan(cx - hw - pw * 2, cx + hw + pw * 2, y, barkI(3, L.far));
    bool dusk = S.night > 0.15f;
    if (dusk) { int lx = cx + hw + pw + 1, ly = by - ht * 2 / 3; put(lx, ly, R_ACCENT + A_YEL_L); put(lx, ly + 1, R_ACCENT + A_YEL); }
}

// var 0 a cave, 1 a dungeon stair (steps going down), 2 the way out seen from inside (daylight)
static void drawCaveMouth(float sx, float baseY, float s, float halfW, float hgt, const Lighting& L, uint32_t seed, uint8_t var) {
    int cx = (int)lroundf(sx), by = (int)lroundf(baseY), hw = (int)(halfW * s), ht = (int)(hgt * s);
    if (hw < 2 || ht < 2) return;
    int rim = (int)fmaxf(1.f, s * 0.5f);
    for (int y = by - ht - rim; y <= by; y++)                  // the rock around the mouth
        for (int x = cx - hw - rim * 2; x <= cx + hw + rim * 2; x++) {
            float u = (float)(x - cx) / (hw + rim * 2), v = (float)(by - y) / (ht + rim);
            if (u * u + v * v > 1.f) continue;
            uint32_t hh = hash32((uint32_t)(x * 17 + y * 5) ^ seed);
            put(x, y, stoneI(((x > cx) == (L.side >= 0.f) ? 4 : 2) + (int)(hh & 1u), L.far));
        }
    for (int y = by - ht; y <= by; y++)                       // and the dark going in
        for (int x = cx - hw; x <= cx + hw; x++) {
            float u = (float)(x - cx) / hw, v = (float)(by - y) / ht;
            float d = u * u + v * v;
            if (d > 1.f) continue;
            uint8_t c = d > 0.75f && dith(x, y) < 0.5f ? (uint8_t)(R_ACCENT + A_BIRD) : (uint8_t)(R_ACCENT + A_SIL);
            if (var == 2) c = d > 0.7f ? (uint8_t)(R_ACCENT + A_YEL) : (dith(x, y) < 0.5f + 0.3f * sinf(g_t * 1.3f) ? (uint8_t)(R_ACCENT + A_WHITE) : (uint8_t)(R_ACCENT + A_YEL_L));
            else if (var == 1 && ((by - y) % (int)fmaxf(2.f, s * 0.3f)) == 0 && fabsf(u) < 0.8f) c = stoneI(2, L.far);   // the stair
            put(x, y, c);
        }
    if (var == 2)                                                 // daylight spilling in
        for (int k = 0; k < 16; k++) {
            uint32_t g = hash32(seed + k * 977u);
            int x = cx + (int)(((g & 255) / 255.f - 0.5f) * hw * 2.f), y = by + 1 + (int)(((g >> 8) & 15) * s * 0.05f);
            if (dith(x, y) < 0.5f) put(x, y, R_ACCENT + A_YEL);
        }
}

// ------------------------------------------------------------------------------------------------ the wizard's tower
// A round tower of coursed stone, built up from the outcrop's way of lighting stone (a lit face and a shaded face of the
// same stone ramp) but turned into a cylinder: each column's light follows the curve toward the sun. A plinth and an
// arched door, slit windows that light at dusk, a corbelled, crenellated parapet, and a crooked cone of plum slate with
// a green band and a glowing orb: Orrin's hat, in stone. A little stair-turret leans on its shoulder; ivy climbs the
// shaded side. Far away it simplifies to the silhouette and the lit windows.
static void towerCylinder(int cx, int yBase, int yTop, float w0, float w1, float s, float sideSun, const Lighting& L, uint32_t seed, bool courses) {
    float courseH = fmaxf(2.f, s * 0.42f);
    for (int y = yTop; y <= yBase; y++) {
        float t = (float)(yBase - y) / fmaxf(1.f, (float)(yBase - yTop));
        float w = w0 + (w1 - w0) * t;
        int hw = (int)(w + 0.5f);
        int course = (int)((yBase - y) / courseH);
        bool mortarRow = courses && (int)fmodf((float)(yBase - y), courseH) == 0;
        float blockW = courseH * 2.2f;
        float off = (course & 1) ? blockW * 0.5f : 0.f;
        for (int x = -hw; x <= hw; x++) {
            float u = hw ? (float)x / w : 0.f;                       // -1 .. 1 across the curve
            u = u < -1.f ? -1.f : u > 1.f ? 1.f : u;
            float lit = 0.5f + 0.5f * (u * sideSun) + 0.15f * (1.f - u * u);
            int sh = (int)(lit * 6.f + 0.5f);
            if (fabsf(u) > 0.88f) sh -= 1;                         // the limb turns away from you
            if (courses && s > 6.f) {
                // blocks: joints where the course's arc-length crosses a block edge
                float arc = asinf(u) * w + off + (seed & 63);
                uint32_t hb = hash32((uint32_t)(int)floorf(arc / blockW) * 2654435761u ^ (uint32_t)course * 977u ^ seed);
                if (mortarRow || fmodf(arc + 1000.f * blockW, blockW) < 1.f) sh -= 2;
                else sh += (int)(hb & 1u) - (int)((hb >> 1) & 1u);
            }
            put(cx + x, y, stoneI(clampi(sh, 0, 7), L.far));
        }
    }
}
static void towerCone(int cx, int yBase, int yTip, float w0, float sideSun, float lean, const Lighting& L, uint32_t seed) {
    for (int y = yTip; y <= yBase; y++) {
        float t = (float)(yBase - y) / fmaxf(1.f, (float)(yBase - yTip));     // 0 at the eaves, 1 at the tip
        float w = w0 * (1.f - t) * (1.f - 0.25f * t);
        int hw = (int)(w + 0.5f);
        int ox = (int)(lean * t * t * t * w0 * 2.2f);                    // the crooked tip
        for (int x = -hw; x <= hw; x++) {
            float u = hw ? (float)x / (w + 0.01f) : 0.f;
            float lit = 0.5f + 0.5f * u * sideSun;
            uint32_t hh = hash32((uint32_t)((x + ox) * 31 + (y >> 1) * 977) ^ seed);
            uint8_t c;
            // plum slate: the darkest accents, lifted by lavender on the lit side; slate rows every few pixels
            if (((yBase - y) % 3) == 0) c = (uint8_t)(R_ACCENT + A_SIL);
            else if (lit > 0.72f) c = (hh & 3u) ? (uint8_t)(R_ACCENT + A_BIRD) : (uint8_t)(R_ACCENT + A_LAV);
            else if (lit > 0.4f) c = (hh & 7u) ? (uint8_t)(R_ACCENT + A_BIRD) : (uint8_t)(R_ACCENT + A_BLUE_D);
            else c = (uint8_t)(R_ACCENT + A_SIL);
            put(cx + x + ox, y, c);
        }
    }
}
static void drawWizardTower(float sx, float baseY, float s, float radius, float hgt, const Lighting& L, uint32_t seed) {
    int cx = (int)lroundf(sx), by = (int)lroundf(baseY);
    float w = radius * s;
    int H_ = (int)(hgt * s);
    if (H_ < 4) { put(cx, by - 1, stoneI(3, L.far)); put(cx, by - 2, R_ACCENT + A_BIRD); return; }
    const float sideSun = L.side >= 0.f ? 1.f : -1.f;
    const bool dusk = S.night > 0.15f || g_scene.tod > 0.72f || g_scene.tod < 0.24f;
    const bool detail = s > 5.f;
    int bodyTop = by - (int)(H_ * 0.64f);
    int parapet = (int)fmaxf(1.f, s * 0.7f);
    int roofBase = bodyTop - parapet;
    int tip = by - H_;
    // the stair-turret on its shoulder (behind the body, so first)
    {
        float tw = w * 0.42f;
        int tcx = cx + (int)(w * 0.92f * (L.side >= 0.f ? -1.f : 1.f));
        int ttop = by - (int)(H_ * 0.42f);
        towerCylinder(tcx, by, ttop, tw, tw * 0.95f, s, sideSun, L, seed ^ 0x51u, detail);
        towerCone(tcx, ttop, ttop - (int)(H_ * 0.12f), tw * 1.12f, sideSun, 0.f, L, seed ^ 0x52u);
        if (detail) { int wy = ttop + (int)(s * 1.2f); for (int y = wy; y < wy + (int)fmaxf(2.f, s * 0.5f); y++) put(tcx, y, dusk ? (uint8_t)(R_ACCENT + A_YEL) : stoneI(0, L.far)); }
    }
    // plinth, body
    int plinthH = (int)fmaxf(1.f, s * 0.6f);
    towerCylinder(cx, by, by - plinthH, w * 1.12f, w * 1.1f, s, sideSun, L, seed ^ 0x11u, false);
    towerCylinder(cx, by - plinthH - 1, bodyTop, w, w * 0.92f, s, sideSun, L, seed, detail);
    // ivy up the shaded side
    if (detail) {
        float side = -sideSun;
        for (int k = 0; k < (int)(s * 9.f); k++) {
            uint32_t h = hash32(seed + k * 7919u);
            float t = ((h & 1023u) / 1023.f);
            int y = by - plinthH - (int)(t * t * (H_ * 0.5f));
            float wy = w * (1.f - 0.08f * (float)(by - y) / H_);
            float u = 0.45f + 0.55f * (((h >> 10) & 255u) / 255.f);
            int x = cx + (int)(side * u * wy);
            put(x, y, leafI(1 + (int)((h >> 18) & 3u), L.far));
            if ((h >> 20) & 1u) put(x, y + 1, leafI(1, L.far));
        }
    }
    // the door: an arch, studded, a step before it
    {
        int dw = (int)fmaxf(1.f, s * 0.42f), dh = (int)fmaxf(2.f, s * 1.7f);
        for (int y = by - dh; y <= by - 1; y++) {
            float t = (float)(by - y) / dh;
            int hw = t > 0.75f ? (int)(dw * sqrtf(fmaxf(0.f, 1.f - (t - 0.75f) * (t - 0.75f) * 16.f))) : dw;
            for (int x = -hw; x <= hw; x++) put(cx + x, y, (detail && ((x + y) % 4 == 0) && abs(x) < hw) ? stoneI(1, L.far) : barkI(x == 0 ? 0 : 1, L.far));
            put(cx - hw - 1, y, stoneI(5, L.far)); put(cx + hw + 1, y, stoneI(2, L.far));
        }
        hspan(cx - dw - 2, cx + dw + 2, by, stoneI(4, L.far));
    }
    // slit windows up the front, lit at dusk (the top one always holds a little violet: he's working)
    {
        int ww = (int)fmaxf(0.f, s * 0.14f), wh = (int)fmaxf(2.f, s * 0.75f);
        const float lev[3] = {0.34f, 0.5f, 0.62f};
        for (int k = 0; k < 3; k++) {
            int wy = by - (int)(H_ * lev[k]);
            int wx = cx + (int)(w * (k == 1 ? -0.3f : 0.18f));
            uint8_t c = (k == 2 && (S.night > 0.05f || ((int)(g_t * 2.f) & 7) != 0)) ? (uint8_t)(R_ACCENT + A_LAV) : dusk ? (uint8_t)(R_ACCENT + A_YEL_L) : stoneI(0, L.far);
            for (int y = wy - wh; y <= wy; y++) hspan(wx - ww, wx + ww, y, c);
            put(wx, wy - wh - 1, c == stoneI(0, L.far) ? stoneI(0, L.far) : c);
            if (detail) { hspan(wx - ww - 1, wx + ww + 1, wy + 1, stoneI(5, L.far)); }
            if (dusk && detail) for (int g = 0; g < 6; g++) { uint32_t h = hash32((uint32_t)(wx * 31 + g)); int gx = wx + (int)(h % 5u) - 2, gy = wy - (int)((h >> 4) % (unsigned)(wh + 2)); if (dith(gx, gy) < 0.3f) put(gx, gy, R_ACCENT + A_YEL); }
        }
    }
    // the corbelled parapet: a wider ring on corbels, crenellated
    {
        float pw = w * 1.18f;
        int cor = (int)fmaxf(1.f, s * 0.3f);
        for (int y = bodyTop - cor; y <= bodyTop; y++) {               // corbels: little teeth under the ring
            for (int x = -(int)pw; x <= (int)pw; x++) {
                bool tooth = ((x + 400) / (int)fmaxf(2.f, s * 0.5f)) % 2 == 0;
                if (!tooth && y > bodyTop - cor) continue;
                float u = x / pw;
                put(cx + x, y, stoneI(clampi((int)(3.5f + 2.f * u * sideSun), 0, 7), L.far));
            }
        }
        towerCylinder(cx, bodyTop - cor - 1, roofBase, pw, pw, s, sideSun, L, seed ^ 0x77u, false);
        int mw = (int)fmaxf(1.f, s * 0.45f), mh = (int)fmaxf(1.f, s * 0.5f);
        for (int x = -(int)pw; x <= (int)pw - mw; x += mw * 2) {          // merlons
            float u = (x + mw * 0.5f) / pw;
            for (int y = roofBase - mh; y < roofBase; y++) for (int k = 0; k < mw; k++) put(cx + x + k, y, stoneI(clampi((int)(3.5f + 2.5f * u * sideSun), 0, 7), L.far));
        }
    }
    // the hat: a band, a crooked cone of plum slate, an orb
    {
        float rw = w * 1.08f;
        int bandH = (int)fmaxf(1.f, s * 0.35f);
        int coneBase = roofBase - (int)fmaxf(1.f, s * 0.2f);
        towerCone(cx, coneBase, tip, rw, sideSun, 0.55f, L, seed);
        for (int y = coneBase - (int)(s * 1.4f) - bandH; y < coneBase - (int)(s * 1.4f); y++) {   // the green band
            float t = (float)(coneBase - y) / fmaxf(1.f, (float)(coneBase - tip));
            int hw = (int)(rw * (1.f - t) * (1.f - 0.25f * t));
            for (int x = -hw; x <= hw; x++) put(cx + x, y, leafI(x * sideSun > 0 ? 4 : 2, L.far));
        }
        int ox = (int)(0.55f * rw * 2.2f);
        float pulse = 0.5f + 0.5f * sinf(g_t * 2.1f);
        int orbR = (int)fmaxf(0.f, s * 0.28f);
        splat(cx + ox, tip - orbR - 1, orbR, R_ACCENT + A_LAV);
        put(cx + ox - (orbR > 0 ? 1 : 0), tip - orbR - 2, R_ACCENT + A_WHITE);
        if (S.night > 0.2f || pulse > 0.8f)                              // it hums at night
            for (int k = 0; k < 8; k++) {
                float a = g_t * 1.3f + k * 0.785f;
                int r = orbR + 2 + (int)(pulse * 2.f);
                int x = cx + ox + (int)(cosf(a) * r), y = tip - orbR - 1 + (int)(sinf(a) * r);
                if (dith(x, y) < 0.45f) put(x, y, R_ACCENT + (k & 1 ? A_LAV : A_PINK_L));
            }
    }
}

// ------------------------------------------------------------------------------------------------ actors
static inline uint8_t actorIdx(uint8_t c) { return c < 16 ? (uint8_t)(R_ACCENT + c) : (uint8_t)(R_FAUNA + (c - 16)); }
static void blitFrame(const ActorFrame& fr, const ActorView& v, float cx, float by, float k, float alpha, int stamp = 0) {
    float dw = fr.w * k, dh = fr.h * k;
    int x0 = (int)floorf(cx - dw * 0.5f), y0 = (int)floorf(by - dh), x1 = x0 + (int)ceilf(dw), y1 = (int)floorf(by);
    float savedA = g_alpha;
    g_alpha = alpha;
    const ActorVCol* vp = actorVPal();
    for (int y = y0 < 0 ? 0 : y0; y <= y1 && y < H; y++) {
        int sy = (int)((y - y0) / k);
        if (sy < 0 || sy >= fr.h) continue;
        for (int x = x0 < 0 ? 0 : x0; x <= x1 && x < W; x++) {
            int sxp = (int)((x - x0) / k);
            if (sxp < 0 || sxp >= fr.w) continue;
            if (v.flip) sxp = fr.w - 1 - sxp;
            uint8_t c = fr.px[sy * fr.w + sxp];
            if (c == 255) continue;
            const ActorVCol& vc = vp[c];
            uint8_t ci = vc.mix && dith(x, y) < vc.mix * 0.25f ? vc.b : vc.a;
            uint8_t col = v.flash > 0.f ? (uint8_t)(R_ACCENT + A_WHITE) : actorIdx(ci);
            if (stamp) { if (g_alpha < 1.f && dith(x, y) >= g_alpha) continue; fb[y * W + x] = col; s_stamp[y * W + x] = (uint8_t)stamp; s_stampCol[y * W + x] = col; }
            else put(x, y, col);
        }
    }
    g_alpha = savedA;
}

// A person far off is their far frame; as they come within a few paces the near frame (the same recipe painted at
// twice the size: the whole face, strands, folds) dissolves in over it through a band of distance, so the detail
// arrives the way your eye finds it, never in a pop.
static void drawActorSprite(const ActorView& v, float rng) {
    float ex = v.x - g_camX, ey = v.y - g_camY;
    float rel = wrapPi(atan2f(ey, ex) - g_yaw);
    const ActorFrame& fr = v.art ? *v.art : actorFrame(v.frame);
    float s = PXR / rng;
    float k = s / fr.ppm;                                     // frame pixels -> screen pixels
    float dw = fr.w * k, dh = fr.h * k;
    if (fabsf(rel) - atanf(dw * 0.5f / s / rng) > FOV * 0.5f + 0.05f) return;
    float cx = W * 0.5f + rel * PXR, by = HOR + ZK / rng - v.h * s;
    if (v.h < 0.05f && dw > 3.f) {                            // a soft contact shadow
        int sw = (int)(dw * 0.3f);
        for (int x = (int)cx - sw; x <= (int)cx + sw; x++) { int y = (int)by; if ((unsigned)x < (unsigned)W && (unsigned)y < (unsigned)H && isGround(fb[y * W + x]) && dith(x, y) < 0.6f) fb[y * W + x] = groundShade(fb[y * W + x], 0); }
    }
    float t = v.artHi ? clampf((k - 0.85f) / 0.5f, 0.f, 1.f) : 0.f;
    if (t < 1.f) blitFrame(fr, v, cx, by, k, v.alpha);
    if (t > 0.f) {
        float kh = s / v.artHi->ppm;
        int stamp = 0;
        if (v.artHi->rgb && v.flash <= 0.f && s_nPort < 4) {     // and again over the world, in full resolution
            if (!s_stamp) { s_stamp = (uint8_t*)memSlow(W * H); s_stampCol = (uint8_t*)memSlow(W * H); if (s_stamp) memset(s_stamp, 0, W * H); }
            if (s_stamp) {
                Portrait& p = s_port[s_nPort];
                float dwh = v.artHi->w * kh, dhh = v.artHi->h * kh;
                p.fr = v.artHi; p.k = kh * 2.f; p.flip = v.flip; p.alpha = v.alpha * t;
                p.x0 = floorf(cx - dwh * 0.5f) * 2.f; p.y0 = floorf(by - dhh) * 2.f;
                stamp = ++s_nPort;
                s_stampLive = 1;
            }
        }
        blitFrame(*v.artHi, v, cx, by, kh, v.alpha * t, stamp);
    }
    if (v.targeted && dh > 6.f && S.night > 0.5f) {           // in the dark you can still make out who you've picked
        put((int)cx, (int)(by - dh) - 2, R_ACCENT + A_YEL_L);
    }
}

static void drawShots() {
    ShotView sv[4];
    int n = rpgShotViews(sv, 4);
    for (int i = 0; i < n; i++) {
        const ShotView& s = sv[i];
        float t = s.t, x = s.x0 + (s.x1 - s.x0) * t, y = s.y0 + (s.y1 - s.y0) * t;
        float t2 = fmaxf(0.f, t - 0.12f), xb = s.x0 + (s.x1 - s.x0) * t2, yb = s.y0 + (s.y1 - s.y0) * t2;
        float hA = 1.25f + sinf(t * PI_F) * (s.kind == 0 ? 0.8f : 0.3f), hB = 1.25f + sinf(t2 * PI_F) * (s.kind == 0 ? 0.8f : 0.3f);
        float sxA, byA, tyA, sxB, byB, tyB;
        if (!renderProject(x, y, hA, sxA, byA, tyA) || !renderProject(xb, yb, hB, sxB, byB, tyB)) continue;
        uint8_t c = s.kind == 0 ? stoneI(4, false) : s.kind == 1 ? barkI(4, false) : s.kind == 2 ? (uint8_t)(R_ACCENT + A_LAV) : (uint8_t)(R_ACCENT + A_PINK_L);
        line((int)sxB, (int)tyB, (int)sxA, (int)tyA, c);
        if (s.kind >= 2) { put((int)sxA, (int)tyA, R_ACCENT + A_WHITE); put((int)sxA + 1, (int)tyA, c); put((int)sxA, (int)tyA - 1, c); }
    }
}

static void drawShade() {
    float x, y;
    if (!rpgShadeView(x, y)) return;
    for (int k = 0; k < 10; k++) {
        float a = g_t * (0.8f + k * 0.13f) + k * 0.63f;
        float h = 0.4f + 0.9f * fmodf(g_t * 0.2f + k * 0.1f, 1.f);
        float sx, by, ty;
        if (!renderProject(x + cosf(a) * 0.35f, y + sinf(a) * 0.35f, h, sx, by, ty)) continue;
        if (((int)(g_t * 6.f) + k) % 3) put((int)sx, (int)ty, R_ACCENT + ((k & 1) ? A_YEL_L : A_LAV));
    }
}
