// Rogue Mantis: the quest engine, and talking to people.
//
// Every quest, authored or radiant, is a QuestDef: a little graph of nodes (rpg_int.h). A node has an objective
// (talk to someone, visit, clear, search, kill, deliver, catch, witness, read, sketch, reach a level, sleep in the tower),
// dialogue with choices, each choice behind a condition (a skill, an attribute, a speech check against the person, your
// purse, a faction's regard, a story flag, the quest's complication) and carrying effects (pay, give, reveal a place,
// teach a spell, change a faction's regard or a person's opinion of you, spare or fight, start another quest), and the
// node it leads to. One interpreter runs them all.
//
// Radiant quests are composed: a person's want (from their role and traits) picks a def; the generator finds a real
// place for it in this world (and that place's hook: who keeps it, what was lost there, whose kin lives there) and rolls
// a complication (the keeper pleads, a claimant turns up, the thing is cursed, an ambush on the road, the giver
// haggles). Complications are just conditions in the def's own choices, so the same graph tells many stories.
//
// Talking: a person's greeting comes from their role, traits and opinion of you; then topics (WORK, RUMOURS, TRADE) or,
// if one of your quests is waiting on them, that quest's node.
#include "rpg_int.h"
#include "universe.h"
#include "scene.h"
#include "haptics.h"
#include "audio.h"
#include <math.h>
#include <stdio.h>
#include <stdarg.h>

namespace mantis {
namespace rpg {

void tradeOpenKind(uint8_t kind);

// ================================================================================================ the defs
#define NC {C_NONE, 0, 0}
#define NE {E_NONE, 0, 0}
#define NOCH {nullptr, NC, nullptr, 0, {NE, NE, NE}}
#define CH(l, c, f, n, e0, e1, e2) {l, c, f, n, {e0, e1, e2}}
#define EF(t, a, v) {t, a, v}
#define CD(t, a, v) {t, a, v}
constexpr uint8_t D = Q_DONE;

static const QNode N_ORRIN[] = {
    /*0*/ {O_TALK, W_ORRIN, 0, "AH. ANOTHER ONE THE DREAM WASHED UP. I AM ORRIN VAEL, AND THIS TOWER WAS HERE BEFORE THE LAND WAS. YOU'LL WANT TO KNOW WHERE THINGS ARE. THAT IS EARNED: BRING ME A FISH FROM THE WATER AND A BUG FROM THE AIR.",
           "MEET ORRIN VAEL AT HIS TOWER", {CH("I WILL", NC, nullptr, 1, EF(E_REP, FA_CIRCLE, 5), NE, NE), CH("WHO ARE YOU REALLY?", NC, nullptr, 0, EF(E_LORE, 0, 0), NE, NE), NOCH}, 1, {NE, NE, NE}},
    /*1*/ {O_FISH, W_ORRIN, 1, "A FISH FIRST. WATER GIVES TO WHOEVER ASKS IT PROPERLY: STAND AT THE EDGE, FACE IT, TAP. THEN BE PATIENT, WHICH IS THE HARD PART.", "ORRIN WANTS A FISH FROM THE WATER", {NOCH, NOCH, NOCH}, 2, {NE, NE, NE}},
    /*2*/ {O_BUG, W_ORRIN, 1, "NOW A BUG. TAP ONE OUT OF THE AIR.", "...AND A BUG FROM THE AIR", {NOCH, NOCH, NOCH}, 3, {NE, NE, NE}},
    /*3*/ {O_TALK, W_ORRIN, 0, "A FISH AND A BUG: YOU CAN TAKE FROM THE DREAM WITHOUT BEING TAKEN BY IT. TAKE MY OLD MAP CASE: WHAT YOU HEAR OF, IT WRITES TRUER. AND LEARN THIS: REVEAL. ASK THE DREAM WHERE IT HIDES THINGS.",
           "TAKE THE FISH AND THE BUG TO ORRIN", {CH("THANK YOU", NC, nullptr, 4, EF(E_ITEM, IT_MAPCASE, 0), EF(E_SPELL, SP_REVEAL, 0), EF(E_GLIMMER, 0, 15)), NOCH, NOCH}, 4, {NE, NE, NE}},
    /*4*/ {O_READ, W_ORRIN, 2, "THE STONES ON THE OLD ROADS REMEMBER WHO PASSED. READ TWO OF THEM, THEN COME BACK.", "READ TWO STANDING STONES ({N}/2)", {NOCH, NOCH, NOCH}, 5, {EF(E_REVEALTARGET, 0, 0), EF(E_REP, FA_CIRCLE, 10), NE}},
    /*5*/ {O_TALK, W_ORRIN, 0, "THE STONES REMEMBER HER, THEN. HERE IS THE TRUTH: MY APPRENTICE WREN WALKED INTO THE DREAM AND DID NOT WALK OUT. SHE WAS LAST AT {PLACE}, {WHERE}. IT WILL HAVE COMPANY. GO ARMED.",
           "TELL ORRIN WHAT THE STONES SAID", {CH("I'LL FIND HER", NC, nullptr, 6, EF(E_GLIMMER, 0, 30), NE, NE), NOCH, NOCH}, 6, {NE, NE, NE}},
    /*6*/ {O_CLEAR, W_ORRIN, 1, "WREN IS STUBBORN AND BRAVE AND TWENTY-TWO, WHICH IS TO SAY IN TROUBLE.", "FIND WREN AT {PLACE}, {WHERE}", {NOCH, NOCH, NOCH}, 7, {NE, NE, NE}},
    /*7*/ {O_TALK, W_WREN, 0, "YOU CAME FROM ORRIN. I CAN TELL: YOU WALK LIKE SOMEONE WITH A MAP. I'M NOT LOST. OUT HERE I DREAM WHOLE VALLEYS AND WALK THEM BY MORNING. HE WANTS ME BACK COPYING STAR-CHARTS.",
           "TALK TO WREN", {CH("HE MISSES YOU. COME HOME.", CD(C_SPEECHCHECK, 0, 55), "SHE LAUGHS. 'YOU DON'T EVEN BELIEVE THAT.'", 8, EF(E_FLAG, SF_WREN_HOME, 0), EF(E_PRACTICE, SK_SPEECH, 10), NE),
                            CH("HE'S AFRAID FOR YOU", CD(C_ATTR, AT_PER, 55), "'ORRIN HAS NEVER BEEN AFRAID OF ANYTHING.'", 8, EF(E_FLAG, SF_WREN_HOME, 0), NE, NE),
                            CH("THEN DREAM ON, WREN", NC, nullptr, 8, EF(E_FLAG, SF_WREN_FREE, 0), EF(E_ITEM, IT_MOTHSTAFF, 0), NE)}, 8, {NE, NE, NE}},
    /*8*/ {O_TALK, W_ORRIN, 0, "WELL? YOU FOUND HER. I CAN SEE IT ON YOU.", "TELL ORRIN ABOUT WREN",
           {CH("SHE'S COMING HOME", CD(C_FLAG, SF_WREN_HOME, 0), nullptr, 9, EF(E_ITEM, IT_ASHSTAFF, 0), EF(E_SPELL, SP_MOTHBOLT, 0), EF(E_REP, FA_CIRCLE, 25)),
            CH("SHE CHOSE THE DREAM", CD(C_FLAG, SF_WREN_FREE, 0), nullptr, 9, EF(E_ITEM, IT_HAREFOOT, 0), EF(E_SPELL, SP_CALM, 0), EF(E_PRACTICE, SK_OMENS, 10)), NOCH}, 9, {NE, NE, NE}},
    /*9*/ {O_LEVEL, W_ORRIN, 5, "GROW. SLEEP, DREAM, WAKE WITH SOMETHING NEW. AT YOUR FIFTH WAKING, SLEEP IN MY TOWER.", "GROW: ORRIN WILL SHOW YOU THE UNDERDREAM AT LEVEL 5", {NOCH, NOCH, NOCH}, 10, {NE, NE, NE}},
    /*10*/{O_SLEEP_TOWER, W_ORRIN, 1, "THE BED AT THE TOP OF THE STAIR. SLEEP, AND CHOOSE WHAT THIS WORLD BECOMES.", "SLEEP IN ORRIN'S BED, AT THE TOP OF HIS TOWER", {NOCH, NOCH, NOCH}, D, {EF(E_TOWERDREAM, 0, 0), NE, NE}},
};
static const QNode N_KNIGHT[] = {
    /*0*/ {O_TALK, W_KNIGHT, 0, "HALT! NO - FORGIVE ME. I AM... I WAS... SIR SOMEBODY. I SET MY NAME DOWN BY A STANDING STONE TO REST, AND THE DREAM TOOK IT. YOU HAVE THE LOOK OF ONE WHO READS STONES.",
           "A KNIGHT WAITS ON THE ROAD AT DUSK", {CH("I'LL FIND YOUR NAME", NC, nullptr, 1, EF(E_REP, FA_WARDENS, 5), NE, NE), CH("FIGHT ME FOR IT", NC, nullptr, 1, EF(E_FIGHT, 0, 0), NE, NE), NOCH}, 1, {NE, NE, NE}},
    /*1*/ {O_READ, W_KNIGHT, 3, "THREE STONES HOLD IT. SO FAR YOU HAVE: {NAME}. FIND ME AT DUSK WHEN YOU HAVE IT ALL.", "READ STANDING STONES FOR THE KNIGHT'S NAME ({N}/3)", {NOCH, NOCH, NOCH}, 2, {NE, NE, NE}},
    /*2*/ {O_TALK, W_KNIGHT, 0, "YOU HAVE IT. SAY IT, OR DON'T. I HAVE GROWN FOND OF GALLOWMERE.", "FIND THE KNIGHT AT DUSK AND TELL HIM HIS NAME",
           {CH("YOU ARE {NAME}", NC, nullptr, D, EF(E_ITEM, IT_KNIGHTSWORD, 0), EF(E_FLAG, SF_KNIGHT_FADED, 0), EF(E_PRACTICE, SK_BLADE, 20)),
            CH("YOU ARE GALLOWMERE", NC, nullptr, D, EF(E_ITEM, IT_SCALE, 0), EF(E_FLAG, SF_KNIGHT_GUARD, 0), EF(E_REP, FA_WARDENS, 20)), NOCH}, D, {NE, NE, NE}},
};
static const QNode N_MOTH[] = {
    /*0*/ {O_TALK, W_ILSABET, 0, "OH! MIND THE JAR - THEY'RE SINGING. YOU CAN'T HEAR IT? NOBODY CAN. I COLLECT NIGHT-MOTHS FOR THE CHOIR. THREE MORE VOICES AND IT WILL BE ENOUGH.",
           "ILSABET MOTH COLLECTS NIGHT-MOTHS", {CH("I'LL CATCH THREE", NC, nullptr, 1, NE, NE, NE), CH("WHAT CHOIR?", NC, nullptr, 0, EF(E_LORE, 1, 0), NE, NE), NOCH}, 1, {NE, NE, NE}},
    /*1*/ {O_NIGHTBUG, W_ILSABET, 3, "NIGHT-MOTHS, MIND. DAY BUGS SING FLAT.", "CATCH THREE MOTHS BY NIGHT FOR ILSABET ({N}/3)", {NOCH, NOCH, NOCH}, 2, {NE, NE, NE}},
    /*2*/ {O_TALK, W_ILSABET, 0, "THREE! HEAR HOW THE OLD ONES MAKE ROOM? NOW WE NEED A SKY THAT BURNS: GREEN RIBBONS, A BOW, A WHEELING FLOCK, FALLING STARS. STAND UNDER IT AND LISTEN.",
           "BRING ILSABET THE MOTHS: A VILLAGE, AFTER DARK", {CH("I'LL WATCH", NC, nullptr, 3, EF(E_ITEM, IT_HONEY, 0), EF(E_REP, FA_CHOIR, 10), NE), NOCH, NOCH}, 3, {NE, NE, NE}},
    /*3*/ {O_WITNESS, W_ILSABET, 1, "NOT YET? THE SKY KEEPS ITS OWN HOURS.", "WATCH THE SKY DO SOMETHING STRANGE, THEN FIND ILSABET", {NOCH, NOCH, NOCH}, 4, {NE, NE, NE}},
    /*4*/ {O_TALK, W_ILSABET, 0, "YOU HEARD IT. NOBODY TALKS FOR A WHILE AFTER. NOW, THE CHOIR. I COULD KEEP THEM AND SELL THEIR SONG IN LAMPS. OR WE LET THEM GO, AND SEE WHAT COMES TO LISTEN.",
           "TELL ILSABET WHAT YOU HEARD: A VILLAGE, AFTER DARK", {CH("LET THEM GO", NC, nullptr, D, EF(E_FLAG, SF_MOTHS_FREED, 0), EF(E_PRACTICE, SK_BEASTLORE, 15), EF(E_REP, FA_CHOIR, 25)),
                                          CH("KEEP THEM - SELL ME A LAMP", NC, nullptr, D, EF(E_ITEM, IT_MOTHLAMP, 0), EF(E_GLIMMER, 0, 40), EF(E_REP, FA_CHOIR, -10)), NOCH}, D, {NE, NE, NE}},
};
static const QNode N_COURT[] = {
    /*0*/ {O_KILL, W_ANY, 4, "", "THE HOLLOWS CARRY A MARK. FELL MORE OF THEM ({N}/4)", {NOCH, NOCH, NOCH}, 1, {NE, NE, NE}},
    /*1*/ {O_TALK, W_ANY, 0, "THAT MARK? THE HOLLOW COURT: NIGHTMARES WITH MANNERS. THEIR DOOR IS NEVER FAR FROM WHERE THEY HUNT.", "ASK A PRIEST ABOUT THE HOLLOWS' MARK",
           {CH("WHERE IS THEIR DOOR?", NC, nullptr, 2, EF(E_REVEALTARGET, 0, 0), EF(E_REP, FA_CHOIR, 5), NE), NOCH, NOCH}, 2, {NE, NE, NE}},
    /*2*/ {O_CLEAR, W_ANY, 1, "GO BY DAY. TAKE LIGHT.", "BREAK THE HOLLOW COURT AT {PLACE}, {WHERE}", {NOCH, NOCH, NOCH}, D, {EF(E_FLAG, SF_COURT_DONE, 0), EF(E_REP, FA_WARDENS, 30), EF(E_ITEM, IT_DREAMPLATE, 0)}},
};

// ---- radiant defs: node 0 is always the offer (said by the giver); {WANT} is their want, in their own voice
#define OFFER(j) {O_TALK, W_GIVER, 0, "{WANT}", j, {CH("I'LL DO IT", NC, nullptr, 1, EF(E_REVEALTARGET, 0, 0), EF(E_PRACTICE, SK_SPEECH, 1), NE), CH("NOT NOW", NC, nullptr, D, NE, NE, NE), NOCH}, 1, {NE, NE, NE}}
#define PAYBACK(say, j) {O_TALK, W_GIVER, 0, say, j, {CH("THANK YOU", NC, nullptr, D, EF(E_PAYQ, 0, 100), EF(E_HELPED, 0, 0), NE), \
                          CH("WE SAID MORE", CD(C_COMP, CP_HAGGLE, 0), nullptr, D, EF(E_PAYQ, 0, 70), EF(E_HELPED, 0, 0), NE), \
                          CH("A FAIR PRICE IS {REWARD}", CD(C_SPEECHCHECK, 0, 45), "'THAT WAS THE PRICE. TAKE IT OR DON'T.'", D, EF(E_PAYQ, 0, 125), EF(E_HELPED, 0, 0), EF(E_PRACTICE, SK_MERCANTILE, 4))}, D, {NE, NE, NE}}

