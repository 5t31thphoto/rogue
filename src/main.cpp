// The far world is a panorama sampled from (direction, distance walked); the near world is a small
// LCD push on core 0, everything else here on core 1.
#include <M5Unified.h>
#include "sim.h"
#include "universe.h"
#include "field.h"
#include "scene.h"
#include "render.h"
#include "display.h"
#include "haptics.h"
#include "audio.h"
#include "journey.h"
#include "fishing.h"
#include "trophy.h"
#include "storage.h"
#include "wall.h"
#include "bugs.h"
#include "jar.h"
#include "creatures.h"
#include "planet.h"
#include "rpg.h"
#include "actorgen.h"
#include "mem.h"
#ifndef HOST
#include <Preferences.h>
#endif


static float totalDistance = 0.0f;
static float currentYaw = 0.0f;
static float currentSpeed = 0.0f;
static bool wasBumped = false;
static bool introBell = false;
static float stepPhase = 0.65f;
static int lastBeat = -1;

// Long press anywhere on the screen: sound off / on. The motor keeps going either way.
static uint32_t touchDown = 0;
static int touchX0 = 0, touchY0 = 0;
static bool longFired = false;
static uint32_t muteIconAt = 0;
static bool tapPending = false;
static bool aligning = false;
static int alignLastX = 0;
static int tapX = 0, tapY = 0;
static uint8_t prevFishState = 0;
static uint32_t landedAt = 0;
static bool trophySaved = false;
static bool showFps = false;
static float fpsAvg = 30.f;

static void saveMute(bool m) {
#ifndef HOST
    Preferences p;
    if (p.begin("mantisplanet", false)) { p.putBool("mute", m); p.end(); }
#else
    (void)m;
#endif
}
static bool loadMute() {
#ifndef HOST
    Preferences p;
    bool m = false;
    if (p.begin("mantisplanet", true)) { m = p.getBool("mute", false); p.end(); }
    return m;
#else
    return false;
#endif
}

static void serviceTouch() {
    auto td = M5.Touch.getDetail();
    uint32_t now = millis();
    mantis::rpgTouch(td.isPressed(), td.x, td.y);              // the journal's map pans under a finger
    const bool rpgHeld = mantis::rpgCapturesTouch();
    if (td.wasPressed()) { touchDown = now; touchX0 = td.x; touchY0 = td.y; longFired = false; aligning = false; }
    if (td.isPressed() && aligning) {
        int dx = td.x - alignLastX;
        alignLastX = td.x;
        if (dx) mantis::controlsAlign(-(dx * 0.5f) * mantis::renderFov() / 160.f);
    }
    else if (td.isPressed() && touchDown) {
        bool canAlign = touchY0 < 240 && !rpgHeld && !mantis::wallActive() && !mantis::jarActive() && mantis::fishingView().state != mantis::FS_FIGHT && !longFired;
        if (canAlign && abs(td.x - touchX0) > 12 && abs(td.x - touchX0) > abs(td.y - touchY0)) {   // a sideways drag: aligning the world
            aligning = true; alignLastX = td.x; touchDown = 0;
            mantis::controlsAlign(-((td.x - touchX0) * 0.5f) * mantis::renderFov() / 160.f);
        }
        else if (abs(td.x - touchX0) + abs(td.y - touchY0) > 14) touchDown = 0;          // a drag, not a hold
        else if (!longFired && !rpgHeld && now - touchDown > 650) {
            longFired = true;
            bool m = !mantis::audioMuted();
            mantis::audioSetMuted(m);
            saveMute(m);
            hx::confirmMute(m);
            muteIconAt = now;
        }
    }
    if (td.wasReleased()) {
        if (aligning) { aligning = false; mantis::controlsAlignDone(); hx::fishTick(0.3f); }   // the correction teaches the drift tracker
        if (touchDown && !longFired && now - touchDown < 350 && touchY0 < 240) { tapPending = true; tapX = touchX0; tapY = touchY0; }   // a short tap on the screen
        touchDown = 0;
    }
}

static uint8_t bumpKind() {
    const mantis::FieldObj* o = mantis::fieldObjects();
    float best = 1e9f;
    uint8_t k = mantis::BUMP_WATER;
    for (int i = 0; i < mantis::FIELD_N; i++) {
        if (!o[i].solid) continue;
        float d = sqrtf(o[i].x * o[i].x + o[i].y * o[i].y) - o[i].radius;
        if (d < best) { best = d; k = (o[i].type == mantis::OBJ_BOULDER || o[i].type == mantis::OBJ_OUTCROP) ? (uint8_t)mantis::BUMP_ROCK : (uint8_t)mantis::BUMP_TREE; }
    }
    return best < 1.0f ? k : (uint8_t)mantis::BUMP_WATER;
}

