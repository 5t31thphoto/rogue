// Rogue Mantis: insides. Orrin's tower first; the same engine will furnish inns, houses and smithies.
//
// A building with an inside is a stack of round rooms (RoomDef): a radius, a height, windows, a door or none, a stair
// in the same corner on every floor, and furnishings placed by angle and distance from the centre, each a kit prop and
// many of them something you can use. You go in through the door: it swings open on lamplight, you step into the light,
// and the room comes up out of it. No load, no black. The stair is the same in miniature.
//
// Inside, the room lives in its own little space far from the world (like a delve's tunnel): the renderer draws the
// round wall, floor and roof from rpgInteriorView(), the field keeps you inside the wall and holds the furniture, and
// everything you can target is a "feature" site (FT_*), never put on a map.
//
// The tower's rooms are worth climbing: Orrin's desk holds his notes (a page a visit, and they say more than he does);
// each bookcase teaches its own school; the lectern's great book teaches spells to those ready for them; the cauldron
// brews a draught a night; the telescope finds far places, by night; the crystal shows where your light lies; the bed
// at the top of the stair is the one his story sends you to.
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

struct Furn { uint8_t prop; float ang, r; uint8_t feature; char name[22]; };
struct RoomDef {
    char name[18];
    float R, H;
    bool door, hatch;
    uint8_t nWin; float win[4];
    uint8_t nF; Furn f[14];
    uint8_t lights;                    // how many of the furnishings (from the start) are lights
};
constexpr float STAIR_A = -2.45f;      // the stair: north-west, on every floor
constexpr float DOOR_A = 1.5708f;      // the door: south
#define PI_ 3.14159265f
static const RoomDef TOWER[4] = {
    {"THE STUDY", 4.6f, 3.6f, true, false, 3, {0.35f, -1.25f, 2.75f, 0},
     12, {{kit::PR_DESK, -1.5708f, 3.55f, FT_DESK, "ORRIN'S DESK"}, {kit::PR_BRAZIER, PI_, 3.0f, 0, ""}, {kit::PR_CANDELABRA, 2.05f, 3.85f, 0, ""},
          {kit::PR_STAIR, STAIR_A, 3.75f, FT_UP, "THE STAIR UP"}, {kit::PR_BOOKSHELF, -0.95f, 3.95f, FT_SHELF, "A BOOKCASE"},
          {kit::PR_BOOKSHELF, -0.3f, 4.0f, FT_SHELF, "A BOOKCASE"}, {kit::PR_CHAIR, -1.95f, 2.75f, 0, ""}, {kit::PR_OWLPERCH, 0.55f, 3.6f, FT_OWL, "THE OWL"},
          {kit::PR_CHEST, 1.1f, 3.85f, FT_CHEST, "A CHEST"}, {kit::PR_EASEL, 2.55f, 3.7f, FT_CHART, "A STAR CHART"}, {kit::PR_PLANT, 2.95f, 4.0f, 0, ""},
          {kit::PR_STOOL, -2.9f, 2.2f, 0, ""}}, 3},
    {"THE LIBRARY", 4.6f, 3.4f, false, false, 2, {0.95f, 2.6f, 0, 0},
     12, {{kit::PR_LECTERN, -1.5708f, 1.4f, FT_LECTERN, "THE GREAT BOOK"}, {kit::PR_CANDELABRA, -2.2f, 2.2f, 0, ""}, {kit::PR_CANDELABRA, -0.9f, 2.2f, 0, ""},
          {kit::PR_STAIR, STAIR_A, 3.75f, FT_UP, "THE STAIR UP"}, {kit::PR_BOOKSHELF, -1.6f, 4.0f, FT_SHELF, "A BOOKCASE"},
          {kit::PR_BOOKSHELF, -0.75f, 4.0f, FT_SHELF, "A BOOKCASE"}, {kit::PR_BOOKSHELF, 0.1f, 4.0f, FT_SHELF, "A BOOKCASE"},
          {kit::PR_BOOKSHELF, 1.75f, 4.0f, FT_SHELF, "A BOOKCASE"}, {kit::PR_BOOKSHELF, -3.2f, 4.0f, FT_SHELF, "A BOOKCASE"},
          {kit::PR_STOOL, 0.6f, 1.9f, 0, ""}, {kit::PR_STAIR, STAIR_A + 0.55f, 3.75f, FT_DOWN, "THE STAIR DOWN"}, {kit::PR_TABLE, 2.4f, 3.2f, 0, ""}}, 2},
    {"THE STILLROOM", 4.6f, 3.4f, false, false, 3, {0.2f, 1.6f, -1.0f, 0},
     12, {{kit::PR_CAULDRON, 1.5708f, 0.9f, FT_CAULDRON, "THE CAULDRON"}, {kit::PR_BRAZIER, 2.6f, 3.4f, 0, ""}, {kit::PR_ALCHEMY, -1.5708f, 3.6f, FT_CAULDRON, "THE BENCH"},
          {kit::PR_STAIR, STAIR_A, 3.75f, FT_UP, "THE STAIR UP"}, {kit::PR_HERBRACK, -0.55f, 3.8f, FT_HERBS, "DRYING HERBS"},
          {kit::PR_JARSHELF, 0.45f, 3.95f, FT_HERBS, "JARS OF THINGS"}, {kit::PR_BARREL, 1.2f, 3.9f, 0, ""}, {kit::PR_CRATE, 1.55f, 3.6f, 0, ""},
          {kit::PR_PLANT, 2.1f, 3.95f, 0, ""}, {kit::PR_STOOL, -1.2f, 2.6f, 0, ""}, {kit::PR_STAIR, STAIR_A + 0.55f, 3.75f, FT_DOWN, "THE STAIR DOWN"},
          {kit::PR_BARREL, -3.4f, 3.9f, 0, ""}}, 2},
    {"THE OBSERVATORY", 4.6f, 4.2f, false, true, 4, {0.0f, 1.57f, 3.14f, -1.57f},
     10, {{kit::PR_CRYSTAL, PI_ + 0.35f, 3.1f, FT_CRYSTAL, "THE SCRYING GLASS"}, {kit::PR_CANDELABRA, 2.2f, 3.6f, 0, ""},
          {kit::PR_TELESCOPE, -1.5708f, 1.2f, FT_SCOPE, "THE TELESCOPE"}, {kit::PR_ORRERY, 0.75f, 2.8f, FT_ORRERY, "THE ORRERY"},
          {kit::PR_BED, 1.75f, 3.55f, FT_BED, "ORRIN'S BED"}, {kit::PR_CHEST, 0.0f, 3.9f, FT_CHEST, "A CHEST"},
          {kit::PR_EASEL, -0.75f, 3.7f, FT_CHART, "A STAR CHART"}, {kit::PR_STAIR, STAIR_A + 0.55f, 3.75f, FT_DOWN, "THE STAIR DOWN"},
          {kit::PR_PLANT, 2.7f, 4.0f, 0, ""}, {kit::PR_STOOL, -1.2f, 2.0f, 0, ""}}, 2},
};
static const RoomDef& room() { return TOWER[L->room < 4 ? L->room : 0]; }
const char* roomName() { return room().name; }