static const QNode N_R_CLEAR[] = {
    OFFER(""),
    /*1*/ {O_CLEAR, W_TARGET, 1, "{KEEPER} STEPS OUT, HANDS EMPTY. 'WE ONLY TAKE WHAT WE NEED. LET US GO, AND {GIVER} WILL NOT SEE US AGAIN.'", "QUIET {PLACE}, {WHERE}, FOR {GIVER}",
           {CH("GO, THEN", CD(C_COMP, CP_PLEAD, 0), nullptr, 2, EF(E_SPARE, 0, 0), EF(E_REP, FA_BARROW, 10), EF(E_PRACTICE, SK_SPEECH, 4)),
            CH("NO MERCY", CD(C_COMP, CP_PLEAD, 0), nullptr, 1, EF(E_FIGHT, 0, 0), NE, NE), NOCH}, 2, {NE, NE, NE}},
    /*2*/ PAYBACK("IT'S QUIET? THEN THE NIGHTS WILL BE TOO. HERE, AS PROMISED.", "TELL {GIVER} IT'S DONE"),
};
static const QNode N_R_FETCH[] = {
    OFFER(""),
    /*1*/ {O_SEARCH, W_TARGET, 1, "", "FIND {LOST} AT {PLACE}, {WHERE} (SEARCH IT)", {NOCH, NOCH, NOCH}, 2, {NE, NE, NE}},
    /*2*/ {O_TALK, W_GIVER, 4, "{LOST}. I'D STOPPED LETTING MYSELF LOOK FOR IT. HERE, TAKE THIS BEFORE I GO SOFT.", "BRING {LOST} TO {GIVER}",
           {CH("HERE IT IS", NC, nullptr, D, EF(E_TAKEITEM, 0, 0), EF(E_PAYQ, 0, 100), EF(E_HELPED, 0, 0)),
            CH("IT'S CURSED. DON'T TOUCH IT.", CD(C_COMP, CP_CURSED, 0), nullptr, D, EF(E_TAKEITEM, 0, 0), EF(E_PAYQ, 0, 60), EF(E_PRACTICE, SK_MYSTICISM, 8)), NOCH}, D, {NE, NE, NE}},
    /*3*/ {O_TALK, W_RIVAL, 0, "THAT'S {LOST}! IT WAS MY MOTHER'S. {GIVER} HAD NO RIGHT TO IT.", "",
           {CH("THEN IT'S YOURS", NC, nullptr, D, EF(E_TAKEITEM, 0, 0), EF(E_GLIMMER, 0, 25), EF(E_WRONGED, 0, 0)),
            CH("IT GOES TO {GIVER}", NC, nullptr, 2, EF(E_SPARE, 0, 0), NE, NE),
            CH("PROVE IT", CD(C_SPEECHCHECK, 0, 45), "'I DON'T HAVE TO PROVE ANYTHING TO YOU.'", 2, EF(E_LORE, 2, 0), EF(E_SPARE, 0, 0), EF(E_PRACTICE, SK_SPEECH, 5))}, 2, {NE, NE, NE}},
};
static const QNode N_R_DELIVER[] = {
    OFFER(""),
    /*1*/ {O_TALK, W_KIN, 0, "FROM {GIVER}? ...OH. NO, DON'T ASK WHAT IT IS. I'LL OPEN IT WHEN YOU'VE GONE.", "CARRY {GIVER}'S PARCEL TO {KIN} AT {PLACE}, {WHERE}",
           {CH("IT WAS NO TROUBLE", NC, nullptr, D, EF(E_PAYQ, 0, 100), EF(E_HELPED, 0, 0), NE),
            CH("WHAT'S IN IT?", CD(C_SPEECHCHECK, 0, 40), "'THAT'S BETWEEN {GIVER} AND ME.'", D, EF(E_LORE, 3, 0), EF(E_PAYQ, 0, 100), EF(E_HELPED, 0, 0)), NOCH}, D, {NE, NE, NE}},
};
static const QNode N_R_KIN[] = {
    OFFER(""),
    /*1*/ {O_TALK, W_KIN, 0, "{GIVER} SENT YOU? TELL THEM I'M WELL. NO - TELL THEM I'M SORRY. THEY'LL KNOW WHAT FOR.", "SEE HOW {KIN} FARES AT {PLACE}, {WHERE}",
           {CH("I'LL TELL THEM", NC, nullptr, 2, EF(E_PRACTICE, SK_SPEECH, 2), NE, NE), CH("YOU LOOK HUNGRY", CD(C_COMP, CP_PLEAD, 0), nullptr, 3, NE, NE, NE), NOCH}, 2, {NE, NE, NE}},
    /*2*/ {O_TALK, W_GIVER, 0, "WELL? NO, DON'T SOFTEN IT. ...THEY SAID THAT? I'VE HAD THAT ARGUMENT WITH THE WALL ALL WINTER. HERE. FOR THE WALKING.", "TELL {GIVER} HOW {KIN} FARES", {CH("THEY'RE WELL", NC, nullptr, D, EF(E_PAYQ, 0, 100), EF(E_HELPED, 0, 0), NE), NOCH, NOCH}, D, {NE, NE, NE}},
    /*3*/ {O_FISH, W_KIN, 1, "A FISH FOR THE POT AND I'LL WRITE TO {GIVER} MYSELF.", "{KIN} NEEDS A FISH FOR THE POT", {NOCH, NOCH, NOCH}, 4, {NE, NE, NE}},
    /*4*/ {O_TALK, W_KIN, 0, "SUPPER, AND NOT OFF MY OWN LINE FOR ONCE. TELL {GIVER} I'LL WRITE. I MEAN IT THIS TIME.", "BRING {KIN} THE FISH", {CH("I WILL", NC, nullptr, 2, EF(E_GLIMMER, 0, 8), EF(E_PRACTICE, SK_BEASTLORE, 2), NE), NOCH, NOCH}, 2, {NE, NE, NE}},
};
static const QNode N_R_SUPPER[] = { OFFER(""), {O_FISH, W_GIVER, 2, "", "CATCH TWO FISH FOR {GIVER} ({N}/2)", {NOCH, NOCH, NOCH}, 2, {NE, NE, NE}}, PAYBACK("TWO, AND FAT ONES. NO, YOU'RE EATING HERE. NOBODY CATCHES MY SUPPER AND WALKS OFF HUNGRY.", "BRING THE FISH TO {GIVER}") };
static const QNode N_R_GLOW[] = { OFFER(""), {O_BUG, W_GIVER, 3, "", "CATCH THREE GLOWBUGS FOR {GIVER} ({N}/3)", {NOCH, NOCH, NOCH}, 2, {NE, NE, NE}}, PAYBACK("LOOK AT THEM GO. THE LAMP-FEAST WILL BE A LAMP-FEAST AFTER ALL.", "BRING THE GLOWBUGS TO {GIVER}") };
static const QNode N_R_BOUNTY[] = { OFFER(""), {O_KILL, W_GIVER, 3, "", "FELL THREE OF WHAT HUNTS THE ROADS ({N}/3)", {NOCH, NOCH, NOCH}, 2, {NE, NE, NE}},
    {O_TALK, W_GIVER, 0, "THREE. I'LL MARK THEM IN THE BOOK. COUNT IT IF YOU LIKE, EVERYONE DOES.", "CLAIM THE WARDENS' BOUNTY FROM {GIVER}", {CH("THANK YOU", NC, nullptr, D, EF(E_PAYQ, 0, 100), EF(E_REP, FA_WARDENS, 10), EF(E_HELPED, 0, 0)), NOCH, NOCH}, D, {NE, NE, NE}} };
static const QNode N_R_FEUD[] = {
    OFFER(""),
    /*1*/ {O_TALK, W_RIVAL, 0, "{GIVER} SENT YOU? OF COURSE THEY DID. THEY STARTED IT, YOU KNOW. THEY ALWAYS START IT.", "PERSUADE {RIVAL}, AT {PLACE}, TO END THE FEUD",
           {CH("FOR EVERYONE'S SAKE", CD(C_SPEECHCHECK, 0, 50), "'EASY FOR YOU TO SAY. YOU DON'T LIVE HERE.'", 2, EF(E_PRACTICE, SK_SPEECH, 8), NE, NE),
            CH("WORTH YOUR WHILE (20)", CD(C_GLIMMER, 0, 20), "YOUR PURSE IS TOO LIGHT FOR THAT.", 2, EF(E_TAKEGLIM, 0, 20), EF(E_PRACTICE, SK_MERCANTILE, 4), NE),
            CH("OR ELSE", CD(C_ATTR, AT_STR, 55), "THEY LAUGH IN YOUR FACE.", 2, EF(E_REP, FA_WARDENS, -5), NE, NE)}, 2, {NE, NE, NE}},
    /*2*/ PAYBACK("PEACE? {RIVAL} SAID THAT? ...I'LL BAKE THEM SOMETHING. SOMETHING SMALL. I'M NOT MADE OF FORGIVENESS.", "TELL {GIVER} THERE'S PEACE"),
};
static const QNode N_R_SKY[] = { OFFER(""), {O_WITNESS, W_GIVER, 1, "", "WATCH THE SKY DO SOMETHING STRANGE FOR {GIVER}", {NOCH, NOCH, NOCH}, 2, {NE, NE, NE}}, PAYBACK("YOU SAW IT? WHICH WAY DID IT TURN? WHAT COLOUR WAS THE EDGE? NO, FROM THE BEGINNING. SLOWLY.", "TELL {GIVER} WHAT THE SKY DID") };
static const QNode N_R_DEER[] = { OFFER(""), {O_PET, W_GIVER, 1, "", "SIT WITH A DEER UNTIL IT TRUSTS YOU", {NOCH, NOCH, NOCH}, 2, {NE, NE, NE}}, PAYBACK("SO IT CAN STILL BE DONE. THEN IT'S ME THEY'RE AFRAID OF, NOT THE WORLD. THAT I CAN MEND.", "TELL {GIVER} THE DEER CAME TO YOU") };
static const QNode N_R_FACE[] = { OFFER(""), {O_SKETCH, W_GIVER, 1, "", "SKETCH {PLACE} FOR {GIVER} (PRESS A), {WHERE}", {NOCH, NOCH, NOCH}, 2, {NE, NE, NE}}, PAYBACK("THAT'S IT. THAT'S HOME. I'D FORGOTTEN THE ROOF WAS BLUE.", "BRING THE SKETCH TO {GIVER}") };

