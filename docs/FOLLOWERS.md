# Rogue Mantis — the character recipe, and a follower system built on it

Part 1 is the recipe exactly as the code rolls it today: every table, every rule, every number, with the file it
lives in. Part 2 is the proposal: followers whose actions, kit, services, temper, wants and stories all come out of
that recipe, with nothing for the player to manage.

---

# PART 1 — THE RECIPE, AS IT IS

A villager is never stored. They are re-rolled, identically, every time from three things: **the world seed, their
home place, and their slot in it** (`personAt`, `rpg_people.cpp`). The roll runs in this order, and each step can
read the steps before it.

## 1. Slot → role (`personAt`)

| Place | Slot 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | People placed |
|---|---|---|---|---|---|---|---|---|---|
| **Town** | Innkeeper | Guard | Merchant | Smith | Priest | Scholar | Fence | Elder | 6 (slots 0–5) |
| **Village** | from `[Farmer, Weaver, Elder, Hunter, Miller, Farmer]` starting at slot + (id bit 0) | | | | | | | | 3 |
| **Farm** | Farmer | Farmer | Miller | | | | | | 2 |
| **Mine** | Miner (every slot) | | | | | | | | 2, daytime only |

So a village's three people are three consecutive entries of that list, shifted by one 50% of the time.
Farmers are twice as common in villages as anything else.

## 2. Role → faction, the body they fight with, trade (`ROLES`)

| Role | Faction | Fights as (kind) | Trades |
|---|---|---|---|
| Farmer | — | Folk | no |
| Miller | Wayfolk | Folk | no |
| Smith | Lantern Wardens | Miner | **yes** |
| Innkeeper | Wayfolk | Folk | **yes** |
| Guard | Lantern Wardens | Guard | no |
| Priest | Moth Choir | Hermit | **yes** |
| Hunter | — | Folk | no |
| Miner | — | Miner | no |
| Scholar | Orrin's Circle | Folk | no |
| Merchant | Wayfolk | Peddler | **yes** |
| Weaver | — | Folk | no |
| Elder | — | Folk | no |
| Fence | Barrow Guild | Cutpurse | **yes** |

**The six fighting bodies** (`KINDS`, `rpg_actors.cpp`). Every person of a role fights with exactly these numbers today:

| Kind | HP | Reach m | Swing every s | Damage | Speed | Armour | Evade | Height |
|---|---|---|---|---|---|---|---|---|
| Folk | 20 | 1.6 | 1.2 | 2–4 | 1.4 | 0 | 10 | 2.0 |
| Miner | 24 | 1.7 | 1.2 | 2–5 | 1.3 | 1 | 10 | 2.0 |
| Guard | 40 | 2.4 | 1.2 | 3–7 | 2.0 | 4 | 15 | 2.1 |
| Hermit | 40 | 1.8 | 1.4 | 3–6 | 1.0 | 1 | 10 | 2.0 |
| Peddler | 30 | 1.6 | 1.3 | 2–4 | 1.0 | 1 | 5 | 2.0 |
| Cutpurse | 16 | 2.8 | 1.0 | 2–4 | 2.6 | 1 | 15 | 2.0 |

## 3. Traits (`personAt`)

Two picks from eight, from separate hash bits; **the same trait can come up twice**, so about 1 in 8 people has
only one. Kind (1), Greedy (2), Brave (4), Pious (8), Curious (16), Gruff (32), Anxious (64), Merry (128).
The one word for a person (`traitWord`) is the first of: gruff → grasping → nervous → merry → pious → bold →
curious → kindly.

## 4. Want: what makes them ask a stranger for help (`WANT[role][3]`, one of three)

| Role | Want options |
|---|---|
| Farmer | Supper (catch fish) · Threat (clear a lair or ruin) · Deer (calm a deer) |
| Miller | Parcel (deliver) · Supper · Lost (find a lost thing) |
| Smith | Lost · Threat · Parcel |
| Innkeeper | Supper · Parcel · Kin (news of a relative) |
| Guard | Bounty (kill three) · Threat · Bounty |
| Priest | Sky (witness an omen) · Glow (catch glow-bugs) · Face (sketch a place) |
| Hunter | Threat · Deer · Bounty |
| Miner | Lost · Threat · Kin |
| Scholar | Face · Lost · Sky |
| Merchant | Parcel · Lost · Threat |
| Weaver | Glow · Kin · Face |
| Elder | Feud (make peace with a rival) · Kin · Feud |
| Fence | Lost · Parcel · Lost |