static void step(uint8_t surf, float str) {
    hx::footstep(surf, str);
    mantis::sfxFootstep(surf, str);
}

void setup() {
    auto cfg = M5.config();
    cfg.internal_imu = true;
    cfg.internal_spk = true;
    cfg.internal_mic = false;                 // the Core2 shares one I2S port: the speaker keeps it
    M5.begin(cfg);
    mantis::audioSpeakerBegin();
    M5.Display.setRotation(1);
    M5.Display.setBrightness(110);
    if (M5.Imu.isEnabled()) {
        M5.Imu.loadOffsetFromNVS();
        for (int i = 0; i < 15; i++) { M5.Imu.update(); delay(4); }
    }

    mantis::storageBegin();                       // the SD card first: the journey is kept there (/rogue)
    mantis::initControls();
    uint32_t savedSeed = 0; float savedD = 0.f, savedYaw = 0.f;
    if (mantis::rpgLoad(savedSeed, savedD, savedYaw)) {           // Rogue Mantis: this device's world, where you left it
        mantis::universeInitRaw(savedSeed);
        mantis::journeyInit(mantis::worldSeed(), savedD);
        totalDistance = savedD;
        currentYaw = savedYaw;
        mantis::setYaw(savedYaw);
    } else {
        for (int tries = 0; tries < 24; tries++) {                    // a new dream: somewhere dry to wake
            mantis::universeInit(esp_random() | 1u);
            mantis::journeyInit(mantis::worldSeed(), 0.f);
            int wet = 0, n = 0;
            bool underfoot = mantis::lakeField(0.f, 0.f) > mantis::LAKE_T - 0.05f;
            for (int k = 0; k < 16; k++)
                for (float z = 2.f; z < 30.f; z += 4.f, n++)
                    if (mantis::lakeField(k * 0.3927f, z) > mantis::LAKE_T) wet++;
            if (!underfoot && wet * 4 < n) break;                   // dry feet, mostly open land around
        }
    }
    mantis::renderInit();
    mantis::planetLoad();                         // a planet's colours, if the card has one
    mantis::creaturesLoadMods();                  // creature art from the card (/mp-sprites/), if any
    mantis::bugsInit();
    mantis::actorsGenerate();                     // Rogue Mantis: paint the cast (no sprite sheets in flash)
    {                                             // ...and an SD card's art pack over it, if there is one
        const size_t cap = 300 * 1024;
        uint8_t* buf = (uint8_t*)mantis::memSlow(cap);
        size_t got = 0;
        if (buf && mantis::storageReadFile("/rogue/art/actors.rma", buf, cap, &got)) mantis::actorsLoadPack(buf, (int)got);
        free(buf);
    }
    mantis::rpgInit(mantis::worldSeed());         // the adventure: sites, folk, your sheet (loaded or new)
    mantis::fieldInit(currentYaw, totalDistance);
    mantis::sceneInit();
    mantis::displayInit();
    hx::begin();
    mantis::audioBegin();
    if (loadMute()) { mantis::audioSetMuted(true); muteIconAt = millis(); }
}


