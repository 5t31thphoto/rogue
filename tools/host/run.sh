#!/bin/sh
# static RAM budget first: the ESP32 linker overflows if big buffers are static
"$(dirname "$0")/ramcheck.sh" || exit 1
# fishing: the fight's balance per tier and play style (fast), then the flow end to end
g++ -std=gnu++11 -O2 -DHOST -I"$(dirname "$0")/stubs" -I"$(dirname "$0")/../../src" "$(dirname "$0")/fishsim.cpp" "$(dirname "$0")/../../src/fishing.cpp" "$(dirname "$0")/../../src/fishgen.cpp" "$(dirname "$0")/../../src/bugs.cpp" "$(dirname "$0")/bug_render_stub.cpp" "$(dirname "$0")/../../src/universe.cpp" "$(dirname "$0")/../../src/journey.cpp" -o /tmp/fishsim && /tmp/fishsim || exit 1
# the locked .mg image format, byte for byte
g++ -std=gnu++11 -O2 "$(dirname "$0")/mgtest.cpp" "$(dirname "$0")/../../src/mgimage.cpp" -o /tmp/mgtest && /tmp/mgtest || exit 1
# Build the firmware on a desktop compiler against tools/host/stubs and soak the walking logic.
# No ESP32 needed.
set -e
cd "$(dirname "$0")"
S=../../src
SRCS="$S/sim.cpp $S/haptics.cpp $S/universe.cpp $S/field.cpp $S/scene.cpp $S/journey.cpp $S/fishing.cpp $S/fishgen.cpp $S/ui.cpp $S/storage.cpp $S/trophy.cpp $S/wall.cpp $S/bugs.cpp $S/jar.cpp $S/creatures.cpp $S/planet.cpp $S/mgimage.cpp $S/render.cpp $S/display.cpp $S/dsp.cpp $S/audio.cpp $S/nature.cpp $S/music.cpp $S/rpg_char.cpp $S/rpg_world.cpp $S/rpg_actors.cpp $S/rpg_quest.cpp $S/rpg_people.cpp $S/rpg_progress.cpp $S/rpg_ui.cpp $S/rpg_delve.cpp $S/actorgen.cpp $S/kit.cpp $S/rpg_lore.cpp $S/rpg_interior.cpp $S/rpg_bestiary.cpp $S/rpg_items.cpp"
g++ -std=gnu++11 -O2 -DHOST -Wall -Wno-unused-function -Istubs -I$S walktest.cpp $SRCS -o walktest
for seed in 1 2 3 4 5 6; do ./walktest $seed ${1:-2}; done
rm -f walktest
# fishing end to end (cast, bite, strike, fight, land, miss, turn away, no water)
g++ -std=gnu++11 -O2 -DHOST -Istubs -I$S -I. fishtest.cpp $SRCS -o /tmp/fishtest
rm -rf sdcard && /tmp/fishtest
# the catch wall: logged catches drawn from the log, paging, opening a trophy, read back at boot
g++ -std=gnu++11 -O2 -DHOST -Istubs -I$S -I. walltest.cpp $SRCS -o /tmp/walltest
rm -rf sdcard && /tmp/walltest && rm -rf sdcard
# frame-rate caches must be exact: the same moment cold and warm, every pixel identical
g++ -std=gnu++11 -O2 -DHOST -Istubs -I$S -I. cachetest.cpp $SRCS -o /tmp/cachetest
/tmp/cachetest
# quality soaks: placement in all 17 biomes, way-finding in all 8 directions
g++ -std=gnu++11 -O2 -DHOST -Istubs -I$S -I. soak.cpp $SRCS -o /tmp/soak
/tmp/soak
# drag to align: sliding the world back into line teaches the drift tracker
g++ -std=gnu++11 -O2 -DHOST -Istubs -I$S -I. aligntest.cpp $SRCS -o /tmp/aligntest
/tmp/aligntest
# the sun's arc reads as the time of day (east at dawn, out of view through the middle of the day, west at dusk)
g++ -std=gnu++11 -O2 -DHOST -Istubs -I$S -I. suntest.cpp $SRCS -o /tmp/suntest
/tmp/suntest
# the bug jar: opens over the scene, bugs alive inside, tap a bug for bait or the lure, closes cleanly
g++ -std=gnu++11 -O2 -DHOST -Istubs -I$S -I. jartest.cpp $SRCS -o /tmp/jartest
rm -rf sdcard && /tmp/jartest && rm -rf sdcard
# (MantisPlanet's pixel-exact golden frames don't apply here: Rogue Mantis draws roads, sites and people into them.)
# drift: a trembling hand mustn't wander, and slow deliberate turns mustn't be eaten as "bias"
g++ -std=gnu++11 -O2 -DHOST -Istubs -include stubs/Arduino.h -I$S driftbench.cpp $S/sim.cpp -o /tmp/driftbench
/tmp/driftbench 24
# frame-rate independence: walking, turning and the day clock are the same at 20 and 40 fps
g++ -std=gnu++11 -O2 -fno-math-errno -DHOST -Istubs -I$S -I. ratetest.cpp $SRCS -o /tmp/ratetest
rm -rf sdcard && /tmp/ratetest && rm -rf sdcard
# creature mods from the SD card: valid files taken, broken ones skipped, the rest built-in
g++ -std=gnu++11 -O2 -DHOST -Istubs -I$S -I. modtest.cpp $SRCS -o /tmp/modtest
rm -rf sdcard && /tmp/modtest
# Mantis Sprite Studio core: templates round-trip exactly, swatches round-trip
python3 ../sprites/test_spritelib.py