## 5. A life (`dressPerson`, `rpg_lore.cpp`)

| Parameter | How it's rolled |
|---|---|
| **Sex** | One hash bit of the id: 0 man, 1 woman. |
| **Culture** | From where their home stands, by bearing from the first hearth. Within 120 m: the Vale. Beyond, by octant: E and SE → East (the Lantern-Lands); S, SW, W → West (the Western Shore); NW, N → North (the Snow-Country); NE → the Vale. |
| **Age** | Elders are always old. Otherwise 2/9 young, 5/9 grown, 2/9 old. Guards are never old. |
| **Origin** | 60% born here, 20% came here, 10% dream-washed (woke here not knowing who they were), 10% Wayfolk (road people). Fences are never "born here". |
| **Bond** | One of seven: alone, wed, widowed, courting, has children, lost a sibling to the dream, lives with a parent. The young can't be widowed or have children (→ courting) and aren't alone (→ lives with a parent). The old aren't courting (→ widowed). |
| **Kin** | A seed of its own: the person the bond is with, with their own name, sex and face. |
| **Love** (16) | honey cakes · rain on a thatched roof · the old songs · birds' eggs in spring · a good knife · the smell before snow · the lamp-feast dancing · maps of places that aren't there · cats, any cats · black cherries · a proper storm · quiet · moths at the window · dice when nobody's looking · plum brandy · counting stars |
| **Fear** (12) | the Hollows · deep water · the dark under the hills · wolves · being forgotten · the dream shifting while I sleep · fire · the Mire Knights · crows (all of them) · growing old alone · the sound the stones make at night · **the named thing in the nearest lair** (its keeper, e.g. "GRUL THE MIRE-BORN"). Hunters and guards never fear wolves (→ being forgotten). |
| **Hope** (12) | to see the sea before I die · a field with my name on it · to hear the Moth Choir sing · to learn my letters · to walk to the edge of the dream · to out-brew the next town · to see my children settled (only if they have children; otherwise → to be remembered in a song) · to be remembered in a song · to sleep one night without dreaming · to find out who I was (always, for the dream-washed) · to meet the Pale Stag · to go home, if there is one |
| **Quirk** (10) | hums when thinking · counts things under the breath · keeps a button from every stranger · talks to the goat (and the goat answers) · throws salt at every crossroads · never sits with back to a door · knows every bird by its song · sleeps with a knife under the pillow · writes everything down, then loses it · laughs too loud at funerals |
| **Years** | Years at their trade. Young 1–5, grown 6–25, old 30–51. |
| **Marks** (from the life) | Scar: hunters, guards, smiths and fences, 1 in 3. Weary: widowed, or anxious. Freckles: the young outside the East, 1 in 3. |

## 6. Name (`personName`)

A first name from the culture's list for their sex (20 each), and a family name from the culture's 16.

- **Vale:** Agnes, Mabel, Elspeth… / Edric, Godwin, Oswin… · Thatch, Millward, Hook, Barrow, Green…
- **North:** Sigrun, Astrid, Ingrid… / Halvard, Ulf, Bjorn… · Stave, Rime, Holm, Fjell…
- **West:** Morwenna, Tegan, Branwen… / Cadoc, Bran, Tristan… · Trewin, Penrose, Kestle…
- **East:** Akane, Yuki, Chiyo… / Kenji, Ryo, Daisuke… · Mori, Ishida, Kawai…

## 7. Wardrobe: what they wear and carry (`kit::wardrobe`, `kit.cpp`)

**Defaults for everyone, before role:**

- **Build.** Women: slight, slight, average, average, tall or stout. Men: slight, average ×3, stocky, tall or stout.
- **Skin and hair by culture.**
  - North: mostly fair/rosy skin, flax/auburn/chestnut/brown/white hair.
  - West: rosy to deep skin, black/auburn/chestnut/brown hair.
  - East: fair/olive/tawny/rosy skin, mostly black hair.
  - Vale: the full range of both.
