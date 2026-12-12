#pragma once
#include <stdint.h>

// the biome fields at that direction and distance, so the only thing that persists is what

namespace mantis {

enum ObjType : uint8_t {
    OBJ_NONE, OBJ_PINE, OBJ_BROAD, OBJ_BUSH, OBJ_FLOWERS, OBJ_TUFT, OBJ_BOULDER, OBJ_OUTCROP, OBJ_REEDS, OBJ_LANTERN, OBJ_BAMBOO, OBJ_TORII, OBJ_SAGUARO, OBJ_PEAR, OBJ_LOG, OBJ_TUNNELTREE, OBJ_HOLLOWLOG, OBJ_BIGLEAF,
    // Rogue Mantis site pieces (only ever pinned, never spawned). OBJ_HUT var: 0 cottage, 1 longhouse, 2 town house / inn, 3 barn
    OBJ_HUT, OBJ_CAMPFIRE, OBJ_MENHIR, OBJ_FENCE, OBJ_WELL, OBJ_CROPS, OBJ_ADIT, OBJ_CAVE,
    OBJ_TOWER,                                 // a wizard's tower: a = radius, b = height to the roof's tip
    OBJ_PROP                                   // a kit prop (furniture, things): var = kit::PR_*
};

struct FieldObj {
    float x, y;
    float a, b;        // type sizes (height / crown, width / height ...)
    float radius;      // collision radius for solid objects
    uint32_t seed;
    uint8_t type;
    bool solid;
    uint8_t var;       // outcrops: 1 waterfall, 2 ruin walls, 4 mesa, 8 hoodoo, 16 arch, 32 sea stack, 64 karst pillar, 128 tower; trees: 3 cherry, 4 maple, 5 black pine, 6 redwood, 7 rainforest giant

    bool wet;          // drifted into water: hidden and walk-through until it's dry again
};

enum : uint8_t { CR_DEER, CR_RABBIT, CR_BIRDS, CR_BUTTERFLY, CR_DUCK, CR_BEAVER, CR_SQUIRREL, CR_KOI, CR_LIZARD, CR_KINDS };
// up), sniff (close, nose out), show (turned away: the white rump, the tail flicking and flagging), nurse (a
enum : uint8_t { DEER_GRAZE, DEER_ALERT, DEER_WALK, DEER_STOMP, DEER_SNIFF, DEER_NURSE, DEER_APPROACH, DEER_SHOW, DEER_PET };
struct FieldCritter {
    bool on;
    uint8_t kind;
    float x, y, h;     // position in the local plane; height above ground (butterflies, ducks taking off, squirrels climbing)
    float t0, idleT;
    int dir;           // flee direction: +1 / -1 across the line of sight
    bool faceRight;
    bool fleeing;
    float tx, ty;      // a target: the water for a beaver, the tree for a squirrel
    float fleeT;       // seconds since it started fleeing
    uint32_t seed;
    float splashT;     // beaver: time of the plunge (for the ring on the water)
    uint8_t variant;   // 1: the north / marsh version; 2: the garden's; 3: the canyon's (mule deer, jackrabbit, roadrunner)
    uint8_t sex;       // deer: 0 doe, 1 buck, 2 fawn
    uint8_t mood;      // deer: see DEER_* below
    bool awayFlee;
    bool willTurn;     // straight-away flight that breaks off to the side
    float turnT;       // flight time (s) at which it breaks off
    float moodT;       // seconds left in this mood
    int8_t mom;        // a fawn: its mother's slot (-1: none)
};
constexpr int CRIT_N = 6;

struct Firefly { float x, y, h, ph, drift; };
constexpr int FIREFLY_N = 40;

constexpr int   FIELD_N = 340;
constexpr float FIELD_R = 34.f;
constexpr float BODY_R  = 0.42f;
constexpr float LAKE_STOP = 3.2f;

void fieldInit(float yaw, float distance);

// Try to walk `ds` along heading `yaw`. Solid things in the way are slid around; a shore stops
float fieldStep(float yaw, float ds, float distance, bool* bumped);
void  fieldLastStep(float& dx, float& dy);   // the last step's true displacement (a slide along something isn't along the heading)
void  fieldSetRoadTest(bool (*fn)(float relX, float relY));    // Rogue Mantis: is a spot (relative to you) on a road? nothing spawns there
void  fieldSetBridgeTest(bool (*fn)(float relX, float relY));  // Rogue Mantis: is a spot (relative to you) on a bridge's deck? the shore doesn't stop you there
bool  fieldOnDeck();                                            // ...and are you on one (over a creek: planks underfoot, not a splash)
void  fieldClearRoads(bool all);                                 // the roads changed: clear what stands on them (beyond 14 m; all: everywhere)

// Encounters (critters) and their timing. Standing still invites them closer; walking spooks them.
int fieldTick(float yaw, float distance, float timeSec, float dt, float speed, float stillFor);
void fieldBolt(int i, uint8_t& kind, float& dist);

const FieldObj*     fieldObjects();
const FieldCritter* fieldCritters();     // CRIT_N slots
bool fieldTryPet(float tapRel);   // tapRel: the tap's bearing across the view (radians, + right)
const Firefly*      fieldFireflies();
float               rockFieldAt(float angle, float D);
float               fieldNearestFalls();      // metres to the nearest waterfall (999 if none)

// Rogue Mantis: the last PIN_N object slots are reserved for pinned site pieces (hearth fires, huts, shrines, stones,
// the tower). The adventure layer re-pins them every frame at their exact relative positions; spawning never uses them.
constexpr int PIN_N = 16;
void fieldPin(int slot, float relX, float relY, uint8_t type, uint8_t var, float a, float b, float radius, uint32_t seed, bool solid);
void fieldUnpin(int slot);
// Underground (a delve): no trees or wildlife; stalagmites, columns and rubble, and rock walls either side of the
// tunnel. The tunnel's axis is given relative to you (a point on it and its heading) and updated every frame.
void fieldSetUnder(bool on);
// Inside a room: nothing grows, the room's round wall (rpgInteriorView) stops you, and the room's furnishings are pinned
// into the ordinary slots (there is nothing else to fill them).
void fieldSetInside(bool on);
bool fieldInside();
void fieldPinRoom(int slot, float relX, float relY, uint8_t type, uint8_t var, float radius, uint32_t seed, bool solid);
void fieldClearRoom();
void fieldUnderAxis(float relX, float relY, float yaw);
bool fieldUnder();

}

