# ROGUE MANTIS — an adventure in a dreaming world
 
A roguelike adventure RPG for the **M5Stack Core2**, built on the **MantisPlanet** engine (v40). Oblivion's
learn-by-doing and radiant errands, Dark Souls' walk-back-for-your-light, Breath of the Wild's open wandering and the
Fighting Fantasy / *Sorcery!* books' voice, in a pocket world that dreams itself as you walk.

The rest of the family: Rally (Gran Turismo), Space Mantis (Elite / No Man's Sky), Air (the flight sim) and Planet
(the dream walker this grew from).

## Install

* **Browser:** open the GitHub Pages site in Chrome or Edge, connect the Core2 with a USB data cable, click
  **Install Rogue Mantis**. The page also links the **merged full-flash .bin**
  (`esptool.py --chip esp32 write_flash 0x0 firmware-merged.bin`).
* **CI:** push this folder, or drop its zip in the repo root. `.github/workflows/ci.yml` (the same pinned workflow as
  Rally and Air) unpacks a root zip over the tree, runs the host checks, builds with PlatformIO, merges
  `firmware-merged.bin` (and fails rather than publish an app-only image) and deploys `website/` to Pages. The run
  summary prints the site URL and the merged-bin link.
* **Local:** `pio run -e m5stack-core2 -t upload`.
* **SD card:** strongly recommended. Your journey is kept on it (see *What's kept, and where*). Without a card you
  can play, but nothing is remembered.

## Controls

There is no HUD. Everything you see is a thing in the world or in your hands.

| Input | Does |
|---|---|
| Tip forward | walk (further is faster); hold it level to stand |
| Turn | look around: the screen is a window, the world stays put |
| Tap a person, foe or place | **target it**: corner brackets, its name and state, and the verbs it offers (as in Space Mantis) |
| Tap a verb chip | GREET, TRADE, ATTACK / DUEL, PARLEY, REST, INN, PRAY, READ, SEARCH, ENTER, CLIMB OUT, WATCH, RECLAIM. Out of range, a chip shows the distance |
| Tap water (nothing targeted) | cast. While the rod is out, every tap is for the line |
| **Button C** | the **journal**: MAP · DEEDS · SELF · GEAR · FOLK (the catch wall is on the GEAR page) |
| Button B | tap: the bug jar · hold: your lantern |
| Button A | sketch the scene (a screenshot to the card); sketching a place counts for errands and cartography |
| Stand still a moment | you check your **brass compass**: the card turns so N points north; **waypoint pins** on the bezel mark everything whose whereabouts you know (the tower from the start, errand goals or who's waiting on you, quest places and the people waiting on you, rumours, the way out of a delve, your lost glimmer), and the most pressing gets the big pin and a slip with its name and distance |
| Long press | sound off / on |

## The world

The **land between places is a dream.** As in MantisPlanet, the panorama (sky, ranges, forests, lakes, weather,
wildlife) is sampled from direction and distance walked, and biomes radiate from where you woke by bearing: the garden
east, karst south-east, rainforest south, canyon south-west, coast west, redwoods north-west, tundra north, the grove
north-east.

**Places are fixed by the seed.** Over that, Rogue Mantis keeps an absolute position and a plane cut into 110 m
cells. Whether a cell holds a place, what kind, where and what it's called is a pure function of the world seed and the
cell. Orrin's is a real **wizard's tower**, 22 m of coursed round stone with a door, lit slit windows, a
corbelled parapet and a crooked plum-slate cone with a green band and a humming orb (his hat, in stone), seen over
the treeline from far off. Kinds: **hearths** (sleep here), **villages, towns** (with an inn and a watch), **farms**, **shrines**,
**standing stones**, **ruins**, **lairs**, **mines, dungeons and caves** (delves you walk into), and **Orrin Vael's
tower**, which stands north-east of the first hearth in every world. Towns appear away from where you woke, and lairs
and dungeons grow commoner the farther you go.

* **The wild is never stored.** The land between places regenerates from the same seed every time you pass: the same
  road always links the same two places across the same kind of country, but nothing on it is remembered. Encounters
  are rolled fresh out there.
* **What you know is what you keep.** Your map holds places you've been and places you've **heard of**. Folk tell
  rumours, standing stones name places, quests point at real ones; a rumour goes on the map as a **ring of doubt** with
  a question mark (smaller with Cartography and Orrin's map case). Walk there and the rumour comes true and is inked firm.
* **Falling is roguelike.** When you fall you wake by the first hearth, near the tower, in a **new world**: a new seed.
  Every place you'd been to (or were sent to) is re-marked on your map, the old world's rumours are gone, and the
  glimmer you carried lies where you fell, marked on the map and the compass. You keep yourself: level, attributes,
  skills, spells, gear and Orrin's thread.
* **Roads follow traffic.** Settlements are joined to their nearest neighbours (towns to two), shrines and stones get
  footpaths to the nearest folk, and the old road runs from the first hearth to the tower. A town's roads are broad
  and a shrine's path is narrow. Roads are laid in **world space** along a seeded meander that leans away from dense
  forest and rock, then **bent around the trees and rocks actually standing in the near field** (they spawn first;
  the road routes, it never clears them). Packed dirt down the middle, worn shoulders, scuffed edges, pebbles.
* **Sites keep their own ground.** Their pieces are pinned into reserved near-field slots, so the wild never spawns
  over them.

### Delves, without loading screens

Mines, dungeons and caves have a mouth (a timbered adit, a stair under broken walls, a dark arch). **ENTER** and you
walk into the dark: the light closes to your lantern's circle and goes out. In that moment of black the near field
re-dreams as a tunnel (rock walls either side, stalagmites, columns, rubble), the renderer turns the sky into a cave
roof and the palette to cave light, the weather stops, and the lantern comes back up. One way runs ~150 m to a deep
chamber and whatever keeps it; the hoard there is better than anything on the surface. **CLIMB OUT** at the mouth
reverses the walk. A cleared delve stays cleared.

## You

**Seven attributes** (STRENGTH, ENDURANCE, AGILITY, INTELLECT, WILLPOWER, PERSONALITY, LUCK) govern **seventeen skills
that rise by use**, Oblivion style:

* Combat: BLADE, BLUNT, ARMOUR, ATHLETICS, MARKSMAN.
* Wandering: STEALTH, ANGLING, ENTOMOLOGY, CARTOGRAPHY, BEASTLORE.
* The art: ALCHEMY, DESTRUCTION, RESTORATION, MYSTICISM, OMENS.
* People: SPEECH, MERCANTILE.

Walking is athletics, walking by night unseen is stealth, fishing is angling, catching bugs is entomology, sitting
with deer is beastlore, talking is speech, haggling is mercantile, finding places and reading stones is cartography and
omens, casting trains the spell's school. Every skill has **masteries** at 25, 50, 75 and 100, each with a perk you'll
feel (apprentice anglers get more bites; master stealth makes night foes blind to you; journeyman blades swing cheaper).

**You level by sleeping on it.** After ten rises you're *ready to dream*. Sleep at a hearth (or an inn) and the dream
shows all seven attributes with what your recent life earned each: up to +5 for the ones your rising skills govern.
Choose three. You wake at dawn, healed and a level up. Health, stamina and magicka come from your attributes and level.

**Spells**: MOTH BOLT, EMBER, FROST, MEND, WARD, LANTERN, CALM and REVEAL, learnt from people and quests. Ready a bolt
in the journal and foes get a **CAST** chip; self and world spells are cast straight from the page.

**Glimmer** is money and souls at once. Foes, quests and hoards pay it. **Fall** and it stays where you fell, in the
next world. Walk back for it. Fall again first, and it's gone (unless your omens are mastered).

## People, factions and quests

**Everyone is a person.** Villagers, farmers, the watch, miners, priests, innkeepers and more are generated from their
home place's seed, so the same person is there every time you come: a **name**, a **role**, a **faction**, **traits**
(warm, gruff, anxious, merry, greedy, brave…) and a **want**. What they think of you is remembered: met, helped,
wronged, dead. **Six factions** (the Lantern Wardens, the Wayfolk, the Moth Choir, the Barrow Guild, the Hollow
Court, Orrin's Circle) keep your standing and ranks.

**One quest engine runs everything.** A quest is a graph of nodes. Each node has an objective (talk, visit, clear,
search, kill, deliver, catch, witness, read, sketch, reach a level, sleep in the tower) and dialogue whose choices are
gated by skills, attributes, a speech check against that person, your purse, a faction's regard or the story so far.
Choices carry effects (pay, give, reveal a place, teach a spell, shift a faction or a person, spare or fight) and lead
to the next node.

**Radiant work is composed, not canned.** Ask someone **ANY WORK?** and their want picks a quest graph. The
generator finds a real place in this world for it, with that place's hook (who keeps it, what was lost there, whose
kin lives there), and rolls a complication: the keeper pleads, a claimant runs after you, the thing is cursed, an
ambush waits on the road, the giver haggles. The same graph tells many stories, in the giver's own voice. Folk also
tell **RUMOURS** and **TRADE**.

**Four authored threads** give the world direction without a main quest:

* **The Cartographer's Sleep:** Orrin Vael wants proof you can take from the dream (a fish and a bug), gives you his
  map case and REVEAL, sends you to read the standing stones, then after his apprentice **Wren**, lost in a ruin. Talk
  her home (speech) or let her dream on. At level 5, sleep in his tower and dream the **Underdream**: *wake the world*
  or *deepen the dream*.
* **The Knight Who Forgot:** at dusk, Sir Gallowmere waits on the road. Read stones until his name is whole; say it and
  he is gone, leaving his sword, or let him keep Gallowmere and he guards your fire.
* **The Moth Choir:** Ilsabet Moth collects night-moths for a choir only she can hear. Free them or sell their song.
* **The Hollow Court:** fell enough hollows and their mark leads a priest to name their door.

Also on the road: **Brother Thistle** at a shrine (blessings), **Maudlin Reed** at the water (she ferries you to your
fire or the tower), **Tobias Kettle** (trade), cutpurses who want half your purse (pay, bluff, or draw), the **Pale Stag**.

## Fighting

Oblivion-style and automatic. **Tap a foe, tap ATTACK**, and you swing with whatever is in your hand whenever it's in
reach. Out of reach, walk closer: the chip says **CLOSE IN**, then **FIGHTING**. Hit chance comes from the weapon's
skill, your luck and the foe's evasion; damage from the weapon and skill, less the foe's armour. Ranged weapons (sling,
ash bow) and the staffs (a moth of light) loose shots you can see. Foes notice you at a distance that depends on the
hour and their kind, close in or keep their range, and fight back on their own clock; your armour and ARMOUR skill
soak it. Foes scale with your level. **Hollows** and **moth-wraiths** walk at night; **thornwolves** run in forest
packs; **cutpurses** work the roads; **mire knights** keep the deep places. Wounds show at the edge of sight with
a heartbeat in your hands. Rest, pray, a honey draught or smoked fish mend them, and they close slowly on their own
out of a fight.

## The cast: painted by the device

No sprite sheets in flash. `src/actorgen.cpp` paints every figure at boot (~36 frames, into PSRAM) from a small paper
doll, lit the way `assets/wizard/wizard_sheet.jpeg` is (rim light upper-left, core shadow right, selective outline)
and matched to the engine's 32 lit character colours with ordered dithering for the tones between, so characters
light, fog and darken with the world. **Moddable:** `tools/art/forge_actors.py` exports the cast to PNGs, cuts Orrin's
frames from the wizard sheet, and packs any PNGs into `/rogue/art/actors.rma`, which replaces frames by id at boot.
`sdcard_pack/rogue/art/actors.rma` is an example pack (Orrin from the sheet). See `tools/art/forge_actors.py`.

## What's kept, and where (SD card, never flash)

| Path | What |
|---|---|
| `/rogue/save.bin` | the journey: world seed, where you stand, your sheet, gear, the places you know, the people you've met, your quests, where you fell. Written beside itself and swapped in, the previous one kept as `save.bin.bak` |
| `/rogue/art/actors.rma` | an optional art pack |
| `/images/planet/`, `/images/fish/` | sketches (button A) and fishing trophies, as in MantisPlanet |

Saved at hearths, after story beats, when you find a place, and every so often while you walk. A save made
underground wakes you at the delve's mouth.

## Code

| File | Role |
|---|---|
| `src/rpg.h` | the adventure's surface to the engine |
| `src/rpg_char.cpp` | glue to the engine, the SD save |
| `src/rpg_progress.cpp` | attributes, skills, masteries, spells, items, levelling by dream, falling |
| `src/rpg_people.cpp` | factions, roles, people generated from their place, what they remember of you |
| `src/rpg_quest.cpp` | the quest-graph interpreter, the radiant generator, authored threads, dialogue |
| `src/rpg_world.cpp` | cells, what you know, rumours, sites and their pinned pieces, roads by traffic, new worlds |
| `src/rpg_actors.cpp` | who lives where, wanderers, auto-combat, targeting and verbs |
| `src/rpg_delve.cpp` | mines, dungeons and caves: the walk into the dark, the tunnel, the chamber |
| `src/rpg_ui.cpp` | the journal, dialogue scroll, ledger, dream, compass, wounds, the dark, brackets and chips |
| `src/actorgen.*`, `actor_frames.h` | the painted cast and SD art packs |
| `src/render_rogue.inc` | roads, the wizard's tower, site pieces (cottages, inns, barns, fires, stones, fences, wells, crops, adits, cave mouths), actors, shots: drawn into the renderer's own palette pipeline |
| `src/field.*` | MantisPlanet's near field + 16 pinned site slots + underground spawning |
| `src/render.*` | MantisPlanet's renderer + the cave roof and cave light |
| `src/storage.*` | + `storageWriteFile` (safe swap) and the `/rogue` folders |

## Host tools (no ESP32 needed)

* `tools/host/roguetest.cpp`: Rogue Mantis end to end on the real `main.cpp` (CI runs it). 72 checks: a new journey with the tower
  on the compass, Orrin's thread through its nodes, a villager's rumour confirmed on arrival, radiant work composed
  from a person's want and played to its end, steel and spells, a mastery and a level-up dream, a cave in and out, the
  SD save round trip and a reboot, and a fall into a new world carrying what you knew. `roguetest shots` also writes proof frames (`snaps/rogue_*.ppm`).
* `tools/host/ramcheck.sh`: the static-RAM budget (CI runs it).
* `tools/host/actorsheet.cpp`: the painted cast on one sheet; with a pack, the cast as the pack will make it.
* `tools/host/run.sh`, `tests.sh`: MantisPlanet's suite (walking, fishing, wall, jar, sun, drift, frame-rate
  independence, mods). The pixel-exact golden frames are Planet-only and are not run here.

See `CHECKPOINT_STATUS.md` for what this checkpoint does and doesn't do yet.
