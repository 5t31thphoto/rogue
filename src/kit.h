#pragma once
// Rogue Mantis: the parts kit. Everyone you meet and everything in a room is assembled, not drawn whole.
//
//   MATERIALS  an indexed table of things the world is made of (five skins, seven hairs, sixteen dyes, leathers, straw,
//              metals, woods, stone, glass, parchment, and lights that glow: lamplight, moth-light, ember, frost, bane)
//   SLOTS      what a recipe dresses: skin, hair, the garment, what goes over it, trim, legs, hat, leather, metal, wood,
//              glow. A part never names a colour; it paints "the garment" or "the metal", so one part takes any skin.
//   PARTS      indexed pieces in categories that layer in a fixed order: back, legs, garment, over, belt, (arms), head,
//              face, hair, hat, right hand, left hand, extra. Each part draws against a POSE: the anchors a BUILD gives
//              (shoulders, hips, hem, head, hands, belly, stoop), and the pose's act (the right arm raised).
//   RECIPES    a build, one part per category, one material per slot. Twelve bytes and a half make a person.
//   WARDROBES  a role and a temperament dress a person from a seed: a gruff smith in a soot-dark apron with a hammer, a
//              merry weaver in saffron with a shawl and a basket of yarn, a pious elder in undyed wool with a stick.
//   NAMED      Orrin, Wren, Thistle, Maudlin, Tobias, Gallowmere, Ilsabet are recipes too (their own parts where it
//              matters: the crooked hat, the moth wings), so a pack or a mod re-skins them the same way.
//   PROPS      furniture and things are kit pieces painted the same way (shelves with seeded spines, a desk with
//              its candle, the cauldron, the telescope...), each with a footprint, a solidity and a light.
//
// Frames are painted on demand into a small PSRAM cache, so a town of strangers costs nothing in flash.
#include <stdint.h>
#include "actorgen.h"

