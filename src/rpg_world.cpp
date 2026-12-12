// Rogue Mantis: places, and what you know of them.
//
// The plane is cut into CELL-sized squares centred on the origin. Whether a square holds a place, what kind, where and
// what it's called is a pure function of the world seed and the cell: the same world always has the same places, and
// the land between them is MantisPlanet's panorama, regenerated from the same seed as you pass and never stored.
//
// What you *know* is saved: places you've visited, places you've heard of (a rumour: a rough mark with an uncertainty
// that arriving confirms), places a quest sent you to. When you fall, the world is reseeded around you, and the places
// you knew are carried into the new world where they were: the new world is generated around them.
#include "rpg_int.h"
#include "universe.h"
#include "field.h"
#include "haptics.h"
#include "audio.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

namespace mantis {
namespace rpg {

const SiteDef SITE_DEFS[ST_N] = {
    {"", ""}, {"HEARTH", "A FIRE TO SLEEP BY"}, {"VILLAGE", "FOLK AND THEIR TROUBLES"}, {"TOWN", "WALLS, A MARKET, AN INN"},
    {"FARM", "FIELDS AND A FARMHOUSE"}, {"SHRINE", "A PLACE TO PRAY"}, {"RUIN", "OLD WALLS, NEW THIEVES"},
    {"STONE", "CARVINGS THAT REMEMBER"}, {"LAIR", "SOMETHING SLEEPS HERE"}, {"TOWER", "ORRIN VAEL'S TOWER"},
    {"MINE", "A SHAFT INTO THE HILL"}, {"DUNGEON", "STAIRS DOWN INTO THE DARK"}, {"CAVE", "A MOUTH IN THE ROCK"}};


float distTo(float x, float y) { float dx = x - L->s.px, dy = y - L->s.py; return sqrtf(dx * dx + dy * dy); }
static inline int16_t cellOf(float v) { return (int16_t)floorf((v + CELL * 0.5f) / CELL); }

void siteName(uint8_t kind, uint32_t seed, char* out, int n) {
    static const char PRE[24][9] = {"ASH", "BRACKEN", "CINDER", "DUSK", "ELDER", "FERN", "GLOAM", "HOLLOW", "IVY", "LARK",
                                        "MOTH", "NETTLE", "OWL", "RUSH", "SLOE", "THISTLE", "WREN", "YEW", "MERE", "BRAM",
                                        "HEATHER", "CROW", "WILLOW", "SORROW"};
    static const char HAM[6][6] = {"STEAD", "WICK", "FORD", "HAM", "BY", "COTE"};
    static const char SUF[ST_N][3][13] = {
        {"", "", ""}, {" HEARTH", " CAMP", " FIRE"}, {"", "", ""}, {"", "", ""}, {" FARM", " CROFT", " FIELDS"},
        {" SHRINE", " CHAPEL", " BELL"}, {" KEEP", " BARROW", " WALLS"}, {" STONE", " STONES", " CIRCLE"},
        {" DEN", " HOLLOW", " DARK"}, {" TOWER", " TOWER", " TOWER"}, {" MINE", " DIGGINGS", " DELF"},
        {" UNDERCROFT", " DEEPS", " VAULT"}, {" CAVE", " GROTTO", " HOLE"}};
    static const char TOWN[4][8] = {"BRIDGE", "MARKET", "MINSTER", "BURY"};
    const char* p = PRE[hash32(seed) % 24u];
    if (kind == ST_VILLAGE) snprintf(out, n, "%s%s", p, HAM[hash32(seed ^ 0x55u) % 6u]);
    else if (kind == ST_TOWN) snprintf(out, n, "%s %s", p, TOWN[hash32(seed ^ 0x77u) % 4u]);
    else snprintf(out, n, "%s%s", p, SUF[kind < ST_N ? kind : 0][hash32(seed ^ 0xAAu) % 3u]);
}


// ------------------------------------------------------------------------------------------------ the seeded places
Site siteAtCell(int16_t cx, int16_t cy, bool* exists) {
    Site st;
    memset(&st, 0, sizeof st);
    st.cx = cx; st.cy = cy; st.known = -1;
    *exists = false;
    const uint32_t seed = L->s.seed;
    if (cx == 0 && cy == 0) {                                // where you wake: a fire, in every world
        st.kind = ST_HEARTH; st.x = HEARTH0_X; st.y = HEARTH0_Y; st.seed = hash32(seed ^ 0xF1A5u);
        snprintf(st.name, sizeof st.name, "THE FIRST HEARTH");
        *exists = true; return st;
    }
    if (cx == cellOf(TOWER_X) && cy == cellOf(TOWER_Y)) {    // and Orrin's tower, north-east of it
        st.kind = ST_TOWER; st.x = TOWER_X; st.y = TOWER_Y; st.seed = 0xA71C0u;
        snprintf(st.name, sizeof st.name, "ORRIN'S TOWER");
        *exists = true; return st;
    }
    uint32_t h = h32(seed ^ 0x51AEu, (uint32_t)cx * 73856093u ^ (uint32_t)cy * 19349663u);
    int ring = abs(cx) > abs(cy) ? abs(cx) : abs(cy);
    float chance = ring <= 1 ? 0.8f : 0.6f;
    if (frand01(h) > chance) return st;
    float d = (float)ring;
    float w[ST_N];
    for (int i = 0; i < ST_N; i++) w[i] = 0.f;
    w[ST_HEARTH] = 0.15f; w[ST_VILLAGE] = 0.14f; w[ST_TOWN] = ring >= 2 ? 0.06f : 0.f; w[ST_FARM] = 0.11f;
    w[ST_SHRINE] = 0.08f; w[ST_RUIN] = 0.07f + 0.01f * d; w[ST_STONE] = 0.08f;
    w[ST_LAIR] = ring <= 1 ? 0.02f : 0.04f + 0.015f * d; w[ST_MINE] = 0.06f; w[ST_DUNGEON] = ring <= 1 ? 0.f : 0.03f + 0.01f * d; w[ST_CAVE] = 0.06f;
    if (sflag(L->s, SF_DEEP_DREAM)) { w[ST_LAIR] *= 1.6f; w[ST_SHRINE] *= 1.4f; w[ST_CAVE] *= 1.5f; w[ST_DUNGEON] *= 1.5f; }
    if (sflag(L->s, SF_WAKE_DREAM)) { w[ST_VILLAGE] *= 1.5f; w[ST_TOWN] *= 1.6f; w[ST_FARM] *= 1.4f; w[ST_HEARTH] *= 1.3f; }
    float tot = 0.f;
    for (int i = 0; i < ST_N; i++) tot += w[i];
    float r = frand01(h ^ 0x1u) * tot;
    uint8_t k = ST_HEARTH;
    for (int i = 1; i < ST_N; i++) { if (r < w[i]) { k = (uint8_t)i; break; } r -= w[i]; }
    st.kind = k;
    st.x = cx * CELL + (frand01(h ^ 0x2u) - 0.5f) * CELL * 0.62f;
    st.y = cy * CELL + (frand01(h ^ 0x3u) - 0.5f) * CELL * 0.62f;
    st.seed = hash32(h ^ 0x4u);
    siteName(k, st.seed, st.name, sizeof st.name);
    *exists = true;
    return st;
}

// ------------------------------------------------------------------------------------------------ knowledge
Site siteFromKnown(int i) {
    const Known& k = L->s.known[i];
    Site st;
    memset(&st, 0, sizeof st);
    st.kind = k.kind; st.flags = k.flags; st.known = (int8_t)i;
    st.x = k.x; st.y = k.y; st.seed = k.seed;
    st.cx = cellOf(st.x); st.cy = cellOf(st.y);
    if (k.kind == ST_TOWER) snprintf(st.name, sizeof st.name, "ORRIN'S TOWER");
    else if (fabsf(st.x - HEARTH0_X) < 0.5f && fabsf(st.y - HEARTH0_Y) < 0.5f) snprintf(st.name, sizeof st.name, "THE FIRST HEARTH");
    else siteName(k.kind, k.seed, st.name, sizeof st.name);
    return st;
}
int knownAt(float x, float y, float r) {
    for (int i = 0; i < L->s.nKnown; i++) {
        float dx = L->s.known[i].x - x, dy = L->s.known[i].y - y;
        if (dx * dx + dy * dy < r * r) return i;
    }
    return -1;
}
// remember a place (or add to what you know of it); errM > 0 is a rumour's uncertainty
int knowPlace(const Site& st, uint8_t flags, float errM) {
    Save& s = L->s;
    int i = knownAt(st.x, st.y, 2.f);
    if (i < 0) {
        if (s.nKnown >= MAX_KNOWN) {                       // forget the oldest rumour that came to nothing
            int drop = -1;
            for (int k = 0; k < s.nKnown; k++) if (s.known[k].flags == KN_RUMOUR) { drop = k; break; }
            if (drop < 0) return -1;
            for (int k = drop; k + 1 < s.nKnown; k++) s.known[k] = s.known[k + 1];
            s.nKnown--;
        }
        i = s.nKnown++;
        Known& k = s.known[i];
        k.x = (int16_t)st.x; k.y = (int16_t)st.y; k.kind = st.kind; k.flags = 0; k.seed = st.seed; k.pad = 0;
        k.err = (uint8_t)fminf(250.f, errM * 0.5f);
        L->nearDirty = true;
    }
    Known& k = s.known[i];
    if (flags & KN_VISITED) { k.err = 0; k.flags &= (uint8_t)~KN_RUMOUR; }
    k.flags |= flags;
    if ((k.flags & KN_VISITED)) k.flags &= (uint8_t)~KN_RUMOUR;
    dirty();
    return i;
}

void rumourCentre(const Known& k, float& x, float& y) {
    x = k.x; y = k.y;
    if (!(k.flags & KN_RUMOUR) || (k.flags & KN_VISITED) || !k.err) return;
    float a = frand01(k.seed ^ 0xC17Cu) * kTau, r = k.err * 2.f * (0.25f + 0.6f * frand01(k.seed ^ 0x51Du));
    x += cosf(a) * r; y += sinf(a) * r;
}

// a rumour: the nearest place of a kind you don't know yet, marked roughly where it is
bool rumourOfKind(uint8_t kind, float maxD, uint32_t salt, char* out, int n) {
    int16_t pcx = cellOf(L->s.px), pcy = cellOf(L->s.py);
    int R = (int)(maxD / CELL) + 1;
    float best = maxD; Site pick; bool got = false;
    for (int dy = -R; dy <= R; dy++)
        for (int dx = -R; dx <= R; dx++) {
            bool ex; Site st = siteAtCell((int16_t)(pcx + dx), (int16_t)(pcy + dy), &ex);
            if (!ex || (kind != ST_NONE && st.kind != kind) || knownAt(st.x, st.y, 4.f) >= 0) continue;
            float d = distTo(st.x, st.y);
            if (d < best && d > 25.f) { best = d; pick = st; got = true; }
        }
    if (!got) return false;
    int m = mastery(SK_CARTOGRAPHY);
    float err = m >= 3 ? 0.f : (55.f + frand01(salt) * 35.f) * (m >= 1 ? 0.7f : 1.f) * (L->s.equipC == IT_MAPCASE ? 0.6f : 1.f);
    if (knowPlace(pick, KN_RUMOUR, err) < 0) return false;          // (the journal's full of places you've been: no room for talk)
    practice(SK_CARTOGRAPHY, 1.5f);
    if (out) snprintf(out, n, "%s", pick.name);
    return true;
}

// ------------------------------------------------------------------------------------------------ the near places
void worldRefreshNear(bool force) {
    Save& s = L->s;
    int16_t pcx = cellOf(s.px), pcy = cellOf(s.py);
    if (!force && !L->nearDirty && pcx == L->nearCx && pcy == L->nearCy) return;
    float ax[MAX_ACTORS], ay[MAX_ACTORS];                   // keep actors attached to their places across the rebuild
    for (int i = 0; i < MAX_ACTORS; i++) {
        Actor& a = L->actors[i];
        ax[i] = ay[i] = 1e9f;
        if (a.on && a.site >= 0 && a.site < L->nNear) { ax[i] = L->near[a.site].x; ay[i] = L->near[a.site].y; }
    }
    L->nearCx = pcx; L->nearCy = pcy; L->nearDirty = false;
    int n = 0;
    if (L->inside) n = interiorSites(L->near);
    else if (L->under) n = delveSites(L->near);
    else {
        // what you know comes first: in a new world, the places you knew are where you left them
        for (int i = 0; i < s.nKnown && n < MAX_NEAR; i++) {
            const Known& k = s.known[i];
            if (fabsf(k.x - s.px) > CELL * (NEAR_R + 0.5f) || fabsf(k.y - s.py) > CELL * (NEAR_R + 0.5f)) continue;
            L->near[n++] = siteFromKnown(i);
        }
        for (int dy = -NEAR_R; dy <= NEAR_R; dy++)
            for (int dx = -NEAR_R; dx <= NEAR_R && n < MAX_NEAR; dx++) {
                bool ex;
                Site st = siteAtCell((int16_t)(pcx + dx), (int16_t)(pcy + dy), &ex);
                if (!ex) continue;
                bool dup = false;                         // a known place in (or beside) this spot takes it
                for (int k = 0; k < n && !dup; k++) if (fabsf(L->near[k].x - st.x) < 34.f && fabsf(L->near[k].y - st.y) < 34.f) dup = true;
                if (dup) continue;
                L->near[n++] = st;
            }
    }
    L->nNear = n;
    for (int i = 0; i < MAX_ACTORS; i++) {
        Actor& a = L->actors[i];
        if (!a.on || a.site < 0 || a.follows) continue;
        a.site = -1;
        for (int k = 0; k < n; k++) if (fabsf(L->near[k].x - ax[i]) < 0.5f && fabsf(L->near[k].y - ay[i]) < 0.5f) { a.site = (int8_t)k; break; }
        if (a.site < 0 && !kindOf(a).foe) despawnActor(i);
    }
    if (L->target >= 100 && L->target < 200) L->target = -1;
}

void setSiteFlags(int i, uint8_t f) {
    Site& st = L->near[i];
    st.flags |= f;
    if (st.known == -2) { if (f & (KN_CLEARED | KN_LOOTED)) delveMark(f & (KN_CLEARED | KN_LOOTED)); return; }   // underground
    int k = knowPlace(st, f, 0.f);
    st.known = (int8_t)k;
}

void siteVisit(int i) {
    Site& st = L->near[i];
    if (st.flags & KN_VISITED) return;
    bool wasRumour = (st.flags & KN_RUMOUR) != 0;
    setSiteFlags(i, KN_VISITED);
    practice(SK_CARTOGRAPHY, wasRumour ? 7.f : 5.f);
    note(wasRumour ? "THE RUMOUR WAS TRUE: %s" : "YOU FIND %s", st.name);
    hx::swell();
    questEvent(O_VISIT, 1, st.x, st.y, st.seed);
    rpgSave();
}

int nearestSiteOfKind(uint8_t kind, float maxD, bool undone) {
    int best = -1; float bd = maxD;
    for (int i = 0; i < L->nNear; i++) {
        if (L->near[i].kind != kind || (undone && (L->near[i].flags & KN_CLEARED))) continue;
        float d = distTo(L->near[i].x, L->near[i].y);
        if (d < bd) { bd = d; best = i; }
    }
    return best;
}

// a place for a story: the nearest of a kind within a ring (from the seed: it is really there)
bool findSite(uint8_t kind, float minD, float maxD, uint32_t salt, Site& out) {
    int16_t pcx = cellOf(L->s.px), pcy = cellOf(L->s.py);
    int R = (int)(maxD / CELL) + 1;
    float best = 1e9f; bool got = false;
    for (int dy = -R; dy <= R; dy++)
        for (int dx = -R; dx <= R; dx++) {
            bool ex; Site st = siteAtCell((int16_t)(pcx + dx), (int16_t)(pcy + dy), &ex);
            int k = ex ? knownAt(st.x, st.y, 34.f) : -1;
            if (k >= 0) st = siteFromKnown(k);
            if (!ex || st.kind != kind) continue;
            if (st.flags & KN_CLEARED) continue;
            float d = distTo(st.x, st.y);
            if (d < minD || d > maxD) continue;
            float score = d + frand01(salt ^ st.seed) * 60.f;    // not always the very nearest
            if (score < best) { best = score; out = st; got = true; }
        }
    return got;
}

// somewhere that way (within 40 degrees of it): a place people go (for a companion who wants to walk west)
bool findSiteToward(float dx, float dy, float minD, float maxD, uint32_t salt, Site& out) {
    const float dl = sqrtf(dx * dx + dy * dy); if (dl < 1e-3f) return false;
    dx /= dl; dy /= dl;
    int16_t pcx = cellOf(L->s.px), pcy = cellOf(L->s.py);
    int R = (int)(maxD / CELL) + 1;
    float best = 1e9f; bool got = false;
    for (int cy = -R; cy <= R; cy++)
        for (int cx = -R; cx <= R; cx++) {
            if ((cx * dx + cy * dy) < 0.f) continue;                 // (not behind you)
            bool ex; Site st = siteAtCell((int16_t)(pcx + cx), (int16_t)(pcy + cy), &ex);
            if (!ex) continue;
            if (!(isSettlement(st.kind) || st.kind == ST_HEARTH || st.kind == ST_SHRINE || st.kind == ST_STONE)) continue;
            int k = knownAt(st.x, st.y, 34.f);
            if (k >= 0) st = siteFromKnown(k);
            const float ox = st.x - L->s.px, oy = st.y - L->s.py, d = sqrtf(ox * ox + oy * oy);
            if (d < minD || d > maxD || (ox * dx + oy * dy) < d * 0.77f) continue;
            const float score = -d + frand01(salt ^ st.seed) * 80.f;     // the farthest that way, near enough
            if (score < best) { best = score; out = st; got = true; }
        }
    return got;
}

// a fall: a new world, generated around the places you knew; you wake at the first hearth, by the tower
void worldReseed() {
    L->s.seenSp[0] = L->s.seenSp[1] = 0;                // a new world, new animals
    Save& s = L->s;
    uint32_t ns = hash32(s.seed ^ 0x5EEDu ^ (s.worlds * 2654435761u)) | 1u;
    // rumours were of the old world: only what you'd been to (or were sent to) comes with you
    int n = 0;
    for (int i = 0; i < s.nKnown; i++) if (s.known[i].flags & (KN_VISITED | KN_QUEST)) s.known[n++] = s.known[i];
    s.nKnown = (uint8_t)n;
    s.seed = ns;
    s.worlds++;
    s.px = HEARTH0_X + 2.5f; s.py = HEARTH0_Y + 2.5f;
    L->newSeed = ns; L->reseed = true;
    L->teleport = true; L->tpYaw = -0.78f;                  // facing the tower
    L->nearDirty = true;
    questsOnFall();
}

// the buildings standing near you this frame (houses, the inn, barns, wells, fields): a tap on one names it
static Building s_bld[PIN_N]; static int s_bldN = 0;
int buildingCount() { return s_bldN; }
const Building& buildingAt(int i) { return s_bld[i < 0 ? 0 : i >= s_bldN ? s_bldN - 1 : i]; }

static struct { uint32_t seed; uint8_t type, nth; bool on; } s_pickB;
void buildingPick(int i) { const Building& b = buildingAt(i); s_pickB = {b.siteSeed, b.type, b.nth, true}; }
bool buildingPicked(Building& out) {
    if (!s_pickB.on) return false;
    for (int i = 0; i < s_bldN; i++) if (s_bld[i].siteSeed == s_pickB.seed && s_bld[i].type == s_pickB.type && s_bld[i].nth == s_pickB.nth) { out = s_bld[i]; return true; }
    return false;
}
// what a building is called, and whose it is: the people of the place, by the house they keep
void buildingName(const Building& b, char* name, int nn, char* info, int ni) {
    info[0] = 0;
    const Site* st = b.site >= 0 && b.site < L->nNear && L->near[b.site].seed == b.siteSeed ? &L->near[b.site] : nullptr;
    if (b.type == OBJ_WELL) { snprintf(name, nn, "%s", st && st->kind == ST_TOWN ? "THE TOWN WELL" : "THE WELL"); if (st) snprintf(info, ni, "%s", st->name); return; }
    if (b.type == OBJ_CROPS) {
        static const char CROP[6][16] = {"BARLEY", "BEANS", "OATS", "CABBAGES", "FLAX", "TURNIPS"};
        snprintf(name, nn, "%s", CROP[(hash32(b.siteSeed ^ 0xC2u) + b.nth * 2u + b.var) % 6u]);
        if (st) snprintf(info, ni, "%s", st->name);
        return;
    }
    if (!st) { snprintf(name, nn, "A HOUSE"); return; }
    int slot = b.nth;
    const char* fixed = nullptr;
    if (st->kind == ST_TOWN) {                                       // the inn, the smithy, the merchant's, the watch, the chapel
        static const int8_t SLOT[5] = {0, 3, 2, 1, 4};
        static const char* const WHAT[5] = {nullptr, "THE SMITHY", "THE MERCHANT'S", "THE WATCH HOUSE", "THE CHAPEL"};
        slot = b.nth < 5 ? SLOT[b.nth] : -1; fixed = b.nth < 5 ? WHAT[b.nth] : "A TOWN HOUSE";
        if (b.nth == 0) {
            static const char INN[8][20] = {"THE DROWSY HARE", "THE LANTERN AND KEY", "THE WET DOG", "THE CROOKED STAR", "THE MOTH'S REST", "THE THREE CROWS", "THE KETTLE", "THE PALE STAG"};
            fixed = INN[hash32(st->seed ^ 0x1AAu) % 8u];
        }
    } else if (st->kind == ST_FARM && b.nth > 0) { snprintf(name, nn, "%s", b.var == 3 ? "THE BARN" : "A STORE-HOUSE"); snprintf(info, ni, "%s", st->name); return; }
    if (slot < 0) { snprintf(name, nn, "%s", fixed ? fixed : "A HOUSE"); snprintf(info, ni, "%s", st->name); return; }
    Person p = personAt(st->seed, st->kind, st->x, st->y, slot);
    char first[12]; int k = 0; while (p.name[k] && p.name[k] != ' ' && k < 11) { first[k] = p.name[k]; k++; } first[k] = 0;
    const PersonMem* m = personMemById(p.id);
    if (fixed) snprintf(name, nn, "%s", fixed);
    else {
        const char* kind = st->kind == ST_FARM ? "FARMHOUSE" : p.role == RO_MILLER ? "MILL" : p.role == RO_HUNTER ? "LODGE" : p.role == RO_WEAVER ? "LOOM-HOUSE" : "HOUSE";
        if (p.role == RO_ELDER) snprintf(name, nn, "THE ELDER'S HOUSE"); else snprintf(name, nn, "%s'S %s", first, kind);
    }
    if (m && (m->flags & PM_DEAD)) snprintf(info, ni, "SHUT. NOBODY KEEPS IT NOW");
    else snprintf(info, ni, "%.17s, %s", p.name, ROLES[p.role].name);
}

static void pinSite(int& slot, const Site& st, int si) {
    float rx = st.x - L->s.px, ry = st.y - L->s.py;
    float o = frand01(st.seed) * kTau;
    float co = cosf(o), so = sinf(o);
    uint8_t nth[OBJ_PROP + 1]; memset(nth, 0, sizeof nth);                 // (the first hut, the second...: which one this is)
    auto at = [&](float ox, float oy, uint8_t type, uint8_t var, float a, float b, float r, bool solid) {
        if (slot >= PIN_N) return;
        uint32_t sd = st.seed ^ (uint32_t)(slot * 977);
        const float px = rx + ox * co - oy * so, py = ry + ox * so + oy * co;
        fieldPin(slot, px, py, type, var, a, b, r, sd, solid);
        if ((type == OBJ_HUT || type == OBJ_WELL || type == OBJ_CROPS) && isSettlement(st.kind) && s_bldN < PIN_N)
            s_bld[s_bldN++] = {L->s.px + px, L->s.py + py, type == OBJ_HUT ? a : type == OBJ_CROPS ? a * 0.5f : 0.9f, type == OBJ_HUT ? b : type == OBJ_WELL ? 1.4f : 0.6f,
                               st.seed, (int8_t)si, type, var, nth[type]++};
        slot++;
    };
    switch (st.kind) {
        case ST_HEARTH:
            at(0.f, 0.f, OBJ_CAMPFIRE, 0, 0.8f, 0.f, 0.55f, true);
            at(1.9f, 0.9f, OBJ_LOG, 0, 2.6f, 0.6f, 0.6f, true);
            break;
        case ST_VILLAGE:
            at(0.f, 0.f, OBJ_HUT, 0, 2.3f, 3.4f, 2.1f, true);
            at(8.f, 3.f, OBJ_HUT, 1, 2.6f, 3.0f, 2.3f, true);
            at(-6.5f, 4.5f, OBJ_HUT, 0, 2.0f, 3.1f, 1.9f, true);
            at(2.5f, 6.5f, OBJ_WELL, 0, 0.8f, 0.f, 0.8f, true);
            at(4.f, -3.f, OBJ_LANTERN, 0, 1.5f, 0.f, 0.35f, true);
            break;
        case ST_TOWN:
            at(0.f, 0.f, OBJ_HUT, 2, 3.0f, 5.2f, 2.8f, true);           // the inn
            at(8.5f, -1.f, OBJ_HUT, 2, 2.6f, 4.8f, 2.4f, true);
            at(-8.5f, 1.f, OBJ_HUT, 2, 2.6f, 4.6f, 2.4f, true);
            at(4.f, 9.f, OBJ_HUT, 0, 2.2f, 3.4f, 2.0f, true);
            at(-5.f, 10.f, OBJ_HUT, 1, 2.8f, 3.2f, 2.5f, true);
            at(0.f, 5.f, OBJ_WELL, 0, 0.8f, 0.f, 0.8f, true);
            at(-3.f, -3.5f, OBJ_LANTERN, 0, 1.7f, 0.f, 0.35f, true);
            at(3.5f, -3.5f, OBJ_LANTERN, 0, 1.7f, 0.f, 0.35f, true);
            at(14.f, 4.f, OBJ_FENCE, 0, 3.5f, 0.f, 0.f, false);
            at(-14.f, 5.f, OBJ_FENCE, 0, 3.5f, 0.f, 0.f, false);
            break;
        case ST_FARM:
            at(0.f, 0.f, OBJ_HUT, 0, 2.2f, 3.2f, 2.0f, true);           // the farmhouse
            at(7.f, -2.f, OBJ_HUT, 3, 3.0f, 3.8f, 2.7f, true);          // the barn
            at(2.f, 8.f, OBJ_CROPS, 0, 4.5f, 0.f, 0.f, false);
            at(2.f, 11.f, OBJ_CROPS, 1, 4.5f, 0.f, 0.f, false);
            at(2.f, 14.f, OBJ_CROPS, 0, 4.5f, 0.f, 0.f, false);
            at(-4.f, 11.f, OBJ_FENCE, 0, 3.f, 0.f, 0.f, false);
            at(8.f, 11.f, OBJ_FENCE, 0, 3.f, 0.f, 0.f, false);
            break;
        case ST_SHRINE:
            at(0.f, 0.f, OBJ_TORII, 0, 4.2f, 3.4f, 0.f, false);
            at(-2.6f, 2.f, OBJ_LANTERN, 0, 1.4f, 0.f, 0.35f, true);
            at(2.6f, 2.f, OBJ_LANTERN, 0, 1.4f, 0.f, 0.35f, true);
            break;
        case ST_RUIN:
            at(0.f, 0.f, OBJ_OUTCROP, 2, 3.0f, 4.6f, 2.4f, true);
            at(6.f, 2.5f, OBJ_OUTCROP, 2, 1.8f, 2.8f, 1.5f, true);
            break;
        case ST_STONE:
            for (int k = 0; k < 3; k++) at(cosf(k * 2.094f) * 3.2f, sinf(k * 2.094f) * 3.2f, OBJ_MENHIR, (uint8_t)k, 0.55f, 2.6f + k * 0.4f, 0.5f, true);
            break;
        case ST_LAIR:
            at(0.f, 0.f, OBJ_OUTCROP, 16, 4.0f, 5.0f, 0.f, false);
            at(4.6f, 1.2f, OBJ_BOULDER, 0, 0.9f, 0.f, 0.8f, true);
            at(-4.2f, 0.8f, OBJ_BOULDER, 0, 0.7f, 0.f, 0.6f, true);
            break;
        case ST_TOWER:                                                 // Orrin's tower: a lantern by the door, stones about
            at(0.f, 0.f, OBJ_TOWER, 0, 2.6f, 22.f, 2.7f, true);
            at(3.8f, -2.2f, OBJ_LANTERN, 0, 1.5f, 0.f, 0.35f, true);
            at(-4.6f, 1.8f, OBJ_BOULDER, 0, 0.7f, 0.f, 0.6f, true);
            break;
        case ST_MINE:                                                  // a timbered adit into a rock face, spoil heaps
            at(0.f, 1.2f, OBJ_OUTCROP, 0, 4.5f, 5.5f, 3.6f, true);
            at(0.f, -2.6f, OBJ_ADIT, 0, 0.9f, 2.0f, 0.f, false);
            at(4.f, -3.f, OBJ_BOULDER, 0, 0.6f, 0.f, 0.5f, true);
            at(5.f, -1.5f, OBJ_BOULDER, 0, 0.45f, 0.f, 0.4f, true);
            at(-3.5f, -3.5f, OBJ_LANTERN, 0, 1.3f, 0.f, 0.35f, true);
            break;
        case ST_DUNGEON:                                               // a broken keep with a stair going down
            at(-4.f, 1.f, OBJ_OUTCROP, 2, 2.4f, 4.0f, 2.0f, true);
            at(4.f, 1.f, OBJ_OUTCROP, 2, 2.4f, 3.6f, 2.0f, true);
            at(0.f, 0.f, OBJ_CAVE, 1, 1.2f, 1.4f, 0.f, false);
            break;
        case ST_CAVE:
            at(0.f, 0.f, OBJ_CAVE, 0, 1.6f, 2.4f, 0.f, false);
            at(3.6f, 0.6f, OBJ_BOULDER, 0, 0.8f, 0.f, 0.7f, true);
            at(-3.4f, 0.4f, OBJ_BOULDER, 0, 0.6f, 0.f, 0.5f, true);
            break;
        default: break;
    }
}

void worldPins() {
    int order[MAX_NEAR];
    float dd[MAX_NEAR];
    int m = 0;
    for (int i = 0; i < L->nNear; i++) {
        float d = distTo(L->near[i].x, L->near[i].y);
        if (d > FIELD_R + 6.f && !(L->near[i].kind == ST_TOWER && d < 400.f)) continue;   // the tower is a landmark: seen from afar
        int j = m++;
        while (j > 0 && dd[j - 1] > d) { order[j] = order[j - 1]; dd[j] = dd[j - 1]; j--; }
        order[j] = i; dd[j] = d;
    }
    int slot = 0;
    s_bldN = 0;
    for (int k = 0; k < m && slot < PIN_N; k++) pinSite(slot, L->near[order[k]], order[k]);
    for (; slot < PIN_N; slot++) fieldUnpin(slot);
}

void worldTick(float dt) {
    (void)dt;
    static int lastNear = -1; static float lastPx = 1e9f, lastPy = 1e9f;
    const bool rebuilt = L->nearDirty || cellOf(L->s.px) != L->nearCx || cellOf(L->s.py) != L->nearCy;
    worldRefreshNear(false);
    {   // the roads near you: cached for the near field (nothing grows on them), refreshed as the places around you change
        static bool hooked = false;
        if (!hooked) { fieldSetRoadTest(::mantis::rpgOnRoad); fieldSetBridgeTest(::mantis::rpgOnBridge); hooked = true; }
        static float tickPx = 1e9f, tickPy = 1e9f;
        const float jx = L->s.px - tickPx, jy = L->s.py - tickPy;
        const bool jumped = jx * jx + jy * jy > 5.f * 5.f;              // carried somewhere (a ferry, a door, a waking): the field was just re-grown
        tickPx = L->s.px; tickPy = L->s.py;
        const float mx = L->s.px - lastPx, my = L->s.py - lastPy;
        if (rebuilt || jumped || L->nNear != lastNear || mx * mx + my * my > 20.f * 20.f) {
            ::mantis::roadsCache(); fieldClearRoads(jumped);
            lastNear = L->nNear; lastPx = L->s.px; lastPy = L->s.py;
        }
        ::mantis::waysSurveyTick();
    }
    if (L->inside) return;                                             // the room pins its own (interiorTick)
    if (L->under) { worldPins(); return; }
    for (int i = 0; i < L->nNear; i++) {
        const Site& st = L->near[i];
        float r = st.kind == ST_TOWER || st.kind == ST_TOWN ? 20.f : isSettlement(st.kind) ? 16.f : 12.f;
        if (!(st.flags & KN_VISITED) && distTo(st.x, st.y) < r) siteVisit(i);
    }
    worldPins();
    Save& s = L->s;
    if (s.shadeGlimmer && distTo(s.shadeX, s.shadeY) < 2.2f) {
        gainGlimmer((int)s.shadeGlimmer, "RECLAIMED");
        s.shadeGlimmer = 0;
        hx::swell();
        rpgSave();
    }
}

}   // namespace rpg

using namespace rpg;

// The roads and footpaths near you. Each place joins the nearest settlement it can (a settlement: the one nearest it;
// anything else, if a settlement is within 140 m). Shortest first, and a way that would cross one already laid isn't
// laid: the paths read as a network, never a knot.
// How wide a way is depends on where it goes: to a town, a road; between villages, a lane; between hamlets and hearths,
// a path; to the tower, a rumoured place or any lone site (a shrine, a ruin, a cave), a narrow footpath.
static float wayWidth(uint8_t a, uint8_t b) {                       // (half-width, metres)
    auto lone = [](uint8_t k) { return !(isSettlement(k) || k == ST_HEARTH); };   // the tower is a destination, not a settlement
    if (lone(a) || lone(b)) return 0.45f;                              // a footpath
    if (a == ST_TOWN || b == ST_TOWN) return 1.1f;                    // a road
    if (a == ST_VILLAGE || b == ST_VILLAGE) return 0.8f;              // a lane
    return 0.55f;                                                      // a path
}
static bool crosses(float ax, float ay, float bx, float by, float cx, float cy, float dx, float dy) {
    auto shared = [](float x0, float y0, float x1, float y1) { return fabsf(x0 - x1) < 1.f && fabsf(y0 - y1) < 1.f; };
    if (shared(ax, ay, cx, cy) || shared(ax, ay, dx, dy) || shared(bx, by, cx, cy) || shared(bx, by, dx, dy)) return false;   // (meeting at a place is a crossroads, not a crossing)
    auto side = [](float px, float py, float qx, float qy, float rx, float ry) { return (qx - px) * (ry - py) - (qy - py) * (rx - px); };
    const float d1 = side(ax, ay, bx, by, cx, cy), d2 = side(ax, ay, bx, by, dx, dy), d3 = side(cx, cy, dx, dy, ax, ay), d4 = side(cx, cy, dx, dy, bx, by);
    return ((d1 > 0.f) != (d2 > 0.f)) && ((d3 > 0.f) != (d4 > 0.f));
}
int rpgRoadsNear(float* abxy, int maxRoads, float& px, float& py, float* halfW) {
    if (!L || L->inside) return 0;
    px = L->s.px; py = L->s.py;
    struct Cand { float ax, ay, bx, by, hw, len, d; };
    Cand c[24], keep[24];
    int nc = 0, nk = 0;
    auto add = [&](float ax, float ay, float bx, float by, float hw) {
        if (nc >= 24) return;
        for (int i = 0; i < nc; i++)                                    // the same way found from both ends
            if ((fabsf(c[i].ax - bx) < 0.5f && fabsf(c[i].ay - by) < 0.5f && fabsf(c[i].bx - ax) < 0.5f && fabsf(c[i].by - ay) < 0.5f) ||
                (fabsf(c[i].ax - ax) < 0.5f && fabsf(c[i].ay - ay) < 0.5f && fabsf(c[i].bx - bx) < 0.5f && fabsf(c[i].by - by) < 0.5f)) return;
        float vx = bx - ax, vy = by - ay, l2 = vx * vx + vy * vy;
        float t = l2 > 1e-3f ? ((px - ax) * vx + (py - ay) * vy) / l2 : 0.f;
        t = t < 0.f ? 0.f : t > 1.f ? 1.f : t;
        float qx = ax + vx * t - px, qy = ay + vy * t - py;
        c[nc++] = {ax, ay, bx, by, hw, sqrtf(l2), sqrtf(qx * qx + qy * qy)};
    };
    if (L->under) {                                                     // underground: the one way through
        add(L->delveX, L->delveY, L->delveX + cosf(L->delveYaw) * 150.f, L->delveY + sinf(L->delveYaw) * 150.f, 1.3f);
    } else {
        for (int i = 0; i < L->nNear; i++) {
            const Site& a = L->near[i];
            const bool settle = isSettlement(a.kind) || a.kind == ST_HEARTH || a.kind == ST_TOWER;
            int best = -1; float bd = settle ? 280.f * 280.f : 140.f * 140.f;
            for (int j = 0; j < L->nNear; j++) {
                if (j == i) continue;
                const Site& b = L->near[j];
                if (!(isSettlement(b.kind) || b.kind == ST_HEARTH || b.kind == ST_TOWER)) continue;
                if (!settle && b.kind == ST_HEARTH) continue;               // a shrine's path leads to folk, not a campfire
                float dx = b.x - a.x, dy = b.y - a.y, dd = dx * dx + dy * dy;
                if (dd < bd) { bd = dd; best = j; }
            }
            if (best < 0) continue;
            const Site& b = L->near[best];
            add(a.x, a.y, b.x, b.y, wayWidth(a.kind, b.kind));
        }
    }
    // lay them shortest first, the old road before all; none may cross one already laid
    for (int i = 0; i < nc; i++) for (int j = i + 1; j < nc; j++) if (c[j].len < c[i].len) { Cand t = c[i]; c[i] = c[j]; c[j] = t; }
    if (!L->under) {                                                    // the old road, to the tower's door step: always there
        keep[nk++] = {HEARTH0_X, HEARTH0_Y, TOWER_X - 3.4f, TOWER_Y + 3.4f, 0.45f, 0.f, 0.f};   // (to the tower: a footpath)
        float vx = keep[0].bx - keep[0].ax, vy = keep[0].by - keep[0].ay, l2 = vx * vx + vy * vy;
        float t = l2 > 1e-3f ? ((px - keep[0].ax) * vx + (py - keep[0].ay) * vy) / l2 : 0.f; t = t < 0.f ? 0.f : t > 1.f ? 1.f : t;
        float qx = keep[0].ax + vx * t - px, qy = keep[0].ay + vy * t - py; keep[0].d = sqrtf(qx * qx + qy * qy);
    }
    for (int i = 0; i < nc && nk < 24; i++) {
        bool ok = true;
        for (int k = 0; k < nk && ok; k++) if (crosses(c[i].ax, c[i].ay, c[i].bx, c[i].by, keep[k].ax, keep[k].ay, keep[k].bx, keep[k].by)) ok = false;
        if (ok) keep[nk++] = c[i];
    }
    // the nearest few, within sight
    int m = 0;
    for (int i = 0; i < nk; i++) if (keep[i].d <= 56.f) keep[m++] = keep[i];
    for (int i = 0; i < m; i++) for (int j = i + 1; j < m; j++) if (keep[j].d < keep[i].d) { Cand t = keep[i]; keep[i] = keep[j]; keep[j] = t; }
    int n = m < maxRoads ? m : maxRoads;
    for (int i = 0; i < n; i++) { abxy[i * 4] = keep[i].ax; abxy[i * 4 + 1] = keep[i].ay; abxy[i * 4 + 2] = keep[i].bx; abxy[i * 4 + 3] = keep[i].by; halfW[i] = keep[i].hw; }
    return n;
}

// The ways you know, for the map: the same rule the world lays its roads by, over the places you've found (a rumour's
// place isn't known well enough to have a way drawn to it). cls: 0 footpath, 1 path, 2 lane, 3 road.
int rpgMapWays(float* abxy, uint8_t* cls, int maxWays) {
    if (!L) return 0;
    const Save& s = L->s;
    struct Pt { float x, y; uint8_t k; };
    struct W { float ax, ay, bx, by, len; uint8_t c; };
    static Pt p[MAX_KNOWN]; static W c[MAX_KNOWN], keep[MAX_KNOWN + 1];
    int n = 0, nc = 0, nk = 0;
    for (int i = 0; i < s.nKnown; i++) {
        const Known& k = s.known[i];
        if ((k.flags & KN_RUMOUR) && !(k.flags & KN_VISITED)) continue;
        p[n++] = {(float)k.x, (float)k.y, k.kind};
    }
    auto settles = [](uint8_t k) { return isSettlement(k) || k == ST_HEARTH || k == ST_TOWER; };
    auto clsOf = [](float hw) -> uint8_t { return hw > 1.f ? 3 : hw > 0.7f ? 2 : hw > 0.5f ? 1 : 0; };
    for (int i = 0; i < n; i++) {
        const bool settle = settles(p[i].k);
        int best = -1; float bd = settle ? 280.f * 280.f : 140.f * 140.f;
        for (int j = 0; j < n; j++) {
            if (j == i || !settles(p[j].k) || (!settle && p[j].k == ST_HEARTH)) continue;
            float dx = p[j].x - p[i].x, dy = p[j].y - p[i].y, dd = dx * dx + dy * dy;
            if (dd < bd) { bd = dd; best = j; }
        }
        if (best < 0) continue;
        bool dup = false;
        for (int k = 0; k < nc && !dup; k++)
            dup = (fabsf(c[k].ax - p[best].x) < 0.5f && fabsf(c[k].ay - p[best].y) < 0.5f && fabsf(c[k].bx - p[i].x) < 0.5f && fabsf(c[k].by - p[i].y) < 0.5f);
        if (!dup) c[nc++] = {p[i].x, p[i].y, p[best].x, p[best].y, sqrtf(bd), clsOf(wayWidth(p[i].k, p[best].k))};
    }
    for (int i = 0; i < nc; i++) for (int j = i + 1; j < nc; j++) if (c[j].len < c[i].len) { W t = c[i]; c[i] = c[j]; c[j] = t; }
    keep[nk++] = {HEARTH0_X, HEARTH0_Y, TOWER_X - 3.4f, TOWER_Y + 3.4f, 0.f, 0};   // the old road to the tower: a footpath
    for (int i = 0; i < nc; i++) {
        bool ok = true;
        for (int k = 0; k < nk && ok; k++) if (crosses(c[i].ax, c[i].ay, c[i].bx, c[i].by, keep[k].ax, keep[k].ay, keep[k].bx, keep[k].by)) ok = false;
        if (ok) keep[nk++] = c[i];
    }
    int m = nk < maxWays ? nk : maxWays;
    for (int i = 0; i < m; i++) { abxy[i * 4] = keep[i].ax; abxy[i * 4 + 1] = keep[i].ay; abxy[i * 4 + 2] = keep[i].bx; abxy[i * 4 + 3] = keep[i].by; cls[i] = keep[i].c; }
    return m;
}

// is this spot (relative to you) on a road or footpath, or just beside one? (the near field keeps them clear)
static float s_rd[8 * 4], s_rw[8]; static int s_rn = 0; static float s_rpx = 0.f, s_rpy = 0.f;
#ifdef HOST
float g_bridgeMax = 24.f, g_jetty = 5.f;                         // (host checks can shrink them, to try the ferry on a small pond)
#define BRIDGE_MAX g_bridgeMax
#define JETTY g_jetty
#else
constexpr float BRIDGE_MAX = 24.f, JETTY = 5.f;                  // longest bridge; how far a dock runs out
#endif
struct Span { float t0, t1; };
static Span s_span[8][3]; static uint8_t s_spanN[8]; static int s_survey = 0;
static int s_svT = -1;                       // the metre the survey's at, on way s_survey (-1: start a way)
static float s_svOpen, s_svLast; static Span s_svSp[3]; static uint8_t s_svN;
void roadsCache() {
    float od[8 * 4]; Span os[8][3]; uint8_t on[8]; const int orn = s_rn;
    memcpy(od, s_rd, sizeof od); memcpy(os, s_span, sizeof os); memcpy(on, s_spanN, sizeof on);
    s_rn = rpgRoadsNear(s_rd, 8, s_rpx, s_rpy, s_rw);
    for (int i = 0; i < 8; i++) {                                                // a way that's still here keeps its survey
        s_spanN[i] = 0;
        for (int j = 0; j < orn && i < s_rn; j++)
            if (fabsf(od[j * 4] - s_rd[i * 4]) < 0.01f && fabsf(od[j * 4 + 1] - s_rd[i * 4 + 1]) < 0.01f && fabsf(od[j * 4 + 2] - s_rd[i * 4 + 2]) < 0.01f && fabsf(od[j * 4 + 3] - s_rd[i * 4 + 3]) < 0.01f) {
                memcpy(s_span[i], os[j], sizeof os[j]); s_spanN[i] = on[j]; break;
            }
    }
    s_survey = 0; s_svT = -1;
}
bool rpgOnRoad(float relX, float relY) {
    if (!L || L->inside) return false;
    const float wx = L->s.px + relX, wy = L->s.py + relY;
    for (int i = 0; i < s_rn; i++) {
        const float ax = s_rd[i * 4], ay = s_rd[i * 4 + 1], vx = s_rd[i * 4 + 2] - ax, vy = s_rd[i * 4 + 3] - ay, l2 = vx * vx + vy * vy;
        float t = l2 > 1e-3f ? ((wx - ax) * vx + (wy - ay) * vy) / l2 : 0.f; t = t < 0.f ? 0.f : t > 1.f ? 1.f : t;
        const float qx = ax + vx * t - wx, qy = ay + vy * t - wy, r = s_rw[i] + 1.4f;   // (the road and a stride either side)
        if (qx * qx + qy * qy < r * r) return true;
    }
    return false;
}

// A way meets water and goes over it. Water that's narrow enough (BRIDGE_MAX) gets a plank bridge the whole way across;
// wider water gets a short dock out from each shore, and Maudlin Reed at the near one to pole you across, free. The
// water itself is never moved: each way is surveyed for where the dream puts its water, one way a frame, round and
// round, so the cost is small and the same every frame. A deck is at least a stride and a half wide (a footpath's
// too, or nobody could keep to it). Drawn by render_rogue.inc and walked by fieldStep with the same width.
float rpgDeckHalf(float roadHalf) { return roadHalf > 0.75f ? roadHalf : 0.75f; }
static bool wetWorld(float wx, float wy) {
    const float rx = wx - L->s.px, ry = wy - L->s.py, z = sqrtf(rx * rx + ry * ry);
    return lakeField(atan2f(ry, rx), L->distance + z) > LAKE_T;
}
// The survey walks the middle of each near way a metre at a time (the one line the dream holds still as you walk along
// it: off to the sides its water reshapes as you come), 32 metres a frame, so the cost is fixed and small. A way is done when its
// stretch within 80 m of you is walked (far enough to see both shores of water too wide to bridge before you're there); then the next way. All the near ways are fresh again every second or two.
void waysSurveyTick() {
    if (!L || L->inside || L->under || s_rn <= 0) return;
    for (int step = 0; step < 32; step++) {
        if (s_survey >= s_rn) s_survey = 0;
        const int i = s_survey;
        const float ax = s_rd[i * 4], ay = s_rd[i * 4 + 1], vx = s_rd[i * 4 + 2] - ax, vy = s_rd[i * 4 + 3] - ay;
        const float len = sqrtf(vx * vx + vy * vy);
        if (len < 1.f) { s_spanN[i] = 0; s_survey++; s_svT = -1; continue; }
        const float ux = vx / len, uy = vy / len;
        const float tm = (L->s.px - ax) * ux + (L->s.py - ay) * uy;
        const int ta = (int)fmaxf(0.f, tm - 80.f), tb = (int)fminf(len, tm + 80.f);
        if (s_svT < 0) { s_svT = ta; s_svOpen = -1.f; s_svLast = -9.f; s_svN = 0; }
        const float t = (float)s_svT;
        const bool w = wetWorld(ax + ux * t, ay + uy * t);
        if (w) { if (s_svOpen < 0.f) s_svOpen = t; s_svLast = t; }
        else if (s_svOpen >= 0.f && t - s_svLast > 1.5f) {                  // (a step of dry land in the reeds isn't a shore)
            if (s_svN < 3) s_svSp[s_svN++] = {s_svOpen - 1.f, s_svLast + 1.f};
            s_svOpen = -1.f;
        }
        if (++s_svT > tb) {                                                    // this way's done: its spans stand until the next pass
            if (s_svOpen >= 0.f && s_svN < 3) s_svSp[s_svN++] = {s_svOpen - 1.f, s_svLast + 1.f};
            memcpy(s_span[i], s_svSp, sizeof s_svSp); s_spanN[i] = s_svN;
            s_survey++; s_svT = -1;
        }
    }
}
// is this world spot on a deck? Water on a way is always decked (a bridge, a boardwalk where a shore laps its edge, the
// docks), except the open stretch between the docks of water too wide to bridge: that's Maudlin's.
bool rpgDeckAt(float wx, float wy, float pad) {
    if (!L || L->inside || L->under) return false;
    int bi = -1; float bd = 1e9f, bt = 0.f;
    for (int i = 0; i < s_rn; i++) {                                             // the way it's on (the nearest, if two meet)
        const float ax = s_rd[i * 4], ay = s_rd[i * 4 + 1], vx = s_rd[i * 4 + 2] - ax, vy = s_rd[i * 4 + 3] - ay, l2 = vx * vx + vy * vy;
        if (l2 < 1e-3f) continue;
        float t = ((wx - ax) * vx + (wy - ay) * vy) / l2; t = t < 0.f ? 0.f : t > 1.f ? 1.f : t;
        const float qx = ax + vx * t - wx, qy = ay + vy * t - wy, d2 = qx * qx + qy * qy, r = rpgDeckHalf(s_rw[i]) + pad;
        if (d2 < r * r && d2 < bd) { bd = d2; bi = i; bt = t * sqrtf(l2); }
    }
    if (bi < 0) return false;
    for (int k = 0; k < s_spanN[bi]; k++) {
        const Span& sp = s_span[bi][k];
        if (sp.t1 - sp.t0 > BRIDGE_MAX && bt > sp.t0 + JETTY && bt < sp.t1 - JETTY) return false;   // open water: the ferry's
    }
    return true;
}
bool rpgOnBridge(float relX, float relY) {                                       // (the deck, and the body's half-width)
    return L && rpgDeckAt(L->s.px + relX, L->s.py + relY, 0.25f);
}
// the nearest water too wide to bridge, on a way near you: where its near dock ends, and where the far one sets you down
bool rpgFerryDock(float& nx, float& ny, float& fx, float& fy, float& fyaw) {
    if (!L || L->inside || L->under) return false;
    float best = 45.f; bool got = false;
    for (int i = 0; i < s_rn; i++)
        for (int k = 0; k < s_spanN[i]; k++) {
            const Span& sp = s_span[i][k];
            if (sp.t1 - sp.t0 <= BRIDGE_MAX) continue;
            const float ax = s_rd[i * 4], ay = s_rd[i * 4 + 1], vx = s_rd[i * 4 + 2] - ax, vy = s_rd[i * 4 + 3] - ay;
            const float len = sqrtf(vx * vx + vy * vy); if (len < 1.f) continue;
            const float ux = vx / len, uy = vy / len;
            const float tm = (L->s.px - ax) * ux + (L->s.py - ay) * uy;
            const bool fromStart = fabsf(tm - sp.t0) <= fabsf(tm - sp.t1);       // which shore you're on
            // she waits half a metre from the end of her dock; you're set down two metres in from the end of the far one
            // (so when you land, and the far dock becomes the near one, she's a stride and a half behind you, not in you)
            const float tn = fromStart ? sp.t0 + JETTY - 0.5f : sp.t1 - JETTY + 0.5f;
            const float tf = fromStart ? sp.t1 - JETTY + 2.0f : sp.t0 + JETTY - 2.0f;
            const float ex = ax + ux * tn - L->s.px, ey = ay + uy * tn - L->s.py, d = sqrtf(ex * ex + ey * ey);
            if (d >= best) continue;
            best = d; got = true;
            nx = ax + ux * tn; ny = ay + uy * tn; fx = ax + ux * tf; fy = ay + uy * tf;
            fyaw = fromStart ? atan2f(uy, ux) : atan2f(-uy, -ux);                // facing on, toward the far shore's land
        }
    return got;
}

bool rpgShadeView(float& x, float& y) {
    if (!L || !L->s.shadeGlimmer || L->under || L->inside) return false;
    x = L->s.shadeX - L->s.px; y = L->s.shadeY - L->s.py;
    return x * x + y * y < 40.f * 40.f;
}

}   // namespace mantis