- **Materials.** Leather (light ×2, dark), metal (iron, steel, brass), wood (oak ×2, ash), lamplight glow, a legs colour and a hat colour.
- **Cloth dye by temperament.**
  - Merry: saffron, rose, weld, madder, teal.
  - Gruff: charcoal, slate, russet, moss.
  - Anxious: undyed, linen, slate, heather.
  - Pious: snow, linen, heather, undyed.
  - Anyone else: moss, woad, ochre, russet, madder, teal, undyed.
- **Clothes.** Legs: trousers ×2, skirt or hose. Garment: tunic ×2, smock or dress. Belt: belt ×2, none or rope.
- **Hair:** short ×2, long, braid, bun, tail, curls or wild.
- **Face:** 30% stubble/beard/moustache/fork-beard, else 15% freckles. No beard with a bun or braid.

**The role outfit** (this overrides the defaults; RIGHT/LEFT are the hands):

| Role | Garment / over | Hat | Right hand | Left hand | Extra | Build bias |
|---|---|---|---|---|---|---|
| Farmer | default; apron 40% | straw hat 55%, else kerchief 40% | pitchfork ×2, scythe, or nothing | basket (with apples, pears or greens), bucket, sack, or nothing | — | — |
| Miller | smock in linen/snow/undyed, white apron | linen cap | nothing | **sack** | — | — |
| Smith | dark tunic, dark leather apron | none | **hammer** (iron) | — | — | stocky ×2, average, stout. Always bearded or stubbled. Hair short, balding or tail. |
| Innkeeper | apron (linen/snow) | kerchief 35% | ladle or nothing | **mug** | **keys** | stout ×2, average, stocky |
| Guard | **mail** (steel/iron), tabard (woad/madder, gold trim) | kettle helm ×2 or coif | **spear** | shield 40% | — | hair kept short |
| Priest | **robe** (snow/undyed/heather/slate), stole (saffron/heather/madder) | hood 45% | walking stick or **staff** | **book** ×2 or **lantern** | silver necklace; moth-light glow | — |
| Hunter | **jerkin** (leather/fur/moss), cloak | hood, feather cap, or none | **bow** | — | — (quiver on back) | — |
| Miner | dark tunic | **candle helm** | **pick** | lantern 30% | — | stocky ×2, average, slight |
| Scholar | robe or coat (plum/woad/teal/slate) | cap 40% | **quill** | **book** or **scroll** | satchel; spectacles 55% | — |
| Merchant | **coat** (madder/teal/plum/saffron, gold trim) | feather cap, wide hat or cap | nothing | scroll, pots, or nothing | gold necklace; belt-pouch; pack 30% | stout, average, tall |
| Weaver | dress ×2 or tunic, shawl (heather/rose/teal/saffron/woad) | kerchief 40% | nothing | **basket** | flower 40%, else scarf | — |
| Elder | robe, coat or dress | hood 25% | **walking stick** | — | shawl 45% | elder build, grey or white hair, often long-bearded |
| Fence | **jerkin** (charcoal/dark leather/slate), cloak | **hood** | **knife** (steel) | — | belt-pouch; mask 40% | — |

**Then the person shows through the role:**

- **Traits:** curious → a satchel or pouch; greedy → a gold necklace; merry → a flower or a scarf (only if the extra slot is still free).
- **Age:** old → elder build (unless stout), grey or white hair. Young and stout → slight.
- **Women:**
  - Never bearded, with long hair kept with care.
  - Non-fighting roles mostly in dresses. The fighting roles (guard, hunter, fence, smith, miner) braid or tie their hair back.
  - Sheen on the hair; earrings 55%; rouge when merry or 25%; a necklace, flower or scarf 45%.
  - The body: bust, hips, waist and neckline, 4 steps each. The neckline is modest for priests, scholars, elders, the pious and the anxious, and bolder for innkeepers, weavers, merchants, the merry and the greedy.
- **Men:**
  - Beards with age: 35% grown, 60% old. The young never have long or forked beards.
  - Heavy brows 45%; scars 35% in fighting roles; sheen 25%.
  - Chest broad for smiths, guards and the stocky.
- **Everyone:** weary 40% if anxious or gruff; a mole 12%.

## 8. What they think of you (`personMem`, saved, up to 48 people)

Their starting regard for you is:

> kind +12, merry +6, gruff −12, anxious −4, plus a quarter of your standing with their faction.

After that it moves with what you do. Memory flags: met · helped · wronged · owes you · dead · lied to · asked for rumours.

## 9. Their home's hooks (`hooksFor`, from the place's seed)