static uint8_t s_pending = 0;          // 1 in, 2 out, 3 up, 4 down
static uint32_t s_usedNight = 0xFFFFFFFFu;

// ------------------------------------------------------------------------------------------------ geometry
static void furnPos(const Furn& f, float& x, float& y) { x = L->inX + cosf(f.ang) * f.r; y = L->inY + sinf(f.ang) * f.r; }

int interiorSites(Site* out) {
    const RoomDef& R = room();
    int n = 0;
    if (R.door) {
        Site& d = out[n++]; memset(&d, 0, sizeof d);
        d.kind = FT_DOOR; d.known = -3; d.flags = KN_VISITED; d.seed = 0xD00Du;
        d.x = L->inX + cosf(DOOR_A) * (R.R - 0.4f); d.y = L->inY + sinf(DOOR_A) * (R.R - 0.4f);
        snprintf(d.name, sizeof d.name, "THE DOOR");
    }
    for (int i = 0; i < R.nF && n < 24; i++) {
        const Furn& f = R.f[i];
        if (!f.feature) continue;
        if (f.feature == FT_UP && L->room >= 3) continue;
        Site& s = out[n++]; memset(&s, 0, sizeof s);
        s.kind = f.feature; s.known = -3; s.flags = KN_VISITED; s.seed = hash32(0x70E0u + L->room * 31u + i);
        furnPos(f, s.x, s.y);
        if (f.feature == FT_SHELF) {             // each bookcase is a school
            static const char SCHOOL[6][22] = {"SHELVES OF FIRE-LORE", "SHELVES OF MENDING", "SHELVES OF THE UNSEEN", "SHELVES OF HERBALS", "SHELVES OF OMENS", "SHELVES OF MAPS"};
            snprintf(s.name, sizeof s.name, "%s", SCHOOL[(L->room * 3 + i) % 6]);
        } else snprintf(s.name, sizeof s.name, "%s", f.name);
    }
    return n;
}