// ---- a companion's own story: composed from who they are (hope, bond, origin, fear, trade). They tell it on the road;
// what it ends in changes them (companionGrow). [KIN] [SIB] [SPOUSE] [KINSHE] [PARENT] [FEAR] [HOPE] are theirs (rpg_lore).
#define FOFFER(say, j, go) {O_TALK, W_FOLLOWER, 0, say, j, {CH(go, NC, nullptr, 1, EF(E_REVEALTARGET, 0, 0), NE, NE), CH("NOT NOW", NC, nullptr, D, NE, NE, NE), NOCH}, 1, {NE, NE, NE}}
#define FDO(o, n, j, nx) {o, W_FOLLOWER, n, "", j, {NOCH, NOCH, NOCH}, nx, {NE, NE, NE}}
#define FEND(say, j, lab, g) {O_TALK, W_FOLLOWER, 0, say, j, {CH(lab, NC, nullptr, D, EF(E_FGROW, g, 0), EF(E_DISP, 0, 10), NE), NOCH, NOCH}, D, {NE, NE, NE}}
static const QNode N_F_WEST[] = {
    FOFFER("[HOPE]. I'VE ALWAYS SAID SO, AND I'VE NEVER BEEN FURTHER WEST THAN THIS. THERE'S {PLACE} THAT WAY, {WHERE}, AND PAST IT THE LAND JUST GOES ON. WALK THERE WITH ME?", "{GIVER} WANTS TO WALK WEST", "WE'LL GO"),
    FDO(O_VISIT, 1, "WALK WEST WITH {GIVER} TO {PLACE}, {WHERE}", 2),
    FEND("THERE. ALL OF THAT, AND MORE PAST IT, ALL THE WAY TO THE EDGE OF THE SKY. I THOUGHT I'D FEEL SMALL. I DON'T. I FEEL... FURTHER.", "TALK TO {GIVER}, OUT WEST", "IT SUITS YOU", G_WEST),
};
static const QNode N_F_LETTERS[] = {
    FOFFER("CAN I TELL YOU SOMETHING? I CAN'T READ. NOT A WORD. THE STONES TALK TO YOU AND I STAND THERE LIKE A POST. THERE WAS A SCHOOL ONCE AT {PLACE}, {WHERE}. IF THERE'S A PRIMER LEFT IN THE RUBBLE...", "{GIVER} WANTS TO LEARN TO READ", "WE'LL FIND ONE"),
    FDO(O_SEARCH, 1, "SEARCH {PLACE} FOR A PRIMER, {WHERE}", 2),
    FDO(O_READ, 1, "LET {GIVER} TRY A STANDING STONE", 3),
    FEND("IT SAYS... A NAME. AND HOW FAR. AND SOMETHING RUDE, CARVED SMALLER, LATER. I READ IT. I READ IT!", "TALK TO {GIVER} ABOUT THE STONE", "YOU READ IT", G_LETTERS),
};
static const QNode N_F_STAG[] = {
    FOFFER("WHEN I WAS SMALL MY [PARENT] SAW THE PALE STAG AT THE STONES, AND NEVER HAD A BAD YEAR AFTER. {PLACE} IS NEAR, {WHERE}. IF WE WAITED THERE ONE NIGHT...", "{GIVER} WANTS TO SEE THE PALE STAG", "WE'LL WAIT FOR IT"),
    FDO(O_VISIT, 1, "WAIT AT {PLACE} WITH {GIVER}, AFTER DARK, {WHERE}", 2),
    FEND("THERE - BETWEEN THE STONES. NO, DON'T LOOK STRAIGHT AT IT. ...GONE. YOU SAW IT. TELL ME YOU SAW IT.", "TALK TO {GIVER} AT THE STONES", "I SAW IT", G_OMEN),
};
static const QNode N_F_FEARPLACE[] = {
    FOFFER("I'VE NEVER SAID THIS OUT LOUD. I'M AFRAID OF [FEAR]. ALL MY LIFE. AT {PLACE}, {WHERE}, IT'S WAITING. I WANT TO GO IN THERE WITH YOU AND WALK BACK OUT. THEN IT'S ONLY A PLACE.", "{GIVER} WANTS TO FACE WHAT THEY FEAR", "WE'LL GO TOGETHER"),
    FDO(O_CLEAR, 1, "QUIET {PLACE} WITH {GIVER}, {WHERE}", 2),
    FEND("IT'S QUIET. LOOK AT MY HANDS: STILL SHAKING. BUT IT'S QUIET, AND I'M STILL HERE.", "TALK TO {GIVER}", "YOU STOOD YOUR GROUND", G_FEARLESS),
};
static const QNode N_F_FEARKILL[] = {
    FOFFER("[FEAR]. YOU'VE SEEN WHAT I'M LIKE WHEN THEY COME: NO USE TO YOU OR ANYONE. I DON'T WANT TO BE THAT. NEXT TIME WE MEET THEM, I'LL STAND. HELP ME STAND.", "{GIVER} WANTS TO STOP BEING AFRAID", "WE'LL FACE THEM"),
    FDO(O_KILL, 3, "FELL THREE OF WHAT {GIVER} FEARS ({N}/3)", 2),
    FEND("THREE. I WATCHED EVERY ONE OF THEM FALL. THEY'RE ONLY THINGS. THINGS FALL.", "TALK TO {GIVER}", "THEY DO", G_FEARLESS),
};
static const QNode N_F_KIN[] = {
    FOFFER("MY [SIB], [KIN]. WALKED INTO THE DREAM AND NEVER WROTE. A TRAVELLER SWORE [KINSHE] KEEPS A HOUSE AT {PLACE} NOW, {WHERE}. I'VE NEVER HAD THE NERVE TO GO AND KNOCK.", "{GIVER} HAS NEWS OF A LOST [SIB]", "WE'LL GO AND KNOCK"),
    {O_TALK, W_KIN, 0, "...{GIVER}? IT IS. LOOK AT YOU. I MEANT TO WRITE. EVERY WINTER I MEANT TO. I'M NOT COMING BACK, YOU KNOW. BUT I'M GLAD. I'M SO GLAD.", "FIND [KIN] AT {PLACE} WITH {GIVER}, {WHERE}",
           {CH("WRITE THIS TIME", NC, nullptr, D, EF(E_FGROW, G_KIN, 0), EF(E_DISP, 0, 15), NE),
            CH("COME HOME WITH US", CD(C_SPEECHCHECK, 0, 60), "'THIS IS HOME NOW. IT TOOK ME LONG ENOUGH TO FIND IT.'", D, EF(E_FGROW, G_KIN, 0), EF(E_DISP, 0, 20), EF(E_PRACTICE, SK_SPEECH, 6)), NOCH}, D, {NE, NE, NE}},
};
static const QNode N_F_WIDOW[] = {
    FOFFER("MY [SPOUSE], [KIN], IS BURIED AT {PLACE}, {WHERE}. I HAVEN'T BEEN BACK SINCE. I'D LIKE TO LEAVE SOMETHING THERE. WOULD YOU WALK THAT WAY WITH ME?", "{GIVER} WANTS TO VISIT A GRAVE", "I'LL WALK WITH YOU"),
    FDO(O_VISIT, 1, "WALK WITH {GIVER} TO [KIN]'S GRAVE AT {PLACE}, {WHERE}", 2),
    FEND("THERE. THE KIND OF FLOWER [KINSHE] PUT ON THE TABLE EVERY SPRING, BREAD OR NO BREAD. I THOUGHT IT WOULD HURT MORE. IT'S LIGHTER, MOSTLY.", "TALK TO {GIVER} AT THE GRAVE", "[KINSHE]'D BE GLAD", G_FLOWER),
};
static const QNode N_F_TOOL[] = {
    FOFFER("EVERYONE IN MY TRADE HAS ONE THING THEY'D GIVE THEIR TEETH FOR. MINE'S {TOOL}. THERE'S SAID TO BE SOME AT {PLACE}, {WHERE}, IF NOBODY'S BEATEN US TO IT.", "{GIVER} HAS A MASTERWORK IN MIND", "WE'LL GO AND LOOK"),
    FDO(O_SEARCH, 1, "FIND {TOOL} AT {PLACE} FOR {GIVER}, {WHERE}", 2),
    FEND("LOOK AT IT. LOOK. I'LL MAKE SOMETHING OF THIS THEY'LL STILL TALK ABOUT WHEN I'M GONE.", "BRING {GIVER} WHAT YOU FOUND", "MAKE IT SING", G_MASTER),
};
static const QNode N_F_HIDES[] = {
    FOFFER("THERE'S A CLOAK I'VE WANTED SINCE I WAS SMALL. THE PELT HAS TO BE TAKEN FAIR, FROM SOMETHING THAT HUNTS FOR ITS OWN LIVING. TWO OF THEM, FOR A CLOAK THAT LONG. HUNT WITH ME?", "{GIVER} WANTS A HUNTER'S CLOAK", "WE'LL HUNT"),
    FDO(O_KILL, 2, "HUNT TWO OF THE LAND'S HUNTERS WITH {GIVER} ({N}/2)", 2),
    FEND("TWO. CLEAN. I'LL SCRAPE THEM TONIGHT AND STITCH BY THE FIRE. YOU'LL SEE IT ON ME BY MORNING.", "TALK TO {GIVER} ABOUT THE PELTS", "I'LL LOOK FOR IT", G_MASTER),
};
static const QNode N_F_FIELD[] = {
    FOFFER("[HOPE]: THAT'S ALL I EVER WANTED. THERE'S A DEED TO A FIELD NOBODY'S CLAIMED, LOST AT {PLACE}, {WHERE}. IF WE FOUND IT, THE NAME ON IT COULD BE MINE.", "{GIVER} WANTS A FIELD OF THEIR OWN", "WE'LL FIND IT"),
    FDO(O_SEARCH, 1, "FIND THE DEED AT {PLACE} FOR {GIVER}, {WHERE}", 2),
    {O_TALK, W_FOLLOWER, 0, "A DEED. A NAME ON IT, AND THE NAME'S MINE. I'LL GO HOME AND DIG. COME AND EAT WITH ME WHENEVER YOU PASS. I MEAN WHENEVER.", "BRING {GIVER} THE DEED",
           {CH("GO AND DIG", NC, nullptr, D, EF(E_FGROW, G_SETTLE, 0), EF(E_DISP, 0, 20), NE), CH("STAY WITH ME A WHILE YET", NC, nullptr, 3, EF(E_DISP, 0, 5), NE, NE), NOCH}, D, {NE, NE, NE}},
    /*3*/ {O_LEVEL, W_FOLLOWER, 255, "", "{GIVER}'S FIELD IS WAITING, WHEN YOU CAN SPARE THEM", {NOCH, NOCH, NOCH}, D, {NE, NE, NE}},   // (they'll go when you tell them)
};
static const QNode N_F_DREAM[] = {
    {O_TALK, W_FOLLOWER, 0, "THE STONES. WHEN WE PASS ONE I HEAR SOMEONE SAY A NAME, AND I TURN ROUND. I THINK IT'S MINE: THE ONE I HAD BEFORE THE DREAM WASHED ME UP. READ ME TWO, WOULD YOU? SLOWLY.", "{GIVER} HEARS A NAME IN THE STONES",
           {CH("I'LL READ THEM", NC, nullptr, 1, NE, NE, NE), CH("NOT NOW", NC, nullptr, D, NE, NE, NE), NOCH}, 1, {NE, NE, NE}},
    {O_READ, W_FOLLOWER, 2, "", "READ TWO STONES FOR {GIVER} ({N}/2)", {NOCH, NOCH, NOCH}, 2, {EF(E_REVEALTARGET, 0, 0), NE, NE}},
    FDO(O_VISIT, 1, "TAKE {GIVER} TO {PLACE}, THE PLACE THE STONES NAMED, {WHERE}", 3),
    {O_TALK, W_FOLLOWER, 0, "I KNOW THIS ROAD. I KNOW THAT ROOF. SOMEONE HERE WOULD KNOW MY OLD NAME, IF I ASKED. ...I DON'T THINK I WILL. I LIKE THE ONE I HAVE.", "TALK TO {GIVER}",
           {CH("KEEP IT, THEN", NC, nullptr, D, EF(E_FGROW, G_DREAM, 0), EF(E_DISP, 0, 10), NE), CH("ASK. YOU SHOULD KNOW", NC, nullptr, D, EF(E_FGROW, G_DREAM, 0), EF(E_DISP, 0, 5), NE), NOCH}, D, {NE, NE, NE}},
};

//                         title                           faction      place       nodes
const QuestDef QUESTS[] = {
    {"THE CARTOGRAPHER'S SLEEP", FA_CIRCLE,  ST_RUIN,    sizeof N_ORRIN / sizeof N_ORRIN[0], N_ORRIN},
    {"THE KNIGHT WHO FORGOT",    FA_WARDENS, ST_STONE,   sizeof N_KNIGHT / sizeof N_KNIGHT[0], N_KNIGHT},
    {"THE MOTH CHOIR",           FA_CHOIR,   ST_NONE,    sizeof N_MOTH / sizeof N_MOTH[0], N_MOTH},
    {"THE HOLLOW COURT",         FA_WARDENS, ST_DUNGEON, sizeof N_COURT / sizeof N_COURT[0], N_COURT},
    {"QUIET {PLACE}",            FA_NONE,    ST_LAIR,    sizeof N_R_CLEAR / sizeof N_R_CLEAR[0], N_R_CLEAR},
    {"{LOST}",                   FA_NONE,    ST_RUIN,    sizeof N_R_FETCH / sizeof N_R_FETCH[0], N_R_FETCH},
    {"A PARCEL FOR {KIN}",       FA_WAYFOLK, ST_VILLAGE, sizeof N_R_DELIVER / sizeof N_R_DELIVER[0], N_R_DELIVER},
    {"NEWS OF {KIN}",            FA_NONE,    ST_VILLAGE, sizeof N_R_KIN / sizeof N_R_KIN[0], N_R_KIN},
    {"SUPPER FOR {GIVER}",       FA_NONE,    ST_NONE,    sizeof N_R_SUPPER / sizeof N_R_SUPPER[0], N_R_SUPPER},
    {"THE LAMP-FEAST",           FA_NONE,    ST_NONE,    sizeof N_R_GLOW / sizeof N_R_GLOW[0], N_R_GLOW},
    {"THE WARDENS' BOUNTY",      FA_WARDENS, ST_NONE,    sizeof N_R_BOUNTY / sizeof N_R_BOUNTY[0], N_R_BOUNTY},
    {"BAD BLOOD AT {PLACE}",       FA_NONE,  ST_VILLAGE, sizeof N_R_FEUD / sizeof N_R_FEUD[0], N_R_FEUD},
    {"A LETTER IN THE SKY",      FA_CHOIR,   ST_NONE,    sizeof N_R_SKY / sizeof N_R_SKY[0], N_R_SKY},
    {"THE DEER OF {HOME}",       FA_NONE,    ST_NONE,    sizeof N_R_DEER / sizeof N_R_DEER[0], N_R_DEER},
    {"THE FACE OF {PLACE}",      FA_NONE,    ST_FARM,    sizeof N_R_FACE / sizeof N_R_FACE[0], N_R_FACE},
#define FQ(t, k, n) {t, FA_NONE, k, sizeof n / sizeof n[0], n}
    FQ("{GIVER}'S WEST",           ST_NONE,    N_F_WEST),
    FQ("{GIVER}'S LETTERS",        ST_RUIN,    N_F_LETTERS),
    FQ("THE PALE STAG",            ST_STONE,   N_F_STAG),
    FQ("WHAT {GIVER} FEARS",       ST_LAIR,    N_F_FEARPLACE),
    FQ("STANDING WITH {GIVER}",    ST_NONE,    N_F_FEARKILL),
    FQ("[KIN]",                    ST_VILLAGE, N_F_KIN),
    FQ("A FLOWER FOR [KIN]",       ST_SHRINE,  N_F_WIDOW),
    FQ("{GIVER}'S MASTERWORK",     ST_RUIN,    N_F_TOOL),
    FQ("{GIVER}'S CLOAK",          ST_NONE,    N_F_HIDES),
    FQ("A FIELD FOR {GIVER}",      ST_RUIN,    N_F_FIELD),
    FQ("WHO {GIVER} WAS",          ST_VILLAGE, N_F_DREAM),
#undef FQ
};
static_assert(sizeof QUESTS / sizeof QUESTS[0] == QD_N, "a def for every QD_*");
const int QUEST_N = sizeof QUESTS / sizeof QUESTS[0];
static const uint8_t WANT_DEF[WT_N] = {QD_R_SUPPER, QD_R_GLOW, QD_R_KIN, QD_R_FETCH, QD_R_CLEAR, QD_R_DELIVER, QD_R_SKY, QD_R_DEER, QD_R_FACE, QD_R_FEUD, QD_R_BOUNTY};

// a person asking, in their own voice: [want][temperament: warm / gruff / anxious / merry]
static const char* const WANT_TEXT[WT_N][4] = {
    {"MY POT'S EMPTY AND MY HEARTH'S GONE SULKY. TWO FISH, ANY WATER, AND {REWARD} GLIMMER IS YOURS.", "TWO FISH. ANY WATER. {REWARD} GLIMMER. DON'T DAWDLE.",
     "I'VE NOTHING FOR SUPPER AND THE CHILDREN ASK. COULD YOU... TWO FISH? I'LL PAY {REWARD}.", "TWO FISH AND I'LL COOK FOR THREE! {REWARD} GLIMMER, AND A SEAT AT MY TABLE."},
    {"THE LAMP-FEAST IS SOON AND WE'VE NOT ONE GLOWBUG. CATCH ME THREE? {REWARD} GLIMMER.", "THREE GLOWBUGS. FOR THE FEAST. {REWARD}.",
     "IF THE LAMPS ARE DARK AT THE FEAST IT'S BAD LUCK ALL YEAR. THREE GLOWBUGS? PLEASE?", "NO FEAST WITHOUT GLOWBUGS! THREE OF 'EM, {REWARD} GLIMMER, AND I'LL SAVE YOU A DANCE."},
    {"MY {KINREL} {KIN} LIVES AT {PLACE}, {WHERE}. NOT A WORD IN MONTHS. WOULD YOU SEE THEY'RE WELL?", "{KIN}. {PLACE}. {WHERE}. FIND OUT IF THEY'RE ALIVE. I'LL PAY.",
     "{KIN} HASN'T WRITTEN AND THE ROADS AREN'T SAFE. I KEEP DREAMING SOMETHING'S WRONG. {PLACE}, {WHERE}...", "GO AND KICK {KIN} FOR ME, WOULD YOU? AT {PLACE}, {WHERE}. LAZY THING NEVER WRITES."},
    {"I LOST {LOST} AT {PLACE}, {WHERE}. IT MEANS MORE THAN IT'S WORTH. {REWARD} GLIMMER IF YOU BRING IT BACK.", "{LOST}. AT {PLACE}, {WHERE}. BRING IT BACK. {REWARD}.",
     "{LOST}... I DROPPED IT RUNNING FROM {PLACE}. I CAN'T GO BACK THERE. I CAN'T.", "I LEFT {LOST} AT {PLACE} - DON'T ASK WHY I WAS THERE. {REWARD} TO FETCH IT?"},
    {"SOMETHING CAME OUT OF {PLACE}, {WHERE}, AND TOOK OUR GEESE. {KEEPER}, THEY CALL IT. MAKE IT QUIET AND I'LL PAY {REWARD}.", "{PLACE}. {WHERE}. CLEAR IT OUT. {REWARD}.",
     "THERE'S A THING AT {PLACE}. {KEEPER}. WE HEAR IT AT NIGHT. PLEASE.", "{KEEPER} OF {PLACE} HAS HAD OUR SHEEP. GO AND HAVE A WORD, EH? {REWARD} GLIMMER."},
    {"CARRY THIS PARCEL TO {KIN} AT {PLACE}, {WHERE}? THEY'LL PAY YOU AT THE OTHER END.", "PARCEL. {KIN}, AT {PLACE}. {WHERE}. THEY PAY.",
     "THIS MUST GET TO {KIN} AT {PLACE}. DON'T OPEN IT. PLEASE DON'T OPEN IT.", "A LITTLE SOMETHING FOR {KIN} AT {PLACE}, {WHERE}! THEY'LL PAY YOU, AND KISS YOU, PROBABLY."},
    {"MY MOTHER SAID THE SKY WRITES LETTERS. NEXT TIME IT BURNS OR BENDS, WATCH, AND TELL ME. {REWARD} GLIMMER.", "WATCH THE SKY. TELL ME WHAT IT DOES. {REWARD}.",
     "THE SKY'S BEEN WRONG LATELY. I DAREN'T LOOK. WILL YOU LOOK FOR ME?", "I COLLECT SKIES! RIBBONS, BOWS, FALLING STARS. CATCH ME ONE, I'LL PAY {REWARD}."},
    {"THE DEER USED TO EAT FROM MY HAND. NOW THEY BOLT. SIT WITH ONE TILL IT COMES TO YOU, AND TELL ME IT CAN STILL BE DONE.", "DEER. GET ONE TO TRUST YOU. PROVE IT CAN BE DONE.",
     "THE DEER RUN FROM ME NOW. WHAT DID I DO? COULD YOU TRY?", "BET YOU CAN'T GET A DEER TO SIT WITH YOU. {REWARD} SAYS YOU CAN'T!"},
    {"I WAS BORN AT {PLACE}, {WHERE}, AND I'VE FORGOTTEN ITS FACE. SKETCH IT FOR ME? {REWARD} GLIMMER.", "SKETCH {PLACE}. {WHERE}. {REWARD}.",
     "I CAN'T REMEMBER WHAT {PLACE} LOOKS LIKE AND IT FRIGHTENS ME. WILL YOU DRAW IT?", "DRAW ME {PLACE}! I WANT IT OVER MY BED. {REWARD} GLIMMER."},
    {"THE {KIN} AND {RIVAL} HOUSES HAVEN'T SPOKEN IN A YEAR. IT'S POISONING US. TALK SENSE INTO {RIVAL} AT {PLACE}?", "{RIVAL} AT {PLACE}. MAKE THEM SEE SENSE. {REWARD}.",
     "IF THE FEUD GOES ON SOMEONE WILL GET HURT. {RIVAL}, AT {PLACE}. PLEASE TALK TO THEM.", "SOMEONE HAS TO MAKE {RIVAL} LAUGH AGAIN. YOU'VE A FUNNY FACE. {PLACE}, {WHERE}."},
    {"HOLLOWS ON THE ROADS AT NIGHT. FELL THREE AND THE WARDENS PAY {REWARD}.", "THREE HOLLOWS. OR WOLVES. ANYTHING THAT HUNTS THE ROADS. {REWARD}.",
     "WE LOST A CARTER LAST WEEK. FELL THREE OF THEM, WHATEVER THEY ARE. {REWARD}.", "BOUNTY'S OPEN! THREE OF THE NIGHT'S UGLY THINGS, {REWARD} GLIMMER. GOOD HUNTING!"},
};
static const char* const LORE[] = {
    "REALLY? I'M A MAN WHO TRADED A GREAT DEAL FOR A TOWER THAT DOESN'T MOVE, IN A WORLD THAT DOES. ASK ME AGAIN WHEN YOU'VE WOKEN IN A HUNDRED WORLDS.",
    "THE CHOIR IS EVERY MOTH THAT EVER FLEW AT A LAMP AND MISSED. THEY SING THE DREAM TO SLEEP. IF THEY STOP, SOMETHING ELSE WILL SING IT.",
    "SHE PRODUCES A FADED BILL OF SALE. IT'S REAL. {GIVER} BOUGHT IT FAIR. SHE PUTS IT AWAY, ASHAMED, AND GOES.",
    "IT'S A LOCK OF HAIR AND A PRESSED FLOWER. THEY TURN AWAY FROM YOU TO READ THE NOTE.",
};