- **A keeper of the nearest dark place,** named from 10 × 8 parts, e.g. "VESK THE QUIET". By the kind of place: a lair is a thornwolf or a mire knight; a ruin, a cutpurse; a cave, a moth-wraith; anything else, a hollow.
- **A thing lost there** (12): a silver locket · the mill ledger · a wedding ring · grandfather's compass · a carved flute · the shrine bell · a letter, unopened · a child's shoe · the deed to a field · a blue glass bead · an old sword · a book of songs.
- **A relative and a rival,** each a full name with a face.
- **A trouble number** (0–3).

## 10. The named characters (fixed recipes, `kit::named`)

- **Orrin Vael.** Tall, old. Plum robe, moss mantle, wizard hat, long beard, orb-staff.
  - Fights: 90 HP, reach 9, 6–12 damage.
- **Brother Thistle.** Old. Russet robe, hood, balding, bearded; staff and lantern.
  - Fights: 40 HP, 3–6 damage. Trades.
- **Maudlin Reed.** Slight. Slate dress and cloak, wide hat, long black hair; a pole.
  - Fights: 40 HP, 3–6 damage.
- **Tobias Kettle.** Stout. Moss tunic, cap, beard; a pack and pots.
  - Fights: 30 HP, 2–4 damage. Trades.
- **Sir Gallowmere.** Tall. Steel plate, greaves, great helm, madder tabard, cape; sword.
  - Fights: 60 HP, reach 3.2, 4–8 damage, armour 4.
- **Ilsabet Moth.** Slight. Moth wings, antennae, heather dress, plum shawl, white hair in a bun; moth-net.
  - Fights: 30 HP. Trades.
- **Wren.** Young, slight. Woad tunic, saffron sash, auburn tail, freckles; book and satchel.
  - Fights: 30 HP, reach 9, 3–6 damage.

## 11. Creatures (`roll`, `rpg_bestiary.cpp`)

Forty-eight species a world: **8 lands × 6 niches**. Each is rolled from the world seed, its land and its niche.

| Parameter | How it's rolled |
|---|---|
| **Land** (8, by bearing from the first fire) | E the lantern-lands (lantern, ink, silk, paper, plum, temple) · SE karst (glass, hollow, cave, pale, drip, blind) · S rainforest (moss, vine, jewel, frog, rain, orchid) · SW canyons (ash, dust, sun, red, bone, scorch) · W coast (salt, shell, tide, gull, wrack, brine) · NW redwoods (bark, giant, red, fern, stump, old) · N tundra (rime, frost, pale, snow, white, wind) · NE the grove (thorn, briar, moss, dusk, blossom, holly). Each land also sets 3 hide palettes, an accent and an eye colour. |
| **Niche** (6) | Grazer · Hunter · Lurker · Flier · the small Folk · Elite. |
| **Noun → form → body plan** | One of six nouns per niche. The noun decides the anatomy (19 forms), and the form decides the plan (quadruped, biped, winged, serpent, insect, wisp). Grazers: boar, elk, goat, hare, aurochs, deer. Hunters: wolf, lynx, hound, stalker, ghoul, mantis. Lurkers: adder, spider, lurker, toad, wyrm, maw. Fliers: bat, moth, kite, wisp, crow, harpy. Folk: kin, folk, imps, gobs, people, tribe. Elites: drake, titan, mother, king, horror, behemoth. |
| **Size** | Folk 0, elite 3, otherwise 1 or 2. A quarter of grazers are size 0 (hares and their kind). |
| **Parts** (8 flags, 1 in 8 each) | horns · antlers · spines · mane · tusks · club tail · many eyes · shell. Elites always have one. Wisps and serpents get no antlers, mane or tusks. Folk keep only horns and eyes. Aurochs always horned; deer antlered half the time; boars tusked; drakes horned. |
| **Coat** | plain · dark back · stripes · spots. |
| **Colours** | The land's hide palette ±15%, a belly from the hide, the land's accent and eyes. |
| **Night** | Lurkers, half of hunters, and all wisps. |
| **Pack** | Grazers 2–4, hunters 2–3, folk 2–3, the rest alone. |
| **Name** | Mostly the land's word plus the noun ("RIME ELK"). Otherwise a part word plus the noun ("SPINED BOAR"). The folk always take the land's word. |
| **Lore line** | One of four per niche. |

