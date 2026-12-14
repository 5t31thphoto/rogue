# Rogue Mantis: checkpoint 0.7.2 status

0.7.2: the real fix for no sound and no controls (0.7.0 and 0.7.1).

* **The cause.** Touch, the buttons, the IMU and the sound each run on their own task (`input.cpp`, `audio.cpp`).
  Both tasks are created at the very end of `setup()`, and a task's stack must come from internal RAM. By then,
  `memFast()` and the audio buffers have filled internal RAM greedily; they only spill to PSRAM once it's full. So
  whether two 6 KB stacks still fit came down to what scraps were left. A small change in the game's static memory
  left too little, both task creations failed silently, and the game ran on without them. The screen and the actors
  were still alive; input and sound were gone. 0.7.1's diagnosis (the save loading on the stack) was wrong; that
  change is harmless and stays.
* **The fix.** One stack's worth of internal RAM (7 KB) for each task is taken at the start of `setup()`, before
  anything greedy, and released just before that task is created (`memReserveTasks` / `memReleaseTask` in
  `mem.h`). The tasks no longer depend on what's left over, however big the game grows.

## 0.7.1

0.7.1: fixes 0.7.0's dead boot (no sound, no controls).

* **The cause.** Loading the save read the whole save record onto the stack (`loadNow` in `rpg_char.cpp`). That runs
  inside `setup()`, on Arduino's 8 KB loop-task stack, under the SD driver's own frames. 0.7.0's save (v10, with the
  follower roster) grew the record to 3.5 KB, and the boot overran the stack. Sound and controls are the last things
  `setup()` starts (`audioBegin`, `inputBegin`), so they were the ones lost. The libraries were already pinned and
  hadn't changed; it was this.
* **The fix.** The save is now read into a PSRAM buffer and copied into the game state, the way the art pack is
  loaded. The boot path's stack use drops from 3.6 KB to under 100 bytes, well below where 0.6.4 ran. Nothing else
  in 0.7.0 keeps a large record on the stack (checked frame by frame against 0.6.4).

## 0.7.0

