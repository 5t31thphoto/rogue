// Rogue Mantis: the adventure's lifecycle, the per-frame glue, small shared helpers and the save (/rogue/save.bin).
#include <stddef.h>
#include "rpg_int.h"
#include "mem.h"
#include "universe.h"
#include "storage.h"
#include "haptics.h"
#include "audio.h"
#include <math.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <stdlib.h>
#ifndef HOST
#include <Arduino.h>
#else
uint32_t millis();
#endif

namespace mantis {
namespace rpg {

Live* L = nullptr;

uint32_t h32(uint32_t a, uint32_t b) { return hash32(a * 0x9E3779B1u ^ hash32(b + 0x7F4A7C15u)); }
float frand01(uint32_t h) { return (hash32(h) >> 8) * (1.f / 16777216.f); }
void dirty() { if (L) L->autoSaveDirty = 1.f; }
float todNow() { return timeOfDayAt(L->t, L->distance); }
bool isNight() { float t = todNow(); return t < 0.23f || t > 0.79f; }

const char* bearingWord(float dx, float dy) {
    // the near field's +x is the world's east and +y its south (universe.h: AZ_SOUTH = +90 degrees)
    static const char* const W8[8] = {"EAST", "SOUTH-EAST", "SOUTH", "SOUTH-WEST", "WEST", "NORTH-WEST", "NORTH", "NORTH-EAST"};
    int k = (int)floorf(atan2f(dy, dx) / (kTau / 8.f) + 0.5f);
    return W8[((k % 8) + 8) % 8];
}
void pacesText(char* out, int n, float m) {
    if (m < 15.f) snprintf(out, n, "CLOSE BY");
    else if (m < 1000.f) snprintf(out, n, "ABOUT %d PACES", ((int)(m * 1.3f) + 5) / 10 * 10);
    else snprintf(out, n, "A LONG WAY");
}
void note(const char* fmt, ...) {
    if (!L) return;
    Note& nt = L->notes[0].t <= 0.f ? L->notes[0] : L->notes[1].t <= 0.f ? L->notes[1] : L->notes[2];
    va_list ap; va_start(ap, fmt);
    vsnprintf(nt.text, sizeof nt.text, fmt, ap);
    va_end(ap);
    for (char* c = nt.text; *c; c++) if (*c >= 'a' && *c <= 'z') *c -= 32;
    nt.t = 3.2f;
}
// a line too long for one slip: broken at a word across two (someone talking, mostly)
void noteLong(const char* fmt, ...) {
    if (!L) return;
    char t[128];
    va_list ap; va_start(ap, fmt);
    vsnprintf(t, sizeof t, fmt, ap);
    va_end(ap);
    const int W = (int)sizeof(L->notes[0].text) - 1;
    const int n = (int)strlen(t);
    if (n <= W) { note("%s", t); return; }
    int cut = W;
    while (cut > W / 2 && t[cut] != ' ') cut--;
    if (t[cut] != ' ') cut = W;
    char a[64]; snprintf(a, sizeof a, "%.*s", cut, t);
    note("%s", a);
    note("  %.*s", W - 2, t + cut + (t[cut] == ' ' ? 1 : 0));
}

// ------------------------------------------------------------------------------------------------ the save (SD only)
static const char* SAVE_PATH = "/rogue/save.bin";
static bool saveValid(const Save& s) { return s.magic == SAVE_MAGIC && s.version == SAVE_VERSION && s.size == (uint16_t)sizeof(Save) && s.level >= 1; }
static bool readSave(Save& out) {
    static const char* const TRY[2] = {"/rogue/save.bin", "/rogue/save.bin.bak"};
    const size_t v7 = offsetof(Save, fol), v8 = offsetof(Save, track), v9 = offsetof(Save, folHome);  // older saves: everything up to what came after them
    for (int i = 0; i < 2; i++) {
        size_t got = 0;
        if (storageReadFile(TRY[i], (uint8_t*)&out, sizeof(Save), &got) && got == sizeof(Save) && saveValid(out)) return true;
        const bool old7 = got == v7 && out.version == 7 && out.size == (uint16_t)v7, old8 = got == v8 && out.version == 8 && out.size == (uint16_t)v8;
        const bool old9 = got == v9 && out.version == 9 && out.size == (uint16_t)v9;
        if ((old7 || old8 || old9) && out.magic == SAVE_MAGIC && out.level >= 1) {   // carried forward: what's new starts empty
            memset((uint8_t*)&out + got, 0, sizeof(Save) - got);
            out.version = SAVE_VERSION; out.size = (uint16_t)sizeof(Save);
            return true;
        }
    }
    return false;
}
static void saveNow() {
    if (!L) return;
    Save& s = L->s;
    s.magic = SAVE_MAGIC; s.version = SAVE_VERSION; s.size = (uint16_t)sizeof(Save);
    s.distance = L->distance; s.yaw = L->yaw;
    float keepX = s.px, keepY = s.py;
    if (L->under) { s.px = L->entryX + 3.f; s.py = L->entryY + 3.f; }   // a save underground wakes at the mouth
    if (L->inside) { s.px = L->entryX; s.py = L->entryY; }              // a save indoors wakes at the door
    bool ok = storageWriteFile(SAVE_PATH, (const uint8_t*)&s, sizeof(Save));
    if (!ok && storageReady()) note("THE JOURNAL WOULD NOT TAKE THE INK (SD)");
    s.px = keepX; s.py = keepY;
    L->autoSaveDirty = 0.f;
    L->saveT = 0.f;
}
static void ensureLive() { if (!L) L = (Live*)memSlow(sizeof(Live)); }
static bool loadNow(uint32_t& seed, float& distance, float& yaw) {
    ensureLive();
    if (!L) return false;
    // read into PSRAM, never onto the stack: this runs inside setup() on the 8 KB loop task, under the SD driver's own
    // frames, and a whole Save there (3.5 KB at v10) left no room (0.7.0: the boot overran it; no sound, no input)
    Save* tmp = (Save*)memSlow(sizeof(Save));
    if (!tmp) return false;
    const bool ok = readSave(*tmp);
    if (ok) {
        L->s = *tmp;
        L->loaded = true;
        seed = tmp->seed; distance = tmp->distance; yaw = tmp->yaw;
    }
    free(tmp);
    return ok;
}
static void initNow(uint32_t seed) {
    ensureLive();
    if (!L) return;
    bool keep = L->loaded && L->s.seed == seed;
    if (!keep) {
        memset(&L->s, 0, sizeof(Save));
        L->s.seed = seed;
        L->s.worlds = 1;
        charNew();
        L->s.px = 0.f; L->s.py = 0.f;
    }
    L->target = -1; L->combat = -1; L->ui = UI_NONE; L->page = PG_MAP;
    L->nearDirty = true;
    L->mapScale = 0.5f; L->mapCx = L->s.px; L->mapCy = L->s.py;
    L->lastTrailX = L->s.px; L->lastTrailY = L->s.py;
    L->encounterAt = 90.f;
    for (int i = 0; i < MAX_ACTORS; i++) L->actors[i].on = false;
    worldRefreshNear(true);
    if (!storageReady()) note("NO SD CARD: THIS JOURNEY WON'T BE KEPT");
    if (!keep) {
        // you wake knowing two things: the fire you woke by, and that the tower stands north-east
        for (int i = 0; i < L->nNear; i++) {
            if (L->near[i].kind == ST_HEARTH && L->near[i].cx == 0 && L->near[i].cy == 0) knowPlace(L->near[i], KN_VISITED | KN_HOME, 0.f);
            if (L->near[i].kind == ST_TOWER) knowPlace(L->near[i], KN_RUMOUR, 0.f);
        }
        saveNow();
    }
}

}   // namespace rpg

using namespace rpg;

void rpgSave() { saveNow(); }
bool rpgLoad(uint32_t& seed, float& distance, float& yaw) { return loadNow(seed, distance, yaw); }
void rpgNewGame() { ensureLive(); memset(L, 0, sizeof(Live)); }
void rpgInit(uint32_t seed) { initNow(seed); }

void rpgMove(float stepX, float stepY) {               // the step as the field took it (a slide included)
    const float moved = sqrtf(stepX * stepX + stepY * stepY);
    if (!L || moved <= 0.f) return;
    L->s.px += stepX;
    L->s.py += stepY;
    static float acc = 0.f;
    acc += moved;
    if (acc >= 1.f) {
        L->s.walkedM += (uint32_t)acc;
        practice(SK_ATHLETICS, acc * 0.05f);
        if (isNight() || L->under) practice(SK_STEALTH, acc * 0.02f);
        acc -= floorf(acc);
    }
    float dx = L->s.px - L->lastTrailX, dy = L->s.py - L->lastTrailY;
    if (!L->under && !L->inside && dx * dx + dy * dy > 18.f * 18.f) {     // the journal remembers where you walked
        Save& s = L->s;
        s.trail[s.trailHead][0] = (int16_t)s.px; s.trail[s.trailHead][1] = (int16_t)s.py;
        s.trailHead = (uint8_t)((s.trailHead + 1) % 96);
        if (s.trailN < 96) s.trailN++;
        L->lastTrailX = s.px; L->lastTrailY = s.py;
    }
}

void rpgUpdate(float dt, float t, float yaw, float distance, float walkSpeed) {
    {   // The builder's time: an allowance that fills by a seventh of the world's measured frame each frame (between 0.6
        // and 4 ms) and holds at most 14 ms. A part is only started when what's left of the allowance covers what that
        // kind of part has been costing, so on average the builder never takes more than its share, however much is
        // queued and however dear a part is on this hardware. (Full allowance: one part goes regardless, so nothing
        // can stall behind a costly part.) People and creatures take turns going first.
        static uint32_t lastT = 0, lastBuild = 0, worldAvg = 40000, credit = 0;
        static bool peopleFirst = true;
        const uint32_t CAP = 14000;
        const uint32_t now = kit::nowUs();
        kit::frameTick();
        if (lastT) {
            const uint32_t period = now - lastT, world = period > lastBuild ? period - lastBuild : 0;
            worldAvg = (worldAvg * 7 + (world < 200000 ? world : 200000)) / 8;
            uint32_t fill = worldAvg / 7; fill = fill < 600 ? 600 : fill > 4000 ? 4000 : fill;
            credit = credit + fill > CAP ? CAP : credit + fill;
            const bool strict = credit < CAP;
            uint32_t used = peopleFirst ? kit::pumpFor(credit, strict) : bestiaryPumpFor(credit, strict);
            if (used < credit) used += peopleFirst ? bestiaryPumpFor(credit - used, true) : kit::pumpFor(credit - used, true);
            credit = used >= credit ? 0 : credit - used;
            lastBuild = used;
            peopleFirst = !peopleFirst;
        }
        lastT = now;
    }
    bestiaryRoll(L->s.seed);                           // (this world's animals: rolled once a world)
    if (!L) return;
    L->dt = dt; L->t = t; L->yaw = yaw; L->distance = distance; L->walkSpeed = walkSpeed;
    L->stillFor = walkSpeed < 0.05f ? L->stillFor + dt : 0.f;
    if (L->ui != UI_JOURNAL && L->ui != UI_DREAM) for (int i = 0; i < 3; i++) if (L->notes[i].t > 0.f) L->notes[i].t -= dt;
    if (L->hurtFlash > 0.f) L->hurtFlash -= dt * 2.5f;
    delveTick(dt);
    interiorTick(dt);
    if (L->ui == UI_DREAM) { L->dream.t += dt; return; }
    worldTick(dt);
    actorsTick(dt);
    questsTick(dt);
    progressTick(dt);
    L->saveT += dt;
    if (L->autoSaveDirty > 0.f && L->saveT > 40.f && L->combat < 0) saveNow();
    if (L->saveT > 180.f && L->combat < 0) saveNow();
}

bool rpgHold(int x, int y) {
    if (!L || L->ui != UI_NONE) return false;
    return followHold(x, y);
}

float rpgTeleportWalked() { if (!L) return 0.f; const float w = L->tpWalk; L->tpWalk = 0.f; return w; }
bool rpgTeleported(float& yawOut) {
    if (!L || !L->teleport) return false;
    L->teleport = false;
    yawOut = L->tpYaw;
    return true;
}
bool rpgReseeded(uint32_t& seed) {
    if (!L || !L->reseed) return false;
    L->reseed = false;
    seed = L->newSeed;
    return true;
}
bool rpgBlocksWalking() { return L && (L->ui == UI_TALK || L->ui == UI_JOURNAL || L->ui == UI_TRADE || L->ui == UI_DREAM || L->fadeDir != 0.f); }
bool rpgInCombat() { return L && L->combat >= 0; }
float rpgWalkScale() { return L ? (1.f + (mastery(SK_ATHLETICS) >= 2 ? 0.12f : 0.f) + (attr(AT_AGI) - 40) / 400.f) : 1.f; }
bool rpgJournalOpen() { return L && L->ui == UI_JOURNAL; }
float rpgWound() {
    if (!L) return 0.f;
    float f = 1.f - L->s.hp / hpMax();
    float w = f < 0.45f ? 0.f : (f - 0.45f) / 0.55f;
    if (L->hurtFlash > 0.f && L->hurtFlash > w) w = L->hurtFlash * 0.7f;
    return w;
}

void rpgNoteFish(uint8_t tier, float lengthCm) {
    if (!L) return;
    (void)lengthCm;
    L->s.fish++;
    practice(SK_ANGLING, 4.f + tier * 3.f);
    if (mastery(SK_ANGLING) >= 2) healPlayer(8.f);
    if (mastery(SK_ANGLING) >= 4) gainGlimmer(2 + tier * 2, "FROM THE RIVER");
    if (L->s.equipC == IT_RIVERSTONE) practice(SK_ANGLING, 2.f);
    questEvent(O_FISH, 1, L->s.px, L->s.py, tier);
    dirty();
}
void rpgNoteBug() {
    if (!L) return;
    L->s.bugs++;
    practice(SK_ENTOMOLOGY, 3.f);
    if (mastery(SK_ENTOMOLOGY) >= 2) gainGlimmer(1, nullptr);
    if (mastery(SK_ENTOMOLOGY) >= 4) healPlayer(3.f);
    questEvent(O_BUG, 1, L->s.px, L->s.py, 0);
    if (isNight()) questEvent(O_NIGHTBUG, 1, L->s.px, L->s.py, 0);
    dirty();
}
void rpgNotePet() { if (!L) return; practice(SK_BEASTLORE, 4.f); questEvent(O_PET, 1, L->s.px, L->s.py, 0); }
void rpgNoteSketch() {
    if (!L) return;
    int best = -1; float bd = 40.f;
    for (int i = 0; i < L->nNear; i++) { float d = distTo(L->near[i].x, L->near[i].y); if (d < bd) { bd = d; best = i; } }
    practice(SK_CARTOGRAPHY, best >= 0 ? 3.f : 0.8f);
    if (best >= 0) { note("YOU SKETCH %s", L->near[best].name); questEvent(O_SKETCH, 1, L->near[best].x, L->near[best].y, L->near[best].seed); }
    else note("YOU SKETCH THE VIEW");
}
void rpgNoteMoment(uint8_t kind) {
    // the same sky can't count twice in a minute (it flickers at its edges), but an aurora tonight is a new aurora
    static uint32_t lastAt = 0;
    const uint32_t now = millis();
    if (!L || kind == MOMENT_INTRO || (kind == L->lastMoment && now - lastAt < 60000u)) return;
    L->lastMoment = kind; lastAt = now;
    practice(SK_OMENS, 6.f);
    questEvent(O_WITNESS, 1, L->s.px, L->s.py, kind);
    storyOnWitness(kind);
}
void rpgNoteBumped() {}

}   // namespace mantis