**Numbers.** `sz = 0.6 + 0.45 × size`.

- **HP:** base × sz, and ×1.4 with a shell. Base: elite 70, grazer 12, folk 18, others 16.
- **Reach:** 1.6 + 0.9 × sz, +0.8 for serpents.
- **Swing:** every 1.0 s for insects, 1.4 + 0.2 × sz for the rest.
- **Damage:**
  - minimum = (1 for grazers, else 2) × sz, +1 if horned;
  - maximum = 2 × minimum, +2 with tusks or a club tail, +6 for elites.
- **Speed:** fliers and wisps 3.2, grazers 3.0, others 2.2 (+0.6 for insects).
- **Armour:** 4 with a shell, else the size.
- **Evade:** 25 at size 0, else 10.
- **Height:** bipeds 1.8 × sz (1.0 × sz for the folk); everything else 0.9 × sz.
- **Glimmer dropped:** (60 elite / 2 grazer / 6 other) × sz.
- **Hostile by nature:** hunters, lurkers, fliers and elites.

**Who can follow today:**
- any villager not tied to a quest;
- any creature you've calmed by watching it, except the small Folk.

Followers currently walk, wait, catch up and talk, and do nothing else.

---

# PART 2 — THE PROPOSAL

> **Built in 0.7.0** (`src/rpg_companion.cpp`, with hooks in actors, quest, follow, progress, items and the compass).
> As proposed, except: the Moth Choir hope has no thread yet (it falls to the trade masterwork); the widow thread
> ends at a shrine; "walk west" ends on arrival rather than a night's stay. Travellers (hearths, shrines, stones,
> passers-through) were added alongside, as more people to meet and take on.

## The idea in one line

**A follower can do what their life says they can do.** Nothing is assigned. Their aptitudes, their actions in a fight,
the services they offer, how they talk and what they want are all *read off the recipe Part 1 already rolls*. They
are re-derived every time, the same way their face is. Two farmers are different because one is a young, brave,
stocky woman of the snow-country holding a scythe, and the other is an anxious old man with a basket who fears wolves.
The player never sees a number. They see Mabel shove a wolf off them with a pitchfork, and old Josse hang back
and offer them a pear.

## Rules this design keeps

1. **Derived, never assigned.** The capability profile is a pure function of the recipe plus a little history (below). No class labels, no perk picks, nothing to fill in.
2. **What's in their hands is what they use.** The held parts (`KC_HELD_R`, `KC_HELD_L`, `KC_BACK`, `KC_EXTRA`) are their kit. The pitchfork you see is the thing that hits. When they get a better one, you see it change.
3. **No new interface.** Everything surfaces through what already exists: what they do in the world, what they say on the road, the follower's TALK, notes, the dream at a rest, and the deeds page.
4. **They can never hurt you.** No friendly fire, never hostile, and never a target for your ATTACK (turning on a follower is a parting, as now).
5. **A person first.** Their want, temper, love, fear, hope and quirk keep showing while they follow.

## A. The profile: nine qualities read off the recipe

Each follower gets nine hidden qualities, 0–100. They are computed when the follower joins and recomputed when
anything about them changes. They are never shown, only felt.

| Quality | Means | Mostly from |
|---|---|---|
| **Grit** | stands and fights hand to hand | role (guard, smith, miner, hunter, fence), build (stocky/stout/tall +), age (grown best), years at a hard trade, scar mark, brave |
| **Aim** | hits from range | hunter, bow + quiver; sling-type items later; curious (patience) |
| **Nerve** | whether they engage at all | brave +, anxious −, guard/hunter +, old −, their fear when it's what they're facing (a big −) |
| **Mending** | binds wounds, brews, soothes | priest (book/lantern), innkeeper (mug/ladle), weaver (care), kind +, pious +, old + (years) |
| **Lore** | reads stones, knows places and creatures, maps | scholar (quill/book/scroll/spectacles), priest (book), elder (years), curious +, origin dream-washed (strange knowing) |
| **Woodcraft** | tracks, forages, reads beasts | hunter, farmer (basket), weaver (basket), North and West cultures +, love "birds' eggs" / "the smell before snow" + |
| **Hands** | makes, mends and carries | smith (hammer), miller (sack), miner (pick), merchant (pack), stout/stocky build + |
| **Tongue** | talks people round, haggles | merchant (coat, pouch, scroll), innkeeper, elder, fence (other ways), merry +, greedy + (haggling), gruff − |
| **Shadow** | moves unseen, opens what's shut | fence (knife, mask, hood, belt-pouch), hunter (hood, cloak), slight build +, Wayfolk origin + |

