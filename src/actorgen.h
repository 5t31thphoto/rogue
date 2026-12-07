#pragma once
#include <stdint.h>
#include "actor_frames.h"

// Rogue Mantis characters, painted at boot (no sprite sheets in flash).
//
// Every person and beast is built from a small paper doll: flat material shapes (robe, hood, beard, staff ...) are
// shaded the way the reference wizard sheet is (rim light from the upper left, a core shadow on the right, a selective
// dark outline) and quantised to the engine's 32 lit character colours: the accent ramp (0..15) and the fauna ramp
// (16..31). Tones between them are ordered-dither mixes of two, so each pixel is a "virtual colour" {a, b, mix}.
//
// An SD card can replace any frame: /rogue/art/actors.rma (tools/art/forge_actors.py packs PNGs into it, including
// frames cut from assets/wizard/wizard_sheet.jpeg). Missing or broken frames keep the painted ones.
namespace mantis {

struct ActorVCol { uint8_t a, b, mix; };
struct ActorFrame { uint8_t w, h; float ppm; const uint8_t* px; const uint16_t* rgb; };   // px: w*h virtual-colour indices, 255 = clear; rgb: the same in true colour (near frames), 0 = clear

void actorsGenerate();                         // paint the cast (once, at boot; ~10 ms)
bool actorsLoadPack(const uint8_t* data, int n);   // an SD pack's frames over the painted ones
const ActorFrame& actorFrame(int id);
const ActorVCol*  actorVPal();
int               actorVPalCount();
extern const uint8_t ACTOR_BASE_RGB[32][3];    // the unlit character colours (forge / previews)

}
