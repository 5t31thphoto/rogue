// Rogue Mantis: delves. Mines, dungeons and caves are entered on foot, without a loading screen.
//
// ENTER at the mouth and you walk forward into the dark: the light closes in to a lantern's circle and goes out (the
// overlay draws it), and in that moment of black the world is swapped: the near field re-dreams as a tunnel (rock
// walls either side, stalagmites, rubble), the renderer turns the sky into a cave roof and the palette to cave light,
// the weather stops. The lantern comes back up and you are underground. A single way runs from the mouth you came in by
// to a deep chamber ~150 m on, where whatever lives here keeps what it has. CLIMB OUT at the mouth, and the same walk
// into light brings you back to the surface where you went in. Underground nothing re-dreams; if you clear the chamber,
// the place stays cleared.
#include "rpg_int.h"
#include "field.h"
#include "render.h"
#include "scene.h"
#include "universe.h"
#include "haptics.h"
#include "audio.h"
#include <math.h>
#include <stdio.h>

namespace mantis {
namespace rpg {

static uint8_t s_pending = 0;      // 1 going down, 2 coming up

static void weatherUnder(bool on) {
    if (on) {
        g_force.cloud = 0.f; g_force.rain = 0.f; g_force.storm = 0.f; g_force.fog = 0.35f; g_force.wind = 0.f; g_force.wet = 0.f;
        g_force.rainbow = 0.f; g_force.murmur = 0.f; g_force.aurora = 0.f; g_force.meteors = 0.f; g_force.fireflies = 0.5f;   // glow-worms
    } else g_force = WeatherForce();
}

void delveEnter(int si) {
    if (si < 0 || si >= L->nNear || L->fadeDir != 0.f) return;
    const Site& st = L->near[si];
    if (!isDelve(st.kind)) return;
    L->entryX = st.x; L->entryY = st.y;
    L->underKind = st.kind;
    L->delveSeed = st.seed;
    L->delveBoss = !(st.flags & KN_CLEARED);
    L->delveLooted = (st.flags & KN_LOOTED) != 0;
    knowPlace(st, KN_VISITED, 0.f);                       // you know this place now; its depths will be as you leave them
    s_pending = 1;
    L->fadeDir = 1.f;
    L->target = -1; L->combat = -1;
    hx::heartbeat();
    sfxFootstep(SURF_STONE, 0.8f);
}

void delveClimbOut() {
    if (!L->under || L->fadeDir != 0.f) return;
    s_pending = 2;
    L->fadeDir = 1.f;
    L->target = -1; L->combat = -1;
    sfxFootstep(SURF_STONE, 0.8f);
}

static void goDown() {
    Save& s = L->s;
    L->under = 1;
    L->delveYaw = L->yaw;                                  // the tunnel runs the way you walked in
    L->delveX = 40000.f + (float)(L->delveSeed % 1000u) * 60.f;
    L->delveY = 40000.f;
    s.px = L->delveX + cosf(L->delveYaw) * 4.f;
    s.py = L->delveY + sinf(L->delveYaw) * 4.f;
    for (int i = 0; i < MAX_ACTORS; i++) if (L->actors[i].on) despawnActor(i);
    fieldSetUnder(true); universeSetDry(true);       // (the surface's lakes and creeks aren't down here)
    fieldUnderAxis(L->delveX - s.px, L->delveY - s.py, L->delveYaw);
    renderSetUnder(true);
    weatherUnder(true);
    L->nearDirty = true;
    L->encounterAt = 40.f; L->wanderM = 0.f;
    L->teleport = true; L->tpYaw = L->yaw;
    static const char* const WHAT[3] = {"THE MINE SWALLOWS THE DAYLIGHT", "STONE STAIRS, AND THEN NOTHING", "THE CAVE BREATHES OUT, COLD"};
    note("%s", WHAT[L->underKind == ST_MINE ? 0 : L->underKind == ST_DUNGEON ? 1 : 2]);
    practice(SK_CARTOGRAPHY, 3.f);
}

static void goUp() {
    Save& s = L->s;
    L->under = 0;
    float back = L->yaw + 3.14159265f;
    s.px = L->entryX + cosf(back) * 4.f;
    s.py = L->entryY + sinf(back) * 4.f;
    for (int i = 0; i < MAX_ACTORS; i++) if (L->actors[i].on) despawnActor(i);
    fieldSetUnder(false); universeSetDry(false);
    renderSetUnder(false);
    weatherUnder(false);
    L->nearDirty = true;
    L->teleport = true; L->tpYaw = back;                   // you come out facing away from the mouth
    note("DAYLIGHT");
    rpgSave();
}

// a fall underground ends the delve too: you wake at your fire
void delveAbandon() {
    if (!L->under) return;
    L->under = 0;
    fieldSetUnder(false); universeSetDry(false);
    renderSetUnder(false);
    weatherUnder(false);
    L->fade = 0.f; L->fadeDir = 0.f; s_pending = 0;
}

void delveTick(float dt) {
    if (L->fadeDir != 0.f && !L->fadeWarm) {           // (a door's warm threshold is the interior's to run)
        L->fade += L->fadeDir * dt * (L->fadeDir > 0.f ? 0.9f : 0.7f);
        if (L->fadeDir > 0.f && L->fade >= 1.f) {
            L->fade = 1.f;
            if (s_pending == 1) goDown(); else if (s_pending == 2) goUp();
            s_pending = 0;
            L->fadeDir = -1.f;
        } else if (L->fadeDir < 0.f && L->fade <= 0.f) { L->fade = 0.f; L->fadeDir = 0.f; }
    }
    if (L->under) fieldUnderAxis(L->delveX - L->s.px, L->delveY - L->s.py, L->delveYaw);
}

// the places underground: the mouth behind you, the chamber ahead
int delveSites(Site* out) {
    Site& m = out[0];
    memset(&m, 0, sizeof m);
    m.kind = L->underKind; m.known = -2; m.flags = KN_VISITED;
    m.x = L->delveX - cosf(L->delveYaw) * 1.5f; m.y = L->delveY - sinf(L->delveYaw) * 1.5f;
    m.seed = L->delveSeed;
    snprintf(m.name, sizeof m.name, "THE WAY OUT");
    Site& c = out[1];
    memset(&c, 0, sizeof c);
    c.kind = ST_RUIN; c.known = -2;
    c.flags = KN_VISITED | (L->delveBoss ? 0 : KN_CLEARED) | (L->delveLooted ? KN_LOOTED : 0);
    c.x = L->delveX + cosf(L->delveYaw) * 150.f; c.y = L->delveY + sinf(L->delveYaw) * 150.f;
    c.seed = hash32(L->delveSeed ^ 0xC4A3u);
    static const char* const NAME[3] = {"THE DEEP SEAM", "THE DROWNED HALL", "THE BREATHING ROOM"};
    snprintf(c.name, sizeof c.name, "%s", NAME[L->underKind == ST_MINE ? 0 : L->underKind == ST_DUNGEON ? 1 : 2]);
    return 2;
}

// the chamber was cleared or looted: the place on the surface remembers
void delveMark(uint8_t flag) {
    if (flag & KN_CLEARED) L->delveBoss = false;
    if (flag & KN_LOOTED) L->delveLooted = true;
    int k = knownAt(L->entryX, L->entryY, 2.f);
    if (k >= 0) { L->s.known[k].flags |= flag; dirty(); }
}

}   // namespace rpg
}   // namespace mantis