// ================================================================================================ runtime
static QuestRun s_offer;                 // an offer on the table (not yet in your journal)
static int s_talkRun = -1;               // which run the open dialogue belongs to (-2: the offer)
static uint8_t s_talkNode = 0;
enum : uint8_t { TA_BYE, TA_QCHOICE, TA_WORK, TA_RUMOUR, TA_TRADE, TA_FERRY_HOME, TA_FERRY_TOWER, TA_PAY, TA_BLUFF, TA_DRAW, TA_BLESS, TA_LORE_BACK, TA_ABOUT, TA_GOSSIP, TA_TOPICS, TA_FOL_HOW, TA_FOL_PART, TA_FERRY_ACROSS,
                 TA_FOL_THREAD, TA_FOL_TEND, TA_FOL_SETTLE };

static void knightName(char* out, int n, int parts) {
    static const char A[6][4] = {"AL", "BER", "COR", "DUN", "ED", "GAR"};
    static const char B[6][5] = {"DRIC", "WIN", "MUND", "STAN", "RIC", "WALD"};
    static const char C[6][5] = {"MOOR", "FELL", "MERE", "ASH", "HOLT", "BRAY"};
    uint32_t h = 0x6A11u * 2654435761u;                      // the knight's name is the same in every world
    snprintf(out, n, "%s%s OF THE %s", parts > 0 ? A[h % 6u] : "?", parts > 1 ? B[(h >> 4) % 6u] : "...", parts > 2 ? C[(h >> 8) % 6u] : "...");
}
static int bitsSet(uint8_t b) { int n = 0; while (b) { n += b & 1; b >>= 1; } return n; }

static const QNode& nodeOf(const QuestRun& q) { const QuestDef& d = QUESTS[q.def]; return d.nodes[q.node < d.nNodes ? q.node : 0]; }

// tokens: {GIVER} {PLACE} {WHERE} {KEEPER} {LOST} {KIN} {KINREL} {RIVAL} {N} {REWARD} {NAME} {TITLE} {WANT} {HOME}
static void expand(const char* tpl, const QuestRun* q, char* out, int n) {
    int o = 0;
    Hooks hk;
    bool hooks = false;
    for (const char* p = tpl; p && *p && o < n - 1;) {
        if (*p != '{') { out[o++] = *p++; continue; }
        const char* e = strchr(p, '}');
        if (!e) { out[o++] = *p++; continue; }
        char key[12]; int kl = (int)(e - p - 1); if (kl > 11) kl = 11;
        memcpy(key, p + 1, (size_t)kl); key[kl] = 0;
        char val[200]; val[0] = 0;
        if (q && !hooks && (q->placeSeed || q->giver)) { hk = hooksFor(q->placeSeed, q->placeKind); hooks = true; }
        if (!strcmp(key, "GIVER")) snprintf(val, sizeof val, "%s", q ? q->giverName : "");
        else if (!strcmp(key, "PLACE")) snprintf(val, sizeof val, "%s", q && q->place[0] ? q->place : "A PLACE YET TO BE FOUND");   // (it's looked for as you go)
        else if (!strcmp(key, "WHERE") && q && q->tx == 0x7fff) { while (o > 0 && (out[o - 1] == ' ' || out[o - 1] == ',')) o--; }   // (no ", " dangling)
        else if (!strcmp(key, "WHERE") && q && q->tx != 0x7fff) { char pc[24]; pacesText(pc, sizeof pc, distTo(q->tx, q->ty)); snprintf(val, sizeof val, "%s, %s", bearingWord(q->tx - L->s.px, q->ty - L->s.py), pc); }
        else if (!strcmp(key, "KEEPER") && hooks) snprintf(val, sizeof val, "%s", hk.keeper);
        else if (!strcmp(key, "LOST") && hooks) snprintf(val, sizeof val, "%s", hk.lost);
        else if (!strcmp(key, "KIN") && hooks) snprintf(val, sizeof val, "%s", hk.kinName);
        else if (!strcmp(key, "RIVAL") && hooks) snprintf(val, sizeof val, "%s", hk.rival);
        else if (!strcmp(key, "KINREL") && q) { static const char R[4][8] = {"SISTER", "BROTHER", "COUSIN", "SON"}; snprintf(val, sizeof val, "%s", R[q->seed % 4u]); }
        else if (!strcmp(key, "N") && q) snprintf(val, sizeof val, "%d", q->have);
        else if (!strcmp(key, "REWARD") && q) snprintf(val, sizeof val, "%d", q->reward);
        else if (!strcmp(key, "NAME")) knightName(val, sizeof val, q && q->def == QD_KNIGHT && q->node < 2 ? bitsSet(L->s.nameBits) : 3);
        else if (!strcmp(key, "TITLE")) title(val, sizeof val);
        else if (!strcmp(key, "TOOL") && q) {                            // what their trade would give its teeth for
            static const char TOOL[RO_N][26] = {"A GOOD SCYTHE-BLADE", "A DRESSING-HAMMER", "DEEP IRON", "MY [PARENT]'S RECIPES", "AN OLD WARDEN'S BLADE", "A SILVER CHAIN",
                                                "A PELT", "A SILVER SEAM", "A BOOK NOBODY'S COPIED", "THE OLD TRADE-LEDGER", "SAFFRON THREAD", "THE OLD CHARTER", "A LOCK NOBODY CAN PICK"};
            snprintf(val, sizeof val, "%s", TOOL[q->giverRole % RO_N]);
        }
        else if (!strcmp(key, "HOME") && q) { char nm[22]; siteName(ST_VILLAGE, q->seed ^ 0x40Eu, nm, sizeof nm); snprintf(val, sizeof val, "%s", nm); }
        else if (!strcmp(key, "WANT") && q) {
            int temper = (q->flags >> 5) & 3;
            char tmp[220];
            expand(WANT_TEXT[q->pad < WT_N ? q->pad : 0][temper], q, tmp, sizeof tmp);
            snprintf(val, sizeof val, "%s", tmp);
        }
        for (char* v = val; *v && o < n - 1; v++) out[o++] = *v;
        p = e + 1;
    }
    out[o] = 0;
    if (q && q->def >= QD_F_WEST && strchr(out, '[')) {               // a companion's story: in their own terms (their kin, their fear)
        Person fp;
        if (followerPerson(fp) && fp.id == q->giver) { static char t[260]; loreExpand(out, fp, t, sizeof t); snprintf(out, n, "%s", t); }
    }
}

const char* questTitle(const QuestRun& q) { static char t[40]; expand(QUESTS[q.def].title, &q, t, sizeof t); return t; }
void questLine(const QuestRun& q, char* out, int n) { expand(nodeOf(q).journal, &q, out, n); if (!out[0]) snprintf(out, n, "%s", questTitle(q)); }

static int runOfDef(uint8_t def) { for (int i = 0; i < MAX_QUESTS; i++) if (L->s.quests[i].def == def && (L->s.quests[i].flags & QF_ACTIVE)) return i; return -1; }
static int runFromGiver(uint32_t person) { for (int i = 0; i < MAX_QUESTS; i++) if ((L->s.quests[i].flags & QF_ACTIVE) && L->s.quests[i].giver == person && person) return i; return -1; }
static int threadIdx(uint8_t def) { return def <= QD_COURT ? def : -1; }

static int addRun(const QuestRun& q) {
    for (int i = 0; i < MAX_QUESTS; i++) {
        if (L->s.quests[i].flags & QF_ACTIVE) continue;
        L->s.quests[i] = q;
        L->s.quests[i].flags |= QF_ACTIVE;
        int t = threadIdx(q.def);
        if (t >= 0) L->s.thread[t] = 1;
        note("NEW DEED: %.40s", questTitle(L->s.quests[i]));
        dirty();
        return i;
    }
    note("YOUR JOURNAL HAS NO ROOM FOR MORE");
    return -1;
}
static void endRun(int i, bool done) {
    QuestRun& q = L->s.quests[i];
    int t = threadIdx(q.def);
    if (t >= 0) L->s.thread[t] = done ? 255 : 0;
    if (done) note("DONE: %.44s", questTitle(q));
    // anyone who was only here for this quest goes
    for (int k = 0; k < MAX_ACTORS; k++) if (L->actors[k].on && L->actors[k].quest == i + 1) { L->actors[k].quest = 0; if (!L->actors[k].hostile) L->actors[k].deathT = 0.001f; }
    if (L->s.track == i + 1) L->s.track = 0;                // (the compass goes back to your first deed, not to whatever takes this slot next)
    memset(&q, 0, sizeof q);
    dirty();
}

// a companion parts from you: their own story waits for another time (the deeds others gave stay yours)
void questsDropGiver(uint32_t person) {
    if (!person) return;
    for (int i = 0; i < MAX_QUESTS; i++) {
        QuestRun& q = L->s.quests[i];
        if ((q.flags & QF_ACTIVE) && q.def >= QD_F_WEST && q.giver == person) endRun(i, false);
    }
}

static Site s_offerSite;                 // the offer's place: marked on your map only if you take the work
static bool resolveTarget(QuestRun& q, bool mark = true) {
    if (q.tx != 0x7fff && q.place[0]) return true;
    uint8_t kind = q.placeKind ? q.placeKind : QUESTS[q.def].placeKind;
    if (kind == ST_NONE) return false;
    Site st;
    bool got = findSite(kind, kind == ST_VILLAGE || kind == ST_TOWN ? 70.f : 60.f, 320.f, q.seed, st) ||
               findSite(kind, 30.f, 520.f, q.seed ^ 1u, st) ||
               findSite(kind, 30.f, 1600.f, q.seed ^ 2u, st);             // (rare places are far: look further before giving up)
    if (!got && q.def == QD_COURT)                                       // their door: any way down will do
        got = findSite(ST_CAVE, 30.f, 1600.f, q.seed ^ 3u, st) || findSite(ST_MINE, 30.f, 1600.f, q.seed ^ 4u, st);
    if (!got) return false;
    q.tx = (int16_t)st.x; q.ty = (int16_t)st.y; q.placeKind = st.kind; q.placeSeed = st.seed;
    snprintf(q.place, sizeof q.place, "%s", st.name);
    if (mark) knowPlace(st, KN_QUEST, 0.f);                // they told you exactly where: it's on your map
    else s_offerSite = st;
    return true;
}

static int speechScore(const QuestRun* q) {
    int disp = 0;
    if (q && q->giver) { PersonMem* m = personMemById(q->giver); if (m) disp = m->disp; }
    return skillLv(SK_SPEECH) + attr(AT_PER) / 2 + disp / 2 + (int)(luck() * 40.f) + mastery(SK_SPEECH) * 5 + companionTongue();   // (a silver tongue beside you)
}
static bool condOK(const QuestRun& q, const QCond& c) {
    switch (c.type) {
        case C_NONE: return true;
        case C_SKILL: return skillLv(c.arg) >= c.value;
        case C_ATTR: return attr(c.arg) >= c.value;
        case C_GLIMMER: return (int)L->s.glimmer >= c.value;
        case C_REP: return rep(c.arg) >= c.value;
        case C_FLAG: return sflag(L->s, c.arg);
        case C_NOFLAG: return !sflag(L->s, c.arg);
        case C_LEVEL: return level() >= c.value;
        case C_SPEECHCHECK: return speechScore(&q) >= c.value;
        case C_HAS: return (q.flags & QF_ITEM) != 0;
        case C_COMP: return q.comp == c.arg;
        default: return true;
    }
}
static bool choiceVisible(const QuestRun& q, const QChoice& ch) {
    if (!ch.label) return false;
    // choices tied to a complication or a story flag only appear when they apply; skill and purse checks always show
    return (ch.cond.type != C_COMP && ch.cond.type != C_FLAG && ch.cond.type != C_NOFLAG) || condOK(q, ch.cond);
}