namespace mantis {
namespace kit {

// ---------------------------------------------------------------- materials
enum : uint8_t {
    KM_SKIN_FAIR, KM_SKIN_ROSY, KM_SKIN_OLIVE, KM_SKIN_TAWNY, KM_SKIN_DEEP,
    KM_HAIR_BLACK, KM_HAIR_BROWN, KM_HAIR_CHESTNUT, KM_HAIR_AUBURN, KM_HAIR_FLAX, KM_HAIR_GREY, KM_HAIR_WHITE,
    KM_UNDYED, KM_LINEN, KM_MADDER, KM_WOAD, KM_WELD, KM_MOSS, KM_PLUM, KM_CHARCOAL, KM_RUSSET, KM_OCHRE, KM_TEAL,
    KM_ROSE, KM_SLATE, KM_HEATHER, KM_SNOW, KM_SAFFRON,
    KM_LEATHER, KM_LEATHER_DK, KM_STRAW, KM_FUR,
    KM_IRON, KM_STEEL, KM_BRASS, KM_GOLD, KM_SILVER,
    KM_OAK, KM_ASH, KM_EBONY, KM_STONE, KM_GLASS, KM_PARCHMENT,
    KM_LAMPLIGHT, KM_MOTHLIGHT, KM_EMBER, KM_FROSTLIGHT, KM_BANE,
    KM_SKIN_MOSS, KM_SKIN_ASH, KM_SKIN_DUSK, KM_SKIN_CLAY,          // the wild folk's skins
    KM_N
};
struct MatDef { char name[12]; uint8_t d[3], m[3], l[3]; uint8_t glow; };
extern const MatDef MATS[KM_N];

// ---------------------------------------------------------------- slots, categories, builds
enum : uint8_t { KS_SKIN, KS_HAIR, KS_MAIN, KS_OVER, KS_TRIM, KS_LEGS, KS_HAT, KS_LEATHER, KS_METAL, KS_WOOD, KS_GLOW, KS_N };
enum : uint8_t { KC_BACK, KC_LEGS, KC_GARMENT, KC_OVER, KC_BELT, KC_FACE, KC_HAIR, KC_HAT, KC_HELD_R, KC_HELD_L, KC_EXTRA, KC_N };
enum : uint8_t { KB_SLIGHT, KB_AVERAGE, KB_STOCKY, KB_TALL, KB_STOUT, KB_ELDER, KB_CHILD, KB_N };
extern const char CAT_NAMES[KC_N][8];
extern const char BUILD_NAMES[KB_N][8];

// ---------------------------------------------------------------- parts
enum : uint8_t {
    P_NONE,
    // back
    P_PACK, P_QUIVER, P_FIREWOOD, P_MOTHWINGS, P_CAPE,
    // legs
    P_TROUSERS, P_SKIRT, P_HOSE, P_GREAVES,
    // garment
    P_TUNIC, P_ROBE, P_DRESS, P_COAT, P_SMOCK, P_MAIL, P_PLATE, P_JERKIN, P_RAGROBE,
    // over
    P_APRON, P_TABARD, P_MANTLE, P_SHAWL, P_CLOAK, P_SASH, P_STOLE, P_VEST,
    // belt
    P_BELT, P_ROPEBELT, P_BELTPOUCH,
    // face
    P_STUBBLE, P_BEARD, P_LONGBEARD, P_FORKBEARD, P_MOUSTACHE, P_MASK, P_SPECTACLES, P_FRECKLES,
    // hair
    P_SHORTHAIR, P_LONGHAIR, P_BRAID, P_BUN, P_WILDHAIR, P_TAIL, P_BALDING, P_CURLS,
    // hat
    P_STRAWHAT, P_CAP, P_HOOD, P_KETTLEHELM, P_GREATHELM, P_CANDLEHELM, P_WIZARDHAT, P_KERCHIEF, P_COIF, P_WIDEHAT,
    P_FEATHERCAP, P_ANTENNAE, P_CIRCLET,
    // right hand
    P_STAFF, P_ORBSTAFF, P_SPEAR, P_SWORD, P_PITCHFORK, P_PICK, P_HAMMER, P_WALKSTICK, P_POLE, P_KNIFE, P_BOW,
    P_MOTHNET, P_QUILL, P_BROOM, P_SCYTHE, P_LADLE,
    // left hand
    P_BASKET, P_LANTERN, P_SHIELD, P_BUCKET, P_BOOK, P_MUG, P_SCROLL, P_SACK, P_FLASK, P_POTS,
    // extra
    P_SATCHEL, P_NECKLACE, P_SCARF, P_FLOWER, P_KEYS, P_POUCH,
    P_N
};
struct PartDef { char name[12]; uint8_t cat; };
extern const PartDef PARTS[P_N];

// sex: 0 a man, 1 a woman. age: 0 young, 1 grown, 2 old. marks: what a life leaves on a face (KF_*)
enum : uint8_t { KF_SCAR = 1, KF_FRECKLES = 2, KF_MOLE = 4, KF_BROWS = 8, KF_WEARY = 16, KF_ROUGE = 32, KF_EARRING = 64, KF_SHEEN = 128 };
// body: the shape under the clothes. bits 0-1 bust (or chest), 2-3 hips, 4-5 waist (0 natural .. 3 cinched), 6-7 neckline
// (0 high, 1 scooped, 2 a low square neckline, period-cut, 3 open). kin: 0 human; 1 the wild folk (big-eared, small);
// 2 brutes (tusked, heavy).
struct Recipe { uint8_t build; uint8_t sex, age, marks; uint8_t body, kin; uint8_t part[KC_N]; uint8_t mat[KS_N]; };
inline int bodyBust(const Recipe& r) { return r.body & 3; }
inline int bodyHips(const Recipe& r) { return (r.body >> 2) & 3; }
inline int bodyWaist(const Recipe& r) { return (r.body >> 4) & 3; }
inline int bodyNeck(const Recipe& r) { return (r.body >> 6) & 3; }

// paint a recipe into paint::canvas() (48 x 64, feet on the bottom row, 26 px a metre)
void paintFigure(const Recipe& r, uint8_t frame, bool hi = false);   // hi: the near frame, twice the size, the full portrait
// the frame for a recipe, painted once and kept while it's in use (key: anything stable: a person's id)
const ActorFrame* figure(uint32_t key, const Recipe& r, uint8_t frame, bool hi = false);   // frame: 0 standing, 1 the gesture, 2..5 a walk (walkFrame)
// ask for a figure ahead of need (people are asked for as they come within sight); pump() paints one a call, so
// meeting a whole market costs a few frames of slack and never a stall. figureReady: painted already?
void warm(uint32_t key, const Recipe& r, bool hi = false);
bool figureReady(uint32_t key, const Recipe& r, uint8_t frame, bool hi = false);
void warmFrame(uint32_t key, const Recipe& r, uint8_t frame, bool hi = false, uint8_t prio = 2);   // prio 0 most urgent .. 3 ahead of need
uint8_t walkFrame(float stride, bool fine = true);     // the walk frame for a point in the stride (fine: eight; else four)
// frame bytes: view * 16 + pose. views: 0 front, 1 three-quarter, 2 side (facing screen-left), 3 three-quarter back, 4 back.
// poses: 0 standing, 1 the gesture, 2..9 the walk, 10 breathing out.
inline uint8_t frameOf(uint8_t view, uint8_t pose) { return (uint8_t)(view * 16 + pose); }
void setSculpted(bool on);                             // (the flat front-only painter, for comparison)
void pump();                                           // (everything queued, now: for sheets and tests)
uint32_t pumpFor(uint32_t budgetUs, bool strict = false);   // strict: never start a part the time left won't cover
void     frameTick();                                  // once a frame: what isn't asked for again soon is dropped
uint32_t nowUs();

// a person, dressed by their role and temperament (roles and traits are rpg's RO_* and TR_* values)
// culture: 0 the Vale, 1 the North, 2 the West shore, 3 the East (by the bearing a home lies on from the first fire)
struct Look { uint32_t seed; uint8_t role, traits, sex, age, culture, marks; };
Recipe wardrobe(const Look& who);
Recipe wardrobe(uint32_t seed, uint8_t role, uint8_t traits);   // (sex, age and culture from the seed)
// the named
enum : uint8_t { NK_ORRIN, NK_THISTLE, NK_MAUDLIN, NK_TOBIAS, NK_GALLOWMERE, NK_ILSABET, NK_WREN, NK_MINER, NK_GUARD, NK_CUTPURSE,
                 NK_FOLK0, NK_FOLK1, NK_FOLK2, NK_FOLK3, NK_N };
Recipe named(uint8_t who);

// ---------------------------------------------------------------- props
enum : uint8_t {
    PR_BOOKSHELF, PR_DESK, PR_CHAIR, PR_STOOL, PR_TABLE, PR_BED, PR_CHEST, PR_BARREL, PR_CRATE, PR_CAULDRON,
    PR_ALCHEMY, PR_HERBRACK, PR_JARSHELF, PR_TELESCOPE, PR_ORRERY, PR_CRYSTAL, PR_STAIR, PR_LECTERN, PR_CANDELABRA,
    PR_BRAZIER, PR_EASEL, PR_PLANT, PR_OWLPERCH, PR_WEAPONRACK, PR_LOOM, PR_ANVIL, PR_N
};
struct PropDef { char name[14]; uint8_t w, h; float ppm; float radius; bool solid; uint8_t light; uint8_t mat[4]; };   // light: 0 none, else the glow material
extern const PropDef PROPS[PR_N];
const ActorFrame* prop(uint8_t id, uint32_t seed);

}   // namespace kit
}   // namespace mantis
