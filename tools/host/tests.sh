#!/bin/sh
# Look check: scripted walks at different times of day -> snaps/sheet.png
set -e
cd "$(dirname "$0")"
S=../../src
SRCS="$S/sim.cpp $S/haptics.cpp $S/universe.cpp $S/field.cpp $S/scene.cpp $S/journey.cpp $S/fishing.cpp $S/fishgen.cpp $S/ui.cpp $S/storage.cpp $S/trophy.cpp $S/wall.cpp $S/bugs.cpp $S/jar.cpp $S/creatures.cpp $S/planet.cpp $S/mgimage.cpp $S/render.cpp $S/display.cpp $S/dsp.cpp $S/audio.cpp $S/nature.cpp $S/music.cpp $S/rpg_char.cpp $S/rpg_world.cpp $S/rpg_actors.cpp $S/rpg_quest.cpp $S/rpg_people.cpp $S/rpg_progress.cpp $S/rpg_ui.cpp $S/rpg_delve.cpp $S/actorgen.cpp $S/kit.cpp $S/rpg_lore.cpp $S/rpg_interior.cpp $S/rpg_bestiary.cpp $S/rpg_items.cpp $S/rpg_follow.cpp $S/input.cpp"
g++ -std=gnu++11 -O2 -DHOST -Wall -Wno-unused-function -Istubs -I$S snap.cpp $SRCS -o snap
rm -rf snaps; mkdir -p snaps
./snap
python3 render.py
rm -f snap
