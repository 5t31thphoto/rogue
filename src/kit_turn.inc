// ================================================================================================ turning and walking the approved figure
// (included by kit.cpp, after the approved painter) The approved painter draws a person from the front, every part placed
// from the pose's numbers. Those numbers ARE an armature: shoulders, elbows, hands, hips, knees, ankles. Here the
// armature is made three-dimensional and moved (a walk: stance and swing, the knee's fold, the arms against the legs),
// and the approved drawings are turned to the view:
//   * the trunk (garment, over, belt, extras: everything the approved painter draws on the body) and the head (head,
//     face, front hair, hat) are painted by the approved routines, untouched, from the front; then each row is wrapped
//     round the body's depth and turned. The back half of each row carries the same cloth (or hair, or skin), and the
//     bust, the seat, the nose and the chin stand out of the wrap so the profile has them.
//   * what hangs behind (a pack, a cloak, long hair) is wrapped round the back.
//   * the limbs are drawn by the approved strokes (the same sweeps, radii, materials, cuffs, boots) at the projected
//     joints, each at its own depth, so a far arm passes behind the body and a near one in front.
// The front view at rest is the approved painter's own frame.

struct RowInfo { int16_t xl, xr; uint8_t back; };                 // a piece's row: its edges, and what its back half is made of
static int16_t* s_zb = nullptr;                                  // depth (raw pixels x 16) of what's been put down (the canvas being painted's own)
static int16_t* s_zbMain = nullptr;                              // (the shared canvas's)
struct TV { float th, cs, sn; int S; };
static int s_wrapA = 0, s_wrapB = 1 << 30;                        // the band of a layer's rows a wrap lays down (a frame is built a band at a time)
static uint8_t s_remap[48];                                     // a layer's materials, as the canvas numbers them
static void remapOf(Fig& F, const Fig& Lr) { for (int i = 0; i < Lr.nm && i < 48; i++) s_remap[i] = (uint8_t)F.mat(Lr.mats[i]); }
static inline void zput(Fig& F, const Fig& Lr, int x, int y, int k, float nx, float ny, float z) {
    if (x < 0 || y < 0 || x >= F.w || y >= F.h || !k) return;
    float zf16 = z * 16.f; int16_t zz = (int16_t)(zf16 < -32000.f ? -32000.f : zf16 > 32000.f ? 32000.f : zf16);
    if (zz < s_zb[y * 128 + x]) return;
    s_zb[y * 128 + x] = zz;
    (void)Lr;
    F.rawN(x, y, s_remap[k - 1], nx, ny);
}
// turn a front-drawn layer round its body. ratio: depth over half-width, row by row; bulge: what stands out of the wrap
// (front, back); backMat: what the back half of a row is made of (0: leave it bare)
static int keepMat(const Fig&, int, int, float, int k) { return k; }
static float noShift(int) { return 0.f; }
static float noShiftX(int) { return 0.f; }
static int noSamp(int, int) { return 0; }
// sc: piece pixels per canvas pixel (1 near, 2 far). xshift: the row's swing across the body (piece px); sampDy: where a
// pixel's content comes from, rows above or below (a bounce inside its own region)
template <typename RatioF, typename BulgeF, typename BackF, typename SideF = int (*)(const Fig&, int, int, float, int), typename ShiftF = float (*)(int),
          typename XShiftF = float (*)(int), typename SampF = int (*)(int, int)>