**Recipe detail moves the numbers, so no two are alike.** Some examples:

- *Love "a good knife"* gives Grit and Shadow with a blade.
- *Fear "deep water"* lowers Nerve near lakes, and they're quiet on Maudlin's ferry.
- *Quirk "knows every bird by its song"* gives Woodcraft.
- *Quirk "never sits with back to a door"* means they're never surprised in an ambush.
- *Hope "to learn my letters"* means low Lore that can grow (see E).
- *Years at a trade* scale how good they are at it.

The weights are small additive terms with a soft cap, so each detail matters a little and none dominates.

## B. In a fight: the role's body, made personal

They fight with **their role's kind** (Part 1, §2) as the base. It is then **modified by everything else about them**,
giving a personal formula:

- **What they hold** (the biggest lever, and visible):
  - **Spear:** reach +1.2, holds foes off, so a foe on a spear-carrier comes at you more slowly.
  - **Pitchfork:** reach +0.8, weak, shoves.
  - **Scythe:** slow, sweeping; hits two.
  - **Hammer / pick:** slow, staggers (the foe's swing is delayed).
  - **Knife:** fast; double damage on a foe that's fighting *you*.
  - **Bow:** shoots from 12 m, keeps distance.
  - **Staff / walking stick:** parries, trips (a foe misses its next swing).
  - **Shield:** they step in when you're hit hard and take part of the blow. They also draw foes to them.
  - **Ladle, quill, book, mug, basket, sack, nothing:** they don't really fight; they act on Mending, Lore or Hands instead (C).
- **Build:** stocky/stout HP +20%; slight evade +10; tall reach +0.2.
- **Age:** young speed +0.3; old HP −15%, but years at a fighting trade more than repay it.
- **Traits:**
  - brave: engages first, never flees;
  - gruff: damage +15%;
  - kind: won't strike a foe that's fleeing or yielding;
  - pious: ×1.4 against Hollows and moth-things;
  - anxious: keeps back, joins in only when you're hurt;
  - curious: aims for weak spots (more criticals).
- **Marks:** a scar makes them a veteran (accuracy +).
- **Their fear, met:** a follower who fears wolves falters against canids (Nerve check each swing: falter means no swing); one who fears the dark under the hills is shaky in delves.

**How they behave in a fight** comes from Nerve and kit. Nobody is told to fight:

1. **Stands with you** (Grit + Nerve high): closes on your foe, fights at your side.
2. **Shoots** (Aim high): keeps 8–12 m back, looses at your foe.
3. **Covers you** (shield, or kind + brave): stays at your shoulder, takes blows meant for you.
4. **Keeps clear** (Nerve low): stays out of it and does what they're good at. A priest mends you mid-fight; an innkeeper presses a draught on you when you're low; a scholar names the foe's weakness ("IT HATES SILVER").

Mechanically, a follower uses the actor code foes already use, with the target swapped: **your current foe** (`L->combat`) or whatever is attacking you. Their blows go through the same hit/damage path, so a follower's kill clears a lair like yours (via the after-hit routine added in 0.6.4). They take damage; at low HP they step back, and they never die in front of you. They're knocked out and sit up after the fight ("MABEL GETS UP SLOWLY"); a few such knocks and they ask to go home (D).

## C. Services: what they do for you, at the right moment, without being asked

Services come from their **role plus their kit** and happen at natural moments. The player notices them; they don't operate them.

| Who (by recipe) | On the road | At a rest | In talk (only when it applies) |
|---|---|---|---|
| Priest (book/lantern) | mends you when you're low, out of a fight | blesses you (as Thistle's blessing, free) | "LET ME SEE THAT" when you're hurt |
| Innkeeper (mug, ladle, keys) | a draught when you're low | a hot meal: the rest heals fully and gives stamina | "SIT. DRINK." · at their own town's inn, the room is free |
| Smith (hammer) | — | sharpens what you carry: your next fight hits harder | "THAT EDGE WON'T LAST" when your weapon's poor |
| Hunter (bow, quiver) | names beasts before you see them; pelts and horns drop more often | meat for the pot (a smoked fish/meat) | "TRACKS. SOMETHING BIG." with a mark on your map (a lair) |
| Farmer (basket/bucket) | forages: honey, fruit, herbs (small heals) | stew (a better rest) | grazers don't bolt from you while they're with you |
| Miller (sack) | carries: three more bag slots while they follow | — | — |
| Miner (pick, candle helm) | lights delves; breaks rubble; the way out is always on the compass | — | "THIS SEAM'S BEEN WORKED. BAD AIR." warns of a delve's chamber |
| Scholar (quill, book/scroll) | rumours they hear are exact; reads stones you pass (marks places) | maps: a rumour or two inked at each rest | knows the name and weakness of what you fight |
| Merchant (pack, pouch) | trades with you anywhere (their own wares); your sales fetch more | — | haggles for you: work pays more |
| Weaver (basket, shawl) | mends your armour after a fight | — | folk you meet are warmer (she knows everyone's cousin) |
| Elder (walking stick) | knows the old roads (rumours of places along the way) | wakes you at the right hour | your speech checks are easier ("LET ME"), feuds come round |
| Guard (spear, mail) | watches: no ambush catches you; cutpurses think twice | keeps watch: no night attack | Wardens think better of you while you walk together |
| Fence (knife, mask) | opens chests and hidden caches; finds glimmer | — | bad prices become good ones in the wrong places; the Watch eyes you |

**Strength and frequency** follow the profile. A brilliant old priest mends often and well; a nervous young one, rarely.
The hands show what's happening: the priest raises the book (act frame); the innkeeper holds out the mug.

## D. Personality on the road: the person keeps showing

- **Lines from who they are,** chosen by what's happening, not at random:
  - near water, someone who fears deep water says so;
  - under a proper storm, the one who loves storms grins;
  - at a stone circle, the one whose hope is to meet the Pale Stag goes quiet and watches;
  - at a crossroads, the salt-thrower throws salt.

  The existing "how are you faring" talk grows into these, built from love, fear, hope, quirk, traits, bond and origin. They come rarely and on the mark.
- **They have opinions about what you do.**
  - Kind ones are hurt if you wrong someone, pleased if you spare.
  - Greedy ones like a good haggle.
  - Pious ones are pleased when you pray.
  - A guard won't like you robbing a chest in front of them.

  Their regard for you (the existing disposition) moves. High regard brings more help, better rolls and their own story (E). Low regard brings fewer services, and eventually "I THINK I'LL GO HOME NOW". They're never hostile.
- **Their want doesn't stop.** It's still the role want (§4). A farmer who wants supper still wants it on the road: "WE COULD EAT, IF YOU CAUGHT SOMETHING." Doing it raises regard.
- **They're from somewhere.** At their own village, people greet them. Their bond's person may be met. A dream-washed follower is unsettled at stones.

## E. Their own story: a procedural thread from the recipe

Every follower carries **a thread of three to five beats** that only exists because of who they are. It's composed the
way radiant deeds already are, with the same quest engine (`QuestDef`/`QNode`, nodes with objectives, choices and
effects). But it's built from the follower's **hope, bond, origin, fear and home hooks**, not from a want table.

**How a beat comes up.** On the road, at a fire or in TALK, when regard is high enough: "THERE'S SOMETHING I'D LIKE TO
DO, IF WE PASS THAT WAY." It becomes a deed in the journal, tied to them. The compass and map treat it like any deed.

**What the beats are made from:**

| Seed in the recipe | Beats it makes |
|---|---|
| Hope: to see the sea | walk west to the coast land together → stand at the shore at dusk (they go quiet) → they want to stay one night → **changed: they lose their fear of deep water; Nerve up** |
| Hope: to learn my letters | the tower's library (Orrin teaches if you've met him) → a book from a ruin → they read a stone for you → **changed: Lore up; they carry a book now (left hand)** |
| Hope: to meet the Pale Stag | a stone circle on a green-sky night → watch it together → **changed: they gain an omen (luck in fights, the stag's calm)** |
| Hope: to hear the Moth Choir | ties into Ilsabet's thread; they're there when the choir is freed or sold, and it marks them either way |
| Hope: a field with my name | the lost-thing hook "the deed to a field", in a ruin → their village elder → **changed: they settle (they leave you, gladly, and their house is theirs; visiting gives you a rest and supper forever)** |
| Bond: lost a sibling to the dream | the sibling has a seed and a face (`kin`): rumours of them in a far village → find them → a choice (bring them home / leave them be) |
| Bond: widowed | their spouse's grave at a shrine → they leave a flower (their extra slot changes to a flower) → **changed: the weary mark fades** |
| Origin: dream-washed | stones speak their old name → the place they came from (a rumour far out) → who they were (a choice between the old life and this one) |
| Fear: the named thing in the lair | the keeper of their home's lair (from the hook) → they want to face it with you → **changed: if you win, that fear is gone and they carry the trophy (a better weapon: the keeper's)** |
| Role: smith / hunter / guard | their trade's masterwork: ore from a mine, a pelt from an elite, an old sword from a ruin's hoard → **changed: their held weapon is upgraded (material tier visible: iron → steel → silver), with new action reach** |