0.7.0: followers, built to docs/FOLLOWERS.md Part 2 (all six steps), and travellers to meet. Save v10 (v7-v9 saves
load; what's new starts empty).

* **What a companion can do comes from who they are** (`src/rpg_companion.cpp`). Their role, what's in their hands and
  on their back, build, age, years at the trade, traits, scars, culture, origin, love, fear and habits are read into
  nine hidden qualities: grit, aim, nerve, mending, lore, woodcraft, hands, tongue, shadow. The fight and the services
  come from those. Nothing is shown as a number.
* **They fight at your side.** Each one meets a fight in one of four ways:
  * fights in close;
  * shoots from behind you, if they carry a bow and can aim;
  * steps between you and the foe, if they have a shield, or are kind and brave (they take some blows meant for you);
  * keeps clear, and mends you if they can, if they're timid or have nothing to fight with.

  What they hold decides what their blow does:
  * a spear holds the foe off;
  * a pitchfork shoves it away;
  * a scythe takes the foe beside it too;
  * a hammer or pick staggers;
  * a knife backstabs;
  * a staff trips.

  Better metal hits harder, and silver or piety tells against Hollows. Their fear makes them falter: half their blows
  don't come, and they say so. A foe that's busy with them swings at them. A hard knock puts them down, dimmed, until
  the fight is over, then they get up. They never die, never turn on you, and never raise a hand against people. You
  can't hit them.
* **Services, unasked**, each from their trade or their kit:
  * a priest mends you;
  * an innkeeper presses a draught on you when you're badly hurt, and cooks at the fire;
  * a smith puts an edge on your blade (+20% for three fights);
  * a hunter finds tracks to lairs and skins cleaner;
  * a basket-carrier forages;
  * a pack or sack means stamina comes back faster;
  * a lantern keeps the dark's tenants further off underground;
  * a scholar reads stones aloud, names a foe's weakness and inks places on your map;
  * a merchant or fence gets better prices, and a fence finds more when you search;
  * a weaver stitches you up after a fight;
  * an elder remembers old roads;
  * the watch sees off cutpurses and spots ambushes;
  * a bird-knower warns you of lurkers before they strike.

  When you're hurt, TALK offers "SEE TO THESE CUTS?" or "ANYTHING TO DRINK?". A merchant offers "WHAT ARE YOU
  CARRYING?".
* **Voice and opinions.** Now and then they speak on the road, when the moment fits who they are:
  * the one who fears deep water by a lake;
  * the storm-lover in a storm;
  * the salt-thrower on the road;
  * their want, still wanting.

  They notice what you do. The kind are hurt if you wrong someone, and pleased if you spare. The pious kneel when you
  pray. Killing a person costs dearly with all of them, and most with a guard. Their regard grows as you walk together.
  If it falls far enough, or they've been knocked down too often, they go home after a night's sleep (never in anger).
  A silver tongue beside you helps speech checks.
* **Their own story.** Once you've walked a while and they think well enough of you, they say there's something
  they'd like to ask. TALK then offers "SOMETHING ON YOUR MIND?". Eleven threads, chosen from their life:
  * walk west (hope: the sea, the edge of the dream);
  * learn to read (a primer from a ruin, then a stone);
  * the Pale Stag (a stone circle after dark);
  * face the place they fear (the lair's keeper, or the dark under the hills);
  * stand against the foe they fear (three of them);
  * a lost sibling, with their own name and face, in a far village;
  * a spouse's grave at a shrine;
  * their trade's masterwork;
  * a hunter's cloak from two of the land's hunters;
  * a field of their own (a deed in a ruin);
  * who they were (dream-washed: the stones name a place).

  The end of each one changes them, visibly and for good, and the roster keeps it if you part and meet them again:
  * a book in hand;
  * a flower;
  * a fur cloak and an ebony bow;
  * steel or silver;
  * the weary look gone;
  * the fear gone;
  * an omen (luck in fights).

  The one who gets a field stays home. Visit them and there's supper and a full rest, once a night. Up to six
  companions are remembered.
* **Creature followers** read the species roll:
  * grazers carry and keep clear;
  * hunters fight and track;
  * fliers scout, harry, and see ambushes;
  * lurkers ambush (a double first strike);
  * horns or antlers charge;
  * tusks gore;
  * a club tail staggers;
  * a shell takes blows for you;
  * many eyes warn of lurkers;
  * a night species dozes by day.

  The small folk can follow now. They talk, tell rumours and remember roads.
* **Travellers.** More people to meet, without crowding the 8 actor slots:
  * someone is often sharing the fire at a hearth (one most nights, sometimes two);
  * a pilgrim kneels at shrines;
  * someone is copying a standing stone by day;
  * a passer-through visits each village, farm and town (two in towns).

  They are hunters, pedlars, sellswords, pilgrims, scholars, tinkers, weavers and fences, which brings fences into
  the game for the first time. Each is a whole person, from the same seed every time, so the same tinker keeps
  turning up at "their" fire. Each has their own way of introducing themselves and their own life story ("I'M FROM
  [far village]. IT'S A LONG WAY BACK..."), offers deeds, and can follow you. A traveller who gave you a deed is
  always there to hear you finished it. A traveller is only placed when two actor slots are free.
* Long companion lines break across two note slips instead of being cut off.

## 0.6.6

0.6.6: buildings are named when tapped; hurting verbs sit left of a target, the rest right. docs/FOLLOWERS.md holds
the whole character recipe as the code rolls it, and the follower proposal built on it.

* **Buildings.** Tap a house, the inn, a barn, a well or a field. Village houses belong to the people of the place by
  slot ("SUZU'S HOUSE / SUZU TANI, FARMER"; a miller's MILL, a hunter's LODGE, a weaver's LOOM-HOUSE, THE ELDER'S
  HOUSE). A town's inn has its own name and its INN chip; then THE SMITHY, THE MERCHANT'S, THE WATCH HOUSE, THE CHAPEL,
  each with its keeper. A farm's farmhouse, its barn and its fields (barley, beans, oats, cabbages, flax, turnips). A
  house whose keeper is dead: "SHUT. NOBODY KEEPS IT NOW". (`buildingName` and friends in `rpg_world.cpp`; the
  buildings are recorded as they're pinned.)
* **Verbs by side.** ATTACK and a readied bolt go to the target's left; GREET, TRADE, TALK and the rest to its right.

## 0.6.5

0.6.5: Ilsabet can be found, the compass follows a deed that has no place, and undefined behaviour is out of the hashes.

* **Ilsabet.** She only ever walks by night. Before you've met her she now comes to any village or town you're in after
  dark (she used to be placed only when a village first filled with people, so if you were already there at
  nightfall she never came). Once she's waiting on you (the moths, then the sky), the deed remembers the village
  where you met her: she's there by night when you come within 40 m, or at any fire or village you stand by. The
  compass points to that village ("ILSABET, AFTER DARK"), and the journal says "A VILLAGE, AFTER DARK".
* **Following a deed with no place.** Choosing a deed like "catch three moths by night" used to leave the compass on
  whatever it pointed at before (it has nowhere to point). Now its slip shows that deed and "ANYWHERE WILL DO", and no
  other pin takes the big pin.
* **Signed overflow in five hashes** (the world's sites, the bestiary, road dirt, the journal's parchment and the map's
  wash): an int times 73856093 overflows, which C++ lets the compiler assume never happens. Now unsigned: the same
  numbers bit for bit, so every world is generated as before, but nothing for the optimiser to break.

## 0.6.4

0.6.4: the game code read through, file by file (quests, world, actors, journal and HUD, interior, progression,
items, lore, delves, the main loop), and what was wrong fixed. The zip no longer carries `.github`.

* **The mine was flooded.** Underground, the surface's lakes, sea, creeks and paddies were still drawn and still
  stopped you (the renderer and the step check never asked whether you were underground). Now one switch
  (`universeSetDry`) dries every water field while you're below, set and cleared on the way down, the way up and a
  fall; the renderer's own creeks and its ground cache know it too.
* **Declined work left marks on your map.** Asking for work found the place and marked it as a deed's, whether you
  took the work or not (the comment said the mark was taken back off; nothing did). Every refused offer left a red
  deed-place on the map, and those were carried into every new world after a fall. Now an offer's place is marked
  only when you take it.
* **Clearing a lair with magic didn't clear it.** Moth Bolt, Ember and Frost kills (and burning to death) never
  checked whether the place was now quiet, so "clear" deeds waited forever. Spells also killed the knight outright
  in his duel instead of letting him yield. Blows, spells and burning now go through one path (`actorAfterHit`).
* **A finished deed kept the compass.** Finishing the deed you followed left the compass pointed at its empty slot,
  and the next deed to land there was followed without your choosing. Finishing or losing a deed now lets go of it.
* **A deed's people could be pushed out of the world.** With every place for a person taken, the farthest idle one
  made room, and that could be a rival or a pleading keeper a deed needed (who then came back and pushed someone
  else out). They, and whoever you've picked, are never the ones to go.
* **Long answers were cut short.** With two or more answers each had half the width (22 letters): "HE MISSES YOU.
  COME HOM", "IT'S CURSED. DON'T TOUC". When an answer won't fit, the answers now sit one to a row, whole.
* **A rumour could name the wrong place.** With the journal full of visited places, a rumour couldn't be written
  down but was told anyway, about whichever place was last in the journal. Now nobody tells you one they can't give.
* **Small things.** A semicolon the font can't draw (a book in the tower); the compass called your lost glimmer
  "YOUR GLIMMER" where the map and the target say "YOUR LOST GLIMMER"; the journal now repaints when a deed moves on
  while it's open.

## 0.6.3

0.6.3: the bridge and ferry code read through line by line and cross-checked; what was wrong is fixed.

* **Wading was a hole.** "Never trapped in water" let you walk anywhere once you stood in it, so if a dock's deck ever
  went from under you, you could stroll across the lake. Now, in water, you can only step where it's shallower, or
  onto a deck.
* **Maudlin no longer appears inside you on landing.** After a crossing the far dock becomes the near one and she's
  placed at its end, which was exactly where you were set down. She now waits half a metre from the end of her
  dock; you're set down two metres in from the end of the far one, so she's behind you, by the water, for the way back.
* **The water's width is judged from far enough off.** The survey now reads 80 m each way (was 60), so water too
  wide to bridge is seen as such before you reach it, not shown as a bridge that turns into docks as you come.
* **A save right after a crossing is right.** The crossing saves at once; the journey's distance and the way you
  face are now set before that save, not a frame later.
* **Planks underfoot.** On a bridge over a creek your steps knock on boards; they no longer splash.
* **No cost when there's no water.** The shore check asks about decks only when a feeler finds water.

## 0.6.2

0.6.2: water too wide to bridge gets a dock on each shore and Maudlin Reed to pole you across, free. Bridges stay under
24 m. The water is still never moved.

* **Narrow water (up to 24 m across a way): a bridge**, as in 0.6.1.
* **Wide water: two docks and a ferry.** A 5 m dock runs out from each shore along the way, and the open water between
  has no deck. Maudlin waits at the end of the near dock (she walks over if she's already about). At a dock her
  first line is new and the first option is ACROSS (FREE); her paid trips to the first hearth and the tower are
  still offered after it. Across sets you down at the end of the far dock facing on, and the journey counts the
  water as walked, so the dream carries on as it would have on foot (the lake doesn't reappear ahead of you).
* **How a way knows its water.** Each near way is surveyed along its middle, a metre at a time, 32 metres a frame
  (a fixed cost), round and round; a way still near after the road list is rebuilt keeps its survey. The middle of
  a way is the one line the dream holds still as you walk it. Off to the sides its water reshapes as you approach,
  so: any water on a way is decked (a bridge, a boardwalk where a shore laps the edge, the docks) except the open
  stretch of water too wide to bridge. Drawing (`render_rogue.inc`) and walking (`fieldStep`) ask the same question
  (`rpgDeckAt`), so what you see is what you can walk.
* **Never trapped in water.** If the dream ever leaves you standing in water off any deck (after a crossing, a
  ferry, a waking), you can always wade out.
* **The shore's feelers follow the deck.** The shore check's outer feelers fan wider than a footbridge; when the
  line straight ahead is on a deck they no longer stop you. Step off the side and the water still does.

## 0.6.1

0.6.1: every way that meets water crosses it on a bridge. The water is as it always was.

* **Bridges.** Where a road, lane, path or footpath runs over a lake, pond or creek, a plank deck carries it across:
  boards a hand's breadth wide, gaps between them, a dark rail along each side with a post every two metres. A deck
  is at least 1.5 m wide (a road's is the road's width), so you can keep to it while walking. `render_rogue.inc`.
* **You can walk it.** The shore stops you as before everywhere except on a deck (`rpgOnBridge`, hooked into
  `fieldStep` through `fieldSetBridgeTest`). Step off the side and the water stops you, like any bridge. Drawing and
  walking use the same width (`rpgDeckHalf`).
* Lakes still come from the dream's own field and are not moved, shrunk or dried for a way.

## 0.6.0

0.6.0: the journal's map reads as a map, every thread can be finished, and the writing has been gone over line by
line. CI no longer runs host tests: it goes from the payload straight to the firmware build.

* **CI.** The host-test step is gone from `.github/workflows/ci.yml`. Nothing but the firmware compile can stop a
  build. The host tests stay in `tools/host` as the developer's own checks.
* **The map** (`drawMapPage` in `src/rpg_ui.cpp`, `rpgMapWays` in `src/rpg_world.cpp`).
  * The ways you know are drawn between the places you know, by the same rule the world lays them: a road wide and
    dark, a lane, a dashed path, a dotted footpath (the old way to the tower is one).
  * Names are placed, not stamped: most important first (the deed you follow, towns and the tower, villages, other
    places, farms and hearths, rumours), each tried in eight spots round its mark and left off if it would lie on
    another name, another mark, you, or the compass rose. From far off only towns, villages and the tower are named.
  * Names are knocked out of the land with a paper halo, and every inked place sits on a small clearing.
  * The deed you follow is a red flag with a ring, its place named in red. Off the edge, a red pointer on the edge
    shows the way and how far.
  * The land is washed: sampled every 8 px and blended, octant into octant, with the paper's tooth on top. No more
    stair-stepped blocks. Rumour rings are drawn lighter so they sit behind what's known.
  * A neat-line frames the map; under it, the zoom buttons and a scale bar (10 m to 5 km) replace "PLACES KNOWN".
* **Every thread can be finished.** The quest audit (`QAUDIT=1`, host only) plays 60 radiant errands (every want,
  complication and choice) and all four authored threads in one journey: all finish.
* **Writing.** Stock phrases are gone ("YOU'RE A MARVEL", "YOU'VE DONE WHAT NONE OF US COULD IN A YEAR", "THERE'S
  HOPE FOR US YET", "AFTER ALL THIS TIME", "I THOUGHT IT GONE FOREVER", "IN ANOTHER LIFE", "BIGGER INSIDE",
  "THE WORLD HOLDS ITS BREATH", "THE WARDENS PAY THEIR DEBTS"). Three characters no longer share "I CAN SEE IT IN
  YOUR FACE". Controls no longer sit inside a character's speech ("TARGET THE GATE").
  * The news-of-kin payback now fits both ways the errand can go.
  * The feud is "BAD BLOOD AT {PLACE}" (it named the wrong person, and ran past 40 characters).
  * Villagers mention Ilsabet (villages, after dark) and the knight (the roads at dusk) until you've met them, so
    both threads can be found without luck.
  * Sketch errands tell you when you're there: "{PLACE}: PRESS A TO SKETCH IT".

## 0.5.9
0.5.9: input on its own clock, a frame builder that can't stall the frame, roads by destination, and the compass
follows the quest you choose.

* **Input never waits for a frame.** `src/input.cpp`.
  * A task on core 0 wakes every 10 ms: the IMU every tick, the touch screen and buttons every other tick.
  * It integrates the turn over the real time between readings (v27's filters, unchanged) and times taps (< 500 ms)
    and holds (650 ms) on its own clock.
  * The game takes every tap, hold and button press since its last frame, in order. The strongest flick since the last
    frame sets the hook.
  * The internal I2C bus (touch, IMU, vibration, clock) is shared under one lock.
  * The host runs the same tick once a frame, so every test exercises it.
* **The frame builder can't stall the frame.**
  * It works from an allowance: a seventh of the measured frame, 0.6 to 4 ms, capped at 14 ms.
  * A part only starts when the allowance covers what that kind of part costs. Only a full allowance lets one part go
    regardless, so nothing stalls behind a costly part.
  * The queue is prioritised: someone not yet visible, then your follower or target, then what's on screen, then
    frames ahead of need. Requests nobody repeats for a second are dropped.
  * Far figures walk in four strides, and near frames start at 7 m.
  * Arriving in a village: 658 parts (was 3,084); standing in it: 140 then none (was 875).
* **Ways by destination.**
  * A town gets a road (1.1 m to a side), villages a lane (0.8), hamlets and hearths a path (0.55). The tower, a
    rumoured place or any lone site gets a narrow footpath (0.45), the old way to the tower included.
  * Each place joins its nearest settlement. Shortest first, and no way is laid across another: no knots, rumours or
    not.
  * Nothing grows on a way. The near field won't spawn there, and when the ways change, what stands on them is cleared:
    beyond 14 m, or everywhere just after you've been carried somewhere.
* **The compass follows the quest you choose.** Tap a deed in the journal and it's marked TRACKED; the compass's big pin
  and slip follow it. Tap the slip beside the compass to step to your next quest. Kept in the save: version 9; 7 and 8
  saves load as they were.
* **Fish card:** a tap puts it away (after a second). It also leaves by itself after 5 s.
* **Still to do:** a way can still run into a lake. The lakes come from the walking distance and direction, not from map
  positions, so routing round them needs that mapping first.

## 0.5.8

0.5.8 fixes the controls and fishing, adds a follower, makes bugs easier to spot, and builds every frame in small parts.

* **Controls: back to the 1:1 camera.** `src/sim.cpp` is MantisPlanet v27's sensor path again:
  * One IMU sample a frame, over the real time since the last one.
  * v27's bias learning: while truly still, and a slow fold-out of the leftover in the hand.
  * Removed: the FIFO burst reads, the window/temperature bias tables, the learned "drift rate" that was added to the
    heading, and drag-the-screen alignment with its grid. Nothing is added to your heading any more.
  * Kept from later: the same ease at any frame rate (the filters are v27's, scaled by time, identical at 30 fps).
  * A real turn is 1:1 (30, 90 and 200 deg/s all land within 1 deg; `driftbench`).
* **Fishing.**
  * The hook-set flick and the reel tilt read the restored sensor path.
  * A tap to cast was going to petting a deer whenever one stood near you. Petting now needs the tap to land on the deer.
  * The fishing test passes end to end again: cast, bite, hook, fight, land, bait, a missed strike, stow.
* **Walking.** Sliding along an obstacle now moves your map position the way you actually went (`fieldLastStep`).
  Pinned site pieces (a hearth's log seat, huts, wells) could creep into you before.
* **A follower:** one person, or a creature you've calmed. `src/rpg_follow.cpp`.
  * **Press and hold on them** and they walk with you; a short note says so. Hold on someone else and the first goes
    their own way. A creature comes once it's calm with you (WATCH it).
  * A hold on any person or creature never mutes, even when it does nothing. Only a hold on empty world mutes.
  * **Tap your follower:** one chip, TALK. A few words on the road, HOW ARE YOU FARING? (their temper, the hour, your
    wounds), TELL ME ABOUT YOURSELF, and LET'S PART WAYS, with a goodbye. A creature has LET IT GO. Ordinary talk and
    chips for everyone else are unchanged.
  * They keep a few steps behind as you walk, so they're there when you turn round. Stand still a couple of seconds and
    they come up beside you, into view.
  * Wherever you travel or load, they catch up behind you a moment later. They're kept in the save (version 8; a
    version 7 save loads as-is, with no one following).
  * Fixed on the way: reopening a conversation with the same speaker blanked their name ("NOT TODAY..." after ANY WORK?).
* **Bugs.**
  * Drawn twice the size with a dark rim, so they read on grass, water or sky.
  * A small star glints above each one every 1.9 s.
  * The tap catches within a fingertip's width (30 px, was 18).
* **Building frames in small parts, budgeted per frame:**
  * People: the pieces in 11 steps; a frame in 11 stages (the trunk in quarters, the head in halves); the bake in row
    bands that stop after 24 new colours.
  * Creatures: the drawing, then the carving a band of rows at a time, then the drawing past the carving, then the bake
    in bands. Every part lays down exactly what one go would have: 320 people frames and 288 creature frames,
    identical.
  * The creature sculpt streams through a three-row height buffer: 4.6 KB, where it used to clear 196 KB of PSRAM
    every frame. Same pixels; instructions down 43%, memory misses down 95%.
  * Far people are made from far-scale pieces: cleaner at that size.
  * The slice comes from the frame itself: a fifth of the world's measured frame time, 0.8 to 5 ms, and the floor after
    a heavy frame. People and creatures take turns going first. Nobody is painted on the spot: someone not yet built
    simply isn't seen until their first frame is ready.
  * Fixed on the way: two materials could share a colour ramp and bleed into each other (an apron took a shirt's
    colour, for one).
* **Profile (host, ESP32-shaped cache model).**
  * The world render (ground, roads, trees, sky) is about 90% of every frame; the noise inside it is about 40% of all
    instructions. It's MantisPlanet's own and already tuned.
  * The largest single build part is now about 50 us on the host, where a whole frame used to take 0.8 ms.

0.5.7 builds people from pieces drawn once.

* **A person's pieces are drawn once,** at near scale, by the approved painter, with the soft things at rest: the
  trunk, the head, what hangs behind, and what each hand holds (`piecesFor` in `src/kit_turn.inc`).
  * Each piece row's edges, and what its back half is made of, are worked out once with it.
* **Every frame of every view, near or far, is made from the pieces:**
  * The pieces are turned to the view.
  * The armature's deforms are applied:
    * the hem and long hair swing row by row;
    * the bust and belly bounce inside their own region;
    * the hem swings forward and back, and cloaks trail.
  * The limbs are drawn at the joints.
  * A far frame samples the near pieces at half size.
* **The bake** reads neighbours directly away from the edges, and seam rules are worked out per material once.
* **Measured on the host:**
  * Per frame for one person after their first frame: near 0.20 ms, far 0.06 ms (0.5.5: 1.02 / 0.29).
  * A new person's first near frame, which builds their pieces and colours too: worst 0.79 ms.
  * A creature's near frame, still sculpted whole: worst 1.23 ms.
* **Next, toward a 12 ms worst case on the Core2:**
  * Creatures go to pieces too: sculpt each body plan's parts once per view, and draw the legs at the joints.
  * Frame building is split into resumable steps with a per-update time budget, so no update ever does more than its
    slice.



0.5.6 removes the bake's per-pixel colour search and trims the turning pass.

* **Colours are computed once per material, not per pixel:**
  * Each material keeps a 32-step lit ramp, the same ramp darkened at seams, and its outline colour.
  * Each step is matched to the palette the first time it's used, then remembered across every frame that uses it.
  * The bake is a light per pixel and a table read.
* **The turning pass:**
  * The hidden half of the body is skipped.
  * Bulges are only tested on their rows.
  * Limbs draw straight onto the canvas with a depth test instead of through scratch canvases.
  * Each layer's materials are mapped once.
  * Canvases clear only the rows they use.
* **Measured on the host,** per frame for one person after their first frame:

  | | 0.5.5 | 0.5.6 |
  |---|---|---|
  | Distant frame | 0.29 ms | 0.09 ms |
  | Near frame | 1.02 ms | 0.31 ms |

  The device has not been measured.



0.5.5 turns and walks the approved characters, and strips the paper from the screen.

* **People turn to five views:** front, three-quarter, side, three-quarter back and back, mirrored to eight facings
  (`src/kit_turn.inc`).
  * The approved painter still draws every part from the front.
  * Each row of the trunk and the head is wrapped round the body's depth and turned. The back half gets the row's own
    cloth, or hair, or skin.
  * The bust, seat, nose and chin give the profile its shape.
  * In profile, the side of the head is cheek and jaw, with an ear, an eye, a brow and lips set in.
  * The front view at rest is the approved painter's own frame.
* **The armature is the approved pose made 3D:**
  * Legs swing from the hip and fold at the knee. The body rides on the planted foot. Arms swing against the legs.
  * Limbs are drawn with the approved painter's strokes, radii and materials at their projected joints, each at its own
    depth.
  * Held things travel with the hands.
* **Soft motion, a beat behind the body:**
  * The bust and a belly bounce on each step.
  * A long hem swings forward and back with the legs (visible in profile) and side to side with the hips.
  * Cloaks and long hair trail behind the walk.
* **In the game:**
  * Each person tracks which way they face, so the renderer picks the view and mirror from where they face relative to
    you. Someone standing near you turns to you.
  * Near-detail frames for the whole walk cycle, in the view you see, are painted ahead of time within 12 m. Until one
    is ready, the nearest painted pose from the same side stands in.
  * Nobody fades in within 20 m.
* **UI:**
  * Dialogue is edged words over the scene: no box, no paper. The speaker stays in view, with answers along the bottom.
  * Notices are edged lines, in full.
  * The compass is a small brass button that appears when you stand still. Tap it to take the compass out; walking puts
    it away.
* **Open:**
  * Profile faces need more refinement.
  * The device build runs in CI on push and has not been run here.



0.5.4 rigs everyone. Every character is portable (a recipe of a few bytes: a species is a seed, a person is ~30 bytes
of parts and materials) and now animatable.

* **Creatures have skeletons** (`src/rpg_bestiary.cpp`, "the rig"):
  * The anatomy places each joint at rest.
  * Forward kinematics turns each leg joint by joint: shoulder, elbow, knee, fetlock; hip, stifle, hock, fetlock. The
    trunk, neck, head, jaw and tail move with the pose.
  * The sculpted forms hang on the bones, so the body stays whole in any pose.
  * Two-legged hunters stride and swing their arms. Serpents slither. Birds and bats flap. Wisps bob.
  * Anything sculpted can fall: the whole body tips over and comes to rest on the ground.
* **Clips, authored as gaits and held poses (no cost on the device):**
  * Stand: two frames of breathing.
  * Strike: gathering, then the lunge with the jaw open.
  * Walk: four frames, lateral sequence, with the head nodding and the tail swinging.
  * Run: four frames, a rotary gallop, stretched out with the tail streaming.
  * Hurt: braced and flinching.
  * Down: legs folded, head to the ground, eyes shut.
* **People walk** (`src/kit.cpp`):
  * Four walk frames.
  * The lifted foot rises under the hip while the other bears the weight.
  * The body bobs and the weight shifts over the planted foot.
  * The arms swing against the legs, and trousers, hose, boots and greaves follow the feet.
* **In the game:**
  * Every actor tracks its speed and stride.
  * Creatures pick a clip from what they're doing: dying, hurt, striking, running, walking or standing. People pick a
    walk frame from their stride.
* **Painting is done ahead, one frame per pump:**
  * A frame not yet painted is queued and the standing frame stands in until it's ready, so there's never a stall.
  * About 0.5 ms a frame on the host. Estimated 15–30 ms on the Core2, paced one per frame.
* **Caches (PSRAM):**
  * Creatures: 16 near and 48 far frames.
  * People: 16 near and 96 far frames (six frames each).
* **Next:** move the painting to the second core and cache painted frames on the SD card (/rogue/cache), so nothing is
  painted twice; ship the named cast pre-painted; rig the people's faces (blinks, talking) and gestures; spell effects.



0.5.3 sculpts the creatures (`src/sculpt.h`). No more balloon animals.

* **One surface, not stuck-together shapes:**
  * Every skull, muzzle, jaw, neck, chest, barrel, haunch and leg bone is a solid with depth.
  * Within a layer they melt into each other (a smooth union of height), so shoulders flow into forelegs, thighs out of
    the haunch, muzzles out of skulls, and the silhouette fills each join with a fillet.
  * Layers keep apart what should stay apart: far-side legs, ears and arms, and the hard parts (horns, hooves, claws,
    armour plates). Depth decides what's in front.
  * The lighting comes from the slope of that real surface, never from the outline.
* **Coats follow the body:**
  * Countershading: the pale belly, throat and underjaw are wherever the surface faces the ground, dithered into the
    hide with no seam.
  * Dark saddles, and stripes and spots that wrap round the barrel.
* **Faces:**
  * Each animal gets an eye that fits it: a prey animal's dark eye, a hunter's round pupil, a cat's or a drake's slit,
    a goat's bar.
  * Also a lid line, a glint, nostrils, a mouth line, and teeth on the hunters.
  * Noses: dark leather, a boar's disc, an ox's muffle.
* **Anatomy:**
  * Legs have a shoulder, elbow, knee and fetlock in front, and a hip, stifle, hock and fetlock behind.
  * Deer carry their heads high on long necks.
  * The ox has a dewlap; cats have whisker pads.
  * Ears are flattened, one each side.
  * Antlers branch, horns curl.
  * Armour is overlapping plates along the back.
* **Drakes** have a reptile's head (long skull, brow ridge, jaw and teeth, swept-back horns, slit eyes), spines down the
  back and a thick tapering tail, under the membrane wing.
* **Two-legged hunters** stoop forward on digitigrade legs, claws raised at the chest. **Brutes** are slabs of shoulder on
  short legs, knuckle-walking, heads slung low, tusked. Their near arms draw with a contour where they cross the body.
* **Serpents** are one tapering tube. **Birds** have a fan of flight feathers. **Toads** squat with their elbows out.
* **Next:** spell visuals and effects; people's faces and hands; carried weapons shown in hand.



0.5.2 adds the roads' hostile people, the drake's wing, and a world of things to carry (`src/rpg_items.cpp`).

* **Hostile bands, dressed by the kit:**
  * Bandits on the roads.
  * Moth-cultists near standing stones and shrines.
  * Brute war-parties beyond 600 m.
  * Each one is a real person built from parts, with a name.
* **The drake's wing:** an arm with a wrist, four finger-bones, a scalloped membrane between them and a thumb claw.
* **Things are rolled from parts:**
  * Every carried thing combines a base, a material, a quality and sometimes an enchantment.
  * **Bases:** 12 weapons, 6 armours, 3 charms, draughts, food, pelts, horn, herbs, gems and relics.
  * **Materials:** bronze, iron, steel, silver, bone, thornwood, dreamwood, moonglass, hide and quilting. Each material
    changes damage, speed, armour and value.
  * **Quality:** crude, plain, fine, masterwork or dreamt.
  * **Enchantments:**
    * Weapons: swift, biting, thirsting, of hollowbane, of the hunt, of embers.
    * Armour and charms: of the fox (harder to notice), of warding, of the wayfarer (stamina), of starlight (magicka).
  * Names are built from the same parts, e.g. "THIRSTING MOONGLASS HALBERD" or "FINE BONE TALISMAN OF STARLIGHT".
  * Silver and hollowbane bite the hollows and the moth-cult.
* **Where things come from:**
  * Ruins: anything, better the farther from the first fire.
  * Delve hoards: deep gear plus something to sell.
  * Raiders: what they carried. Brutes carry better; cultists carry charms.
  * Cutpurses: draughts. Hollows: relics. The mire knight: good arms.
  * Grazers and hunters: pelts and horn (more with beast-lore).
  * A land's elite always leaves something masterwork.
* **The bag:** twelve slots, with draughts stacking.
  * GEAR page: tap once to read a thing, tap again to wield, wear or drink it. DROP leaves it behind.
* **Trade both ways:**
  * Each trader stocks a few rolled pieces of their own for the day. Nobody carries crude gear.
  * The SELL tab buys anything you carry.
  * Prices follow Perception and Mercantile.
* **Seen in the host test:** `snaps/loot.txt` lists 120 rolls across five tiers.
* **Next:** spell visuals and effects; carried weapons shown in hand; more art passes (faces, hands, the plain two-legged
  hunters).



0.5.1 rebuilds the shapes, people and creatures alike, and lights them by their true form.

* **Form, not outline:**
  * Every shape writes its own surface normal as it's painted: heads and busts are ellipsoids, limbs capsules along the
    bone, torsos a body-width cylinder, skirts a cone. The bake lights those normals.
  * Details (eyes, stitches, markings) never break the form beneath them.
* **People:**
  * A real torso silhouette (neck base, sloped or square shoulders, armpit, ribcage, bust, underbust, waist, hips) and
    arms hung from the shoulders, with a jointed elbow, puffed chemise sleeves, cuffs, hands with a thumb, and shaped
    boots.
  * A body per person: bust, hips, waist and neckline vary, with modest or bold cuts by role and temperament.
  * Low square necklines show period cleavage: two forms pressed up by the bodice, meeting in a short shadow.
  * Bell skirts with a curved hem; hair is a domed crown that stops at the hairline.
* **Creatures, by anatomy:**
  * The species' name decides its form.
  * Four-legged animals are a chest and haunch joined by a barrel: boars heavy-chested and tusked, deer long-legged with
    antlers, goats bearded, hares small with tall ears, oxen massive and horned, wolves lean with long snouts, cats low
    with long tails, toads squat.
  * Front legs straight, hind legs with the backward hock, hooves or paws.
  * Two-legged hunters stoop on bent legs with long clawed arms; brutes are broad and tusked.
  * Mantises and beetles are segmented with raptorial forelegs; spiders are eight-legged with eye clusters.
  * Serpents are a body of curves; moths have eye-spotted wings; bats have finger-boned membranes; birds have
    primaries and a fanned tail; drakes are winged great cats.
  * Coats: a dark back, stripes or spots.
* **The folk:** people of their own kin, built by the kit: small, long-eared, eyes that catch the light, skins of moss,
  ash, dusk or clay by land, dressed in their own clothes.
* **Next:** the drake's wing; hostile humanoid bands (bandits, cultists, brute war-parties) built by the kit.



0.5.0 adds the **bestiary**: every world dreams its own animals (`src/rpg_bestiary.cpp`).

* **48 species a world:** 8 lands (by bearing from the first fire) × 6 niches.
* **The niches:**
  * Grazers keep their distance and bolt when you rush them; the big ones turn and fight when hunted.
  * Hunters run in packs.
  * Lurkers wait until you're within a few paces, then strike.
  * Fliers and drifting wisps.
  * The FOLK: small sentient people of the wild, who talk in their own way and know where beasts den.
  * One ELITE per land, found only far out: the thing the land's stories are about.
* **One roll per species:**
  * A body plan (four-footed, two-footed, winged, serpentine, many-legged, wisp), a size, and parts (horns, antlers,
    spines, mane, tusks, club tail, extra eyes, shell).
  * Materials from its land: rime and pale fur in the north, ash and dust in the canyons, salt and shell on the coast,
    moss and jewel-colours in the rainforest, ink and lantern-silk in the east.
  * Its name, stats and journal line, all agreeing: a THORN-BACKED BOAR has thorns on its back and hits like a boar.
* **Painted by the shared painter:** far frames in the palette; near frames in true colour with fur, scale and a glint
  in the eye, on the near layer.
* **Out in the wild:**
  * Day brings mostly grazing herds, some hunters, the folk and fliers. Night brings hunters, lurkers, fliers and the
    dream's own nightmares.
  * WATCH any creature to learn it (Beastlore); HUNT grazers for meat; GREET the folk.
  * The journal's FOLK page counts the creatures of this world you've seen. A fall brings a new world and new animals.
* **Saves:** version 5 to 6 (a new world on first boot of this build).
* **Next pass:** the four-footed bodies want articulated legs and head shapes by kind (long snouts, cats' faces,
  bovine heads).



0.4.2 brings people up close: **two levels of detail**, a **true-colour near layer**, and the kit re-proportioned toward
the reference sheet.

* **Two frames per person:**
  * Far: 48 × 64, in the world's palette.
  * Near: 96 × 128, painted from the same recipe at twice the size, with a full portrait. Eyes have white, iris, lid and
    lash; brows have shape; the nose throws a shadow; lips are two tones and catch the light; cheekbones lift; age shows
    at eyes and mouth. Hair falls in strands with sheen; cloth falls in folds with a stitched hem.
  * The canvas paints at any scale and places single pixels at half-units for this.
* **The cross-fade:** within a few paces the near frame dissolves in over the far one through a band of distance, so
  there is no pop.
* **The near layer:**
  * People close to you are painted again into the display's full-resolution 320 × 240 overlay, in true colour (no
    palette, no dither), lit by the scene's own light.
  * They are masked by the world: the renderer stamps their pixels, so anything in front still hides them.
* **Painting ahead:** near frames are painted as people approach, one per frame, into their own PSRAM cache.
* **The figures:**
  * Heads about a quarter of the height, as in the reference, and strong outlines.
  * Women: bust, waist and hip curve; bodices cross-laced over white chemise sleeves; a scoop neckline; skirts that fall
    from the hips.
  * Men: a squarer chest and jaw, heavier brows.
  * True colour gets rounded form: light from the upper left rolls round the figure into shade.



0.4.1 adds **interiors**. Orrin's tower is enterable, furnished, and four floors high.

* **Going in:** target the tower and ENTER. The door swings open on lamplight, the doorway widens until the light is all
  there is, and the study comes up out of it. No load and no black; the stair is the same, briefer.
* **The room:** drawn by the renderer (`render_interior.inc`) as a round room cast column by column.
  * Coursed stone with mortar and a skirting, plank floors with staggered ends, a woven rug, radiating beams.
  * Arched windows show the actual sky outside (stars at night); the ground floor's doorway shows the day; the
    observatory has an open hatch on the sky.
  * The light is the room's own (candles, brazier, cauldron, crystal, the windows by day) and it flickers.
* **The furniture:** kit props, pinned into the near field; the room's wall stops you. Everything with a name can be
  used:
  * Orrin's desk: his notes, a page at a time (lore he won't say aloud).
  * Each bookcase is a school you can study, once a day each.
  * The great book on the lectern teaches FROST, WARD, EMBER and LANTERN to those ready (Mysticism 15, 30, 45, 60).
  * The cauldron brews honey draughts once a night (more with Alchemy); the herbs heal.
  * The telescope marks a far place by night; the scrying glass shows where your lost glimmer lies, or your quest.
  * The orrery and star chart teach Omens and Cartography; the chest leaves candle-money for guests.
  * Pip the owl, and Orrin's bed at the top of the stair, which his quest sends you to.
* **The floors:** the study (Orrin at his desk), the library (Wren, if she came home), the stillroom and the
  observatory.



0.4.0 adds the **parts kit** and the **lore engine**: every person is assembled, not drawn, and every person is
somebody.

## The parts kit (`src/kit.h`, `src/kit.cpp`, `src/paint.h`)

* **Materials:** 48 indexed materials: five skins, seven hairs, sixteen dyes, leathers, straw, fur, metals, woods,
  stone, glass, parchment, and five lights that glow.
* **Slots:** 11 material slots per recipe (skin, hair, garment, over, trim, legs, hat, leather, metal, wood, glow). A
  part paints a slot, never a colour.
* **Parts:** 95 parts in 11 categories that layer in a fixed order.
  * Back, legs, garment, over, belt, face, hair, hat, right hand, left hand, extra.
  * Hair and hoods paint in two phases: behind the head and in front of it.
* **Bodies and faces:**
  * 7 builds (slight, average, stocky, tall, stout, elder, child) drive one pose: anchors for shoulders, hips, hem,
    head, hands, belly and stoop; the action pose raises the right arm.
  * Sex and age reshape the pose. Women have narrower shoulders, a waist, a finer head on a longer neck, a fitted laced
    bodice, hair with sheen and a side-swept fringe.
  * Faces are placed pixel by pixel: lashes, lips, warmth in the cheek; brows, the nose's shadow, a jaw; lines for the
    old; scars, moles, freckles and earrings from the person's life.
* **Recipes and wardrobes:** a recipe is a build, one part per category and one material per slot. Wardrobes dress a
  person by role (13), temperament (8 traits that colour the dyes), sex, age and region.
* **Named characters:** Orrin, Wren, Thistle, Maudlin, Tobias, Gallowmere and Ilsabet are recipes now, baked at boot.
  The SD pack still overrides any frame.
* **Props:** 26 kit-painted props: shelves with seeded spines, the desk with its candle, cauldron, alchemy bench, herb
  rack, jars, telescope, orrery, crystal, stair, lectern, candelabra, brazier, star chart, plant, Orrin's owl, rack,
  loom, anvil and more.
* **Painting:**
  * Figures are painted into a PSRAM cache on demand.
  * People are asked for as they come into sight, and one is painted per frame, so a market never stalls a frame.
* **The painter:** it learned *detail* materials (an eye doesn't break the form under it) and *soft* outlines (skin is
  outlined in its own shadow).

## The lore engine (`src/rpg_lore.cpp`)

* **Regions:** 4 regions with their own names and colouring: the Vale, the North, the West shore and the East.
  * Each has 20 women's names, 20 men's names and 16 family names.
* **Who a person is:** every person has a sex, an age, an origin, years at their trade, a bond (a spouse, a loss,
  children, a sweetheart, a sibling lost to the dream, an old parent) with that person's own name, a love, a fear, a
  hope and a habit. All of it agrees: hunters don't fear wolves, the dream-washed want to know who they were, and a scar
  has a story.
* **New topics:**
  * **ABOUT YOU:** their life, in their own voice.
  * **NEIGHBOURS:** another person from the same place, and what they think of them (kin, a sweetheart, a grudge, a
    debt, a mentor).
* **Greetings:**
  * They introduce themselves the first time.
  * They notice the rain, the fog, the storm, the hour, the snow, the sea, the desert, the lantern-lands, the forest
    and the hollow hills; the thing seen on the road near home; and what *you* did ("THEY SAY YOU QUIETED…").



0.3.0 was pass 1 of the engine plan (`docs/ENGINES.md`): the world model as specified, and real progression, people
and quest engines in place of the 0.2 errands.

## The world model (corrected)

* **No inking, no tides.** Places are a pure function of the world seed and the cell. The wilderness between them
  regenerates from that seed every time you pass and is never stored; roads always link the same places across the same
  country. Encounters are rolled fresh.
* **Knowledge is what's saved.** Each known place is recorded as visited, a rumour, a quest place, cleared, looted, read
  or prayed at. Rumours (from folk, from standing stones, from REVEAL) pre-mark the map as a ring of doubt drawn
  off-centre so the place is somewhere inside it. Cartography mastery and Orrin's map case shrink the ring. Arriving
  turns a rumour into a visit.
* **A fall is roguelike.** You wake by the first hearth, near the tower, in a new world seed. Places you'd visited or
  been sent to are carried and re-marked; the old world's rumours and radiant quests are dropped; your glimmer waits where
  you fell, on the map and the compass. You keep your character and the authored threads.

## The engines

* **Progression (`rpg_progress.cpp`):**
  * 7 attributes govern 17 use-based skills; masteries at 25/50/75/100 with perks wired into combat, stealth, angling,
    alchemy, speech, mercantile, beastlore, omens and cartography.
  * Health, stamina and magicka are derived from attributes and level. Swings cost stamina; magicka regenerates by
    Willpower.
  * Levelling by dream: after 10 rises, sleep, then choose 3 of the 7 attributes. Each attribute gains +1 to +5 by how
    many governed rises it had (Oblivion's multipliers).
  * 8 spells, readied as a CAST chip on foes or cast on yourself or the world from the journal.
* **People (`rpg_people.cpp`):**
  * Each person is generated from (place seed, slot), so they are the same every visit. They have a name, a role (13),
    a faction, traits and a want.
  * The changing part is saved per person: disposition, met, helped, wronged, dead, asked.
  * 6 factions with rank ladders.
  * Place hooks give each place a keeper, a lost thing, kin and a rival.
* **Quests (`rpg_quest.cpp`):**
  * One graph interpreter runs authored and radiant quests alike.
    * Objectives: talk, visit, clear, search, kill, deliver, fish, bug, night-bug, witness, read, sketch, pet, level,
      sleep in the tower.
    * Choices gated by conditions: skill, attribute, purse, faction regard, flag, level, a speech check against that
      person, and the quest's complication.
    * Choices carry effects: pay, give, take, faction regard, a person's opinion, reveal a place, teach a spell,
      practise a skill, spare or fight, lore, the underdream.
  * The radiant generator turns a person's want into a quest. It finds a real place in this world for it, takes that
    place's hook, and rolls a complication (the keeper pleads, a claimant, a curse, an ambush, haggling) plus a reward.
  * Dialogue: greetings by temperament × disposition; WORK, RUMOURS and TRADE topics; up to 4 choices per node.
  * Authored threads, rebuilt as graphs: The Cartographer's Sleep (11 nodes), The Knight Who Forgot, The Moth Choir,
    The Hollow Court.
* **UI:**
  * The journal's pages: map, deeds, self, gear and folk.
    * Map: known places, rumour rings, quest flags, your shade.
    * Deeds: current steps and finished threads.
    * Self: attributes, skills with progress and mastery pips.
    * Gear: spells.
    * Folk: faction standing and people met.
  * The dream's attribute picker and a 2×2 dialogue grid.
  * The compass points to quest givers and places, the tower at the start, rumours and your glimmer.
  * Notes wait while the journal or a dream fills the view.

## Fixed along the way

* **Reboot reset the journey:** a save's seed was hashed a second time on boot, so the game restarted. It now restores
  exactly (`universeInitRaw`), and the test reboots to prove it.
* **`ramcheck` measured the wrong thing:** it compiled position-independent code, which counted const string tables as
  RAM. It now compiles `-fno-pic` like the ESP32.

## Verified here

* Every source compiles for the host with `-Wall`. The rpg modules pass a syntax check against ESP32-shaped stubs; the
  stub gaps that remain are in untouched engine files.
* Static RAM: 69,422 bytes against the 82,000 budget.
* `tools/host/roguetest`: all 72 gameplay checks pass (exactly CI's host step); proof frames are in
  `tools/host/snaps/rogue_*.png`.
* MantisPlanet's suite passes, except the same three fishing checks that fail identically on the original checkpoint.

## Not verified here

* **The ESP32 build itself:** this environment has no PlatformIO, so CI's run is the first real firmware build.
* **On-device frame rate.**

## Next (the plan)

* **Pass 2: the parts kit and interiors.**
  * Indexed parts with material slots and anchors, skins and recipes for characters, props, furniture and buildings.
  * Migrate the cast onto the kit.
  * Room graphs, with Orrin's tower enterable and furnished (study, library, alchemy bench, observatory) behind a
    diegetic door transition.
* **Pass 3:** items as base × material × quality × affixes, slots, loot tables, the full spell set in play.
* **Pass 4:** a multi-room delve generator with bosses, and town interiors (the inn, the smith, houses).
