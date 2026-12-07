// Rogue Mantis: inside. (Included by render.cpp, after render_rogue.inc.)
//
// A room is a round wall, a floor and a roof, which is all a tower is inside. Each screen column casts one ray to the
// wall; above the wall's top is the roof (radiating beams, and in the observatory an open hatch on the real sky), below
// its foot the floor (planks with staggered ends, a woven rug in the middle). The wall is coursed stone with mortar,
// pierced by arched windows that show the actual sky outside and, on the ground floor, the doorway onto the day. Light
// is the room's own: candles, the brazier, the cauldron, the crystal, and the windows by day, each falling off with
// distance and breathing a little. The ramps the outdoors uses for sky, cloud, ground and the far hills are re-lit as
// stone, timber, planks and the rug (exactly as the cave does), so props, people and the overlay draw as they always do.
static inline float roomLight(float x, float y, float h) {            // x, y relative to the camera
    float L = 0.16f;
    for (int i = 0; i < g_iv.nLight; i++) {
        float dx = x - (g_iv.lx[i] - g_camX), dy = y - (g_iv.ly[i] - g_camY), dz = h - g_iv.lh[i];
        L += g_iv.li[i] / (1.f + (dx * dx + dy * dy + dz * dz * 0.6f) * 0.22f);
    }
    float cx = g_iv.cx - g_camX, cy = g_iv.cy - g_camY;                  // and the windows, by day: a soft fill from the walls
    if (s_outDay > 0.f) { float dx = x - cx, dy = y - cy; L += s_outDay * 0.25f * (0.4f + 0.6f * sqrtf(dx * dx + dy * dy) / g_iv.R); }
    return L;
}
static inline uint8_t rampAt(uint8_t base, float L, float tone, int x, int y) {
    float v = clampf(L * (0.75f + 0.25f * tone), 0.f, 1.25f) * 13.f + (dith(x, y) - 0.5f) * 1.2f;
    int i = (int)v; i = i < 0 ? 0 : i > 15 ? 15 : i;
    return (uint8_t)(base + i);
}