**Upgrades are visible and felt.** A beat's reward changes the follower's own recipe: a part, a material, a mark, a quality. The kit repaints them, so a hunter who got their elite pelt wears it as a fur cloak. Followers grow with you without a single menu.

## F. Creature followers

The same idea, read off the species roll (Part 1, §11):

- **By niche:**
  - **Grazer:** carries (bag slots), smells danger (warns before an ambush), won't fight; bolts if hit and comes back.
  - **Hunter:** fights at your side by its numbers; tracks (marks lairs); fierce at night if it's a night species.
  - **Flier:** scouts, revealing rumours nearby and spotting lurkers; harries your foe (small damage, distraction).
  - **Lurker:** an ambush partner: it waits and strikes the first foe that comes at you.
  - **The small Folk:** they're people. Tongue, Lore and riddles; they trade buttons for secrets. Currently excluded from following; this would let them join.
- **By parts:**
  - horns or antlers: charges (knocks a foe back);
  - spines: whatever hits it is hurt;
  - tusks: gores;
  - club tail: staggers;
  - many eyes: sees lurkers and hidden things;
  - shell: takes blows for you;
  - mane: foes are slower to engage.
- **Land and time:** a night species follows by day but only acts at night; a tundra creature is happiest in the cold.
- **Their "want"** is simple and readable: food (grazers want grass and stopping), the hunt, the night.

