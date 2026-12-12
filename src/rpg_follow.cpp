// Rogue Mantis: a follower. One at a time: a person, or a creature you've calmed (WATCH it a while). Press and hold on
// them and they walk with you; hold on someone else and the first goes their own way. A hold on anyone never mutes.
// Tap your follower and there's one chip, TALK: a few words on the road, their story, and LET'S PART WAYS.
//
// They aren't drawn trailing at your heels. They keep a few steps behind you as you walk, so they're simply there when
// you turn round to look for them; stand still a little while and they walk up beside you, into view. However you
// travel (a ferry, a door, a stair down), they're with you when you get there: who they are is kept in the save, whole,
// and a moment after you arrive they come up behind you.
#include "rpg_int.h"
#include "haptics.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

namespace mantis {
namespace rpg {

static float s_rejoinT = 0.f;            // how long they've been missing (just arrived somewhere): they rejoin shortly
static float s_side = 1.f;               // which side of you they keep (they pick one and keep it)

int followerSlot() {
    for (int i = 0; i < MAX_ACTORS; i++) if (L->actors[i].on && L->actors[i].follows) return i;
    return -1;
}

bool canFollow(const Actor& a) {
    if (!a.on || a.deathT > 0.f || a.follows || a.hostile || a.aggro) return false;
    if (a.kind == AK_BEAST) return a.calmT > 0.f || (speciesNiche(a.species) == 4 && !a.hostile);   // a creature calm with you; the small folk, if they like you
    return a.person != 0 && a.quest == 0;                        // anyone with a life of their own (not someone a tale needs where they are)
}

static void remember(const Actor& a) {
    Save::Follow& f = L->s.fol;
    memset(&f, 0, sizeof f);
    f.on = 1; f.kind = a.kind; f.folkVar = a.folkVar; f.role = a.role; f.species = a.species;
    f.seed = a.seed; f.person = a.person;
    snprintf(f.name, sizeof f.name, "%s", a.name);
    f.hasLook = a.hasLook ? 1 : 0; f.look = a.look;
    // where they're from, so the whole person can be rebuilt on the road (their life, their kin, what they fear)
    Save::FolHome& h = L->s.folHome;
    memset(&h, 0, sizeof h);
    if (a.person && a.site >= 0 && a.site < L->nNear) {
        const Site& st = L->near[a.site];
        for (int k = 0; k < 8; k++) {
            if (personAt(st.seed, st.kind, st.x, st.y, k).id != a.person) continue;
            h.homeSeed = st.seed; h.hx = (int16_t)st.x; h.hy = (int16_t)st.y; h.homeKind = st.kind; h.slot = (uint8_t)k; h.valid = 1;
            break;
        }
    }
}

void partWays() {
    Save::Follow& f = L->s.fol;
    if (f.on && f.person) questsDropGiver(f.person);             // their own story waits for another time
    const int i = followerSlot();
    if (i >= 0) {
        Actor& a = L->actors[i];
        a.follows = false; a.site = -1;
        a.homeX = a.x; a.homeY = a.y;                             // they go their own way from here
        note("%s GOES THEIR OWN WAY", a.name);
    } else if (f.on) note("%s GOES THEIR OWN WAY", f.name);
    memset(&f, 0, sizeof f);
    memset(&L->s.folHome, 0, sizeof L->s.folHome);
    L->compKnock = 0.f;
    companionRefresh();
    dirty();
}

void takeFollower(int slot) {
    if (slot < 0 || slot >= MAX_ACTORS) return;
    Actor& a = L->actors[slot];
    if (!canFollow(a)) return;
    if (L->s.fol.on) partWays();                                 // one at a time
    remember(a);                                                 // (before they leave their place: it's how their home is known)
    a.follows = true; a.site = -1; a.calmT = 0.f;
    growthOf(a.person ? a.person : (a.seed ^ 0xC0000000u ^ (uint32_t)(uint8_t)a.species), true);
    companionApplyLook(a, a.person ? a.person : (a.seed ^ 0xC0000000u ^ (uint32_t)(uint8_t)a.species));
    companionRefresh();
    s_side = (a.seed & 1u) ? 1.f : -1.f;
    note("%s WALKS WITH YOU", a.name);
    hx::fishTick(0.3f);
    dirty();
}

// they come up behind you (out of sight, the way someone catches up)
static void rejoin() {
    const Save::Follow& f = L->s.fol;
    const float fx = cosf(L->yaw), fy = sinf(L->yaw);
    const float x = L->s.px - fx * 6.f - fy * s_side * 1.2f, y = L->s.py - fy * 6.f + fx * s_side * 1.2f;
    int i = f.kind == AK_BEAST ? spawnBeast(f.species, x, y, f.seed) : spawnActor(f.kind, x, y, -1, f.seed);
    if (i < 0) return;
    Actor& a = L->actors[i];
    a.follows = true; a.site = -1; a.hostile = false; a.aggro = false;
    a.folkVar = f.folkVar; a.role = f.role; a.person = f.person;
    snprintf(a.name, sizeof a.name, "%s", f.name);
    if (f.hasLook) { a.hasLook = true; a.look = f.look; }
    a.head = L->yaw; a.fadeT = 1.f;
    companionRefresh();                                          // (their body as worked out, and what they've become, on them)
}

// where they want to be, and getting there (called from the actors' tick in place of their own wandering)
// a press held on the screen: on someone who'd come, they do; on the one with you, you part. false: not on anyone.
bool followHold(int x, int y) {
    const int i = actorUnder(x, y);
    if (i < 0) return false;                                      // (not on anyone: the hold is the mute's, as ever)
    Actor& a = L->actors[i];
    if (canFollow(a)) takeFollower(i);                            // on anyone else it does nothing at all (parting is a word, in talk)
    return true;
}

void followUpdate(float dt) {
    if (!L->s.fol.on) return;
    int i = followerSlot();
    if (i < 0) {                                                  // not here yet (you've just arrived, or just woken)
        s_rejoinT += dt;
        if (s_rejoinT > 1.2f) { rejoin(); s_rejoinT = 0.f; }
        return;
    }
    s_rejoinT = 0.f;
}

// the step itself: from actorsTick, for the actor that follows (vx, vy: the move this tick)
void followStep(Actor& a, float dt, float& vx, float& vy) {
    const float fx = cosf(L->yaw), fy = sinf(L->yaw), rx = -fy, ry = fx;
    const bool waiting = L->stillFor > 2.5f;
    // walking: a few steps behind, a little to their side; waiting: they come up beside you, just ahead, where you can see them
    const float back = waiting ? -2.6f : 5.f, lat = waiting ? 0.6f : 1.5f;   // (waiting: ~13 degrees off centre, well inside the view)
    float tx = L->s.px - fx * back + rx * s_side * lat, ty = L->s.py - fy * back + ry * s_side * lat;
    const float dx = L->s.px - a.x, dy = L->s.py - a.y, d = sqrtf(dx * dx + dy * dy);
    {   // coming up from behind: they swing out round your side rather than walk into you
        const float along = (a.x - L->s.px) * fx + (a.y - L->s.py) * fy;           // + ahead of you
        const float tAlong = (tx - L->s.px) * fx + (ty - L->s.py) * fy;
        if (tAlong > along + 0.5f && d < 2.6f) {
            const float wa = fminf(tAlong, along + 1.2f);
            tx = L->s.px + fx * wa + rx * s_side * 1.8f; ty = L->s.py + fy * wa + ry * s_side * 1.8f;
        }
    }
    float ex = tx - a.x, ey = ty - a.y, ed = sqrtf(ex * ex + ey * ey);
    if (d > 28.f) {                                               // left far behind (you ran, or rode): they catch up out of sight
        a.x = L->s.px - fx * 6.f + rx * s_side * 1.3f; a.y = L->s.py - fy * 6.f + ry * s_side * 1.3f;
        vx = vy = 0.f; return;
    }
    if (ed < 0.25f) { vx = vy = 0.f; return; }
    const float yourPace = L->walkSpeed * 9.f;                    // (your pace, m/s)
    float sp = ed > 4.f ? fmaxf(3.2f, yourPace * 1.25f) : ed > 1.2f ? fmaxf(2.f, yourPace) : 1.f;     // hurry when far, a brisk walk when near
    sp *= dt;
    if (sp > ed) sp = ed;
    vx = ex / ed * sp; vy = ey / ed * sp;
}

}   // namespace rpg
}   // namespace mantis