void loop() {
    static uint32_t prev = micros();
    uint32_t now = micros();
    float dt = (now - prev) / 1e6f;
    if (dt > 0.05f) dt = 0.05f;
    if (dt < 0.001f) dt = 0.001f;
    prev = now;
    const float t = millis() / 1000.0f;

    bool trying = false;
    mantis::updateControls(dt, currentYaw, currentSpeed, trying);   // calls M5.update()
    if (mantis::fishingActive() || mantis::wallActive() || mantis::jarActive() || mantis::rpgBlocksWalking()) { currentSpeed = 0.f; trying = false; }   // the rod is out / a page or a person has you: tilts don't walk
    serviceTouch();
    if (M5.BtnB.wasHold()) {                                  // middle button, held: the lantern
        mantis::renderSetFlashlight(!mantis::renderFlashlight());
        mantis::sfxFish(mantis::FISH_LIGHT, 0.f); hx::fishTick(0.3f);
    } else if (M5.BtnB.wasClicked() && !mantis::rpgCapturesTouch()) {   // middle button, tapped: the bug jar
        if (mantis::jarActive()) mantis::jarClose();
        else if (!mantis::wallActive()) mantis::jarOpen();
    }
    if (M5.BtnC.wasPressed()) {                               // the right touch button: the journal (the catch wall lives in it)
        if (mantis::wallActive()) mantis::wallClose();
        else if (mantis::jarActive()) mantis::jarClose();
        else mantis::rpgButtonC();
    }
    if (M5.BtnA.wasPressed()) {                               // the left touch button: a sketch of the scene (a screenshot to SD)
        if (mantis::storageScreenshot()) { mantis::sfxFish(mantis::FISH_SHUTTER, 0.f); hx::fishTick(0.5f); }
        mantis::rpgNoteSketch();
    }
    fpsAvg += (1.f / dt - fpsAvg) * 0.05f;

    float want = currentSpeed > 0.02f ? currentSpeed * dt * 9.0f * mantis::rpgWalkScale() : 0.f;
    bool bumped = false;
    float moved = 0.f;
    for (float left = want; left > 1e-5f;) {                  // in steps of at most 10 cm: the same walk meets things the same way at any frame rate
        float st = fminf(left, 0.1f);
        bool b = false;
        float m = mantis::fieldStep(currentYaw, st, totalDistance + moved, &b);
        moved += m; bumped |= b; left -= st;
        if (b && m < st * 0.35f) break;                       // stopped dead against something: no further this frame
    }
    totalDistance += moved;
    mantis::rpgMove(currentYaw, moved);           // Rogue Mantis: where you are in absolute terms
    mantis::journeyUpdate(totalDistance, currentYaw, moved);
    bool stopped = bumped && moved < want * 0.35f;
    if (stopped && !wasBumped) { hx::bump(); mantis::sfxBump(bumpKind()); }
    wasBumped = stopped;


    float walkSpeed = moved / (dt * 9.0f);
    mantis::sceneUpdate(t, dt, currentYaw, totalDistance, walkSpeed, trying);
    const mantis::Scene& sc = mantis::g_scene;
    mantis::rpgUpdate(dt, t, currentYaw, totalDistance, walkSpeed);   // sites, folk, foes, fights, deeds
    {
        float ny;
        uint32_t ns;
        if (mantis::rpgReseeded(ns)) {                        // you fell: wake in a new world, by the old tower
            mantis::universeInitRaw(ns);
            mantis::journeyInit(mantis::worldSeed(), totalDistance);
        }
        if (mantis::rpgTeleported(ny)) {                      // a ferry, a fall, a delve: the near field re-dreams around you
            currentYaw = ny; mantis::setYaw(ny);
            mantis::fieldInit(currentYaw, totalDistance);
            mantis::rpgUpdate(0.001f, t, currentYaw, totalDistance, 0.f);
        }
    }
    {   // the sky's moments are omens
        static float pr = 0.f, pa = 0.f, pm = 0.f, pt = 0.f;
        if (sc.rainbow > 0.5f && pr <= 0.5f) mantis::rpgNoteMoment(mantis::MOMENT_RAINBOW);
        if (sc.aurora > 0.5f && pa <= 0.5f) mantis::rpgNoteMoment(mantis::MOMENT_AURORA);
        if (sc.murmur > 0.5f && pm <= 0.5f) mantis::rpgNoteMoment(mantis::MOMENT_MURMUR);
        if (sc.meteors > 0.5f && pt <= 0.5f) mantis::rpgNoteMoment(mantis::MOMENT_GOLDEN);
        pr = sc.rainbow; pa = sc.aurora; pm = sc.murmur; pt = sc.meteors;
    }
    if (tapPending) {
        tapPending = false;
        if (mantis::jarActive()) mantis::jarTap(tapX, tapY);
        else if (mantis::wallActive()) mantis::wallTap(tapX, tapY);
        else if (mantis::fishingActive() && !mantis::rpgCapturesTouch()) mantis::fishingTap(currentYaw, totalDistance);   // the rod is out: taps are for the line
        else if (mantis::rpgTap(tapX, tapY)) {}                // a page, a person, a place, a verb
        else if (mantis::bugsTryCatch(tapX, tapY)) mantis::rpgNoteBug();
        else if (!mantis::fishingActive() && mantis::g_scene.stillFor > 3.f && mantis::fieldTryPet()) { hx::fishTick(0.25f); hx::fishTick(0.15f); mantis::rpgNotePet(); }
        else if (!mantis::rpgInCombat()) mantis::fishingTap(currentYaw, totalDistance);
    }

    if (!mantis::jarActive()) mantis::fishingUpdate(dt, currentYaw, totalDistance, mantis::controlsPitchDeg(), mantis::controlsFlickDps(), sc);   // fishing waits while the jar is open
    mantis::bugsUpdate(dt, currentYaw, totalDistance, walkSpeed, sc);
    {   // landed: hold it up on the trophy card; a moment later it's saved to the card
        uint8_t fs = mantis::fishingView().state;
        if (fs == mantis::FS_LANDED && prevFishState != mantis::FS_LANDED) {
            mantis::trophyBuild(mantis::fishingSpec());
            mantis::overlayEnable(true);
            landedAt = millis();
            trophySaved = false;
            mantis::rpgNoteFish(mantis::fishingSpec().tier, mantis::fishingSpec().lengthCm);   // angling rises; errands notice
        }
        if (fs == mantis::FS_LANDED && !trophySaved && millis() - landedAt > 700) { mantis::storageSaveTrophy(mantis::fishingSpec()); trophySaved = true; }
        if (fs != mantis::FS_LANDED && prevFishState == mantis::FS_LANDED) mantis::overlayEnable(false);
        prevFishState = fs;
    }


    int bolts = mantis::fieldTick(currentYaw, totalDistance, t, dt, walkSpeed, sc.stillFor);
    for (int i = 0; i < bolts; i++) {
        uint8_t kind; float d;
        mantis::fieldBolt(i, kind, d);
        if (kind & 0x80) { mantis::sfxCritter(mantis::CRIT_SPLASH, d); continue; }
        static const uint8_t MAP[7] = {mantis::CRIT_DEER, mantis::CRIT_RABBIT, mantis::CRIT_BIRDS, mantis::CRIT_BUTTERFLY,
                                       mantis::CRIT_DUCK, mantis::CRIT_BEAVER, mantis::CRIT_SQUIRREL};
        uint8_t variant = kind >> 4;
        kind &= 15;
        mantis::sfxCritter(kind == mantis::CR_DUCK && variant == 1 ? (uint8_t)mantis::CRIT_HERON : MAP[kind < 7 ? kind : 0], d);
        if (kind == mantis::CR_DEER) hx::hooves(d);
    }

    if (walkSpeed > 0.05f) {
        float cadence = 1.3f + 0.9f * fminf(1.f, walkSpeed / 0.8f);
        stepPhase += dt * cadence;
        if (stepPhase >= 1.f) { stepPhase -= 1.f; step(sc.surface, walkSpeed); }
    } else stepPhase = 0.65f;
    float beats = mantis::audioBeats();
    // The kick is felt, not heard.
    int beat = (int)floorf(beats);
    if (beat != lastBeat) { lastBeat = beat; float k = mantis::audioKick(); if (k > 0.1f) hx::kick(k); }

    if (mantis::g_thunder.pending && t >= mantis::g_thunder.at) { hx::thunder(mantis::g_thunder.power, mantis::g_thunder.close); mantis::g_thunder.pending = false; }
    hx::rain(sc.rain);
    hx::wind(sc.storm, sc.gust);
    if (!introBell && t > 0.8f) { introBell = true; mantis::sfxMoment(mantis::MOMENT_INTRO); hx::heartbeat(); }
    static float lastAwe = 0.f;
    if (sc.awe > 0.6f && lastAwe <= 0.6f) hx::swell();
    static float lastTodH = 0.f;
    if (sc.japan > 0.5f && lastTodH < 0.715f && sc.tod >= 0.715f) hx::swell();
    lastTodH = sc.tod;
    lastAwe = sc.awe;
    hx::update(dt);

    mantis::renderSetAlign(aligning, mantis::controlsDragSum());
    if (mantis::jarActive()) mantis::jarUpdate(dt);                 // the jar covers the screen: the world isn't redrawn behind it
    else mantis::renderFrame(currentYaw, totalDistance, walkSpeed, t);
    if (muteIconAt) {                                       // the icon shows for a moment, then fades
        float age = (millis() - muteIconAt) / 1000.f;
        float a = age < 1.2f ? 1.f : 1.f - (age - 1.2f) / 0.8f;
        if (a <= 0.f) muteIconAt = 0;
        else mantis::renderMuteIcon(mantis::audioMuted(), a);
    }
    if (showFps) mantis::renderFps((int)(fpsAvg + 0.5f));
    mantis::rpgDrawOverlay(!mantis::wallActive() && !mantis::jarActive() && mantis::fishingView().state != mantis::FS_LANDED);   // journal, people, targets, compass, wounds
    mantis::displayPresent();
}