## G. What needs saving (small)

- **The follower, as now,** plus **their growth:**
  - thread progress (beat index, 1 byte);
  - regard (already in their person memory);
  - knockdowns (1);
  - up to 4 recipe overrides (part/material pairs, 8 bytes);
  - quality nudges (9 small signed bytes).

  About 24 bytes.
- **A roster of past followers** (6 × ~28 bytes), so a person you walked with keeps what they became when you meet them again in their village.
- Save version 10, migrated from 9 by offset, as before.

Everything else is computed. Nothing big is held in RAM; the profile is a few dozen bytes for the one follower you have.

## H. Order of work

1. **The profile** (`followerProfile(person, growth)`): the nine qualities, the fight modifiers, the service list. Pure functions; nothing visible yet.
2. **Fighting at your side:** stances from Nerve and kit; held-item actions; no friendly fire; knockdown instead of death.
3. **Services:** on the road, at rest, and the context-only TALK options.
4. **Voice:** recipe-driven lines on the road; opinions; their want while they follow.
5. **Threads:** beat recipes from hope, bond, origin, fear and role; the growth that changes their recipe; save v10 and the roster.
6. **Creatures:** niche and parts actions; the small Folk allowed to follow.

Each step stands on its own and can be played before the next.

## Two things that changed today (0.6.6)

- **Buildings are named when tapped.**
  - A village house: "SUZU'S HOUSE · SUZU TANI, FARMER". A miller's is a mill, a hunter's a lodge, a weaver's a loom-house; the elder's is "THE ELDER'S HOUSE".
  - A town: the inn has its own name (e.g. "THE DROWSY HARE") and its INN chip; then the smithy, the merchant's, the watch house and the chapel, each with its keeper.
  - A farm: the farmhouse, the barn, and fields of barley, beans, oats, cabbages, flax or turnips.
  - Wells.
  - A house whose keeper you killed says "SHUT. NOBODY KEEPS IT NOW".
  - The keepers are the same people as the role table (§1), so each house belongs to someone you can find.
- **Verbs by side:** what would hurt (ATTACK, a bolt) sits to the target's left; everything else to its right.
