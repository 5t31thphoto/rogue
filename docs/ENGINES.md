# Rogue Mantis — engine plan

Rogue Mantis is a roguelike adventure RPG. The questing, narrative and progression systems are the game; the
renderer, the world generator and the parts engines exist to carry them. Every system here is **data-driven,
indexed and re-skinnable**: content is rows in tables (or packs on the SD card), never one-off code, so the same
engine assembles a wizard, a miller, a mire knight, a lectern or a town.

---------------------------------------------------------------------------------------------------------------------

## 0. The world model (the rules everything else obeys)

| Layer | Persistence | Source |
|---|---|---|
| **Wilderness** between places | none: regenerates from the **same seed** every time you pass (MantisPlanet's panorama + near field) | world seed, direction, distance |
| **Places** (hearths, villages, towns, farms, shrines, stones, ruins, lairs, mines, dungeons, caves, towers) | fixed for the world: a pure function of the world seed and the cell | world seed + cell |
| **Roads** | a road always links the same two places, across the same terrain, with the same meander; nothing on it is remembered | the two places + seed |
| **Encounters** | none: rolled as you travel (hour, region danger, road vs wild) | seed + distance + time |
| **Your knowledge** | saved: places visited, places rumoured (approximate), quest marks, your lost glimmer | the save (`/rogue/save.bin`) |
| **You** | saved: attributes, skills, masteries, level, gear, spells, reputation, people met, quests, threads | the save |

**Falling** is the roguelike turn: a **new world seed**, you wake by the **starting tower**, your glimmer stays where
you fell (marked), and the map keeps only what you knew: **known places are carried into the new world** (re-marked,
and the new world is generated around them). Everything else is new land to learn.

**The map is knowledge**, never creation. Marks come from: walking there, **rumours** (folk, signposts, books, stones
and maps for sale give approximate marks with an uncertainty radius; Cartography shrinks it; arriving confirms or
corrects it), quest givers telling you where, and your shade.

---------------------------------------------------------------------------------------------------------------------

## 1. Narrative engine (`src/story/`)

### 1.1 People (`people.*`)
Every person is a **record**, generated deterministically from (world seed, home place, slot) and saved once met:
`name, role (index), faction, traits (bitset), want (index), wealth, home, relations[] (kin / rival / debtor / lover),
disposition to you, memory flags (helped, wronged, lied to, owes)`. Roles: farmer, miller, smith, innkeeper, guard,
priest, hunter, miner, scholar, merchant, ferryman, thief, noble, child-free elder… Traits steer speech style, quest
choices and how they react (a greedy giver haggles the reward; a pious one pays in blessings; a coward flees fights).

### 1.2 Factions (`factions.*`)
Indexed table: the **Lantern Wardens** (town watch and roads), the **Wayfolk** (traders, ferry, inns), the **Moth Choir**
(mystics, shrines), the **Barrow Guild** (thieves, fences), the **Hollow Court** (the nightmare host), **Orrin's
Circle** (the tower). Reputation −100..100 per faction, changed by quest effects and crimes; it gates prices,
dialogue topics, quest offers, hostility and ranks (each faction has ranks with titles and perks).

### 1.3 Quests are graphs (`quest.*`) — one interpreter for radiant and authored
A **QuestDef** is a table of **nodes**. A node has: an **objective** (verb × target selector × count: KILL, FETCH,
DELIVER, TALK, VISIT, ESCORT, CLEAR, CATCH, WITNESS, READ, SURVIVE, SKETCH), **dialogue** (by role and trait),
**branches** (choices with **conditions**: skill ≥, attribute ≥, item, glimmer, reputation, flag, trait of the giver)
and **effects** (give/take item or glimmer, reputation, flags, reveal a place, spawn a person or foe, start another
quest, change a person's disposition or fate, end). Authored threads (Orrin and Wren, the Knight Who Forgot, the Moth
Choir) are **data in the same format**, not code.

### 1.4 The radiant generator (`radiant.*`)
A radiant quest is **composed**, not picked: **giver** (a person with a want) × **target** (a place or person with a
seeded **hook**) × **complication** (none, a rival wants it too, the target pleads, a time limit, the item is cursed,
the giver lied, an ambush on the road) × **resolution branches** (honour, betray, bargain, spare, keep) × **reward**
(glimmer, item from the loot engine, reputation, a rumour, a skill lesson). Complications are where emergent story
comes from: a spared bandit becomes a fence who sells to you; a betrayed giver's kin hold a grudge.

### 1.5 Hooks seeded into world generation (`hooks.*`)
Every generated place carries **story hooks** from its seed: a lair has a *keeper* with a name and a history; a ruin
has a *lost thing* and someone who wants it; a town has a *feud* between two households, a *shortage*, a *crime*; a
stone has an *inscription* that is a clue in some thread; a mine has a *seam* and a *trouble*. Hooks are what radiant
quests and rumours point at, so stories are anchored in the land.

### 1.6 Dialogue by topics (`dialogue.*`)
Oblivion-style topics: GREETING (role × trait × disposition × time), RUMOURS (reveal places), WORK (offer quests),
named topics learned from other people and books (asking anyone about "Wren" or "the Hollow Court" gives their
take), TRADE, and quest choices. **Persuasion** spends Speech and Personality against the person's traits.

### 1.7 Memory and consequence
People remember (helped, wronged, owes); factions remember (reputation); places remember (cleared, burned, saved).
Consequences re-enter generation: a cleared lair stops spawning raids on the next village; a wronged family's
kin refuse you service; a rescued scholar sends you a book later.

---------------------------------------------------------------------------------------------------------------------

## 2. Progression engine (`src/char/`)

* **Attributes:** STRENGTH, ENDURANCE, AGILITY, INTELLECT, WILLPOWER, PERSONALITY, LUCK.
* **Skills** (rise by use), each **governed by an attribute**: Blade (STR), Blunt (STR), Armour (END), Athletics (END),
  Marksman (AGI), Stealth (AGI), Angling (AGI), Entomology (INT), Cartography (INT), Alchemy (INT), Destruction (WIL),
  Restoration (WIL), Mysticism (WIL), Speech (PER), Mercantile (PER), Beastlore (PER), Omens (LUK).
* **Masteries:** at 25 / 50 / 75 / 100 a skill grants its Apprentice / Journeyman / Expert / Master perk (data table:
  Blade Journeyman = power attacks stagger; Angling Expert = rare fish bite more; Cartography Apprentice = rumours
  are 30% sharper…).
* **Levelling (you become what you do):** 10 skill rises → ready to level. **Sleep** and the dream offers the three
  attributes whose skills you used most, with Oblivion-style multipliers (+2..+5 from how many governed rises), and
  you take them. Your title and **calling** come from your top skills.
* **Derived:** Health (END, level), Stamina (END, AGI, WIL: drives power attacks, sprinting, blocking), Magicka (INT ×
  birth-omen), carry weight (STR), prices (PER, Mercantile), luck rolls.
* **Spells** (data table): school, effect, magnitude, area, cost: Moth Bolt, Ember, Frost Seed, Mend, Lantern, Calm,
  Reveal Rumour, Ward, Call Moth-Spirit. Cast from the verb chips (CAST) at a target. Spells can be bought, learned
  from scrolls, taught by people.

---------------------------------------------------------------------------------------------------------------------

## 3. Item engine (`src/items/`)

Items are **composed**: base type (dagger, sword, mace, bow, staff, buckler, helm, cuirass, gloves, boots, ring,
amulet, potion, scroll, food, book, key, curio) × **material** (bone, iron, thornwood, dreamsteel, moonsilver,
glass) × **quality** × **enchantment affixes** (of Embers, of the Moth, of Warding, Hungry, Lucky…) with tiered loot
tables by region danger. Slots: hand, off-hand, head, body, hands, feet, ring, neck. Books carry lore and topics;
maps for sale are rumours.

---------------------------------------------------------------------------------------------------------------------

## 4. Parts engine — the kit (`src/kit/`)

One engine assembles **characters, creatures, props, furniture and buildings** from **indexed parts**:

* **Part** = a small shape program (ellipse, poly, line, rect, curve) on a local grid with **material slots** (not
  colours) and anchor points (head, hand_r, hand_l, top, seat…).
* **Skin** = a material table mapping slots to tone ramps; re-skin anything by swapping a row.
* **Recipe** = parts + anchors + skin + scale/flip, indexed by id. People are recipes from role × traits × seed (hat,
  hair, beard, robe, apron, armour pieces, held prop); props and furniture are recipes too (bookshelf, lectern,
  cauldron, orrery, desk, bed, barrel, crate, table, chair, chest, candelabra, star chart, alembic, telescope).
* Baked at boot into PSRAM frames through the existing shader (rim light, core shadow, selective outline) and
  quantiser; **SD packs** override any recipe's frames.

---------------------------------------------------------------------------------------------------------------------

## 5. Interiors (`src/interior/`)

Walk-in interiors with the delve's diegetic transition (step through the door, the light changes, you're inside). An
interior is a **room graph** (floor plan cells, walls, doors, stairs) dressed from the **kit** by a room-type recipe
(study, library, bedchamber, observatory, tavern, smithy, cellar). **Orrin's tower** is authored as a stack of rooms:
the ground-floor study, the library, the alchemy floor, the observatory under the hat, joined by the stair. Towns'
inns, homes and shops reuse the same engine with procedural floor plans.

---------------------------------------------------------------------------------------------------------------------

## 6. Build order

1. **World model fix** (seed-fixed places, knowledge registry, rumours, fall = new seed by the tower) + **progression
   engine** + **narrative engine** (people, factions, quest graph interpreter, radiant generator with complications,
   hooks, topics) + authored threads re-expressed as data.  ← this pass
2. **Kit engine** (parts, skins, recipes) migrating the cast onto it + **interiors** + **Orrin's tower inside**.
3. **Item engine** + spells in the verb chips + equipment slots + loot tables.
4. Delve generator (multi-room, levels, bosses) on the interior engine; towns' interiors.