static void sayText(const char* speaker, const char* text);
static void applyEff(int ri, QuestRun& q, const QEff& e, int talker) {
    PersonMem* gm = q.giver ? personMemById(q.giver) : nullptr;
    switch (e.type) {
        case E_GLIMMER: gainGlimmer(e.value, nullptr); break;
        case E_PAYQ: {
            int pay = q.reward * e.value / 100;
            if (mastery(SK_SPEECH) >= 3) pay = pay * 6 / 5;
            gainGlimmer(pay, nullptr);
            practice(SK_SPEECH, 2.f);
            uint8_t f = QUESTS[q.def].faction;
            repChange(f ? f : (gm ? gm->faction : FA_NONE), 5);
            break;
        }
        case E_ITEM: giveItem(e.arg); break;
        case E_TAKEITEM: q.flags &= (uint8_t)~QF_ITEM; break;
        case E_REP: repChange(e.arg ? e.arg : (gm ? gm->faction : FA_NONE), e.value); break;
        case E_FLAG: L->s.sflags |= 1u << e.arg; dirty(); break;
        case E_DISP: if (gm) { int d = gm->disp + e.value; gm->disp = (int8_t)(d < -100 ? -100 : d > 100 ? 100 : d); } break;
        case E_HELPED: if (gm) { gm->flags |= PM_HELPED; int d = gm->disp + 15; gm->disp = (int8_t)(d > 100 ? 100 : d); } if (!(L->s.fol.on && q.giver == L->s.fol.person)) companionOpinion(OP_HELPED); break;
        case E_WRONGED: if (gm) { gm->flags |= PM_WRONGED; int d = gm->disp - 30; gm->disp = (int8_t)(d < -100 ? -100 : d); } companionOpinion(OP_WRONGED); break;
        case E_FGROW: companionGrow((uint8_t)e.arg); break;
        case E_REVEAL: { char nm[22]; if (rumourOfKind(e.arg, 330.f, q.seed, nm, sizeof nm)) note("MARKED: %s", nm); break; }
        case E_REVEALTARGET: if (resolveTarget(q)) note("ON YOUR MAP: %s", q.place); break;
        case E_SPELL: learnSpell(e.arg); break;
        case E_PRACTICE: practice(e.arg, e.value); break;
        case E_HEAL: healPlayer(e.value); break;
        case E_TAKEGLIM: spendGlimmer(e.value); break;
        case E_SPARE:                                         // the quest's people (and the place's) stand down and go
            for (int k = 0; k < MAX_ACTORS; k++) {
                Actor& a = L->actors[k];
                if (!a.on) continue;
                bool atSite = q.tx != 0x7fff && fabsf(a.homeX - q.tx) < 16.f && fabsf(a.homeY - q.ty) < 16.f;
                if (a.quest == ri + 1 || (atSite && kindOf(a).foe)) { a.hostile = false; a.aggro = false; a.deathT = 0.001f; if (L->combat == k) L->combat = -1; }
            }
            if (q.tx != 0x7fff) for (int k = 0; k < L->nNear; k++) if (fabsf(L->near[k].x - q.tx) < 2.f && fabsf(L->near[k].y - q.ty) < 2.f) setSiteFlags(k, KN_CLEARED);
            companionOpinion(OP_SPARE);
            break;
        case E_FIGHT:
            for (int k = 0; k < MAX_ACTORS; k++) {
                Actor& a = L->actors[k];
                if (!a.on) continue;
                bool atSite = q.tx != 0x7fff && fabsf(a.homeX - q.tx) < 16.f && fabsf(a.homeY - q.ty) < 16.f;
                if (a.quest == ri + 1 || k == talker || (atSite && kindOf(a).foe)) { a.hostile = true; a.aggro = true; }
            }
            if (talker >= 0) { L->combat = talker; L->target = talker; if (L->actors[talker].kind == AK_KNIGHT) L->s.sflags |= 1u << SF_KNIGHT_DUEL; }
            break;
        case E_START: break;
        case E_TOWERDREAM: {
            Dream& d = L->dream;
            memset(&d, 0, sizeof d);
            d.kind = 2;
            snprintf(d.line1, sizeof d.line1, "BENEATH THE DREAM THERE IS ANOTHER");
            snprintf(d.line2, sizeof d.line2, "WHAT SHOULD THE WORLDS BECOME?");
            L->ui = UI_DREAM;
            sfxMoment(MOMENT_AURORA);
            hx::swell();
            break;
        }
        case E_LORE: { char t[240]; expand(LORE[e.arg < 4 ? e.arg : 0], &q, t, sizeof t); sayText(L->talk.speaker, t); break; }
        default: break;
    }
}

static void completeNode(int i) {
    QuestRun& q = L->s.quests[i];
    const QNode& n = nodeOf(q);
    for (int k = 0; k < 3; k++) applyEff(i, q, n.eff[k], -1);
    if (!(q.flags & QF_ACTIVE)) return;
    if (n.next == Q_DONE) { endRun(i, true); rpgSave(); return; }
    q.node = n.next; q.have = 0;
    char ln[96]; questLine(q, ln, sizeof ln);
    note("%.32s", ln);
    hx::fishTick(0.4f);
    dirty();
}

// ================================================================================================ events
// what a companion's fear is, as a foe killed (tag: kind | species << 8)
static int fearKillCount(uint8_t fc, uint32_t tag) {
    const uint8_t k = (uint8_t)(tag & 0xFFu); const int sp = (int)(tag >> 8);
    switch (fc) {
        case FC_HOLLOW: return k == AK_HOLLOW || k == AK_MOTHWRAITH;
        case FC_WOLF: return k == AK_THORNWOLF || (k == AK_BEAST && speciesForm(sp) == 5);
        case FC_MIRE: return k == AK_MIREKNIGHT ? 3 : 0;                     // (one of those is worth the three)
        case FC_CROW: return k == AK_BEAST && speciesNiche(sp) == 3;
        default: return 0;
    }
}
void questEvent(uint8_t obj, int amount, float x, float y, uint32_t tag) {
    companionEvent(obj, tag);
    if (obj == O_READ) {                                      // the knight's name is in the stones too
        int kr = runOfDef(QD_KNIGHT);
        if (kr >= 0 && L->s.quests[kr].node == 1) {
            for (int b = 0; b < 3; b++) if (!(L->s.nameBits & (1u << b))) { L->s.nameBits |= (uint8_t)(1u << b); break; }
            char nm[40]; knightName(nm, sizeof nm, bitsSet(L->s.nameBits));
            note("A NAME IN THE STONE: %s", nm);
        }
    }
    for (int i = 0; i < MAX_QUESTS; i++) {
        QuestRun& q = L->s.quests[i];
        if (!(q.flags & QF_ACTIVE)) continue;
        const QNode& n = nodeOf(q);
        if (n.obj != obj) continue;
        bool hit = false;
        switch (obj) {
            case O_FISH: case O_BUG: case O_NIGHTBUG: case O_PET: case O_WITNESS: case O_READ: hit = true; break;
            case O_KILL:
                if (q.def == QD_COURT) hit = tag == AK_HOLLOW || tag == AK_MOTHWRAITH;
                else if (q.def == QD_F_FEARKILL) { const int c = fearKillCount(q.pad, tag); hit = c > 0; if (hit) amount = c; }
                else if (q.def == QD_F_HIDES) { const uint8_t k = (uint8_t)(tag & 0xFFu); const int sp = (int)(tag >> 8); hit = k == AK_THORNWOLF || (k == AK_BEAST && (speciesNiche(sp) == 1 || speciesNiche(sp) == 5)); }
                else hit = true;
                break;
            case O_VISIT: case O_CLEAR: case O_SEARCH: case O_SKETCH:
                hit = q.tx != 0x7fff && fabsf(x - q.tx) < 30.f && fabsf(y - q.ty) < 30.f;
                if (obj == O_VISIT && q.def == QD_F_STAG && !isNight()) hit = false;   // (the stag comes after dark)
                break;
            case O_SLEEP_TOWER: hit = true; break;
            default: break;
        }
        if (!hit) continue;
        if (obj == O_SEARCH && q.def >= QD_F_WEST) { q.flags |= QF_ITEM; static const char* const WHAT[3] = {"A PRIMER, SWOLLEN WITH DAMP", "IT, WRAPPED IN OILCLOTH", "A DEED, THE SEAL STILL WHOLE"};
                                                     note("YOU FIND %s", WHAT[q.def == QD_F_LETTERS ? 0 : q.def == QD_F_FIELD ? 2 : 1]); }
        else if (obj == O_SEARCH) { q.flags |= QF_ITEM; Hooks hk = hooksFor(q.placeSeed, q.placeKind); note("YOU FIND %s", hk.lost); if (q.comp == CP_CURSED) note("IT IS COLD TO THE TOUCH"); }
        q.have = (uint8_t)(q.have + (amount > 0 ? amount : 1));
        int need = n.count ? n.count : 1;
        if (q.have >= need) { q.have = (uint8_t)need; completeNode(i); }
        else dirty();
    }
}

void storyOnRead(const Site& st) { (void)st; questEvent(O_READ, 1, st.x, st.y, st.seed); }
void storyOnWitness(uint8_t moment) { (void)moment; }
void storyOnSleep(const Site* st) {
    if (st && st->kind == ST_TOWER) {
        int r = runOfDef(QD_ORRIN);
        if (r >= 0 && L->s.quests[r].node == 10) questEvent(O_SLEEP_TOWER, 1, st->x, st->y, 0);
    }
}

// a fall: the people who asked you things are a world away now; the authored threads come with you
void questsOnFall() {
    for (int i = 0; i < MAX_QUESTS; i++) {
        QuestRun& q = L->s.quests[i];
        if (!(q.flags & QF_ACTIVE)) continue;
        if (q.def >= QD_R_CLEAR) { if (L->s.track == i + 1) L->s.track = 0; memset(&q, 0, sizeof q); continue; }
        if (q.tx != 0x7fff && knownAt(q.tx, q.ty, 4.f) < 0) { q.tx = q.ty = 0x7fff; q.place[0] = 0; }   // re-found in the new world when needed
    }
    dirty();
}

// ================================================================================================ the radiant generator
#ifdef HOST
int g_forceWant = -1, g_forceComp = -1;                                // (host tests: compose this want, with this complication)
#endif
static bool composeOffer(const Actor& a, QuestRun& q) {
    Person p;
    memset(&p, 0, sizeof p);
    if (a.person) {
        const Site* home = a.site >= 0 && a.site < L->nNear ? &L->near[a.site] : nullptr;
        if (!home) return false;
        int slot = 0;
        for (int k = 0; k < 8; k++) { Person t = personAt(home->seed, home->kind, home->x, home->y, k); if (t.id == a.person) { p = t; slot = k; break; } }
        (void)slot;
        if (!p.id) return false;
    } else return false;
    memset(&q, 0, sizeof q);
#ifdef HOST
    if (g_forceWant >= 0) p.want = (uint8_t)g_forceWant;               // (the quest audit: every kind of want)
#endif
    q.def = WANT_DEF[p.want];
    q.pad = p.want;
    q.giver = p.id; q.giverRole = p.role;
    snprintf(q.giverName, sizeof q.giverName, "%s", p.name);
    q.gx = (int16_t)a.homeX; q.gy = (int16_t)a.homeY;
    q.tx = q.ty = 0x7fff;
    q.seed = h32(p.id, L->s.nights + L->s.worlds * 131u);
    int temper = (p.traits & TR_GRUFF) ? 1 : (p.traits & TR_ANXIOUS) ? 2 : (p.traits & TR_MERRY) ? 3 : 0;
    q.flags = (uint8_t)(temper << 5);
    uint32_t h = q.seed;
    // the reward: the work, the danger, the giver's means and nature
    static const uint8_t BASE[QD_N] = {0, 0, 0, 0, 30, 24, 14, 12, 10, 10, 26, 18, 12, 10, 12};
    int rw = BASE[q.def] + level() * 4 + (int)(h % 8u);
    if (p.traits & TR_GREEDY) rw = rw * 3 / 4;
    if (p.role == RO_MERCHANT || p.role == RO_INNKEEPER || p.role == RO_ELDER) rw = rw * 5 / 4;
    q.reward = (uint16_t)rw;
    // the place it's about
    uint8_t kind = QUESTS[q.def].placeKind;
    if (q.def == QD_R_CLEAR) kind = (h >> 3) & 1u ? ST_LAIR : ST_RUIN;
    if (q.def == QD_R_FETCH) { static const uint8_t K[3] = {ST_RUIN, ST_CAVE, ST_MINE}; kind = K[(h >> 4) % 3u]; }
    if (q.def == QD_R_DELIVER || q.def == QD_R_KIN || q.def == QD_R_FEUD) kind = (h >> 6) % 3u == 0 ? ST_TOWN : ST_VILLAGE;
    if (q.def == QD_R_FACE) { static const uint8_t K[4] = {ST_FARM, ST_VILLAGE, ST_SHRINE, ST_STONE}; kind = K[(h >> 7) % 4u]; }
    q.placeKind = kind;
    if (kind != ST_NONE && !resolveTarget(q, false)) return false;   // (found, not marked: an offer you decline leaves no mark)
    // the complication
    switch (q.def) {
        case QD_R_CLEAR: q.comp = kind == ST_RUIN && (h >> 9) % 3u == 0 ? CP_PLEAD : (h >> 9) % 4u == 1 ? CP_AMBUSH : CP_NONE; break;
        case QD_R_FETCH: q.comp = (h >> 9) % 3u == 0 ? CP_CLAIMANT : (h >> 9) % 3u == 1 ? CP_CURSED : CP_NONE; break;
        case QD_R_DELIVER: q.comp = (h >> 9) % 3u == 0 ? CP_AMBUSH : CP_NONE; break;
        case QD_R_KIN: q.comp = (h >> 9) % 3u == 0 ? CP_PLEAD : CP_NONE; break;
        default: q.comp = (p.traits & TR_GREEDY) && ((h >> 9) & 1u) ? CP_HAGGLE : CP_NONE; break;
    }
#ifdef HOST
    if (g_forceComp >= 0) q.comp = (uint8_t)g_forceComp;               // (the quest audit: every complication)
#endif
    return true;
}

// ================================================================================================ a companion's story
// The beat companionThreadKind picked, made real in this world: where it happens, what they fear as a foe, their kin.
static bool composeThread(uint8_t def, QuestRun& q) {
    Person p;
    if (!followerPerson(p)) return false;
    const Save::Growth* g = growthOf(p.id, false);
    memset(&q, 0, sizeof q);
    q.def = def; q.giver = p.id; q.giverRole = p.role;
    snprintf(q.giverName, sizeof q.giverName, "%s", p.name);
    q.gx = p.homeX; q.gy = p.homeY;
    q.tx = q.ty = 0x7fff;
    q.seed = h32(p.id ^ 0xF011u, (g ? g->beat : 0) * 977u + L->s.worlds);
    q.flags = (uint8_t)((((p.traits & TR_GRUFF) ? 1 : (p.traits & TR_ANXIOUS) ? 2 : (p.traits & TR_MERRY) ? 3 : 0)) << 5);
    uint8_t kind = QUESTS[def].placeKind;
    switch (def) {
        case QD_F_WEST: {                                                // somewhere out west, as far as is sensible
            Site st;
            if (!findSiteToward(-1.f, 0.f, 180.f, 650.f, q.seed, st) && !findSiteToward(-1.f, 0.f, 90.f, 900.f, q.seed ^ 1u, st)) return false;
            q.tx = (int16_t)st.x; q.ty = (int16_t)st.y; q.placeKind = st.kind; q.placeSeed = st.seed;
            snprintf(q.place, sizeof q.place, "%s", st.name);
            s_offerSite = st;
            return true;
        }
        case QD_F_FEARPLACE:
            if (p.fear == 2) kind = (q.seed & 1u) ? ST_CAVE : ST_MINE;    // the dark under the hills
            break;
        case QD_F_FEARKILL:
            q.pad = p.fear == 0 ? FC_HOLLOW : p.fear == 3 ? FC_WOLF : p.fear == 7 ? FC_MIRE : FC_CROW;   // (pad: what counts; comp stays clear of complications)
            return true;
        case QD_F_TOOL: if (p.role == RO_SMITH || p.role == RO_MINER) kind = ST_MINE; break;
        case QD_F_DREAM: q.placeKind = ST_VILLAGE; return true;          // (the stones name it, later)
        case QD_F_HIDES: return true;
        default: break;
    }
    q.placeKind = kind;
    if (kind != ST_NONE && !resolveTarget(q, false)) {                   // (a cave or a mine may be scarce: any way down will do)
        if (def != QD_F_FEARPLACE || p.fear != 2) return false;
        q.placeKind = kind == ST_CAVE ? ST_MINE : ST_CAVE;
        if (!resolveTarget(q, false)) return false;
    }
    if (def == QD_F_FEARPLACE && p.fear == 11) q.placeSeed = p.homeSeed ^ 0x1u;   // the lair's keeper is the one they've always feared
    return true;
}

