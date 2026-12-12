// Rogue Mantis: who people are.
//
// A person is rolled from their home and their slot in it (rpg_people.cpp gives the role a place needs). This file gives
// them the rest, and keeps it agreeing with itself: a sex and an age, the region's names and colouring, where they came
// from, how they came to their work, who they love or lost, what they're soft for, what frightens them, what they hope
// for, a habit; the marks that life left on their face (the kit paints them, and their story explains them). Then it
// lets them talk: about themselves; about what's in front of them (the weather, the hour, the land, the thing in the
// ruin up the road, what you did last week); about their neighbours, who have opinions of each other.
//
// Nothing here is stored. The same person says the same things about themselves in every visit, and something new
// about the day.
#include "rpg_int.h"
#include "scene.h"
#include "kit.h"
#include "universe.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

namespace mantis {
namespace rpg {

// ================================================================================================ names
static const char FEM[CU_N][20][10] = {
    {"AGNES", "MABEL", "ELSPETH", "ROSAMUND", "HILDE", "TAMSIN", "LETTICE", "MAUD", "ISOLDE", "EDITH", "WINIFRED", "CLEMENCY", "BRYONY",
     "MERRIL", "AVICE", "SIBYL", "JOAN", "BEATRIX", "ELLA", "HAWISE"},
    {"SIGRUN", "ASTRID", "INGRID", "SOLVEIG", "HELKA", "RAGNA", "EIRA", "THYRA", "LIV", "GUDRUN", "SIRI", "YRSA", "ALFHILD", "DAGNY",
     "RUNA", "TOVE", "SIGNY", "AUD", "HALLA", "FREYDIS"},
    {"MORWENNA", "TEGAN", "BRANWEN", "ELOWEN", "KERENSA", "DERWA", "LOWENNA", "ENOR", "IWEN", "GWEN", "NESSA", "MELWYN", "RHIAN",
     "CERI", "TAMAR", "ESSYLT", "DEMELZA", "JENNA", "MORVA", "WENNA"},
    {"AKANE", "YUKI", "CHIYO", "HARU", "MIYO", "KAEDE", "SAYA", "TOMOE", "SUZU", "AYAME", "KIKU", "NAMI", "RIN", "SHIZU", "TSUBAKI",
     "MIO", "HOTARU", "SAKI", "NATSU", "IZUMI"}};
static const char MASC[CU_N][20][10] = {
    {"EDRIC", "GODWIN", "OSWIN", "BARTLE", "WAT", "COLM", "ALDOUS", "HUGH", "ROBIN", "TOBIN", "AMBROSE", "GILES", "MILO", "OSBERT",
     "PIERS", "RANULF", "SIMKIN", "WALTER", "JOSSE", "HAL"},
    {"HALVARD", "ULF", "BJORN", "EINAR", "TORSTEN", "KETIL", "ARNE", "LEIF", "SVEN", "GRIM", "ORM", "RAGNAR", "STIG", "VIDAR",
     "HAKON", "ODD", "SKULI", "THRAND", "GEIR", "ASKEL"},
    {"CADOC", "BRAN", "TRISTAN", "GERAINT", "MADOC", "PEDRAN", "JAGO", "KENAN", "EVAN", "OWAIN", "RHYS", "IDRIS", "TALAN", "CONAN",
     "MERIN", "DEWI", "KEVERN", "JOWAN", "PERRAN", "HEDDWYN"},
    {"KENJI", "RYO", "DAISUKE", "HARUTO", "SORA", "TAKESHI", "ISAMU", "JIRO", "KAITO", "MASA", "SHIN", "TORU", "YORI", "GENJI",
     "HIRO", "KOJI", "SEIJI", "ROKU", "TAIGA", "AKIO"}};
static const char FAMILY[CU_N][16][9] = {
    {"THATCH", "MILLWARD", "HOOK", "BARROW", "GREEN", "FARROW", "HOLT", "REEVE", "CROFT", "WHITLOW", "SPARROW", "FENWICK", "ASHBY", "MOSSOP", "TALLOW", "BRAMBLE"},
    {"STAVE", "RIME", "HOLM", "FJELL", "BIRCH", "ELKHORN", "WOLFE", "HALL", "SNOWE", "VARG", "ISLE", "KJELD", "RAVN", "TOFT", "BERG", "HEIM"},
    {"TREWIN", "PENROSE", "KESTLE", "TREGO", "NANCE", "CARNE", "PASCOE", "JORY", "POLGLAZE", "ROWE", "TONKIN", "HOSKEN", "ANGOVE", "BOSANKO", "VOSPER", "KITTO"},
    {"MORI", "ISHIDA", "KAWAI", "NOGUCHI", "OKADA", "SAKAI", "TANI", "UEDA", "FUJI", "HARA", "KUBO", "MIURA", "NAKA", "SATO", "YANO", "ODA"}};
static const char LAND[CU_N][22] = {"THE VALE", "THE SNOW-COUNTRY", "THE WESTERN SHORE", "THE LANTERN-LANDS"};

uint8_t sexOf(uint32_t seed) { return (uint8_t)((hash32(seed ^ 0x5E7u) >> 11) & 1u); }
uint8_t cultureAt(float x, float y) {
    float dx = x - HEARTH0_X, dy = y - HEARTH0_Y;
    if (dx * dx + dy * dy < 120.f * 120.f) return CU_VALE;
    int oct = ((int)lroundf(atan2f(dy, dx) / 0.7853982f) + 8) % 8;      // 0 east, 2 south, 4 west, 6 north
    static const uint8_t C[8] = {CU_EAST, CU_EAST, CU_WEST, CU_WEST, CU_WEST, CU_NORTH, CU_NORTH, CU_VALE};
    return C[oct];
}
static void firstName(uint32_t seed, uint8_t sex, uint8_t cu, char* out, int n) {
    snprintf(out, n, "%s", sex ? FEM[cu % CU_N][hash32(seed) % 20u] : MASC[cu % CU_N][hash32(seed) % 20u]);
}
void personName(uint32_t seed, uint8_t sex, uint8_t culture, char* out, int n) {
    char f[12]; firstName(seed, sex, culture, f, sizeof f);
    snprintf(out, n, "%s %s", f, FAMILY[culture % CU_N][hash32(seed ^ 0x77u) % 16u]);
}
void folkName(uint32_t seed, char* out, int n) { personName(seed, sexOf(seed), L ? cultureAt(L->s.px, L->s.py) : CU_VALE, out, n); }
static void firstOf(const char* full, char* out, int n) { int i = 0; while (full[i] && full[i] != ' ' && i < n - 1) { out[i] = full[i]; i++; } out[i] = 0; }

const char* shePron(const Person& p, int form) {
    static const char* const W[3][2] = {{"HE", "SHE"}, {"HIM", "HER"}, {"HIS", "HER"}};
    return W[form % 3][p.sex & 1];
}

// ================================================================================================ a life
static const char LOVES[16][34] = {"HONEY CAKES", "RAIN ON A THATCHED ROOF", "THE OLD SONGS", "BIRDS' EGGS IN SPRING", "A GOOD KNIFE",
    "THE SMELL BEFORE SNOW", "THE LAMP-FEAST DANCING", "MAPS OF PLACES THAT AREN'T THERE", "CATS, ANY CATS", "BLACK CHERRIES", "A PROPER STORM",
    "QUIET", "MOTHS AT THE WINDOW", "DICE, WHEN NOBODY'S LOOKING", "PLUM BRANDY", "COUNTING STARS"};
static const char FEARS[12][36] = {"THE HOLLOWS", "DEEP WATER", "THE DARK UNDER THE HILLS", "WOLVES", "BEING FORGOTTEN",
    "THE DREAM SHIFTING WHILE I SLEEP", "FIRE", "THE MIRE KNIGHTS", "CROWS. ALL OF THEM", "GROWING OLD ALONE", "THE SOUND THE STONES MAKE AT NIGHT", "@"};
static const char HOPES[12][40] = {"TO SEE THE SEA BEFORE I DIE", "TO HAVE A FIELD WITH MY NAME ON IT", "TO HEAR THE MOTH CHOIR SING",
    "TO LEARN MY LETTERS", "TO WALK TO THE EDGE OF THE DREAM", "TO OUT-BREW THE NEXT TOWN", "TO SEE MY CHILDREN SETTLED",
    "TO BE REMEMBERED IN A SONG", "TO SLEEP ONE NIGHT WITHOUT DREAMING", "TO FIND OUT WHO I WAS", "TO MEET THE PALE STAG", "TO GO HOME, IF THERE IS ONE"};
static const char QUIRKS[10][60] = {"HUMS WHEN THINKING", "COUNTS THINGS UNDER THE BREATH", "KEEPS A BUTTON FROM EVERY STRANGER",
    "TALKS TO THE GOAT, AND THE GOAT, IT SEEMS, ANSWERS", "THROWS SALT OVER A SHOULDER AT EVERY CROSSROADS", "NEVER SITS WITH BACK TO A DOOR",
    "KNOWS EVERY BIRD BY ITS SONG", "SLEEPS WITH A KNIFE UNDER THE PILLOW", "WRITES EVERYTHING DOWN, THEN LOSES IT", "LAUGHS TOO LOUD AT FUNERALS"};

void dressPerson(Person& p) {
    uint32_t h = hash32(p.id ^ 0x11FEu);
    p.sex = sexOf(p.id);
    p.culture = cultureAt(p.homeX, p.homeY);
    p.age = p.role == RO_ELDER ? 2 : (h % 9u) < 2 ? 0 : (h % 9u) < 7 ? 1 : 2;
    if (p.role == RO_GUARD && p.age == 2) p.age = 1;
    p.origin = (uint8_t)((h >> 4) % 10u < 6 ? OR_BORN : (h >> 4) % 10u < 8 ? OR_CAME : (h >> 4) % 10u < 9 ? OR_DREAM : OR_WAYFOLK);
    if (p.role == RO_THIEF && p.origin == OR_BORN) p.origin = OR_WAYFOLK;
    uint8_t b = (uint8_t)((h >> 8) % BO_N);
    if (p.age == 0 && (b == BO_WIDOWED || b == BO_CHILDREN)) b = BO_COURTING;
    if (p.age == 2 && b == BO_COURTING) b = BO_WIDOWED;
    if (p.age == 0 && b == BO_ALONE) b = BO_PARENT;
    p.bond = b;
    p.kin = hash32(p.id ^ 0xB0D5u) | 1u;
    p.love = (uint8_t)((h >> 12) % 16u);
    p.fear = (uint8_t)((h >> 16) % 12u);
    if ((p.role == RO_HUNTER || p.role == RO_GUARD) && p.fear == 3) p.fear = 4;          // hunters don't fear wolves; they fear being forgotten
    p.hope = (uint8_t)((h >> 20) % 12u);
    if (p.origin == OR_DREAM) p.hope = 9;                                                  // the dream-washed want to know who they were
    if (p.bond == BO_CHILDREN && p.hope == 6) p.hope = 6; else if (p.hope == 6 && p.bond != BO_CHILDREN) p.hope = 7;
    p.quirk = (uint8_t)((h >> 24) % 10u);
    p.years = (uint8_t)(p.age == 0 ? 1 + (h >> 27) % 5u : p.age == 1 ? 6 + (h >> 26) % 20u : 30 + (h >> 25) % 22u);
    p.marks = 0;
    if ((p.role == RO_HUNTER || p.role == RO_GUARD || p.role == RO_SMITH || p.role == RO_THIEF) && ((h >> 3) % 3u == 0)) p.marks |= kit::KF_SCAR;
    if (p.bond == BO_WIDOWED || (p.traits & TR_ANXIOUS)) p.marks |= kit::KF_WEARY;
    if (p.age == 0 && p.culture != CU_EAST && (h >> 7) % 3u == 0) p.marks |= kit::KF_FRECKLES;
}

// tokens: [S] she/he  [O] her/him  [P] her/his  [KIN] the bond's first name  [SPOUSE] wife/husband  [SIB] sister/brother
//         [PARENT] mother/father  [YEARS] [HOME] [LAND] [LOVE] [FEAR] [HOPE] [N] (a small number)
static void expandLore(const char* t, const Person& p, char* out, int n) {
    int o = 0;
    char kinFirst[12]; uint8_t ks = p.bond == BO_WED || p.bond == BO_WIDOWED || p.bond == BO_COURTING ? (uint8_t)(1 - p.sex) : sexOf(p.kin);
    firstName(p.kin, ks, p.culture, kinFirst, sizeof kinFirst);
    char home[22]; siteName(p.homeKind, p.homeSeed, home, sizeof home);
    for (const char* c = t; *c && o < n - 1;) {
        if (*c != '[') { out[o++] = *c++; continue; }
        const char* e = strchr(c, ']');
        if (!e) { out[o++] = *c++; continue; }
        char k[10]; int kl = (int)(e - c - 1); if (kl > 9) kl = 9; memcpy(k, c + 1, (size_t)kl); k[kl] = 0;
        char v[48]; v[0] = 0;
        if (!strcmp(k, "S")) snprintf(v, sizeof v, "%s", shePron(p, 0));
        else if (!strcmp(k, "O")) snprintf(v, sizeof v, "%s", shePron(p, 1));
        else if (!strcmp(k, "P")) snprintf(v, sizeof v, "%s", shePron(p, 2));
        else if (!strcmp(k, "KIN")) snprintf(v, sizeof v, "%s", kinFirst);
        else if (!strcmp(k, "SPOUSE")) snprintf(v, sizeof v, "%s", ks ? "WIFE" : "HUSBAND");
        else if (!strcmp(k, "SIB")) snprintf(v, sizeof v, "%s", ks ? "SISTER" : "BROTHER");
        else if (!strcmp(k, "PARENT")) snprintf(v, sizeof v, "%s", ks ? "MOTHER" : "FATHER");
        else if (!strcmp(k, "KINSHE")) snprintf(v, sizeof v, "%s", ks ? "SHE" : "HE");
        else if (!strcmp(k, "YEARS")) snprintf(v, sizeof v, "%d", p.years);
        else if (!strcmp(k, "HOME")) snprintf(v, sizeof v, "%s", home);
        else if (!strcmp(k, "LAND")) snprintf(v, sizeof v, "%s", LAND[(p.culture + 1 + (p.id % 3u)) % CU_N]);
        else if (!strcmp(k, "LOVE")) snprintf(v, sizeof v, "%s", LOVES[p.love % 16]);
        else if (!strcmp(k, "FEAR")) {
            if (FEARS[p.fear % 12][0] == '@') { Hooks hk = hooksFor(p.homeSeed ^ 0x1u, ST_LAIR); snprintf(v, sizeof v, "THAT %s", hk.keeper); }
            else snprintf(v, sizeof v, "%s", FEARS[p.fear % 12]);
        }
        else if (!strcmp(k, "HOPE")) snprintf(v, sizeof v, "%s", HOPES[p.hope % 12]);
        else if (!strcmp(k, "N")) snprintf(v, sizeof v, "%s", (p.id >> 5) % 3u == 0 ? "TWO" : (p.id >> 5) % 3u == 1 ? "THREE" : "FIVE");
        else if (!strcmp(k, "CHILD")) snprintf(v, sizeof v, "%s", p.sex ? "GIRL" : "BOY");
        for (char* q = v; *q && o < n - 1; q++) out[o++] = *q;
        c = e + 1;
    }
    out[o] = 0;
}

void loreExpand(const char* t, const Person& p, char* out, int n) { expandLore(t, p, out, n); }
uint8_t kinSex(const Person& p) { return p.bond == BO_WED || p.bond == BO_WIDOWED || p.bond == BO_COURTING ? (uint8_t)(1 - p.sex) : sexOf(p.kin); }
void kinFullName(const Person& p, char* out, int n) { personName(p.kin, kinSex(p), p.culture, out, n); }

// how they came to their work: [role][young / grown / old]
static const char* const TRADE[RO_N][3] = {
    {"I'M STILL LEARNING THE LAND. IT TELLS YOU THINGS IF YOU'RE DOWN IN IT EARLY ENOUGH.", "I'VE WORKED THESE FIELDS SINCE I COULD WALK BEHIND A PLOUGH.", "[YEARS] HARVESTS. I KNOW EVERY STONE IN EVERY FURROW BY ITS FIRST NAME."},
    {"MY [PARENT] KEPT THE MILL. NOW I DO, AND IT STILL SCOLDS ME WHEN I'M LATE.", "THE WHEEL TURNS, THE STONES GRIND, AND EVERYONE OWES ME A LITTLE FLOUR.", "[YEARS] YEARS OF FLOUR IN MY LUNGS. THE WHEEL AND I ARE OLD FRIENDS."},
    {"I'M THE SMITH'S HANDS NOW. THE OLD SMITH'S EYES WENT, BUT HE STILL TELLS ME WHEN I'M WRONG.", "IRON LISTENS IF YOU HIT IT HONEST. MOST THINGS DO.", "[YEARS] YEARS AT THE ANVIL. MY ARMS REMEMBER EVERY BLADE I'VE MADE."},
    {"I TOOK THE INN WHEN NOBODY ELSE WOULD. NOW EVERYBODY WANTS IT.", "EVERY TRAVELLER LEAVES ME A STORY AND A COIN. I KEEP BOTH.", "[YEARS] YEARS OF FULL CUPS AND EMPTY PROMISES. I'VE HEARD IT ALL. TWICE."},
    {"THE WARDENS TOOK ME ON LAST WINTER. I'VE NOT HAD TO USE THE SPEAR YET.", "I KEEP THE WATCH FOR THE LANTERN WARDENS. THE NIGHTS ARE LONGER THAN THEY USED TO BE.", "[YEARS] YEARS ON THE WALL. I'VE SEEN THINGS COME OUT OF THE DARK YOU WOULDN'T BELIEVE."},
    {"I WAS GIVEN TO THE CHOIR YOUNG. I'M STILL LEARNING WHICH SILENCES MATTER.", "I KEEP THE SHRINE AND THE LAMPS, AND THE PEOPLE WHO COME WHEN THEY'VE NOWHERE ELSE.", "[YEARS] YEARS OF LISTENING. THE DREAM SPEAKS SOFTLY, BUT IT DOES SPEAK."},
    {"I CAN PUT AN ARROW THROUGH A RING AT FORTY PACES. MY [PARENT] COULD DO IT AT SIXTY.", "I HUNT WHAT THE VILLAGE NEEDS AND NOTHING IT DOESN'T.", "[YEARS] YEARS IN THE WOODS. THE DEER KNOW MY SMELL AND FORGIVE ME FOR IT."},
    {"FIRST YEAR DOWN THE SEAM. YOU NEVER GET USED TO THE QUIET.", "I DIG. THE HILL GIVES WHAT IT LIKES AND KEEPS THE REST.", "[YEARS] YEARS UNDERGROUND. MY CHEST SOUNDS LIKE THE MINE NOW."},
    {"I COPY WHAT OTHERS WROTE. ONE DAY I'LL WRITE SOMETHING WORTH COPYING.", "I KEEP RECORDS OF A WORLD THAT WON'T KEEP STILL. IT'S MAD WORK. I LOVE IT.", "[YEARS] YEARS OF INK. I'VE OUTLIVED THREE LIBRARIES AND TWO EMPIRES THAT NEVER EXISTED."},
    {"I BUY WHAT'S CHEAP HERE AND SELL IT WHERE IT'S DEAR. IT'S NOT MAGIC. IT ALMOST IS.", "EVERYTHING HAS A PRICE. MOST PEOPLE JUST DON'T ASK RIGHT.", "[YEARS] YEARS OF HAGGLING. I'VE A LEDGER OF WHO OWES ME IN EVERY TOWN IN THE DREAM."},
    {"MY FIRST BOLT OF CLOTH WAS CROOKED AS A DOG'S HIND LEG. THIS ONE ISN'T.", "I WEAVE WHAT PEOPLE WEAR WHEN THEY WANT TO BE REMEMBERED.", "[YEARS] YEARS AT THE LOOM. HALF THE BRIDES IN [HOME] WORE MY WORK."},
    {"", "THEY CALL ME ELDER BECAUSE I'M OLD, NOT BECAUSE I'M WISE. DON'T TELL THEM.", "I'VE SEEN [HOME] DREAMED [YEARS] DIFFERENT WAYS. IT ALWAYS COMES BACK TO THE SAME PEOPLE."},
    {"I FIND THINGS PEOPLE DON'T KNOW THEY'VE LOST YET.", "I SELL WHAT OTHERS DROPPED. THE DREAM'S CARELESS, AND SO ARE ITS PEOPLE.", "[YEARS] YEARS IN THE TRADE AND NOT ONE NIGHT IN A CELL. ASK ME HOW."}};
static const char* const ORIGIN[OR_N] = {
    "I WAS BORN IN [HOME], AND I'LL BE BURIED HERE IF THE DREAM ALLOWS.",
    "I CAME HERE FROM [LAND] AS A [CHILD] AND NEVER WENT BACK.",
    "THE DREAM WASHED ME UP HERE, LIKE IT DID YOU. I DON'T REMEMBER BEFORE.",
    "MY PEOPLE WERE WAYFOLK. I'M THE FIRST OF US TO STAY PUT."};
static const char* const BOND[BO_N] = {
    "THERE'S NO ONE AT HOME BUT THE CAT, AND SHE DOESN'T CARE FOR ME.",
    "MY [SPOUSE], [KIN], WOULD TELL YOU I WORK TOO HARD. [KINSHE]'S RIGHT.",
    "I LOST MY [SPOUSE], [KIN], SOME WINTERS BACK. I STILL SET TWO CUPS.",
    "THERE'S [KIN]... BUT DON'T YOU SAY A WORD. NOT ONE.",
    "I'VE [N] LITTLE ONES AND NOT ONE OF THEM LISTENS.",
    "MY [SIB] [KIN] WALKED INTO THE DREAM AND NEVER WROTE. I STILL WATCH THE ROAD.",
    "MY OLD [PARENT] LIVES WITH ME. SHARPER THAN ME, STILL."};

static const char* const ORIGIN_AWAY[OR_N] = {
    "I'M FROM [HOME]. IT'S A LONG WAY BACK, AND FURTHER EVERY YEAR.",
    "I CAME FROM [LAND] AS A [CHILD]. I NEVER QUITE STOPPED TRAVELLING.",
    "THE DREAM WASHED ME UP, LIKE IT DID YOU. I'VE BEEN WALKING EVER SINCE.",
    "MY PEOPLE WERE WAYFOLK. THE ROAD'S THE ONLY HOUSE I'VE EVER KEPT."};

void lifeOf(const Person& p, char* out, int n) {
    char a[160], b[160], c[200];
    expandLore((p.away ? ORIGIN_AWAY : ORIGIN)[p.origin % OR_N], p, a, sizeof a);
    const char* tr = TRADE[p.role % RO_N][p.age % 3];
    if (!tr[0]) tr = TRADE[p.role % RO_N][1];
    expandLore(tr, p, b, sizeof b);
    uint32_t h = hash32(p.id ^ 0x71Fu);
    // the third line: who they love, what they're soft for, what they fear, what they hope; or where a scar came from
    static const char* const COLOUR[5] = {"I'M SOFT FOR [LOVE]. EVERYONE HAS SOMETHING.", "IF YOU WANT TO KNOW ME: [LOVE]. THAT'S ALL OF IT.",
                                          "I'M NOT AFRAID OF MUCH. [FEAR], MAYBE.", "WHAT I WANT? [HOPE].", "ONE DAY I'D LIKE [HOPE]. ONE DAY."};
    if ((p.marks & kit::KF_SCAR) && h % 2u == 0) snprintf(c, sizeof c, "%s", p.role == RO_HUNTER ? "THE SCAR? A THORNWOLF, THE WINTER I WAS SIXTEEN. IT CAME OFF WORSE." :
                                                                          p.role == RO_SMITH ? "THE SCAR'S FROM A BLADE THAT DIDN'T WANT TO BE MADE." :
                                                                          p.role == RO_THIEF ? "THE SCAR? I WAS SLOW, ONCE. ONCE." : "THE SCAR'S A HOLLOW'S. I'M STILL HERE. IT ISN'T.");
    else if (h % 3u == 0) expandLore(BOND[p.bond % BO_N], p, c, sizeof c);
    else expandLore(COLOUR[(h >> 4) % 5u], p, c, sizeof c);
    if (h & 8u) snprintf(out, n, "%s %s %s", b, a, c); else snprintf(out, n, "%s %s %s", a, b, c);
}

void introduce(const Person& p, char* out, int n) {
    char first[12]; firstOf(p.name, first, sizeof first);
    static const char* const ROLE_IS[RO_N] = {"THE BARLEY'S MINE, AND THE MUD.", "I KEEP THE MILL.", "I'M THE SMITH. MIND THE SPARKS.",
        "THE INN'S MINE. SO ARE THE RULES.", "I KEEP THE WATCH HERE.", "I KEEP THE LAMPS AT THE SHRINE.", "I HUNT FOR [HOME].",
        "I DIG FOR WHOEVER PAYS.", "I KEEP THE RECORDS. SUCH AS THEY ARE.", "I BUY, I SELL, I SMILE.", "I WEAVE.", "I'M OLDER THAN MOST OF [HOME].",
        "I'M NOBODY. REMEMBER THAT."};
    static const char* const ROAD_IS[RO_N] = {"I'M WALKING HOME FROM MARKET. THE LONG WAY, AS IT TURNS OUT.", "I'M CARRYING SEED-CORN TO MY [SIB]. IT'S HEAVIER THAN IT LOOKS.",
        "I MEND POTS AND BLADES WHEREVER THE ROAD TAKES ME.", "I'M LOOKING FOR AN INN TO BUY. OR ONE TO DRINK IN.", "I SELL MY SPEAR TO WHOEVER'S FRIGHTENED. EVERYONE, LATELY.",
        "I'M WALKING TO EVERY SHRINE IN THE DREAM. I'VE LOST COUNT TWICE.", "I FOLLOW THE DEER. THEY DON'T KEEP TO ROADS.", "I'M LOOKING FOR A SEAM NOBODY'S CLAIMED.",
        "I COPY WHAT THE STONES SAY BEFORE THEY FORGET IT.", "I CARRY WHAT ONE TOWN HAS TO THE NEXT TOWN THAT WANTS IT.", "I TRADE CLOTH FOR STORIES. THE CLOTH'S BETTER.",
        "I'M GOING BACK TO [HOME], TO SEE IF IT'S STILL THERE.", "I'M JUST PASSING THROUGH. YOU'D BE SURPRISED HOW OFTEN THAT'S TRUE."};
    char r[80]; expandLore((p.away ? ROAD_IS : ROLE_IS)[p.role % RO_N], p, r, sizeof r);
    snprintf(out, n, "I'M %s. %s", first, r);
}

// ================================================================================================ talk
static int dayOf() { return (int)(L->s.nights); }

void smallTalk(const Person& p, char* out, int n) {
    const Scene& sc = g_scene;
    const float tod = todNow();
    const char* c[20]; int k = 0;
    char deed[140]; deed[0] = 0;
    char hook[140]; hook[0] = 0;
    // the weather and the hour
    if (sc.storm > 0.4f) c[k++] = "STAY UNDER A ROOF TILL THAT PASSES. THE DREAM THROWS LIGHTNING AT WHOEVER'S TALLEST.";
    else if (sc.rain > 0.4f) c[k++] = p.age == 2 ? "LISTEN TO IT COME DOWN. GOOD FOR THE ROOTS. BAD FOR MY KNEES." : "RAIN AGAIN. THE ROOF'S GOT AN OPINION ABOUT IT.";
    if (sc.fog > 0.5f) c[k++] = "FOG LIKE THIS, THE DREAM COMES RIGHT UP TO THE DOOR AND LISTENS.";
    if (tod < 0.28f && tod > 0.18f) c[k++] = "UP WITH THE LARKS? MOST STRANGERS SLEEP TILL THE SUN'S EMBARRASSED FOR THEM.";
    if (isNight()) c[k++] = p.traits & TR_ANXIOUS ? "YOU SHOULDN'T BE OUT. NOBODY SHOULD. THE HOLLOWS LIKE THE DARK." : "LATE TO BE WALKING. KEEP TO THE LIGHT ON THE WAY HOME.";
    if (tod > 0.68f && tod < 0.8f) c[k++] = "LOOK AT THAT SKY. EVERY EVENING IT TRIES SOMETHING NEW.";
    // the land itself
    if (sc.snowy > 0.5f || sc.tundra > 0.5f) c[k++] = "COLD ENOUGH TO CRACK A KETTLE. YOU GET USED TO IT. YOU DON'T.";
    if (sc.japan > 0.5f) c[k++] = "THE LANTERN-FOLK UP THE HILL LIT THEIR PAPER LAMPS LAST NIGHT. FOR THE DEAD, OR FOR THE MOTHS. NOBODY'S SURE.";
    if (sc.desert > 0.5f) c[k++] = "OUT HERE WATER'S DEARER THAN GLIMMER. DRINK BEFORE YOU'RE THIRSTY.";
    if (sc.oceanNear > 0.4f) c[k++] = "THE SEA'S BEEN SAYING SOMETHING ALL WEEK. I WISH I SPOKE IT.";
    if (sc.tropical > 0.5f) c[k++] = "THE RAIN HERE'S WARM AS BATHWATER, AND THE FROGS NEVER SHUT UP.";
    if (sc.karst > 0.5f) c[k++] = "THESE HILLS ARE HOLLOW. PUT YOUR EAR TO THE ROCK AND YOU'LL HEAR WATER, OR SOMETHING.";
    if (sc.forestNear > 0.6f) c[k++] = "THE TREES ARE CLOSER THAN THEY WERE LAST YEAR. I'D SWEAR IT.";
    // what you've done: news travels
    for (int i = 0; i < L->s.nKnown; i++) {
        const Known& kn = L->s.known[i];
        if (!(kn.flags & KN_CLEARED)) continue;
        float dx = kn.x - p.homeX, dy = kn.y - p.homeY;
        if (dx * dx + dy * dy > 260.f * 260.f) continue;
        Site st = siteFromKnown(i);
        snprintf(deed, sizeof deed, "THEY SAY YOU QUIETED %s. %s", st.name, p.traits & TR_GRUFF ? "TOOK YOUR TIME ABOUT IT." : p.traits & TR_MERRY ? "SOMEONE OWES YOU A DRINK. NOT ME." : "I SLEPT THROUGH LAST NIGHT. FIRST TIME IN A MONTH.");
        c[k++] = deed;
        break;
    }
    if (L->s.level >= 8) c[k++] = "YOU'VE THE LOOK OF SOMEONE WHO'S WALKED THROUGH A HUNDRED WORLDS AND KEPT THEIR BOOTS.";
    if (L->s.worlds >= 3) c[k++] = "I'D SWEAR I'VE MET YOU BEFORE. SAME FACE, DIFFERENT [HOME]. THE DREAM DOES THAT.";
    // the ones the roads talk about, until you've met them: where and when to look
    if (L->s.thread[2] == 0 && !isNight()) c[k++] = "A WOMAN COMES THROUGH THE VILLAGES AFTER DARK WITH A JAR OF MOTHS, SINGING TO THEM. ILSABET. HARMLESS, I THINK.";
    if (L->s.thread[1] == 0 && L->s.level >= 2) c[k++] = "THERE'S A KNIGHT ON THE ROADS AT DUSK, ASKING STRANGERS HIS OWN NAME. NOBODY'S BEEN ABLE TO TELL HIM.";
    // something near their home
    if (!(hash32(p.homeSeed) & 3u)) {
        Hooks hk = hooksFor(p.homeSeed ^ 0x1u, ST_LAIR);
        snprintf(hook, sizeof hook, "%s %s HAS BEEN SEEN ON THE ROAD AGAIN. %s", p.traits & TR_BRAVE ? "IF YOU'RE HUNTING," : "MIND YOURSELF:", hk.keeper,
                 p.traits & TR_BRAVE ? "I'D COME WITH YOU IF I WERE YOUNGER." : "LOCK YOUR DOOR TONIGHT.");
        c[k++] = hook;
    }
    // their own life, peeking through
    static const char* const ROLE_TALK[RO_N][2] = {
        {"THE BARLEY'S COMING IN THIN. THE DREAM GIVES AND THE DREAM SULKS.", "IF YOU SEE A GOOSE WITH A BLUE RIBBON, SHE'S MINE AND SHE'S A LIAR."},
        {"THE WHEEL'S SINGING A NEW NOTE. EITHER THE RIVER'S CHANGED OR I HAVE.", "EVERYONE WANTS FLOUR, NOBODY WANTS TO CARRY IT."},
        {"THIS BLADE'S FOR THE WARDENS. THEY PAY LATE AND COMPLAIN EARLY.", "GOOD IRON'S GETTING SCARCE. THE MINES DIG DEEPER AND BRING UP STRANGER."},
        {"A BARD CAME THROUGH LAST WEEK. SANG ABOUT YOU, I THINK. OR SOMEONE WITH YOUR HAT.", "THE ALE'S GOOD THIS MONTH. DON'T ASK WHAT'S IN IT."},
        {"QUIET NIGHT. I DON'T TRUST QUIET NIGHTS.", "IF YOU SEE A HOLLOW, DON'T BE BRAVE. BE LOUD."},
        {"THE LAMPS BURN BLUE WHEN SOMETHING'S LISTENING. THEY'VE BEEN BLUE ALL WEEK.", "KNEEL WHEN YOU'RE HURT. THE SHRINE ISN'T PARTICULAR WHO."},
        {"THE DEER ARE MOVING EARLY. SOMETHING'S PUSHING THEM.", "THERE'S A WOLF OUT THERE WITH A WHITE EAR. I'VE BEEN AFTER HER TWO YEARS."},
        {"WE BROKE INTO A HALL DOWN THERE. WALLS LIKE GLASS. WE WALLED IT UP AGAIN.", "THE CANARY STOPPED SINGING ON TUESDAY. THEN IT STARTED AGAIN, BACKWARDS."},
        {"I'M WRITING A HISTORY OF THIS PLACE. IT KEEPS CHANGING BEFORE I FINISH A CHAPTER.", "DID YOU KNOW THE STANDING STONES REMEMBER WHO PASSED? THEY DO."},
        {"PRICES ARE UP. THE DREAM'S BEEN STINGY WITH THE ROADS.", "BRING ME SOMETHING STRANGE AND I'LL PAY STRANGE."},
        {"I'M WEAVING A CLOAK FOR A WEDDING. THE BRIDE KEEPS CHANGING HER MIND, AND HER GROOM.", "WOAD FOR SORROW, MADDER FOR LUCK. EVERYONE KNOWS THAT."},
        {"WHEN I WAS A [CHILD], THE ROAD WENT THE OTHER WAY ROUND THE HILL.", "THE YOUNG ONES THINK THE DREAM'S NEW. IT'S OLDER THAN THE SKY."},
        {"I DIDN'T SEE YOU. YOU DIDN'T SEE ME. LOVELY ARRANGEMENT.", "IF YOU'VE ANYTHING THAT FELL OFF SOMETHING, I'M BUYING."}};
    c[k++] = ROLE_TALK[p.role % RO_N][(p.id >> 3) & 1u];
    if (p.quirk == 6) c[k++] = "HEAR THAT? A WREN. NO - A WREN PRETENDING TO BE A THRUSH. CHEEKY.";
    if (p.love == 0) c[k++] = "IF YOU EVER COME BY HONEY CAKES, I'D TRADE YOU A SECRET FOR ONE.";
    if (!k) c[k++] = "FINE DAY. OR IT WILL BE.";
    // the ones that are about now come first; otherwise the day decides
    uint32_t pick = hash32(p.id ^ (uint32_t)dayOf() * 2654435761u ^ (uint32_t)(L->t / 45.f));
    int i = (sc.storm > 0.4f || sc.rain > 0.4f || isNight()) && (pick & 1u) ? 0 : (int)(pick % (uint32_t)k);
    expandLore(c[i], p, out, n);
}

void gossip(const Person& p, char* out, int n) {
    // a neighbour: another of the same place
    int other = (p.slot + 1 + (int)(hash32(p.id ^ (uint32_t)dayOf()) % 3u)) % 6;
    if (other == p.slot) other = (other + 1) % 6;
    Person q = personAt(p.homeSeed, p.homeKind, p.homeX, p.homeY, other);
    char first[12]; firstOf(q.name, first, sizeof first);
    uint32_t rel = hash32(p.id ^ q.id) % 7u;
    const char* qp = shePron(q, 0); const char* qo = shePron(q, 1); const char* qs = shePron(q, 2);
    char line[220];
    switch (rel) {
        case 0: snprintf(line, sizeof line, "%s THE %s? MY %s. %s STOLE MY BOOTS WHEN WE WERE SMALL AND %s STILL HAS THEM.", first, ROLES[q.role].name, q.sex ? "SISTER" : "BROTHER", qp, qp); break;
        case 1: snprintf(line, sizeof line, "%s? ...%s HAS A WAY OF LAUGHING. THAT'S ALL. WHY ARE YOU LOOKING AT ME LIKE THAT?", first, qp); break;
        case 2: snprintf(line, sizeof line, "DON'T TRUST %s. %s SMILES WITH %s TEETH AND NOT %s EYES.", first, qp, qs, qs); break;
        case 3: snprintf(line, sizeof line, "%s AND I HAVE KNOWN EACH OTHER SINCE BEFORE THE ROAD WAS A ROAD. I'D WALK INTO THE DREAM FOR %s.", first, qo); break;
        case 4: snprintf(line, sizeof line, "%s OWES ME %d GLIMMER AND A GOOSE. TELL %s I SAID SO.", first, 3 + (int)(p.id % 9u), qo); break;
        case 5: snprintf(line, sizeof line, "%s TAUGHT ME EVERYTHING I KNOW ABOUT %s. AND A FEW THINGS I'D RATHER NOT.", first, q.role == p.role ? "THE TRADE" : "PEOPLE"); break;
        default: snprintf(line, sizeof line, "HAVE YOU MET %s, THE %s? %s %s.", first, ROLES[q.role].name, qp, q.traits & TR_GRUFF ? "BITES, BUT ONLY IN WINTER" : q.traits & TR_MERRY ? "COULD MAKE A FUNERAL LAUGH" : q.traits & TR_PIOUS ? "PRAYS FOR ALL OF US. SOMEONE HAS TO" : "WOULD GIVE YOU THE COAT OFF ANYONE'S BACK"); break;
    }
    if (p.away) {                                                    // a traveller's neighbours are a long way back
        char home[22]; siteName(p.homeKind, p.homeSeed, home, sizeof home);
        char t[240]; snprintf(t, sizeof t, "BACK IN %s... %s", home, line); snprintf(line, sizeof line, "%s", t);
    }
    if (p.traits & TR_GRUFF && rel != 2) { char t[240]; snprintf(t, sizeof t, "%s NOT THAT IT'S YOUR BUSINESS.", line); snprintf(line, sizeof line, "%s", t); }
    snprintf(out, n, "%s", line);
}

}   // namespace rpg
}   // namespace mantis