static void wrapLayer(Fig& F, const Fig& Lr, const RowInfo* rows, const TV& v, int sc, float dx0, float dy0, RatioF ratio, BulgeF bulge, BackF backMat, bool frontHalf, bool backHalf,
                      SideF sideMat = keepMat, ShiftF zshift = noShift, XShiftF xshift = noShiftX, SampF sampDy = noSamp) {
    remapOf(F, Lr);
    const float inv = 1.f / sc;
    const int yA = s_wrapA < 0 ? 0 : (s_wrapA + sc - 1) / sc * sc, yB = s_wrapB < Lr.h ? s_wrapB : Lr.h;
    for (int y = yA; y < yB; y += sc) {
        const int xl = rows[y].xl, xr = rows[y].xr;
        if (xl < 0) continue;
        const uint8_t* row = Lr.m + y * 128;
        const float c = (xl + xr + 1) * 0.5f, w = fmaxf(0.75f, (xr + 1 - xl) * 0.5f), d = w * ratio(y);
        const int bk = backHalf ? backMat(y, rows[y].back) : 0;
        const int Y = (int)floorf(y * inv + dy0 + 0.5f);
        const float zs = zshift(y), xs = xshift(y);
        for (int half = 0; half < 2; half++) {
            if ((half == 0 && !frontHalf) || (half == 1 && (!backHalf || !bk))) continue;
            if ((half == 1 && v.cs > 0.95f) || (half == 0 && v.cs < -0.95f)) continue;   // (the half you can't see)
            // each run of pixels begins and ends at the body's edge (no depth), so the halves meet with no gap
            float prevX = 0.f; bool have = false;
            for (int x = xl; x <= xr; x += sc) {
                int k = row[x], sy = y;
                if (!k) { have = false; continue; }
                if (half == 0) { int dy = sampDy(x, y); if (dy) { int yy = y - dy; if (yy >= 0 && yy < Lr.h && Lr.m[yy * 128 + x]) { sy = yy; k = Lr.m[yy * 128 + x]; } } }
                const float ex0 = x - c;
                if (!have) { prevX = (c + xs * v.cs + ex0 * v.cs - (x == xl ? 0.f : d * sqrtf(fmaxf(0.f, 1.f - (ex0 / w) * (ex0 / w)))) * (half == 0 ? 1.f : -1.f) * v.sn) * inv + dx0; have = true; }
                if (half == 1) k = bk;                                         // the back: plain cloth, no stitches
                float u = (x + 0.5f - c) / w; u = u < -1.f ? -1.f : u > 1.f ? 1.f : u;
                if (half == 0) k = sideMat(Lr, x, y, u, k);
                float uu = 1.f - u * u; float zf = uu > 0.f ? d * sqrtf(uu) : 0.f;
                float z = (half == 0 ? zf + bulge(x, y, true) : -zf - bulge(x, y, false)) + zs;
                float px = (x + 0.5f - c);
                float X = (c + xs * v.cs + px * v.cs - z * v.sn) * inv + dx0, Z = (px * v.sn + z * v.cs) * inv;
                float snx = Lr.nx[sy * 128 + x] * (1.f / 127.f), sny = Lr.ny[sy * 128 + x] * (1.f / 127.f);
                if (half == 1) { snx = u * 0.9f; sny *= 0.5f; }
                float sq = 1.f - snx * snx - sny * sny; float snz = (sq > 0.f ? sqrtf(sq) : 0.f) * (half == 0 ? 1.f : -1.f);
                float nx = snx * v.cs - snz * v.sn;
                if (have && fabsf(X - prevX) > 0.5f) {                          // fill the gap a stretch opens
                    int a2 = (int)floorf(X < prevX ? X : prevX), b2 = (int)floorf(X < prevX ? prevX : X);
                    for (int xx = a2; xx <= b2; xx++) zput(F, Lr, xx, Y, k, nx, sny, Z);
                } else zput(F, Lr, (int)floorf(X), Y, k, nx, sny, Z);
                prevX = X; have = true;
                if (x + sc > xr) {                                              // close the run at the far edge
                    float Xe = (c + xs * v.cs + (xr + 1 - c) * v.cs) * inv + dx0;
                    int a2 = (int)floorf(Xe < X ? Xe : X), b2 = (int)floorf(Xe < X ? X : Xe);
                    for (int xx = a2; xx <= b2; xx++) zput(F, Lr, xx, Y, k, nx, sny, Z);
                }
            }
        }
    }
}
// draw one stroke of a limb into the scratch layer, then lay it down at its depth
static void limbDown(Fig& F, Fig& T, int mats_nm, const Mat* mats, float depth) {
    for (int y = 0; y < T.h; y++)
        for (int x = 0; x < T.w; x++) {
            int k = T.m[y * 128 + x];
            if (!k) continue;
            zput(F, T, x, y, k, T.nx[y * 128 + x] / 127.f, T.ny[y * 128 + x] / 127.f, depth);
        }
    (void)mats_nm; (void)mats;
}
static void scratch(Fig& T, const Fig& F) { T.init(F.w / F.S, F.h / F.S, F.S); memcpy(T.mats, F.mats, sizeof T.mats); T.nm = F.nm; T.outline = F.outline; }
static void scratchS(Fig& T, const Fig& F, int S2) { T.init(48, 64, S2); memcpy(T.mats, F.mats, sizeof T.mats); T.nm = F.nm; T.outline = F.outline; }
// A person's pieces: the approved painter's trunk, head, what hangs behind, and what each hand holds, drawn once from the
// front at near scale with the soft things at rest. Every frame of every view, near or far, is made from them.
enum { PC_TRUNK, PC_HEAD, PC_BACK, PC_HELDR, PC_HELDL, PC_N };
static const int PIECE_STEPS = 2 + (PC_N - 1) + PC_N;          // the trunk in two, the other pieces, then each piece's rows
struct Pieces { uint32_t key, used; int S, built; Fig* L[PC_N]; RowInfo* rows; int y0[PC_N], y1[PC_N]; };   // built: how many of the steps are done (PC_N layers, then the rows)   // rows: PC_N x 128, each piece's rows (edges, and what its back is made of)
static Pieces s_pcs[4];                                         // two people, near and far
static uint32_t s_pcTick = 0;
static uint32_t recipeKey(const Recipe& r) { uint32_t h = 2166136261u; const uint8_t* b = (const uint8_t*)&r; for (unsigned i = 0; i < sizeof r; i++) { h ^= b[i]; h *= 16777619u; } return h | 1u; }
static Pieces* findPieces(uint32_t key, int S, bool claim) {
    s_pcTick++;
    int lru = 0;
    for (int i = 0; i < 4; i++) { if (s_pcs[i].key == key && s_pcs[i].S == S) { s_pcs[i].used = s_pcTick; return &s_pcs[i]; } if (s_pcs[i].used < s_pcs[lru].used) lru = i; }
    if (!claim) return nullptr;
    Pieces& P = s_pcs[lru];
    P.key = key; P.S = S; P.built = 0; P.used = s_pcTick;
    return &P;
}
// one step of a person's pieces: half the trunk, another piece, or one piece's rows (their edges, and what each back is
// made of). The layer being drawn is its own canvas: the same materials, numbered the same way every time.
static bool stepPieces(Pieces& P, const Recipe& r) {
    if (P.built >= PIECE_STEPS) return true;
    for (int i = 0; i < PC_N; i++) if (!P.L[i]) { P.L[i] = (Fig*)memSlow(sizeof(Fig)); if (!P.L[i]) return false; }
    if (!P.rows) { P.rows = (RowInfo*)memSlow(sizeof(RowInfo) * PC_N * 128); if (!P.rows) return false; }
    const uint8_t* part = r.part;
    const float SL = (float)P.S;
    const int st = P.built;
    Ctx c;
    if (st < 2 + (PC_N - 1)) {
        const int li = st < 2 ? PC_TRUNK : st - 1;                         // (steps 0, 1 the trunk; then head, back, held R, held L)
        Fig& L = *P.L[li];
        setupCtx(c, L, r, 0, P.S, st != 1);                               // (the trunk's second half goes on the first)
        switch (st) {
            case 0:
                drawLegs(c, part[KC_LEGS]);
                if (part[KC_LEGS] != P_SKIRT)                              // (trouser legs are strokes on the armature)
                    for (int y = (int)((c.p.hip + 4.f) * SL); y < L.h; y++) for (int x = 0; x < L.w; x++) L.m[y * 128 + x] = 0;
                drawGarment(c, part[KC_GARMENT]);
                break;
            case 1: drawOver(c, part[KC_OVER]); drawBelt(c, part[KC_BELT]); drawExtra(c, part[KC_EXTRA]); finish(c); break;
            case 2: drawHead(c); drawFace(c, part[KC_FACE]); drawHair(c, part[KC_HAIR], 1); drawHat(c, part[KC_HAT], 1); finish(c); break;
            case 3: drawBack(c, part[KC_BACK]); drawHair(c, part[KC_HAIR], 0); drawHat(c, part[KC_HAT], 0); break;
            case 4: if (part[KC_HELD_R]) drawHeldR(c, part[KC_HELD_R]); break;
            case 5: if (part[KC_HELD_L]) drawHeldL(c, part[KC_HELD_L]); break;
        }
    } else {                                                               // one piece's rows
        const int li = st - (2 + (PC_N - 1));
        static Fig* tmp = nullptr; if (!tmp) tmp = (Fig*)memSlow(sizeof(Fig)); if (!tmp) return false;   // (its own: never a canvas being painted)
        setupCtx(c, *tmp, r, 0, P.S);
        const int skinK = c.m[KS_SKIN], hairK = c.m[KS_HAIR];
        const bool bald = part[KC_HAIR] == P_NONE || part[KC_HAIR] == P_BALDING;
        const Fig& Lr = *P.L[li];
        P.y0[li] = 128; P.y1[li] = -1;
        for (int y = 0; y < 128; y++) {
            RowInfo& ri = P.rows[li * 128 + y]; ri.xl = -1; ri.xr = -1; ri.back = 0;
            if (y >= Lr.h) continue;
            int cnt[48] = {0}, best = 0;
            for (int x = 0; x < Lr.w; x++) { int kk = Lr.m[y * 128 + x]; if (!kk) continue; if (ri.xl < 0) ri.xl = (int16_t)x; ri.xr = (int16_t)x;
                if (kk != skinK && kk < 48 && !Lr.mats[kk - 1].detail) cnt[kk]++; }
            if (ri.xl < 0) continue;
            if (y < P.y0[li]) P.y0[li] = y; P.y1[li] = y;
            for (int kk = 1; kk < 48; kk++) if (cnt[kk] > cnt[best]) best = kk;
            if (li == PC_TRUNK) ri.back = (uint8_t)(best ? best : skinK);
            else if (li == PC_BACK) ri.back = (uint8_t)(best ? best : hairK);
            else if (li == PC_HEAD) { float uy = (y + 0.5f) / SL; ri.back = (uint8_t)(uy > c.p.hy + c.p.hry * 0.6f ? skinK : (best && best != hairK) ? best : bald ? skinK : hairK); }
        }
    }
    P.built++;
    return P.built >= PIECE_STEPS;
}
// the queue's step: scale | 0x100 only asks whether they're all built
static bool piecesStep(const Recipe& r, int scale) {
    const bool ask = (scale & 0x100) != 0; scale &= 0xFF;
    Pieces* P = findPieces(recipeKey(r), scale, !ask);
    if (!P) return false;
    if (ask) return P->built >= PIECE_STEPS;
    return stepPieces(*P, r);
}
// all of a person's pieces at this scale, now (for frames painted outside the queue: sheets, tests)
static const Pieces* piecesFor(const Recipe& r, Ctx& c, const Fig& F) {
    (void)c;
    Pieces* P = findPieces(recipeKey(r), F.S, true);
    while (P->built < PIECE_STEPS) if (!stepPieces(*P, r) && P->built < PIECE_STEPS && !P->rows) return nullptr;
    return P;
}
// stage: -1 the whole frame at once; else one part of it (0 the depth cleared, 1 what hangs behind, 2-5 the trunk a quarter
// at a time, 6-7 the head in halves, 8 the legs, 9 the arms, 10 what's held and the profile's face), so a frame can be
// built over several ticks. Every part lays down exactly what the whole would have. zb: the canvas's depth.
static const int TURN_STAGES = 11;
static void paintTurned(const Recipe& r, uint8_t frame, bool hi, Ctx& c, int stage = -1, int16_t* zb = nullptr) {
    Fig& F = *c.f;
    if (!zb) { if (!s_zbMain) s_zbMain = (int16_t*)memSlow(sizeof(int16_t) * 128 * 128); zb = s_zbMain; if (!zb) return; }
    s_zb = zb;
    auto at = [&](int st) { return stage < 0 || stage == st; };
    if (at(0)) for (int i = 0, n = F.h * 128; i < n; i++) s_zb[i] = -32768;
    if (stage == 0) return;
    const uint8_t view = (uint8_t)((frame >> 4) % 5), pose = (uint8_t)(frame & 15);
    const bool walking = pose >= FR_WALK0 && pose < FR_N;
    const float ph = walking ? (pose - FR_WALK0) / 8.f : 0.f, W2 = 6.2832f;
    TV v; v.th = view * 0.7854f; v.cs = cosf(v.th); v.sn = sinf(v.th); v.S = F.S;
    const float S = (float)F.S;
    const bool fem = r.sex && r.build != KB_CHILD;
    const uint8_t* P = r.part;
    // the approved pose at rest (the walk moves the armature, not the drawings), with the soft things for this beat
    Pose p = poseFor(r.build, pose == FR_ACT ? FR_ACT : 0, r.sex, r.age);
    {
        Pose pw = poseFor(r.build, walking ? pose : 0, r.sex, r.age);
        p.bust = pw.bust; p.hemSw = pw.hemSw; p.hair = pw.hair;
    }
    c.p = p;
    const float k = r.build == KB_CHILD ? 0.7f : 1.f;
    // ---- the armature (body space: x across, y down, z forward; figure units)
    const float ru = (r.build == KB_CHILD ? 1.2f : fem ? 1.45f : 1.75f) + (c.chemise ? 0.45f : 0.f) + (r.build == KB_STOCKY ? 0.3f : 0.f);
    const float rf = (r.build == KB_CHILD ? 1.0f : fem ? 1.05f : 1.35f);
    float sway = walking ? 0.35f * sinf(W2 * ph) * k : 0.f;
    // legs first: the stance foot sets how high the body rides
    struct Leg { float hx, hy, hz, kx, ky, kz, ax, ay, az; } leg[2];
    const float legX[2] = {-(fem ? 2.2f : 2.7f), fem ? 2.3f : 2.8f};
    const float hipY = p.hip + 3.f, ankY = p.G - 4.f, Lt = (ankY - hipY) * 0.5f, Ls = Lt;
    float lowest = -1e9f;
    for (int i = 0; i < 2; i++) {
        float th = 0.f, kb = 0.f;
        if (walking) {
            const bool longs = P[KC_GARMENT] == P_DRESS || P[KC_GARMENT] == P_ROBE || P[KC_GARMENT] == P_RAGROBE || P[KC_LEGS] == P_SKIRT;
            float q = ph + (i ? 0.f : 0.5f), cq = cosf(W2 * q), sq = sinf(W2 * q), sw = sq < 0.f ? -sq : 0.f;
            th = (longs ? 0.26f : 0.42f) * cq * k;
            kb = (0.05f + 1.0f * powf(sw, 1.2f)) * k;
        }
        Leg& L = leg[i];
        L.hx = legX[i]; L.hy = hipY; L.hz = 0.f;
        L.kx = L.hx; L.ky = L.hy + Lt * cosf(th); L.kz = Lt * sinf(th);
        L.ax = L.hx; L.ay = L.ky + Ls * cosf(th - kb); L.az = L.kz + Ls * sinf(th - kb);
        lowest = fmaxf(lowest, L.ay);
    }
    const float bob = walking ? (ankY - lowest) : 0.f;           // the body rides on the planted foot
    for (int i = 0; i < 2; i++) { leg[i].ay += bob; leg[i].ky += bob; leg[i].hy += bob; }
    // arms: from the approved shoulder, elbow and hand
    struct ArmJ { float sx, sy, sz, ex, ey, ez, hx, hy, hz; } arm[2];
    for (int i = 0; i < 2; i++) {
        const float side = i ? 1.f : -1.f;
        bool raised = side > 0 && p.act;
        float shx = side * (p.rw0 + (fem ? -0.2f : 0.6f) + ru * 0.35f) + p.lean * 0.5f, shy = p.sy + 1.8f;
        float hxF = side < 0 ? p.lhx - p.cx : p.rhx - p.cx, hyF = side < 0 ? p.lhy : p.rhy;
        if (!raised) hxF = shx + side * 0.8f;
        float exF = raised ? shx + 3.5f : shx + side * 0.6f, eyF = raised ? shy + 4.f : shy + p.arm * 0.47f;
        ArmJ& A = arm[i];
        A.sx = shx; A.sy = shy + bob; A.sz = 0.f;
        float Lu = sqrtf((exF - shx) * (exF - shx) + (eyF - shy) * (eyF - shy)), Lf = sqrtf((hxF - exF) * (hxF - exF) + (hyF - eyF) * (hyF - eyF));
        if (raised || !walking) { A.ex = exF; A.ey = eyF + bob; A.ez = raised ? 1.5f : 0.f; A.hx = hxF; A.hy = hyF + bob; A.hz = raised ? 2.5f : 0.f; }
        else {
            float q = ph + (i ? 0.5f : 0.f), al = 0.42f * cosf(W2 * q) * k, be = 0.15f + 0.35f * fmaxf(0.f, cosf(W2 * q)) * k;
            A.ex = shx + side * 0.6f; A.ey = shy + bob + Lu * cosf(al); A.ez = Lu * sinf(al);
            A.hx = A.ex + side * 0.2f; A.hy = A.ey + Lf * cosf(al + be); A.hz = A.ez + Lf * sinf(al + be);
        }
    }
    // projection of a body-space point (figure units) to raw pixels, and its depth
    const float CX = p.cx + sway;
    auto prX = [&](float x, float z) { return ((CX + x * v.cs - z * v.sn) + 0.5f) * S - 0.5f; };
    auto prZ = [&](float x, float z) { return (x * v.sn + z * v.cs) * S; };
    // ---- 1-3. the person's pieces (drawn once: trunk, head, what hangs behind, what's held)
    const Pieces* PCs = piecesFor(r, c, F);
    if (!PCs) return;
    const Fig& T = *PCs->L[PC_TRUNK]; const Fig& H = *PCs->L[PC_HEAD]; const Fig& B = *PCs->L[PC_BACK];
    const float SL = (float)PCs->S; const int sc = PCs->S / F.S;       // (pieces at the frame's own scale)
    c.f = &F;
    // the materials the backs of things are made of
    const int skinK = c.m[KS_SKIN];
    // bulges, in raw pixels
    const int bust = bodyBust(r);
    const float br = 1.55f + bust * 0.4f, bxo = 1.25f + bust * 0.28f, bcy = p.sy + 4.6f + bust * 0.25f - 0.4f + p.bust * (0.55f + bust * 0.25f);
    const float trunkBot = p.hip + 2.f;
    const float bustTop = bcy - br, bustBot = bcy + br, bellyTop = p.hip - 10.f, seatTop = p.hip - 2.f, seatBot = p.hip + 5.f;
    auto trunkBulge = [&](int x, int y, bool front) -> float {
        float ux = (x + 0.5f) / SL - p.cx, uy = (y + 0.5f) / SL;
        if (front ? !((fem && uy > bustTop && uy < bustBot) || (p.belly && uy > bellyTop && uy < p.hip + 4.f)) : !(uy > seatTop && uy < seatBot)) return 0.f;
        float b = 0.f;
        if (front) {
            if (fem) for (int s2 = -1; s2 <= 1; s2 += 2) {
                float a = (ux - s2 * bxo) / br, bb = (uy - bcy) / (br * 0.85f), q = 1.f - a * a - bb * bb;
                if (q > 0.f) b = fmaxf(b, br * 0.95f * sqrtf(q));
            }
            if (p.belly && !r.sex) { float a = (ux - 1.f) / (p.rw0 + 1.f), bb = (uy - (p.hip - 3.f) - p.bust * 0.8f) / 7.f, q = 1.f - a * a - bb * bb; if (q > 0.f) b = fmaxf(b, 2.2f * sqrtf(q)); }
        } else {
            float a = ux / (p.rw0 + 0.5f), bb = (uy - (p.hip + 1.5f)) / 3.5f, q = 1.f - a * a - bb * bb;   // the seat
            if (q > 0.f) b = (fem ? 1.4f + bodyHips(r) * 0.3f : 0.8f) * sqrtf(q);
        }
        return b * SL;
    };
    auto trunkRatio = [&](int y) { float uy = (y + 0.5f) / SL; return uy < p.sy + 2.f ? 0.8f : uy < trunkBot ? (fem ? 0.58f : 0.62f) : 0.82f; };
    auto headBulge = [&](int x, int y, bool front) -> float {
        float ux = (x + 0.5f) / SL - (p.cx + p.lean), uy = (y + 0.5f) / SL - p.hy;
        if (!front) { float a = ux / p.hrx, bb = (uy + 0.5f) / (p.hry * 0.8f), q = 1.f - a * a - bb * bb; return q > 0.f ? 0.7f * sqrtf(q) * SL : 0.f; }
        float b = 0.f;
        { float a = ux / 0.7f, bb = (uy - 1.4f) / 1.4f, q = 1.f - a * a - bb * bb; if (q > 0.f) b = fmaxf(b, 1.1f * sqrtf(q)); }   // the nose
        { float a = ux / 1.6f, bb = (uy - (p.hry - 0.6f)) / 1.2f, q = 1.f - a * a - bb * bb; if (q > 0.f) b = fmaxf(b, 0.45f * sqrtf(q)); }   // the chin
        return b * SL;
    };
    auto headRatio = [&](int y) { float uy = (y + 0.5f) / SL; return uy > p.hy + p.hry * 0.75f ? 0.95f : 1.0f; };
    // ---- 4. lay it all down, deepest first doesn't matter: the depth test sorts it
    const float dyRaw = bob * S, dxRaw = sway * S;
    const bool longsT = P[KC_GARMENT] == P_DRESS || P[KC_GARMENT] == P_ROBE || P[KC_GARMENT] == P_RAGROBE || P[KC_LEGS] == P_SKIRT;
    const float hemZ = walking ? (longsT ? 1.7f : 1.0f) * sinf(W2 * ph * 2.f - 1.1f) * k : 0.f;          // the hem swung by each stride
    const float trail = walking ? (1.1f + 0.45f * sinf(W2 * ph * 2.f - 1.4f)) * k : 0.f;                 // a cloak, long hair: behind the walk
    auto skirtShift = [&](int y) -> float { float uy = (y + 0.5f) / SL, t = (uy - (p.hip + 1.f)) / (p.G - p.hip - 1.f); return t > 0.f ? hemZ * t * sqrtf(t) * SL : 0.f; };
    auto trailShift = [&](int y) -> float { float uy = (y + 0.5f) / SL, t = (uy - p.sy) / (p.G - p.sy); return t > 0.f ? -trail * t * SL : 0.f; };
    auto hemSwing = [&](int y) -> float { float uy = (y + 0.5f) / SL, t = (uy - p.hip) / (p.G - p.hip); return t > 0.f ? p.hemSw * t * sqrtf(t) * SL : 0.f; };
    auto hairSwing = [&](int y) -> float { float uy = (y + 0.5f) / SL, t = (uy - p.hy) / (p.G - p.hy); return t > 0.f ? p.hair * t * SL : 0.f; };
    const float bcy0 = p.sy + 4.6f + bust * 0.25f - 0.4f;
    const int bustDy = (int)floorf(p.bust * (0.55f + bust * 0.25f) * SL + 0.5f), bellyDy = (int)floorf(p.bust * 0.8f * SL + 0.5f);
    auto bounce = [&](int x, int y) -> int {
        float ux = (x + 0.5f) / SL - p.cx, uy = (y + 0.5f) / SL;
        if (fem && bustDy && uy > bcy0 - br - 0.6f && uy < bcy0 + br + 0.6f + bustDy / SL)
            for (int s2 = -1; s2 <= 1; s2 += 2) { float a2 = (ux - s2 * bxo) / (br + 0.5f), b2 = (uy - bcy0 - bustDy / SL * 0.5f) / (br + 0.5f); if (a2 * a2 + b2 * b2 < 1.f) return bustDy; }
        if (p.belly && !r.sex && bellyDy && uy > p.hip - 10.f && uy < p.hip + 4.f) { float a2 = (ux - 1.f) / (p.rw0 + 1.f), b2 = (uy - (p.hip - 3.f)) / 7.f; if (a2 * a2 + b2 * b2 < 1.f) return bellyDy; }
        return 0;
    };
    auto fromRow = [](int, int back) { return back; };
    auto band = [&](int li, int q, int n) { const int a0 = PCs->y0[li], a1 = PCs->y1[li] + 1; s_wrapA = stage < 0 ? 0 : a0 + (a1 - a0) * q / n; s_wrapB = stage < 0 ? (1 << 30) : a0 + (a1 - a0) * (q + 1) / n; };
    if (at(1)) wrapLayer(F, B, PCs->rows + PC_BACK * 128, v, sc, dxRaw, dyRaw, [&](int) { return 0.55f; }, [&](int, int, bool) { return 0.f; },
              fromRow, false, true, keepMat, trailShift, hairSwing);
    if (stage < 0 || (stage >= 2 && stage <= 5)) band(PC_TRUNK, stage - 2, 4);
    if (stage < 0 || (stage >= 2 && stage <= 5)) wrapLayer(F, T, PCs->rows + PC_TRUNK * 128, v, sc, dxRaw, dyRaw, trunkRatio, trunkBulge, fromRow, true, true, keepMat, skirtShift, hemSwing, bounce);
    if (stage < 0 || stage == 6 || stage == 7) band(PC_HEAD, stage - 6, 2);
    if (stage < 0 || stage == 6 || stage == 7) wrapLayer(F, H, PCs->rows + PC_HEAD * 128, v, sc, dxRaw, dyRaw, headRatio, headBulge, fromRow, true, true, [&](const Fig& Lr, int x, int y, float u, int kk) -> int {
        // the side of the head, as a profile shows it: temple, cheek and jaw (or beard) from the eyes down; hair above
        float uy = (y + 0.5f) / SL;
        if (view != 2) return kk;                                          // (only the profile needs the side of the head)
        if (fabsf(u) < 0.66f || uy < p.hy - 0.8f || uy > p.hy + p.hry - 0.3f) return kk;
        int xs = (int)floorf((p.cx + p.lean + (u > 0.f ? 0.32f : -0.32f) * p.hrx) * SL);
        int ck = Lr.at(xs, y);
        if (ck == skinK) return skinK;
        if (ck && ck != skinK && !Lr.mats[ck - 1].detail) return ck;      // a beard, a hat brim's shadow, a hood
        (void)x; return kk;
    });
    // ---- 5. the limbs: the approved strokes at the projected joints, each at its depth
    const int sleeve = P[KC_GARMENT] == P_PLATE || P[KC_GARMENT] == P_MAIL ? c.m[KS_METAL] : P[KC_OVER] == P_CLOAK ? c.m[KS_OVER] : c.chemise ? c.chemise : c.m[KS_MAIN];
    const bool longs = P[KC_GARMENT] == P_DRESS || P[KC_GARMENT] == P_ROBE || P[KC_GARMENT] == P_RAGROBE || P[KC_LEGS] == P_SKIRT;
    s_wrapA = 0; s_wrapB = 1 << 30;
    if (at(8)) for (int i = 0; i < 2; i++) {
        const float side = i ? 1.f : -1.f;
        const Leg& L = leg[i];
        // a leg: trouser or hose strokes (or skin), then the boot; the approved radii
        int lm = P[KC_LEGS] == P_TROUSERS || P[KC_LEGS] == P_HOSE ? (i ? variant(F, c.m[KS_LEGS], 1.03f) : c.m[KS_LEGS]) : P[KC_LEGS] == P_GREAVES ? c.m[KS_METAL] : c.m[KS_LEGS];
        float r0 = P[KC_LEGS] == P_HOSE ? 1.9f : 2.4f, r1 = P[KC_LEGS] == P_HOSE ? 1.4f : 1.9f;
        float hx = prX(L.hx, L.hz), hy = L.hy * S, kx = prX(L.kx, L.kz), ky = L.ky * S, ax = prX(L.ax, L.az), ay = L.ay * S;
        float dLeg = prZ(L.hx, (L.hz + L.az) * 0.5f) + 0.5f * S;
        F.zb = s_zb;
        if (!longs) {
            F.zcur = (int16_t)(dLeg * 16.f);
            sweep(F, (hx + 0.5f) / S - 0.5f, (hy + 0.5f) / S - 0.5f, (kx + 0.5f) / S - 0.5f, (ky + 0.5f) / S - 0.5f, r0, (r0 + r1) * 0.5f, lm);
            sweep(F, (kx + 0.5f) / S - 0.5f, (ky + 0.5f) / S - 0.5f, (ax + 0.5f) / S - 0.5f, (ay + 0.5f) / S - 0.5f, (r0 + r1) * 0.5f, r1, lm);
        }
        // the boot: its shaft up the shin, the toe forward
        F.zcur = (int16_t)((prZ(L.ax, L.az) + 1.2f * S) * 16.f);
        const float w = fem ? 1.6f : 2.1f;
        float fx0 = (ax + 0.5f) / S - 0.5f, fy0 = (ay + 0.5f) / S - 0.5f;
        float tdx = side * 0.8f * v.cs - 1.6f * v.sn;                     // the toe: a little out, and forward
        sweep(F, fx0, fy0 - 0.5f, fx0, fy0 + 2.8f, w, w + 0.2f, c.m[KS_LEATHER]);
        F.ellipse(fx0 + tdx, fy0 + 3.2f, w + 0.9f * fabsf(v.cs) + 0.6f * fabsf(v.sn), 1.f, c.m[KS_LEATHER]);
        F.zb = nullptr;
    }
    if (at(9)) for (int i = 0; i < 2; i++) {
        const ArmJ& A = arm[i];
        float sx = (prX(A.sx, A.sz) + 0.5f) / S - 0.5f, sy = A.sy, ex = (prX(A.ex, A.ez) + 0.5f) / S - 0.5f, ey = A.ey, hx = (prX(A.hx, A.hz) + 0.5f) / S - 0.5f, hy = A.hy;
        float dArm = prZ(A.sx, (A.sz + A.hz) * 0.5f) + (ru + 0.6f) * S;
        F.zb = s_zb; F.zcur = (int16_t)(dArm * 16.f);
        F.ellipse(sx, sy, ru + 0.4f, ru + 0.2f, sleeve);
        sweep(F, sx, sy, ex, ey, ru, ru * 0.85f, sleeve);
        sweep(F, ex, ey, hx, hy - 0.5f, ru * 0.8f, rf, sleeve);
        if (c.chemise) F.ellipse(hx, hy - 1.2f, rf + 0.3f, 0.6f, c.m[KS_TRIM]);
        F.ellipse(hx, hy + 0.6f, 1.35f, 1.5f, skinK);
        F.zb = nullptr;
    }
    // ---- 6. what's held: the cached pieces, carried to the projected hands
    if (at(10)) for (int i = 0; i < 2; i++) {
        const Fig& Hd = *PCs->L[i ? PC_HELDR : PC_HELDL];
        if (!(i ? P[KC_HELD_R] : P[KC_HELD_L])) continue;
        const ArmJ& A = arm[i];
        float fhx = i ? p.rhx : p.lhx, fhy = i ? p.rhy : p.lhy;
        if (!(i && p.act)) fhx = p.cx + A.sx + (i ? 0.8f : -0.8f);
        float tx = (prX(A.hx, A.hz) + 0.5f) / S - 0.5f - fhx, ty = A.hy - fhy;
        int ox = (int)floorf(tx * S + 0.5f), oy = (int)floorf(ty * S + 0.5f);
        float dH = prZ(A.hx, A.hz) + (ru + 1.2f) * S;
        remapOf(F, Hd);
        const RowInfo* hr = PCs->rows + (i ? PC_HELDR : PC_HELDL) * 128;
        for (int y = PCs->y0[i ? PC_HELDR : PC_HELDL] & ~(sc - 1); y <= PCs->y1[i ? PC_HELDR : PC_HELDL]; y += sc) if (hr[y].xl >= 0) for (int x = hr[y].xl & ~(sc - 1); x <= hr[y].xr; x += sc) { int kk = Hd.m[y * 128 + x]; if (kk) zput(F, Hd, x / sc + ox, y / sc + oy, kk, Hd.nx[y * 128 + x] / 127.f, Hd.ny[y * 128 + x] / 127.f, dH); }
    }
    c.f = &F;
    // ---- 7. in profile, the near eye, brow and lips (the approved face's colours), set into the profile's skin
    if (at(10) && view == 2) {
        const int skin = c.m[KS_SKIN];
        int white = F.mat(detail(232, 228, 220)), eye = c.eye;
        uint8_t irisKm = r.mat[KS_HAIR] <= KM_HAIR_BROWN ? KM_OAK : r.mat[KS_HAIR] == KM_HAIR_FLAX ? KM_WOAD : r.mat[KS_HAIR] == KM_HAIR_AUBURN ? KM_MOSS : r.mat[KS_HAIR] >= KM_HAIR_GREY ? KM_SLATE : KM_LEATHER;
        if ((r.marks & KF_SHEEN) && r.mat[KS_HAIR] == KM_HAIR_BLACK && fem) irisKm = KM_LEATHER_DK;
        int iris = tint(c, irisKm, 1, 0.9f, 0.9f, 0.9f), deep = tint(c, r.mat[KS_SKIN], 0, 0.82f, 0.8f, 0.8f);
        int brow = (r.marks & KF_BROWS) || fem ? tint(c, r.mat[KS_HAIR], 0, 0.9f, 0.9f, 0.9f) : deep;
        int lip = tint(c, KM_ROSE, (r.marks & KF_ROUGE) ? 1 : 0, 1.0f, 0.92f, 0.95f);
        auto front = [&](int row) { for (int x = 0; x < F.w; x++) if (F.m[row * 128 + x] == skin) return x; return -1; };
        auto put = [&](int x, int y, int kk) { if (x >= 0 && y >= 0 && x < F.w && y < F.h && F.m[y * 128 + x] == skin) F.raw(x, y, kk); };
        int ey = (int)floorf((p.hy + 0.5f + bob) * S + 0.5f), xf = front(ey);
        if (xf >= 0 && P[KC_HAT] != P_GREATHELM) {
            if (F.S >= 2) {
                int ex = xf + 3;
                put(ex, ey, iris); put(ex + 1, ey, white);
                put(ex - 1, ey - 1, eye); put(ex, ey - 1, eye); put(ex + 1, ey - 1, eye);
                if (fem) put(ex + 2, ey - 2, eye);                                    // the lash's flick
                put(ex - 1, ey - 3, brow); put(ex, ey - 3, brow); put(ex + 1, ey - 3, brow);
                {   // the ear: at the middle of the head's depth, below the brow
                    int ery = (int)floorf((p.hy + 1.f + bob) * S + 0.5f), xa = -1, xb = -1;
                    for (int x = 0; x < F.w; x++) { int kk = F.m[ery * 128 + x]; if (kk == skin || kk == c.m[KS_HAIR]) { if (xa < 0) xa = x; xb = x; } }
                    if (xa >= 0) { int ecx = (xa + xb) / 2 + 1, sh2 = tint(c, r.mat[KS_SKIN], 0, 0.86f, 0.84f, 0.84f);
                        for (int dy2 = -2; dy2 <= 2; dy2++) for (int dx2 = -1; dx2 <= 1; dx2++) if (dx2 * dx2 * 4 + dy2 * dy2 <= 5) { int xx = ecx + dx2, yy = ery + dy2; if (xx >= 0 && yy >= 0 && xx < F.w && yy < F.h && (F.m[yy * 128 + xx] == skin || F.m[yy * 128 + xx] == c.m[KS_HAIR])) F.rawN(xx, yy, skin, dx2 * 0.5f, dy2 * 0.3f); }
                        put(ecx, ery, sh2); put(ecx, ery + 1, sh2); }
                }
                int my = (int)floorf((p.hy + p.hry * 0.58f + bob) * S + 0.5f), mf = front(my);
                if (mf >= 0) { put(mf + 1, my, lip); if (fem) put(mf + 1, my + 1, lip); }
            } else put(xf + 1, ey, eye);
        }
    }
}