bool interiorPinRoom() {
    if (!L->inside) return false;
    const RoomDef& R = room();
    for (int i = 0; i < R.nF; i++) {
        const Furn& f = R.f[i];
        float x, y; furnPos(f, x, y);
        const kit::PropDef& d = kit::PROPS[f.prop];
        fieldPinRoom(i, x - L->s.px, y - L->s.py, OBJ_PROP, f.prop, d.radius, hash32(0x70E0u + L->room * 31u + i), d.solid);
    }
    return true;
}

}   // namespace rpg
using namespace rpg;

bool rpgInteriorView(InteriorView& v) {
    if (!L || !L->inside) return false;
    const RoomDef& R = room();
    memset(&v, 0, sizeof v);
    v.cx = L->inX - L->s.px; v.cy = L->inY - L->s.py;
    v.R = R.R; v.H = R.H;
    v.doorA = R.door ? DOOR_A : -99.f;
    v.nWin = R.nWin; for (int i = 0; i < R.nWin; i++) v.winA[i] = R.win[i];
    v.hatch = R.hatch;
    v.seed = hash32(0x70E0u + L->room);
    for (int i = 0; i < R.nF && v.nLight < 8; i++) {
        const kit::PropDef& d = kit::PROPS[R.f[i].prop];
        if (!d.light) continue;
        float x, y; furnPos(R.f[i], x, y);
        v.lx[v.nLight] = x - L->s.px; v.ly[v.nLight] = y - L->s.py;
        v.lh[v.nLight] = R.f[i].prop == kit::PR_CANDELABRA ? 1.7f : R.f[i].prop == kit::PR_DESK ? 1.0f : 0.8f;
        v.li[v.nLight] = R.f[i].prop == kit::PR_BRAZIER ? 1.1f : R.f[i].prop == kit::PR_CAULDRON ? 0.7f : R.f[i].prop == kit::PR_CRYSTAL ? 0.45f : 0.8f;
        v.nLight++;
    }
    if (v.nLight < 8) { v.lx[v.nLight] = 0; v.ly[v.nLight] = 0; v.lh[v.nLight] = 1.6f; v.li[v.nLight] = 0.25f; v.nLight++; }   // your own lantern, a little
    return true;
}

