#pragma once
#include "actorgen.h"
#include <stdint.h>

// ROGUE MANTIS — the adventure layer over the MantisPlanet world.
//
// The land is a dream: the panorama is sampled from (direction, distance walked) and never repeats. The adventure
// lives in absolute coordinates on top of it:
//   * sites (hearths, hamlets, shrines, ruins, standing stones, lairs, the tower) are a pure function of the world
//     seed, a coarse cell and the dream tide; a site you have reached is anchored and stays put, everything you have
//     not reached re-dreams itself each time you sleep or fall
//   * waypoints you ink in your journal become real: walk to one and the dream obliges with a place there, shaped by
//     what you have practised most; the roads you ink appear in the world as worn paths
//   * skills rise by use (Oblivion style); you level when you sleep at a hearth and dream a boon
//   * folk and foes stand in the world; tap one to target it, pick a verb (GREET, ATTACK, TRADE, REST ...); combat is
//     automatic with what you have equipped, in range
//   * there is no HUD: a journal (button C), a brass compass you check when you stand still, wounds at the edge of sight
//
// Persistence is local to this device (NVS): the seed, where you are, who you are, what you've anchored and inked.

namespace mantis {

// ---- lifecycle --------------------------------------------------------------------------------------------------
bool  rpgLoad(uint32_t& seed, float& distance, float& yaw);   // a saved journey on this device? (call before universeInit)
void  rpgInit(uint32_t seed);                                 // after the world is up; keeps loaded state if any
void  rpgSave();                                              // write now (hearths, quests and a timer call this too)
void  rpgNewGame();                                           // forget everything (tests / a fresh dream)

// ---- per frame --------------------------------------------------------------------------------------------------
void  rpgMove(float dx, float dy);                           // absolute position: the step as the field took it (fieldLastStep, summed)
bool  rpgHold(int x, int y);                                  // a press held on the screen (panel px): true if it was for someone in the world
void  rpgUpdate(float dt, float t, float yaw, float distance, float walkSpeed);
bool  rpgReseeded(uint32_t& seed);                            // a fall: a new world under the same sky-rules
// a room you're standing in (positions relative to you): drawn by the renderer, walled in by the field
struct InteriorView {
    float cx, cy, R, H;                  // the round room: centre, radius, height to the beams
    float doorA;                         // where the door is (angle about the centre), or < -9 for none
    float winA[6]; int nWin;             // windows (angles)
    bool hatch;                          // an open sky-hatch in the roof (the observatory)
    float lx[8], ly[8], lh[8], li[8]; int nLight;   // lights: where, how high, how bright
    uint32_t seed;
};
bool  rpgInteriorView(InteriorView& v);
bool  rpgTeleported(float& yawOut);                           // a fall or a ferry moved you: the near field must re-dream
float rpgTeleportWalked();                                    // ...and how far the journey should count it (a ferry across: the width of the water)
bool  rpgBlocksWalking();                                     // journal / dialogue / dream / trade open
bool  rpgInCombat();                                          // a foe is on you: no fishing
float rpgWalkScale();                                         // wayfaring boon: a longer stride

// ---- input ------------------------------------------------------------------------------------------------------
bool  rpgTap(int x, int y);                                   // 320x240; true if the adventure took it
void  rpgTouch(bool down, int x, int y);                      // raw touch (journal map panning)
bool  rpgCapturesTouch();                                     // journal / dialogue: no world-align drags, no mute hold
void  rpgButtonC();                                           // the journal
bool  rpgJournalOpen();
void  rpgOpenTrophies();                                      // (journal) -> the catch wall

// ---- things the world reports -------------------------------------------------------------------------------------
void  rpgNoteFish(uint8_t tier, float lengthCm);
void  rpgNoteBug();
void  rpgNotePet();
void  rpgNoteSketch();                                        // button A: a sketch of the scene (screenshot)
void  rpgNoteMoment(uint8_t kind);                            // audio MOMENT_* (rainbow, murmuration, aurora ...)
void  rpgNoteBumped();

// ---- drawing ------------------------------------------------------------------------------------------------------
void  rpgDrawOverlay(bool allowed);                           // the 320x240 overlay: targets, journal, dialogue, compass, wounds

// render.cpp reads these (positions are relative to the player, metres, in the near-field plane)
struct ActorView {
    float x, y;          // relative position
    float h;             // height above ground (fliers)
    uint8_t frame;       // AFR_* (actor_art.h)
    bool flip;           // mirror (side-on beasts)
    float alpha;         // fading in / dissolving
    float flash;         // 0..1 struck
    bool targeted;
    const ActorFrame* art;   // a kit-painted person (else the frame id)
    const ActorFrame* artHi; // their near frame, when they're close (dissolves in over art)
};
int   rpgActorViews(ActorView* out, int max);
struct ShotView { float x0, y0, x1, y1, t; uint8_t kind; };   // 0 sling stone, 1 arrow, 2 moth bolt, 3 foe dust
int   rpgShotViews(ShotView* out, int max);
// roads near the player: segment ends in absolute metres, each road's half width (traffic), and the player's position
void  roadsCache();                                           // (the roads near you, refreshed for rpgOnRoad)
bool  rpgOnRoad(float relX, float relY);
bool  rpgOnBridge(float relX, float relY);                    // a spot (relative to you) on a way's deck where it crosses water
float rpgDeckHalf(float roadHalf);                            // a bridge's half-width for a way of this half-width
bool  rpgDeckAt(float wx, float wy, float pad);                // a world spot on a deck: a bridge over narrow water, a dock at wide
bool  rpgFerryDock(float& nx, float& ny, float& fx, float& fy, float& fyaw);   // water too wide to bridge: the near dock's end, the far one's
void  waysSurveyTick();                                        // survey one near way a frame for where its water lies                      // a spot (relative to you) on a road or footpath, or a stride beside one
int   rpgRoadsNear(float* abxy, int maxRoads, float& px, float& py, float* halfW);
int   rpgMapWays(float* abxy, uint8_t* cls, int maxWays);          // the ways between the places you know (for the map): 0 footpath .. 3 road
bool  rpgShadeView(float& x, float& y);                       // your dropped glimmer, relative position
float rpgWound();                                             // 0 hale .. 1 near falling

// render.cpp exports this for targeting: fb (160x120) column / ground row / top row of something at a relative position
bool  renderProject(float relX, float relY, float heightM, float& sx, float& by, float& ty);

}