// ================================================================================================ talking
static void open(int who, const char* speaker) {
    Talk& t = L->talk;
    char keep[sizeof t.speaker]; snprintf(keep, sizeof keep, "%s", speaker);   // (it may be the speaker already open, cleared next)
    memset(&t, 0, sizeof t);
    t.who = (uint8_t)(who < 0 ? 255 : who);
    snprintf(t.speaker, sizeof t.speaker, "%s", keep);
    L->ui = UI_TALK;
}
static void say(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
static void say(const char* fmt, ...) { va_list ap; va_start(ap, fmt); vsnprintf(L->talk.text, sizeof L->talk.text, fmt, ap); va_end(ap); }
static void opt(const char* label, uint8_t act, uint8_t arg = 0) {
    Talk& t = L->talk;
    if (t.nOpt >= TALK_OPTS) return;
    snprintf(t.optBuf[t.nOpt], sizeof t.optBuf[0], "%s", label);
    t.opt[t.nOpt] = t.optBuf[t.nOpt]; t.act[t.nOpt] = act; t.arg[t.nOpt] = arg; t.nOpt++;
}
static void sayText(const char* speaker, const char* text) { open(L->talk.who == 255 ? -1 : L->talk.who, speaker); say("%s", text); opt("...", TA_BYE); }
void sayLine(const char* speaker, const char* text) { open(-1, speaker); say("%s", text); opt("...", TA_BYE); }
void talkClose() { if (L->ui == UI_TALK) L->ui = UI_NONE; L->talk.who = 255; s_talkRun = -1; }

static bool whoMatches(uint8_t who, int ri, const Actor& a) {
    const QuestRun& q = ri == -2 ? s_offer : L->s.quests[ri];
    switch (who) {
        case W_GIVER: return a.person && a.person == q.giver;
        case W_TARGET: case W_KIN: case W_RIVAL: return a.quest == ri + 1;
        case W_ORRIN: return a.kind == AK_WIZARD;
        case W_WREN: return a.kind == AK_WREN;
        case W_KNIGHT: return a.kind == AK_KNIGHT;
        case W_ILSABET: return a.kind == AK_MOTHWIFE;
        case W_ANY: return a.kind == AK_HERMIT || (a.person && a.role == RO_PRIEST);
        case W_FOLLOWER: return a.follows && a.person && a.person == q.giver;
        default: return false;
    }
}

// show a quest node's dialogue: its words, and the choices that apply
static void showNode(int ri, int nodeIdx, int who) {
    QuestRun& q = ri == -2 ? s_offer : L->s.quests[ri];
    const QNode& n = QUESTS[q.def].nodes[nodeIdx];
    const Actor& a = L->actors[who];
    char sp[24];
    if (a.person) snprintf(sp, sizeof sp, "%.14s, %s", a.name, ROLES[a.role].name); else snprintf(sp, sizeof sp, "%s", a.name);
    open(who, sp);
    expand(n.say, &q, L->talk.text, sizeof L->talk.text);
    s_talkRun = ri; s_talkNode = (uint8_t)nodeIdx;
    for (int c = 0; c < 3; c++) {
        if (!choiceVisible(q, n.ch[c])) continue;
        char lab[40]; expand(n.ch[c].label, &q, lab, sizeof lab);
        opt(lab, TA_QCHOICE, (uint8_t)c);
    }
    if (!L->talk.nOpt) opt("FAREWELL", TA_BYE);
}

// is one of your quests waiting on this person? (the node itself, or a side-node the current node points to)
static bool questTalk(int who) {
    const Actor& a = L->actors[who];
    for (int i = 0; i < MAX_QUESTS; i++) {
        QuestRun& q = L->s.quests[i];
        if (!(q.flags & QF_ACTIVE)) continue;
        const QNode& n = nodeOf(q);
        if (n.obj == O_TALK && whoMatches(n.who, i, a)) { showNode(i, q.node, who); return true; }
        if (n.obj == O_TALK && n.count && whoMatches(QUESTS[q.def].nodes[n.count - 1].who, i, a)) { showNode(i, n.count - 1, who); return true; }
        if (n.obj != O_TALK && n.ch[0].label && a.quest == i + 1) { showNode(i, q.node, who); return true; }
    }
    return false;
}

static const char* greeting(const Person& p, const PersonMem* m, char* buf, int n) {
    static const char* const G[4][3] = {
        {"WELL MET, %s. SIT A MOMENT IF YOU LIKE.", "THERE YOU ARE. THE KETTLE'S ON.", "BACK AGAIN? GOOD. I'D BEGUN TO WORRY, AND I'M NOT A WORRIER."},
        {"HM. ANOTHER WALKER. WHAT.", "IF YOU'RE SELLING, I'M NOT BUYING.", "YOU. FINE. WHAT IS IT THIS TIME."},
        {"OH - YOU STARTLED ME. THE NIGHTS ARE LOUD LATELY.", "DID YOU SEE SOMETHING ON THE ROAD? NO? GOOD.", "IT'S YOU. THANK THE LANTERNS. SIT, SIT."},
        {"HA! A FACE I DON'T KNOW. THAT'S RARER THAN YOU'D THINK.", "COME IN, COME IN. MIND THE GEESE.", "MY FAVOURITE STRANGER! WHAT NEWS?"}};
    int temper = (p.traits & TR_GRUFF) ? 1 : (p.traits & TR_ANXIOUS) ? 2 : (p.traits & TR_MERRY) ? 3 : 0;
    char tb[40]; title(tb, sizeof tb);
    if (m && (m->flags & PM_WRONGED)) { snprintf(buf, n, "YOU'VE A NERVE, SHOWING YOUR FACE HERE AFTER WHAT YOU DID."); return buf; }
    int k = !m ? 0 : (m->flags & PM_HELPED) || m->disp > 40 ? 2 : 1;
    snprintf(buf, n, G[temper][k], tb);
    return buf;
}

// the person an actor is (rebuilt from their home: nothing about them is stored but what they think of you)
static bool personOf(const Actor& a, Person& p) {
    memset(&p, 0, sizeof p);
    if (a.follows && a.person && followerPerson(p) && p.id == a.person) return true;   // walking with you: rebuilt from their home
    memset(&p, 0, sizeof p);
    const Site* home = a.site >= 0 && a.site < L->nNear ? &L->near[a.site] : nullptr;
    if (home && a.person) for (int k = 0; k < 8; k++) { Person t = personAt(home->seed, home->kind, home->x, home->y, k); if (t.id == a.person) { p = t; return true; } }
    // someone a quest brought: build them from their name's seed, roughly
    p.id = a.person ? a.person : a.seed; p.role = a.role; snprintf(p.name, sizeof p.name, "%s", a.name);
    p.homeX = (int16_t)a.homeX; p.homeY = (int16_t)a.homeY; p.homeSeed = a.seed; p.homeKind = ST_VILLAGE;
    dressPerson(p);
    p.sex = a.hasLook ? a.look.sex : p.sex;
    return false;
}

static char s_spk[24];
static const char* t_speaker_copy(const char* text) {        // reopen with the same speaker, show text, offer to talk on
    snprintf(s_spk, sizeof s_spk, "%s", L->talk.speaker);
    static char keep[240]; snprintf(keep, sizeof keep, "%s", text);
    return keep;
}
static void folkTopics(int who, bool again = false) {
    Actor& a = L->actors[who];
    Person p; personOf(a, p);
    PersonMem* m = personMem(p, true);
    bool first = !(m->flags & PM_MET);
    m->flags |= PM_MET;
    char sp[24]; snprintf(sp, sizeof sp, "%.14s, %s", a.name, ROLES[a.role].name);
    open(who, sp);
    int ri = runFromGiver(a.person);
    if (!again && companionSettledMeal(p.id)) {                     // one who walked with you and stayed: supper, and a bed by the fire
        char fn[12]; int k = 0; while (p.name[k] && p.name[k] != ' ' && k < 11) { fn[k] = p.name[k]; k++; } fn[k] = 0;
        say("SIT DOWN, SIT DOWN. IT'S ONLY BROTH, BUT IT'S FROM MY OWN GROUND. EAT, THEN TELL ME WHERE YOU'VE BEEN.");
        note("%s FEEDS YOU", fn);
    }
    else if (again) say("ANYTHING ELSE?");
    else if (ri >= 0) { char g[160]; greeting(p, m, g, sizeof g); char ln[96]; questLine(L->s.quests[ri], ln, sizeof ln); say("%s %s?", g, ln); }
    else if (m->flags & PM_WRONGED) { char g[160]; greeting(p, m, g, sizeof g); say("%s", g); }
    else {
        char g[160], t[200];
        if (first) introduce(p, g, sizeof g); else greeting(p, m, g, sizeof g);
        smallTalk(p, t, sizeof t);
        say("%s %s", g, t);
    }
    if (!(m->flags & PM_WRONGED)) {
        if (ri < 0) opt("ANY WORK?", TA_WORK);
        opt("ABOUT YOU", TA_ABOUT);
        opt("NEIGHBOURS", TA_GOSSIP);
        opt("RUMOURS", TA_RUMOUR);
        if (ROLES[a.role].trades) opt("TRADE", TA_TRADE);
    }
    opt("FAREWELL", TA_BYE);
}

// ---- the one walking with you: a little talk on the road, and the parting
static uint32_t s_folTalks = 0;                               // (so the road talk doesn't repeat itself)
static void followTalk(int who, bool again = false) {
    Actor& a = L->actors[who];
    if (a.kind == AK_BEAST && speciesNiche(a.species) == 4) {   // the small folk: people, in their way
        open(who, a.name);
        static const char* const FOLK[4] = {"WE WALK WITH YOU A WHILE, TALL-ONE. THE ROADS TALK TO US. WE TELL YOU WHAT THEY SAY.",
                                             "YOUR FEET ARE LOUD. WE FORGIVE THEM. WHERE NEXT?", "WE COUNTED YOUR STEPS. TOO MANY. YOU SHOULD SIT MORE.",
                                             "THE OLD ONE IN THE TOWER STILL OWES US A KETTLE. TELL HIM, IF WE PASS."};
        say("%s", FOLK[(a.seed + s_folTalks++) & 3u]);
        opt("RUMOURS", TA_RUMOUR);
        opt("GO HOME, LITTLE ONE", TA_FOL_PART);
        opt("...", TA_BYE);
        return;
    }
    if (a.kind == AK_BEAST) {                                  // a creature: what it's doing, and letting it go
        open(who, a.name);
        static const char* const BEAST[4] = {"IT KEEPS PACE AT YOUR SIDE, EARS TURNING AT EVERY SOUND.", "IT NOSES AT YOUR HAND, THEN GOES BACK TO WATCHING THE ROAD.",
                                              "IT STOPS WHEN YOU STOP, AND LOOKS WHERE YOU LOOK.", "IT HAS GROWN USED TO YOU. IT DOESN'T STRAY FAR."};
        say("%s", BEAST[(a.seed + s_folTalks) & 3u]);
        opt("LET IT GO", TA_FOL_PART);
        opt("...", TA_BYE);
        return;
    }
    Person p; personOf(a, p);
    char sp[24]; snprintf(sp, sizeof sp, "%.14s, %s", a.name, ROLES[a.role].name);
    open(who, sp);
    if (again) say("WHAT IS IT?");
    else {
        static const char* const OPEN[6] = {"STILL WITH YOU.", "WHERE TO NEXT?", "I'M HERE.", "LEAD ON. I'M LISTENING.", "MY FEET ARE HOLDING UP. MOSTLY.", "SOMETHING ON YOUR MIND?"};
        say("%s", OPEN[(a.seed + s_folTalks) % 6u]);
    }
    // what they can do for you, when it's wanted; and their own story, when it's time
    const Profile& pr = companion();
    uint8_t def;
    for (int i = 0; i < MAX_QUESTS; i++) {
        const QuestRun& q = L->s.quests[i];
        if ((q.flags & QF_ACTIVE) && q.def == QD_F_FIELD && q.node == 3 && q.giver == p.id) { opt("GO AND DIG YOUR FIELD", TA_FOL_SETTLE, (uint8_t)i); break; }
    }
    if (L->s.hp < hpMax() * 0.8f && (pr.svc & (SV_MEND | SV_DRAUGHT | SV_COOK)) && L->compT[3] > 60.f)
        opt((pr.svc & SV_MEND) ? "SEE TO THESE CUTS?" : "ANYTHING TO DRINK?", TA_FOL_TEND);
    if (companionThreadKind(def)) opt("SOMETHING ON YOUR MIND?", TA_FOL_THREAD, def);
    else opt("HOW ARE YOU FARING?", TA_FOL_HOW);
    if (pr.svc & SV_TRADE) opt("WHAT ARE YOU CARRYING?", TA_TRADE);
    opt("TELL ME ABOUT YOURSELF", TA_ABOUT);
    opt("LET'S PART WAYS", TA_FOL_PART);
    opt("CARRY ON", TA_BYE);
}
static void followHow(int who) {
    Actor& a = L->actors[who];
    Person p; personOf(a, p);
    const uint8_t t = p.traits;
    const uint32_t k = hash32(a.seed ^ (s_folTalks++ * 0x9E37u));
    const char* line;
    if (isNight() && (t & TR_ANXIOUS)) line = "THE DARK OUT HERE IS NOT LIKE THE DARK AT HOME. STAY CLOSE, WILL YOU?";
    else if (isNight()) line = (k & 1u) ? "I'D FORGOTTEN HOW MANY STARS THERE ARE AWAY FROM THE FIRES." : "WE'LL WANT A FIRE BEFORE LONG.";
    else if (L->s.hp < hpMax() * 0.5f) line = "YOU'RE HURT. DON'T PRETEND YOU'RE NOT. I CAN SEE IT.";
    else if (t & TR_MERRY) line = (k & 1u) ? "BETTER THAN SWEEPING THE SAME FLOOR TWICE. I'LL TELL YOU THAT FOR NOTHING." : "IF WE MEET A SINGER ON THE ROAD, I'M STOPPING.";
    else if (t & TR_GRUFF) line = (k & 1u) ? "FINE. WALKING. AS YOU SEE." : "I'LL TELL YOU WHEN I'M NOT.";
    else if (t & TR_CURIOUS) line = (k & 1u) ? "EVERY HILL HAS ANOTHER BEHIND IT. I WANT TO SEE THE NEXT ONE." : "WHAT DO YOU SUPPOSE LIVES OUT THERE, PAST THE TREES?";
    else if (t & TR_PIOUS) line = "THE SHRINES OUT HERE ARE OLDER THAN OURS. I SAY A WORD AT EACH ONE.";
    else if (t & TR_BRAVE) line = "IF ANYTHING COMES AT US, I'LL BE BESIDE YOU. YOU KNOW THAT.";
    else if (t & TR_GREEDY) line = "KEEP AN EYE OUT FOR ANYTHING WORTH CARRYING HOME.";
    else if (t & TR_KIND) line = "I'M GLAD OF THE COMPANY. ALONE I TALK TO MYSELF, AND I'M POOR COMPANY.";
    else line = (k & 1u) ? "WELL ENOUGH. THE ROAD SUITS ME." : "TIRED, BUT GOOD TIRED.";
    open(who, L->talk.speaker); say("%s", line);
    opt("...", TA_TOPICS);
}

static void rumour(int who) {
    Actor& a = L->actors[who];
    PersonMem* m = a.person ? personMemById(a.person) : nullptr;
    open(who, L->talk.speaker);
    if (m && (m->flags & PM_ASKED)) { say("I'VE TOLD YOU ALL I KNOW. ASK AT THE NEXT FIRE."); if (a.person) opt("...", TA_TOPICS); else opt("FAREWELL", TA_BYE); return; }
    static const uint8_t BYROLE[RO_N] = {ST_FARM, ST_VILLAGE, ST_MINE, ST_TOWN, ST_LAIR, ST_SHRINE, ST_CAVE, ST_MINE, ST_STONE, ST_TOWN, ST_VILLAGE, ST_RUIN, ST_DUNGEON};
    uint8_t want = a.person ? BYROLE[a.role % RO_N] : a.kind == AK_BEAST ? ((a.seed >> 3) & 1u ? ST_LAIR : ST_CAVE) : ST_NONE;
    char nm[22];
    if (rumourOfKind(want, 360.f, a.seed, nm, sizeof nm) || rumourOfKind(ST_NONE, 360.f, a.seed ^ 7u, nm, sizeof nm)) {
        const Known& kn = L->s.known[L->s.nKnown - 1];
        float rx, ry; rumourCentre(kn, rx, ry);
        char pc[24]; pacesText(pc, sizeof pc, distTo(rx, ry));
        static const char* const ABOUT[ST_N] = {"A PLACE", "A DRY FIRE", "DECENT FOLK", "A TOWN WITH AN INN", "A FARM THAT FEEDS HALF THE VALE", "A SHRINE WHERE THE HURT GO",
                                               "OLD WALLS AND NEW THIEVES", "STONES WITH WRITING ON", "SOMETHING THAT HOWLS", "THE WIZARD'S TOWER", "A MINE THAT DUG TOO DEEP",
                                               "STAIRS UNDER A BROKEN KEEP", "A CAVE THAT BREATHES"};
        say("THEY SAY THERE'S %s AT %s, %s, %s. OR THEREABOUTS. I'VE NEVER BEEN.", ABOUT[kn.kind < ST_N ? kn.kind : 0], nm, bearingWord(rx - L->s.px, ry - L->s.py), pc);
        practice(SK_SPEECH, 1.f);
        if (m) m->flags |= PM_ASKED;
    } else say("NOTHING I'D SWEAR TO. THE LAND'S QUIET ROUND HERE.");
    if (a.person) opt("...", TA_TOPICS); else opt("FAREWELL", TA_BYE);
}

static void named(int who) {
    Actor& a = L->actors[who];
    Save& s = L->s;
    switch (a.kind) {
        case AK_WIZARD:
            if (s.thread[0] == 0) { QuestRun q; memset(&q, 0, sizeof q); q.def = QD_ORRIN; q.tx = q.ty = 0x7fff; q.seed = 0x0A1Eu; snprintf(q.giverName, sizeof q.giverName, "ORRIN VAEL"); q.gx = 113; q.gy = -113; int r = addRun(q); if (r >= 0) { L->s.sflags |= 1u << SF_MET_ORRIN; showNode(r, 0, who); return; } }
            open(who, "ORRIN VAEL");
            say(sflag(s, SF_DEEP_DREAM) ? "THE DREAM IS DEEPER SINCE YOU SLEPT HERE. WILDER. I CAN HEAR IT GROWING AT NIGHT." :
                sflag(s, SF_WAKE_DREAM) ? "THE WORLDS HOLD STILLER SINCE YOU SLEPT HERE. MORE HEARTHS, MORE FOLK. I MISS THE MADNESS A LITTLE." :
                "MAPS, WANDERER. EVERYTHING IS MAPS. GO AND MAKE ME ONE OF SOMEWHERE I HAVEN'T BEEN.");
            opt("RUMOURS", TA_RUMOUR); opt("FAREWELL", TA_BYE);
            return;
        case AK_KNIGHT:
            if (s.thread[1] == 0) { QuestRun q; memset(&q, 0, sizeof q); q.def = QD_KNIGHT; q.tx = q.ty = 0x7fff; snprintf(q.giverName, sizeof q.giverName, "SIR GALLOWMERE"); int r = addRun(q); if (r >= 0) { showNode(r, 0, who); return; } }
            if (a.yielding) { a.yielding = false; open(who, "SIR GALLOWMERE"); say("HOLD - HOLD! YOU FIGHT LIKE ONE WHO STILL HAS A NAME. READ THE STONES FOR ME, AND I'LL TELL THE TALE OF THE DAY I LOST TO YOU."); opt("AGREED", TA_BYE); return; }
            open(who, "SIR GALLOWMERE"); say(sflag(s, SF_KNIGHT_GUARD) ? "ALL QUIET AT THE FIRE, FRIEND. NOTHING CROSSES THIS RING WHILE GALLOWMERE STANDS." : "...");
            opt("FAREWELL", TA_BYE);
            return;
        case AK_MOTHWIFE:
            if (s.thread[2] == 0) { QuestRun q; memset(&q, 0, sizeof q); q.def = QD_MOTH; q.tx = q.ty = 0x7fff; q.gx = (int16_t)a.homeX; q.gy = (int16_t)a.homeY; snprintf(q.giverName, sizeof q.giverName, "ILSABET MOTH"); int r = addRun(q); if (r >= 0) { showNode(r, 0, who); return; } }
            open(who, "ILSABET MOTH"); say(sflag(s, SF_MOTHS_FREED) ? "SOMETHING WHITE WALKS THE STONES AT NIGHT NOW. I'VE SEEN IT. HAVEN'T YOU?" : "THE LAMP STILL SINGS? GOOD. KEEP IT CLOSE ON BAD NIGHTS.");
            opt("TRADE", TA_TRADE); opt("FAREWELL", TA_BYE);
            return;
        case AK_WREN:
            open(who, "WREN");
            say(sflag(s, SF_WREN_HOME) ? "HE MAKES ME DO THE STAR-CHARTS AND I MAKE HIM EAT VEGETABLES. IT'S A TRUCE." : "HELLO AGAIN. I DREAMT A LAKE WITH A MOON AT THE BOTTOM. I'LL TAKE YOU SOMETIME.");
            opt("RUMOURS", TA_RUMOUR); opt("FAREWELL", TA_BYE);
            return;
        case AK_HERMIT:
            open(who, "BROTHER THISTLE");
            if (!sflag(s, SF_MET_HERMIT)) { s.sflags |= 1u << SF_MET_HERMIT; say("PEACE, TRAVELLER. THIS IS A SHRINE TO NOTHING IN PARTICULAR. THAT IS WHY IT WORKS. WHEN YOU'RE HURT, COME AND KNEEL. TAP THE GATE AND PRAY."); }
            else say("THE DREAM IS KIND TO THOSE WHO SLEEP OFTEN AND WALK FAR. YOU ARE DOING BOTH.");
            opt("A BLESSING (5)", TA_BLESS); opt("TRADE", TA_TRADE); opt("RUMOURS", TA_RUMOUR); opt("FAREWELL", TA_BYE);
            return;
        case AK_FERRY: {
            open(who, "MAUDLIN REED");
            const Actor& fa = L->actors[who];
            const bool atDock = L->dockOn && (fa.x - L->dockNx) * (fa.x - L->dockNx) + (fa.y - L->dockNy) * (fa.y - L->dockNy) < 5.f * 5.f;
            if (atDock) {
                if (!sflag(s, SF_MET_FERRY)) { s.sflags |= 1u << SF_MET_FERRY; say("TOO WIDE TO BRIDGE AND TOO COLD TO SWIM. THAT'S WHAT I'M FOR. ACROSS IS FREE, THE WAYFOLK SEE TO THAT. FARTHER, I CHARGE."); }
                else say((hash32((uint32_t)(L->t * 0.2f)) & 1u) ? "ACROSS? STEP IN, MIND THE BAILER." : "SAME WATER AS LAST TIME. IT'S GOT NO SHORTER.");
                opt("ACROSS (FREE)", TA_FERRY_ACROSS);
            } else if (!sflag(s, SF_MET_FERRY)) { s.sflags |= 1u << SF_MET_FERRY; say("I CARRY FOLK ACROSS WATER. ACROSS DISTANCE TOO, IF THEY KNOW WHERE THEY'RE GOING. DON'T ASK HOW. THE POLE KNOWS."); }
            else say("WHERE TO, THEN? THE POLE IS LISTENING.");
            int cost = mastery(SK_CARTOGRAPHY) >= 4 ? 5 : 10;
            char l1[28]; snprintf(l1, sizeof l1, "THE FIRST HEARTH (%d)", cost); opt(l1, TA_FERRY_HOME);
            char l2[28]; snprintf(l2, sizeof l2, "THE TOWER (%d)", cost + 5); opt(l2, TA_FERRY_TOWER);
            opt("NOT TODAY", TA_BYE);
            return;
        }
        case AK_PEDDLER:
            open(who, "TOBIAS KETTLE");
            if (!sflag(s, SF_MET_PEDDLER)) { s.sflags |= 1u << SF_MET_PEDDLER; say("TOBIAS KETTLE, PURVEYOR! POTS, BLADES, BOWS, DRAUGHTS, AND ALL OF IT HONESTLY COME BY, OR AT LEAST COME BY."); }
            else say("BACK AGAIN! THE BOW'S STILL HERE. IT'S BEEN WAITING. IT'S VERY LOYAL.");
            opt("TRADE", TA_TRADE); opt("RUMOURS", TA_RUMOUR); opt("FAREWELL", TA_BYE);
            return;
        case AK_CUTPURSE: {
            open(who, "CUTPURSE");
            int toll = (int)(s.glimmer / 2); if (toll < 5) toll = 5;
            say("THAT'S A HEAVY PURSE FOR SUCH A SMALL WANDERER. HALF OF IT - %d - AND YOU WALK ON WITH ALL YOUR TEETH.", toll);
            char lab[24]; snprintf(lab, sizeof lab, "PAY %d", toll);
            opt(lab, TA_PAY); opt("WALK AWAY, THIEF", TA_BLUFF); opt("DRAW", TA_DRAW);
            return;
        }
        case AK_BEAST: {                                      // the small people of the wild
            static const char* const SPEAK[6] = {
                "YOU WALK LOUD, TALL-ONE. THE GROUND TELLS US. WHAT YOU WANT?",
                "HM. A DREAM-WASHED. WE SEE MANY. MOST DON'T SAY HELLO. YOU SAY HELLO. GOOD.",
                "WE TRADE: A BUTTON FOR A SECRET. YOU HAVE BUTTONS? NO? SAD. WE TELL YOU ONE ANYWAY.",
                "THIS IS OUR HILL. WAS OUR HILL BEFORE HILLS. YOU CAN STAND ON IT. CAREFUL.",
                "TALL-ONES BUILD SQUARE HOUSES. SQUARE! WE LAUGH AND LAUGH.",
                "YOU SMELL OF THE TOWER. THE OLD ONE THERE OWES US A KETTLE."};
            open(who, a.name);
            say("%s", SPEAK[(a.seed + L->s.nights) % 6u]);
            practice(SK_SPEECH, 1.f); practice(SK_BEASTLORE, 1.f);
            opt("RUMOURS", TA_RUMOUR); opt("FAREWELL", TA_BYE);
            return;
        }
        default:
            open(who, a.name); say("..."); opt("FAREWELL", TA_BYE);
            return;
    }
}

void talkOpen(int who) {
    if (who < 0 || who >= MAX_ACTORS || !L->actors[who].on) return;
    Actor& a = L->actors[who];
    if (L->s.met[a.kind] == 0) L->s.met[a.kind] = 30;
    hx::fishTick(0.2f);
    if (a.follows) { if (!questTalk(who)) followTalk(who); return; }   // the one walking with you (their story first, if it's waiting on a word)
    if (questTalk(who)) return;
    if (a.person) { folkTopics(who); return; }
    named(who);
}

static void ferryAcross() {                                       // from her dock to the far one, free
    if (!L->dockOn) { talkClose(); return; }
    L->tpWalk = L->dockLen;                                          // (the journey counts the water as crossed: main adds it on the next frame,
    L->distance += L->dockLen; L->yaw = L->dockYaw;                  //  and the save below must already have it, and the way you face)
    L->s.px = L->dockFx; L->s.py = L->dockFy;
    L->teleport = true; L->tpYaw = L->dockYaw;
    for (int i = 0; i < MAX_ACTORS; i++) if (L->actors[i].on) despawnActor(i);
    L->nearDirty = true;
    practice(SK_CARTOGRAPHY, 0.5f);
    repChange(FA_WAYFOLK, 1);
    sfxMoment(MOMENT_TEMPLE);
    talkClose();
    note("MAUDLIN POLES YOU ACROSS");
    rpgSave();
}

static void ferryTo(float x, float y, int cost) {
    if (!spendGlimmer(cost)) { sayLine("MAUDLIN REED", "NO GLIMMER, NO CROSSING. THE POLE IS VERY PARTICULAR."); return; }
    L->s.px = x + 3.f; L->s.py = y + 3.f;
    L->teleport = true; L->tpYaw = L->yaw;
    for (int i = 0; i < MAX_ACTORS; i++) if (L->actors[i].on) despawnActor(i);
    L->nearDirty = true;
    practice(SK_MERCANTILE, 1.f); practice(SK_CARTOGRAPHY, 1.f);
    repChange(FA_WAYFOLK, 2);
    sfxMoment(MOMENT_TEMPLE);
    talkClose();
    note("MAUDLIN SETS YOU DOWN");
    rpgSave();
}

void talkChoose(int i) {
    Talk& t = L->talk;
    if (i < 0 || i >= t.nOpt) return;
    uint8_t act = t.act[i], arg = t.arg[i];
    int who = t.who == 255 ? -1 : t.who;
    Actor* a = who >= 0 ? &L->actors[who] : nullptr;
    Save& s = L->s;
    switch (act) {
        case TA_BYE: talkClose(); return;
        case TA_RUMOUR: if (who >= 0) rumour(who); return;
        case TA_ABOUT: case TA_GOSSIP: {
            if (!a) return;
            Person p; personOf(*a, p);
            char t[240]; if (act == TA_ABOUT) lifeOf(p, t, sizeof t); else gossip(p, t, sizeof t);
            const char* keep = t_speaker_copy(t);
            open(who, s_spk); say("%s", keep);
            opt("...", TA_TOPICS);
            return;
        }
        case TA_TOPICS: if (who >= 0 && a && a->follows) followTalk(who, true); else if (who >= 0 && a && a->person) folkTopics(who, true); else talkClose(); return;
        case TA_FOL_HOW: if (who >= 0 && a) followHow(who); return;
        case TA_FOL_PART: {                                             // the parting
            if (!a) { talkClose(); return; }
            const bool beast = a->kind == AK_BEAST;
            open(who, t.speaker);
            say("%s", beast ? "IT LOOKS BACK ONCE, THEN IS GONE INTO THE GRASS." : (a->seed & 1u) ? "THEN THIS IS WHERE I TURN BACK. MIND HOW YOU GO." : "IT WAS A GOOD WALK. COME AND FIND ME SOMETIME.");
            opt("...", TA_BYE);
            partWays();
            return;
        }
        case TA_TRADE: talkClose(); if (who >= 0) tradeOpen(who); return;
        case TA_FOL_THREAD:
            if (!a || !composeThread(arg, s_offer)) { open(who, t.speaker); say("...NO. IT'LL KEEP. ANOTHER TIME."); opt("...", TA_TOPICS); return; }
            showNode(-2, 0, who);
            return;
        case TA_FOL_TEND: {
            if (!a) return;
            const Profile& pr = companion();
            open(who, t.speaker);
            if (pr.svc & SV_MEND) { healPlayer(12.f + pr.q[CQ_MEND] / 4.f); say("HOLD STILL. THIS WILL STING, AND THEN IT WON'T."); }
            else { healPlayer(18.f); say((pr.svc & SV_DRAUGHT) ? "HERE. DON'T ASK WHAT'S IN IT. DRINK." : "THERE'S A HEEL OF BREAD AND SOME COLD BROTH. IT'LL DO."); }
            L->compT[3] = 0.f; a->actT = 0.6f;
            opt("...", TA_TOPICS);
            return;
        }
        case TA_FOL_SETTLE: {
            if (arg >= MAX_QUESTS || !(s.quests[arg].flags & QF_ACTIVE)) { talkClose(); return; }
            open(who, t.speaker);
            say("THEN I'M GOING. DON'T LOOK LIKE THAT. YOU KNOW WHERE I'LL BE, AND THERE'LL ALWAYS BE SUPPER.");
            opt("...", TA_BYE);
            { PersonMem* m = personMemById(s.quests[arg].giver); if (m) { int d = m->disp + 20; m->disp = (int8_t)(d > 100 ? 100 : d); } }
            companionGrow(G_SETTLE);
            endRun(arg, true);
            rpgSave();
            return;
        }
        case TA_WORK:
            if (!a) return;
            if (!composeOffer(*a, s_offer)) { open(who, t.speaker); say("NOT TODAY. COME BACK WHEN THE WEATHER TURNS."); opt("FAREWELL", TA_BYE); return; }
            showNode(-2, 0, who);
            return;
        case TA_QCHOICE: {
            int ri = s_talkRun;
            bool offer = ri == -2;
            QuestRun& q = offer ? s_offer : s.quests[ri];
            const QNode& n = QUESTS[q.def].nodes[s_talkNode];
            const QChoice& ch = n.ch[arg];
            if (!condOK(q, ch.cond)) {                      // it didn't work: they say why; you can try something else
                char f[200]; expand(ch.fail ? ch.fail : "THAT DOESN'T MOVE THEM.", &q, f, sizeof f);
                char keep[240]; snprintf(keep, sizeof keep, "%s", f);
                showNode(ri, s_talkNode, who);
                snprintf(L->talk.text, sizeof L->talk.text, "%s", keep);
                if (ch.cond.type == C_SPEECHCHECK) practice(SK_SPEECH, 1.f);
                return;
            }
            if (offer) {
                if (ch.next == Q_DONE) { talkClose(); return; }      // declined
                int r = addRun(s_offer);
                if (r < 0) { talkClose(); return; }
                if (s_offer.tx != 0x7fff) knowPlace(s_offerSite, KN_QUEST, 0.f);   // taken: now it's on your map
                ri = r;
            }
            QuestRun& qq = s.quests[ri];
            uint8_t stayNode = qq.node;
            L->ui = UI_TALK;
            for (int k = 0; k < 3; k++) applyEff(ri, qq, ch.eff[k], who);
            if (!(qq.flags & QF_ACTIVE)) { if (L->ui == UI_TALK && L->talk.nOpt && L->talk.act[0] == TA_BYE && L->talk.opt[0][0] == '.') return; talkClose(); return; }
            bool lore = false; for (int k = 0; k < 3; k++) if (ch.eff[k].type == E_LORE) lore = true;
            if (ch.next == Q_DONE) { endRun(ri, true); rpgSave(); if (!lore) talkClose(); return; }
            qq.node = ch.next; qq.have = 0;
            if (qq.node != stayNode || s_talkNode != stayNode) { char ln[96]; questLine(qq, ln, sizeof ln); note("%.32s", ln); }
            dirty();
            if (lore || L->ui == UI_DREAM) return;
            const QNode& nn = nodeOf(qq);
            if (nn.obj == O_TALK && who >= 0 && whoMatches(nn.who, ri, L->actors[who]) && qq.node != stayNode) { showNode(ri, qq.node, who); return; }
            talkClose();
            return;
        }
        case TA_FERRY_HOME: ferryTo(6.f, 5.f, mastery(SK_CARTOGRAPHY) >= 4 ? 5 : 10); return;
        case TA_FERRY_ACROSS: ferryAcross(); return;
        case TA_FERRY_TOWER: ferryTo(113.f - 5.f, -113.f + 7.f, mastery(SK_CARTOGRAPHY) >= 4 ? 10 : 15); return;
        case TA_BLESS:
            if (!spendGlimmer(5)) { sayLine("BROTHER THISTLE", "BLESSINGS ARE FREE. THE CANDLES ARE NOT."); return; }
            healPlayer(hpMax()); s.magicka = magickaMax(); repChange(FA_CHOIR, 2); practice(SK_RESTORATION, 2.f);
            sayLine("BROTHER THISTLE", "HE PRESSES TWO FINGERS TO YOUR BROW. THE ACHE GOES OUT OF YOU LIKE WATER.");
            return;
        case TA_PAY: {
            int toll = (int)(s.glimmer / 2); if (toll < 5) toll = 5;
            if (!spendGlimmer(toll)) { open(who, "CUTPURSE"); say("THAT'S NOT A PURSE, THAT'S A RUMOUR OF ONE. RIGHT THEN."); opt("DRAW", TA_DRAW); return; }
            repChange(FA_BARROW, 3);
            if (a) { a->hostile = false; a->aggro = false; a->deathT = 0.001f; }
            talkClose(); note("THE CUTPURSE MELTS AWAY");
            return;
        }
        case TA_BLUFF: {
            int score = speechScore(nullptr) + (mastery(SK_STEALTH) >= 3 ? 20 : 0) + level() * 3;
            if (score > 52 || mastery(SK_SPEECH) >= 2) {
                practice(SK_SPEECH, 6.f);
                if (a) { a->hostile = false; a->aggro = false; a->deathT = 0.001f; }
                open(who, "CUTPURSE"); say("...RIGHT. RIGHT YOU ARE. NO HARM MEANT. LOVELY WEATHER."); opt("MOVE ALONG", TA_BYE);
                return;
            }
            practice(SK_SPEECH, 1.5f);
            open(who, "CUTPURSE"); say("BRAVE WORDS. LET'S SEE THE REST OF YOU."); opt("DRAW", TA_DRAW);
            return;
        }
        case TA_DRAW:
            if (a) { a->aggro = true; a->hostile = true; L->combat = who; L->target = who; }
            talkClose();
            return;
        default: talkClose(); return;
    }
}

// ================================================================================================ the stories move on their own
void questsTick(float dt) {
    (void)dt;
    Save& s = L->s;
    const float tod = todNow();
    const bool dusk = tod > 0.66f && tod < 0.86f;
    for (int i = 0; i < MAX_QUESTS; i++) {
        QuestRun& q = s.quests[i];
        if (!(q.flags & QF_ACTIVE)) continue;
        const QNode& n = nodeOf(q);
        if (n.obj == O_LEVEL && level() >= n.count) { completeNode(i); continue; }
        if ((n.obj == O_CLEAR || n.obj == O_SEARCH || n.obj == O_SKETCH || n.obj == O_VISIT) && q.tx == 0x7fff) {   // still to be found: try again now and then
            static float s_retry[MAX_QUESTS];
            s_retry[i] -= L->dt;
            if (s_retry[i] <= 0.f) { s_retry[i] = 2.f; resolveTarget(q); }
        }
        if (n.obj == O_CLEAR && q.tx != 0x7fff && distTo(q.tx, q.ty) < 40.f) {     // already quiet when you get there?
            for (int k = 0; k < L->nNear; k++) if (fabsf(L->near[k].x - q.tx) < 2.f && fabsf(L->near[k].y - q.ty) < 2.f && (L->near[k].flags & KN_CLEARED)) { completeNode(i); break; }
            if (!(q.flags & QF_ACTIVE)) continue;
        }
        if (q.tx == 0x7fff) continue;
        float d = distTo(q.tx, q.ty);
        if (n.obj == O_VISIT && d < 18.f && (q.def != QD_F_STAG || isNight())) { completeNode(i); continue; }   // (somewhere you've been before counts too)
        {   // a sketch is made with the A button, which nothing else in the world asks of you: say so when you're there
            static uint8_t s_hinted[MAX_QUESTS];
            if (n.obj == O_SKETCH && d < 30.f && s_hinted[i] != q.node + 1) { s_hinted[i] = (uint8_t)(q.node + 1); note("%s: PRESS A TO SKETCH IT", q.place[0] ? q.place : "HERE"); }
        }
        // whoever the quest put in the world and is gone again (you walked away; the world forgot them): they can come back
        if (q.flags & QF_SPAWNED) {
            bool here = false;
            for (int k = 0; k < MAX_ACTORS; k++) if (L->actors[k].on && L->actors[k].quest == i + 1) here = true;
            if (!here) q.flags &= (uint8_t)~QF_SPAWNED;
        }
        // the people a quest needs at its place: kin, a rival, a pleading keeper
        uint8_t need = 0;
        if (n.obj == O_TALK && (n.who == W_KIN || n.who == W_RIVAL)) need = n.who;
        if (n.obj == O_CLEAR && q.comp == CP_PLEAD) need = W_TARGET;
        if (need && !(q.flags & QF_SPAWNED) && d < 38.f) {
            Hooks hk = hooksFor(q.placeSeed, q.placeKind);
            float ang = atan2f(s.py - q.ty, s.px - q.tx);
            int k = spawnActor(need == W_TARGET ? AK_CUTPURSE : AK_FOLK, q.tx + cosf(ang) * 6.f, q.ty + sinf(ang) * 6.f, -1, q.seed ^ 0xC1u);
            if (k >= 0) {
                Actor& a = L->actors[k];
                a.quest = (uint8_t)(i + 1); a.hostile = false;
                snprintf(a.name, sizeof a.name, "%s", need == W_KIN ? hk.kinName : need == W_RIVAL ? hk.rival : hk.keeper);
                a.role = need == W_TARGET ? RO_THIEF : need == W_KIN ? RO_FARMER : RO_WEAVER;
                uint32_t lookSeed = need == W_KIN ? hk.kinSeed : need == W_RIVAL ? hk.rivalSeed : q.seed ^ 0xC1u;
                Person fp;
                if (q.def == QD_F_KIN && followerPerson(fp) && fp.id == q.giver) { kinFullName(fp, a.name, sizeof a.name); lookSeed = fp.kin; }   // their own lost one
                setLook(a, lookSeed, a.role, need == W_RIVAL ? TR_GRUFF : TR_KIND);
                q.flags |= QF_SPAWNED;
            }
        }
        // a claimant catches up with you on the way back
        if (n.obj == O_TALK && n.count && q.comp == CP_CLAIMANT && (q.flags & QF_ITEM) && !(q.flags & QF_SPAWNED) && d > 50.f) {
            Hooks hk = hooksFor(q.placeSeed, q.placeKind);
            float ang = L->yaw + 0.3f;
            int k = spawnActor(AK_FOLK, s.px + cosf(ang) * 9.f, s.py + sinf(ang) * 9.f, -1, q.seed ^ 0xC2u);
            if (k >= 0) { L->actors[k].quest = (uint8_t)(i + 1); snprintf(L->actors[k].name, sizeof L->actors[k].name, "%s", hk.rival); L->actors[k].role = RO_WEAVER; setLook(L->actors[k], hk.rivalSeed, RO_WEAVER, TR_ANXIOUS); q.flags |= QF_SPAWNED; note("SOMEONE IS HURRYING AFTER YOU"); }
        }
        // an ambush on the road there
        if (q.comp == CP_AMBUSH && !(q.flags & QF_AMBUSHED) && d < 140.f && d > 50.f && L->walkSpeed > 0.1f && (s.walkedM % 47u) == 0) {
            if (companionHas(SV_WATCH | SV_SCOUT)) {                                         // someone with you saw them first
                q.flags |= QF_AMBUSHED;
                char fn[12]; int c = 0; while (s.fol.name[c] && s.fol.name[c] != ' ' && c < 11) { fn[c] = s.fol.name[c]; c++; } fn[c] = 0;
                note(companion().creature ? "THE %s STOPS DEAD. YOU GO ROUND" : "%s: AMBUSH AHEAD. WE GO ROUND", companion().creature ? s.fol.name : fn);
                continue;
            }
            float ang = L->yaw + 0.4f;
            spawnActor(AK_CUTPURSE, s.px + cosf(ang) * 14.f, s.py + sinf(ang) * 14.f, -1, q.seed ^ 0xA3u);
            spawnActor(AK_CUTPURSE, s.px + cosf(ang - 0.6f) * 16.f, s.py + sinf(ang - 0.6f) * 16.f, -1, q.seed ^ 0xA4u);
            q.flags |= QF_AMBUSHED;
            note("AN AMBUSH");
        }
    }
    // authored threads walking out to meet you
    int kr = runOfDef(QD_KNIGHT);
    bool knightDue = (s.thread[1] == 0 && (s.level >= 2 || s.walkedM > 700)) || (kr >= 0 && s.quests[kr].node == 2);
    if (knightDue && dusk && findActorKind(AK_KNIGHT) < 0 && L->ui == UI_NONE && L->combat < 0 && !L->under && !L->inside) {
        bool clear = true;
        for (int i = 0; i < L->nNear; i++) if (distTo(L->near[i].x, L->near[i].y) < 25.f && L->near[i].kind != ST_STONE && L->near[i].kind != ST_HEARTH) clear = false;
        if (clear) { float ang = L->yaw + 0.25f; if (spawnActor(AK_KNIGHT, s.px + cosf(ang) * 15.f, s.py + sinf(ang) * 15.f, -1, 0x6A11u) >= 0) { note("A FIGURE IN ARMOUR WAITS AHEAD"); hx::heartbeat(); } }
    }
    if (sflag(s, SF_KNIGHT_FADED)) { int k = findActorKind(AK_KNIGHT); if (k >= 0 && L->actors[k].deathT <= 0.f && !L->actors[k].hostile && s.thread[1] == 255 && !sflag(s, SF_KNIGHT_GUARD)) L->actors[k].deathT = 0.001f; }
    int orr = runOfDef(QD_ORRIN);
    if (orr >= 0 && s.quests[orr].node == 7 && findActorKind(AK_WREN) < 0 && s.quests[orr].tx != 0x7fff && distTo(s.quests[orr].tx, s.quests[orr].ty) < 30.f) {
        bool quiet = true;
        for (int i = 0; i < MAX_ACTORS; i++) if (L->actors[i].on && L->actors[i].hostile && L->actors[i].deathT <= 0.f && distTo(L->actors[i].x, L->actors[i].y) < 30.f) quiet = false;
        if (quiet && spawnActor(AK_WREN, s.quests[orr].tx + 3.f, s.quests[orr].ty + 3.f, -1, 0x9E7u) >= 0) note("SOMEONE IS HIDING IN THE RUIN");
    }
    // Ilsabet walks the villages after dark: before you've met her, any village you're in; once she's waiting on you,
    // the one where you met her (the compass knows it), or any fire or village you're standing by
    int mr = runOfDef(QD_MOTH);
    const bool mothDue = (s.thread[2] == 0) || (mr >= 0 && (s.quests[mr].node == 2 || s.quests[mr].node == 4));
    if (mothDue && isNight() && findActorKind(AK_MOTHWIFE) < 0 && !L->under && !L->inside && L->ui == UI_NONE) {
        QuestRun* mq = mr >= 0 ? &s.quests[mr] : nullptr;
        int h = -1;
        if (mq && (mq->gx || mq->gy) && distTo(mq->gx, mq->gy) < 40.f) {
            for (int i = 0; i < L->nNear; i++) if (fabsf(L->near[i].x - mq->gx) < 16.f && fabsf(L->near[i].y - mq->gy) < 16.f) { h = i; break; }
            if (h < 0) spawnActor(AK_MOTHWIFE, mq->gx, mq->gy, -1, 0x307Bu);
        }
        if (h < 0 && findActorKind(AK_MOTHWIFE) < 0) {
            h = nearestSiteOfKind(ST_VILLAGE, 30.f, false);
            if (h < 0) h = nearestSiteOfKind(ST_TOWN, 30.f, false);
            if (h < 0 && mq) h = nearestSiteOfKind(ST_HEARTH, 30.f, false);
        }
        if (h >= 0 && findActorKind(AK_MOTHWIFE) < 0) {
            const int k = spawnActor(AK_MOTHWIFE, L->near[h].x - 2.5f, L->near[h].y + 3.f, h, 0x307Bu);
            if (k >= 0 && mq && !(mq->gx || mq->gy)) { mq->gx = (int16_t)L->actors[k].homeX; mq->gy = (int16_t)L->actors[k].homeY; }
        }
    }
    if (s.thread[3] == 0 && s.felled >= 3) { QuestRun q; memset(&q, 0, sizeof q); q.def = QD_COURT; q.tx = q.ty = 0x7fff; q.seed = 0xC0A7u ^ s.worlds; snprintf(q.giverName, sizeof q.giverName, "A PRIEST"); addRun(q); }
}

}   // namespace rpg
}   // namespace mantis