namespace rpg {

// ------------------------------------------------------------------------------------------------ in, out, up, down
void interiorEnter(int si) {
    if (si < 0 || si >= L->nNear || L->fadeDir != 0.f || L->inside) return;
    const Site& st = L->near[si];
    if (st.kind != ST_TOWER) return;
    float ang = atan2f(L->s.py - st.y, L->s.px - st.x);              // the door is on the side you came to
    L->entryX = st.x + cosf(ang) * 5.2f; L->entryY = st.y + sinf(ang) * 5.2f;
    s_pending = 1; L->fadeWarm = 1; L->fadeDir = 1.f;
    L->target = -1; L->combat = -1;
    sfxFootstep(SURF_STONE, 0.6f);
    hx::fishTick(0.3f);
}
void interiorLeave() { if (!L->inside || L->fadeDir != 0.f) return; s_pending = 2; L->fadeWarm = 1; L->fadeDir = 1.f; L->target = -1; }
void interiorClimb(int dir) {
    if (!L->inside || L->fadeDir != 0.f) return;
    if (dir > 0 && L->room >= 3) return;
    if (dir < 0 && L->room == 0) return;
    s_pending = dir > 0 ? 3 : 4; L->fadeWarm = 2; L->fadeDir = 1.f; L->target = -1;
    sfxFootstep(SURF_STONE, 0.5f);
}

static void people() {
    for (int i = 0; i < MAX_ACTORS; i++) if (L->actors[i].on) despawnActor(i);
    float x, y;
    if (L->room == 0) {                                                   // Orrin, at his desk
        x = L->inX + cosf(-1.5708f) * 2.45f; y = L->inY + sinf(-1.5708f) * 2.45f;
        int k = spawnActor(AK_WIZARD, x + 0.9f, y, -1, 0x0A1Eu); if (k >= 0) L->actors[k].fadeT = 1.f;
    }
    if (L->room == 1 && sflag(L->s, SF_WREN_HOME)) {                      // Wren, among the books she pretends to hate
        x = L->inX + cosf(0.9f) * 2.4f; y = L->inY + sinf(0.9f) * 2.4f;
        int k = spawnActor(AK_WREN, x, y, -1, 0x9E7u); if (k >= 0) L->actors[k].fadeT = 1.f;
    }
}
static void arrive(float px, float py, float yaw) {
    L->s.px = px; L->s.py = py;
    L->teleport = true; L->tpYaw = yaw;
    L->nearDirty = true;
    fieldClearRoom();
    people();
}
static void goIn() {
    L->inside = 1; L->room = 0;
    L->inX = 70000.f; L->inY = 70000.f;
    fieldSetInside(true);
    const RoomDef& R = room();
    arrive(L->inX + cosf(DOOR_A) * (R.R - 1.3f), L->inY + sinf(DOOR_A) * (R.R - 1.3f), -1.5708f);   // just inside the door, facing in
    note("%s", sflag(L->s, SF_MET_ORRIN) ? "THE TOWER. THE STAIRS CLIMB HIGHER THAN THE WALLS DO." : "THE STAIRS CLIMB HIGHER THAN THE WALLS DO.");
    practice(SK_CARTOGRAPHY, 1.f);
}
static void goOut() {
    L->inside = 0; L->room = 0;
    fieldSetInside(false);
    for (int i = 0; i < MAX_ACTORS; i++) if (L->actors[i].on) despawnActor(i);
    float back = atan2f(L->entryY - TOWER_Y, L->entryX - TOWER_X);
    L->s.px = L->entryX; L->s.py = L->entryY;
    L->teleport = true; L->tpYaw = back;
    L->nearDirty = true;
    note("THE DOOR SIGHS SHUT BEHIND YOU");
    rpgSave();
}
static void goFloor(int dir) {
    L->room = (uint8_t)(L->room + dir);
    const RoomDef& R = room();
    // you come out at the stair, facing the room
    float a = STAIR_A + (dir > 0 ? 0.55f : 0.f);
    arrive(L->inX + cosf(a) * (R.R - 1.6f), L->inY + sinf(a) * (R.R - 1.6f), a + PI_);
    note("%s", R.name);
    practice(SK_ATHLETICS, 1.f);
}
void interiorAbandon() {
    if (!L->inside) return;
    L->inside = 0; L->room = 0; fieldSetInside(false);
    L->fade = 0.f; L->fadeDir = 0.f; s_pending = 0; L->fadeWarm = 0;
}

void interiorTick(float dt) {
    if (L->fadeDir != 0.f && L->fadeWarm) {
        L->fade += L->fadeDir * dt * (L->fadeWarm == 2 ? 1.8f : 1.1f);
        if (L->fadeDir > 0.f && L->fade >= 1.f) {
            L->fade = 1.f;
            if (s_pending == 1) goIn(); else if (s_pending == 2) goOut(); else if (s_pending == 3) goFloor(+1); else if (s_pending == 4) goFloor(-1);
            s_pending = 0;
            L->fadeDir = -1.f;
        } else if (L->fadeDir < 0.f && L->fade <= 0.f) { L->fade = 0.f; L->fadeDir = 0.f; L->fadeWarm = 0; }
    }
    if (s_usedNight != L->s.nights) { s_usedNight = L->s.nights; memset(L->usedToday, 0, sizeof L->usedToday); }
    interiorPinRoom();
}

// ------------------------------------------------------------------------------------------------ using things
static const char* const NOTES[12] = {
    "DAY ONE OF THE TOWER. THE LAND CAME AFTER, LIKE A DOG THAT FOLLOWS YOU HOME. I HAVE NOT DECIDED IF I WILL KEEP IT.",
    "THE WORLDS FOLD WHEN SOMEONE FALLS. I HAVE COUNTED FORTY. THE TOWER NEVER MOVES. I DON'T ASK WHY. I PAID FOR IT NOT TO.",
    "WREN SAYS THE MOTHS TALK. WREN IS RIGHT, WHICH IS INCONVENIENT. THEY SAY: THE LAMP IS NOT THE MOON. NOBODY LISTENS.",
    "A WANDERER CAME TODAY WITH THE DREAM STILL ON THEIR BOOTS. I GAVE THEM THE USUAL SPEECH. FISH, BUG. IT WORKS ON EVERYONE.",
    "THE STONES ON THE OLD ROADS ARE NOT STONES. THEY ARE NAMES SET DOWN TO KEEP. I HAVE READ MINE. I PUT IT BACK.",
    "THE HOLLOWS WERE PEOPLE WHO DREAMED TOO DEEP AND FORGOT TO WAKE. BE KIND, EVEN WHILE YOU CUT THEM DOWN.",
    "THE PALE STAG WALKS WHERE THE SKY BURNS GREEN. I FOLLOWED IT ONCE. I CAME BACK, BUT NOT ALL OF ME.",
    "NOTE TO SELF: THE KETTLE IS IN THE STILLROOM. THE STILLROOM IS UPSTAIRS. STOP LOOKING FOR IT HERE.",
    "WHAT I TRADED FOR THE TOWER: A NAME, A WIFE WHO WAS TOO GOOD FOR ME, AND THE ABILITY TO GET LOST. I MISS THE LAST ONE MOST.",
    "THE DREAMER IS NOT ASLEEP. THE DREAMER IS LISTENING. IF YOU READ THIS, WANDERER: SO AM I.",
    "WREN WANTS TO WALK TO THE EDGE OF THE DREAM. THERE IS NO EDGE. I HAVE NOT TOLD HER. SHE WOULD ONLY GO TO CHECK.",
    "IF I AM GONE WHEN YOU READ THIS, THE TOWER IS YOURS. FEED THE OWL. HER NAME IS PIP AND SHE IS NOT IMPRESSED BY YOU."};

static void book(char* out, int n, uint32_t seed, int school) {
    static const char A[8][16] = {"A TREATISE", "NOTES", "A PRIMER", "MEDITATIONS", "LETTERS", "A CONFESSION", "RUDIMENTS", "THE LESSER BOOK"};
    static const char B[6][26] = {"ON THE KINDLING OF AIR", "ON CLOSING WOUNDS", "ON WHAT IS NOT THERE", "ON BITTER ROOTS", "ON BIRDS AND SIGNS", "ON ROADS THAT MOVE"};
    static const char C[8][16] = {"BY A NOBODY", "UNSIGNED", "BY ORRIN VAEL", "BY THE CHOIR", "IN WREN'S HAND", "BY A DEAD MAN", "BY A HOLLOW", "BY YOU?"};
    snprintf(out, n, "%s %s, %s", A[hash32(seed) % 8u], B[school % 6], C[hash32(seed ^ 5u) % 8u]);
}

bool interiorUse(int si, uint8_t verb) {
    if (si < 0 || si >= L->nNear) return false;
    const Site& st = L->near[si];
    if (!isFeature(st.kind)) return false;
    Save& s = L->s;
    uint8_t& used = L->usedToday[st.kind - FT_BASE];
    char t[240];
    switch (st.kind) {
        case FT_DOOR: interiorLeave(); return true;
        case FT_UP: interiorClimb(+1); return true;
        case FT_DOWN: interiorClimb(-1); return true;
        case FT_DESK: {
            int page = (int)((s.nights + s.level * 3u + used) % 12u);
            snprintf(t, sizeof t, "%s", NOTES[page]);
            sayLine("ORRIN'S NOTES", t);
            if (used < 3) { practice(SK_CARTOGRAPHY, 2.f); practice(SK_MYSTICISM, 1.f); used++; }
            return true;
        }
        case FT_SHELF: {
            int school = (int)((st.seed >> 3) % 6u);
            static const uint8_t SK[6] = {SK_DESTRUCTION, SK_RESTORATION, SK_MYSTICISM, SK_ALCHEMY, SK_OMENS, SK_CARTOGRAPHY};
            char title[64]; book(title, sizeof title, st.seed + s.nights, school);
            if (used & (1u << (si & 7))) snprintf(t, sizeof t, "%s. YOU'VE READ ENOUGH OF IT FOR ONE DAY. THE WORDS HAVE STARTED SWAPPING PLACES.", title);
            else {
                snprintf(t, sizeof t, "%s. YOU READ UNTIL THE CANDLE GUTTERS, AND SOMETHING IN YOU SETTLES.", title);
                used |= (uint8_t)(1u << (si & 7));
                practice(SK[school], 8.f + attr(AT_INT) * 0.05f);
                if (attr(AT_INT) >= 50) practice(SK[school], 4.f);
            }
            sayLine("A BOOK FROM THE SHELF", t);
            return true;
        }
        case FT_LECTERN: {
            int myst = skillLv(SK_MYSTICISM);
            uint8_t teach = !knowsSpell(SP_FROST) ? SP_FROST : !knowsSpell(SP_WARD) ? SP_WARD : !knowsSpell(SP_EMBER) ? SP_EMBER : !knowsSpell(SP_LANTERN) ? SP_LANTERN : 255;
            int need = teach == SP_FROST ? 15 : teach == SP_WARD ? 30 : teach == SP_EMBER ? 45 : 60;
            if (teach == 255) sayLine("THE GREAT BOOK", "THE PAGES ARE BLANK NOW. THE BOOK HAS TAUGHT YOU EVERYTHING IT WANTS YOU TO KNOW. IT SEEMS PLEASED.");
            else if (myst < need) { snprintf(t, sizeof t, "THE WORDS SLIDE OFF YOU LIKE RAIN OFF OILCLOTH. YOU ARE NOT READY. (MYSTICISM %d)", need); sayLine("THE GREAT BOOK", t); practice(SK_MYSTICISM, 1.f); }
            else { learnSpell(teach); snprintf(t, sizeof t, "THE PAGE TURNS ITSELF. THE WORDS ON IT ARE ALREADY IN YOUR MOUTH: %s.", SPELLS[teach].name); sayLine("THE GREAT BOOK", t); hx::swell(); }
            return true;
        }
        case FT_CAULDRON: {
            if (used) { sayLine(st.name, "THE CAULDRON IS RESTING. IT HAS MOODS. TOMORROW."); return true; }
            used = 1;
            int n = 1 + (mastery(SK_ALCHEMY) >= 2 ? 1 : 0) + (mastery(SK_ALCHEMY) >= 4 ? 1 : 0);
            s.draughts[0] = (uint8_t)(s.draughts[0] + n > 9 ? 9 : s.draughts[0] + n);
            practice(SK_ALCHEMY, 8.f);
            snprintf(t, sizeof t, "YOU STIR, YOU WAIT, YOU STIR. IT SMELLS OF HONEY AND STORMS. %d DRAUGHT%s, CORKED AND WARM.", n, n > 1 ? "S" : "");
            sayLine(st.name, t);
            dirty();
            return true;
        }
        case FT_HERBS: {
            if (used) { sayLine(st.name, "YOU'VE TAKEN WHAT YOU NEED. ORRIN COUNTS THESE."); return true; }
            used = 1; healPlayer(12.f); practice(SK_ALCHEMY, 3.f);
            sayLine(st.name, "YOU CHEW A SPRIG OF HEAL-ALL. BITTER, THEN BRIGHT. THE ACHE GOES OUT OF YOUR SHOULDERS.");
            return true;
        }
        case FT_SCOPE: {
            if (!isNight()) { sayLine(st.name, "ONLY CLOUDS BY DAY, AND A BIRD THAT LOOKS BACK DOWN THE TUBE AT YOU."); practice(SK_OMENS, 1.f); return true; }
            if (used) { sayLine(st.name, "THE STARS HAVE SAID WHAT THEY'LL SAY TONIGHT."); return true; }
            used = 1; practice(SK_OMENS, 6.f); practice(SK_CARTOGRAPHY, 3.f);
            char nm[22];
            float sx = s.px, sy = s.py; s.px = TOWER_X; s.py = TOWER_Y;          // you look out from the tower, not from its room
            bool got = rumourOfKind(ST_NONE, 520.f, s.nights * 977u + 13u, nm, sizeof nm);
            s.px = sx; s.py = sy;
            if (got) snprintf(t, sizeof t, "THROUGH THE GLASS, FAR OFF, A LIGHT THAT ISN'T A STAR: %s. YOU MARK IT.", nm);
            else snprintf(t, sizeof t, "THE STARS WHEEL. ONE OF THEM WINKS. YOU WINK BACK. NOTHING ELSE HAPPENS.");
            sayLine(st.name, t);
            return true;
        }
        case FT_CRYSTAL: {
            if (s.magicka < 5.f) { sayLine(st.name, "THE GLASS SHOWS ONLY YOUR OWN TIRED FACE. (5 MAGICKA)"); return true; }
            s.magicka -= 5.f; practice(SK_MYSTICISM, 4.f);
            if (s.shadeGlimmer) { char pc[24]; pacesText(pc, sizeof pc, sqrtf((s.shadeX - TOWER_X) * (s.shadeX - TOWER_X) + (s.shadeY - TOWER_Y) * (s.shadeY - TOWER_Y)));
                snprintf(t, sizeof t, "THE GLASS CLOUDS, THEN CLEARS: YOUR LOST LIGHT, %u GLIMMER, LYING %s OF THE TOWER, %s.", (unsigned)s.shadeGlimmer, bearingWord(s.shadeX - TOWER_X, s.shadeY - TOWER_Y), pc); }
            else {
                int q = -1; for (int i = 0; i < MAX_QUESTS; i++) if ((s.quests[i].flags & QF_ACTIVE) && s.quests[i].tx != 0x7fff) { q = i; break; }
                if (q >= 0) snprintf(t, sizeof t, "THE GLASS SHOWS %s, %s OF THE TOWER. SOMETHING THERE IS WAITING FOR YOU.", s.quests[q].place, bearingWord(s.quests[q].tx - TOWER_X, s.quests[q].ty - TOWER_Y));
                else snprintf(t, sizeof t, "THE GLASS SHOWS A ROAD YOU HAVEN'T WALKED, AND SOMEONE ON IT WHO LOOKS A LOT LIKE YOU.");
            }
            sayLine(st.name, t);
            return true;
        }
        case FT_BED: {
            if (rpgInCombat()) return true;
            Site tower; memset(&tower, 0, sizeof tower); tower.kind = ST_TOWER; tower.x = TOWER_X; tower.y = TOWER_Y;
            bool due = false;
            for (int i = 0; i < MAX_QUESTS; i++) if ((s.quests[i].flags & QF_ACTIVE) && s.quests[i].def == QD_ORRIN && s.quests[i].node == 10) due = true;
            if (due) { storyOnSleep(&tower); return true; }
            sleepAtHearth(L->s.px, L->s.py);
            return true;
        }
        case FT_OWL: {
            static const char* const PIP[4] = {"PIP BLINKS AT YOU, SLOWLY. THAT MEANS YES. TO WHAT, NOBODY KNOWS.", "PIP TURNS HER HEAD ALL THE WAY ROUND TO NOT LOOK AT YOU.",
                                               "PIP ACCEPTS ONE (1) SCRATCH BEHIND THE EAR-TUFTS AND THEN BITES YOU, POLITELY.", "PIP HOOTS ONCE. SOMEWHERE ABOVE, SOMETHING SETTLES."};
            sayLine("PIP", PIP[(s.nights + used++) % 4u]);
            practice(SK_BEASTLORE, 2.f);
            return true;
        }
        case FT_ORRERY:
            snprintf(t, sizeof t, "THE BRASS WORLDS TURN ON THEIR WIRES. ONE OF THEM IS YOURS. YOU HAVE WOKEN IN %u OF THEM.", (unsigned)s.worlds);
            sayLine(st.name, t); if (!used) { practice(SK_OMENS, 3.f); used = 1; }
            return true;
        case FT_CHART:
            sayLine(st.name, isNight() ? "THE CHART MATCHES THE SKY OUTSIDE EXCEPT FOR ONE STAR, WHICH ORRIN HAS CIRCLED AND LABELLED 'NO.'" : "CONSTELLATIONS IN ORRIN'S HAND: THE LANTERN, THE STAG, THE DROWNED KING, AND ONE CALLED 'WREN'S MISTAKE'.");
            if (!used) { practice(SK_CARTOGRAPHY, 3.f); used = 1; }
            return true;
        case FT_CHEST:
            if (used) { sayLine(st.name, "EMPTY, BUT FOR A NOTE: 'STILL NOT YOURS.'"); return true; }
            used = 1; { int g = 3 + (int)(hash32(s.nights ^ st.seed) % 5u); gainGlimmer(g, nullptr);
            snprintf(t, sizeof t, "CANDLE-ENDS, STRING, AND %d GLIMMER UNDER A NOTE: 'FOR GUESTS. TAKE WHAT YOU NEED. NOT MORE.'", g); sayLine(st.name, t); }
            return true;
        default: return false;
    }
    (void)verb;
}

}   // namespace rpg
}   // namespace mantis