static void drawInterior() {
    const float R = g_iv.R, Hc = g_iv.H;
    const float cx = g_iv.cx - g_camX, cy = g_iv.cy - g_camY;     // the room's centre from the eye
    const float fwdX = cosf(g_yaw), fwdY = sinf(g_yaw);
    const float flick = 1.f + 0.05f * sinf(g_t * 9.1f) + 0.03f * sinf(g_t * 23.7f);
    for (int i = 0; i < g_iv.nLight; i++) g_iv.li[i] *= flick;
    for (int x = 0; x < W; x++) {
        const float a = g_yaw + (x - W * 0.5f) / PXR;
        const float dx = cosf(a), dy = sinf(a), cosr = dx * fwdX + dy * fwdY;
        const float b = dx * cx + dy * cy, c2 = cx * cx + cy * cy - R * R, disc = b * b - c2;
        const float t = b + sqrtf(disc > 0.f ? disc : 0.f);
        const float hx = dx * t, hy = dy * t;
        const float rng = fmaxf(t * cosr, 0.2f), s = PXR / rng;
        const float by = HOR + ZK / rng, ty = by - Hc * s;
        const float theta = atan2f(hy - cy, hx - cx), u = theta * R;
        const float lw = roomLight(hx, hy, 1.6f);
        // the wall
        int y0 = (int)fmaxf(0.f, ceilf(ty)), y1 = (int)fminf((float)(H - 1), floorf(by));
        float doorD = g_iv.doorA > -9.f ? wrapPi(theta - g_iv.doorA) * R : 99.f;
        float winD = 99.f;
        for (int k = 0; k < g_iv.nWin; k++) { float d = wrapPi(theta - g_iv.winA[k]) * R; if (fabsf(d) < fabsf(winD)) winD = d; }
        for (int y = y0; y <= y1; y++) {
            float h = (by - y) / s;
            uint8_t c;
            float ad = fabsf(doorD), aw = fabsf(winD);
            float doorTop = 2.1f + sqrtf(fmaxf(0.f, 0.36f - ad * ad)) * 0.6f;
            float winTop = 2.45f + sqrtf(fmaxf(0.f, 0.08f - aw * aw)) * 0.7f;
            if (ad < 0.6f && h < doorTop) {                                     // the doorway, and the day beyond it
                float g = clampf(h / 2.6f, 0.f, 1.f);
                c = h < 0.7f ? (uint8_t)(R_LEAF + 3 + (int)(s_outDay * 6.f)) : (uint8_t)(R_SUN + (int)(g * 15.f * (0.3f + 0.7f * s_outDay)));
            } else if (ad < 0.72f && h < doorTop + 0.14f) c = rampAt(R_CLOUD, lw, 0.4f, x, y);   // the door's frame
            else if (aw < 0.28f && h > 1.25f && h < winTop) {                  // a window: the real sky
                float g = clampf((h - 1.25f) / 1.5f, 0.f, 1.f);
                c = (uint8_t)(R_SUN + (int)(g * 15.f));
                if (s_outNight > 0.5f && (hash32((uint32_t)(theta * 400.f) * 977u + (uint32_t)(h * 40.f)) & 63u) == 0) c = R_ACCENT + A_WHITE;
                if (fabsf(winD) < 0.03f) c = rampAt(R_HILLS, lw, 1.f, x, y);    // the mullion
            } else if (aw < 0.38f && h > 1.12f && h < winTop + 0.12f) c = rampAt(R_SKY, lw * 0.55f, 0.f, x, y);   // its deep reveal
            else {                                                              // coursed stone
                float rowf = h / 0.4f; int row = (int)floorf(rowf); float fy = rowf - row;
                float bx = u / 0.72f + (row & 1) * 0.5f; int col = (int)floorf(bx); float fx = bx - col;
                bool mortar = fy < 0.1f || fx < 0.05f;
                uint32_t hh = hash32((uint32_t)(col * 7919 + row * 104729) ^ g_iv.seed);
                float tone = ((hh & 255u) / 255.f - 0.5f) * 0.5f + (fy > 0.75f ? 0.18f : 0.f);   // each stone its own, a lit upper edge
                float lh = lw * (0.85f + 0.3f * clampf(1.f - fabsf(h - 1.6f) / 2.f, 0.f, 1.f));
                c = mortar ? rampAt(R_HILLS, lh, 0.6f, x, y) : rampAt(R_SKY, lh, 0.7f + tone, x, y);
                if (h < 0.18f) c = rampAt(R_CLOUD, lh * 0.7f, 0.2f, x, y);       // the skirting
            }
            fb[y * W + x] = c;
        }
        // the roof
        for (int y = 0; y < y0 && y < HOR; y++) {
            float rc = (Hc - EYE_H) * PXR / (HOR - y), tc = rc / fmaxf(cosr, 0.2f);
            float px = dx * tc - cx, py = dy * tc - cy, r = sqrtf(px * px + py * py);
            float L = roomLight(dx * tc, dy * tc, Hc) * 0.8f;
            uint8_t c;
            if (g_iv.hatch && r < 1.15f) {                                      // the hatch, open on the sky
                c = (uint8_t)(R_SUN + 15 - (int)(r * 6.f));
                if (s_outNight > 0.5f && (hash32((uint32_t)(px * 60.f + 999.f) * 31u + (uint32_t)(py * 60.f + 999.f)) % 41u) == 0) c = R_ACCENT + A_WHITE;
                if (r > 1.0f) c = rampAt(R_HILLS, L, 1.f, x, y);
            } else {
                float ph = atan2f(py, px) * 4.f / 3.14159f;                     // eight beams radiating from the boss
                float bd = fabsf(ph - roundf(ph)) * r;
                bool beam = bd < 0.13f || r > R - 0.35f || r < 0.32f;
                float plank = fmodf(r * 4.f, 1.f);
                c = beam ? rampAt(R_CLOUD, L * 0.8f, 0.9f, x, y) : rampAt(R_CLOUD, L * 0.55f, plank < 0.08f ? 0.f : 0.5f, x, y);
            }
            fb[y * W + x] = c;
        }
        // the floor
        for (int y = y1 + 1; y < H; y++) {
            if (y <= HOR) continue;
            float rf = ZK / (y - HOR), tf = rf / fmaxf(cosr, 0.2f);
            float qx = dx * tf, qy = dy * tf, px = qx - cx, py = qy - cy, r = sqrtf(px * px + py * py);
            float L = roomLight(qx, qy, 0.f);
            uint8_t c;
            if (r < 1.75f) {                                                    // the rug: bands, a border, a medallion
                float band = r / 1.75f;
                int ring = (int)(band * 7.f);
                float ang = atan2f(py, px);
                bool tooth = ring == 5 && fmodf(ang * 12.f / 3.14159f + 24.f, 2.f) < 1.f;
                uint8_t base = (ring == 1 || ring == 4 || tooth) ? R_MTN_NEAR : R_MTN_FAR;
                if (ring == 6) base = R_MTN_NEAR;
                if (r > 1.68f) c = rampAt(R_MTN_FAR, L * 0.6f, 0.f, x, y);
                else c = rampAt(base, L, ring == 0 ? 0.9f : 0.5f, x, y);
            } else {                                                            // planks, staggered
                float v = py / 0.24f; int pl = (int)floorf(v);
                float off = (hash32((uint32_t)(pl + 1000) ^ g_iv.seed) & 255u) / 255.f * 2.1f;
                bool seam = (v - pl) < 0.1f || fmodf(px + off + 50.f, 2.1f) < 0.04f;
                float grain = (((uint32_t)(pl * 13) ^ (uint32_t)((px + off) * 3.f)) & 3u) * 0.08f;
                c = seam ? rampAt(R_GROUND, L * 0.45f, 0.f, x, y) : rampAt(R_GROUND, L, 0.55f + grain, x, y);
            }
            fb[y * W + x] = c;
        }
    }
}

static void drawPropObj(const FieldObj& o, float rng) {
    const ActorFrame* fr = kit::prop(o.var, o.seed);
    if (!fr) return;
    ActorView v;
    memset(&v, 0, sizeof v);
    v.x = o.x; v.y = o.y; v.alpha = 1.f; v.art = fr;
    drawActorSprite(v, rng);
}
