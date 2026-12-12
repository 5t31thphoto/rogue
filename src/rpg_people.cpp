// Rogue Mantis: people, factions and the story hooks seeded into places.
//
// A person is a record generated from (world seed, home place, slot): a role (what they do), a faction, two traits
// (how they are), a want (what would make them ask a stranger for help), and a name. Nothing about them is stored
// until you meet them; then their disposition toward you and what passed between you (helped, wronged, owes, lied)
// is kept. Factions keep a reputation and a rank. Every place carries hooks from its seed: who keeps a lair, what was
// lost in a ruin, whose kin lives where, who a household feuds with. Quests and rumours are built on these.
#include "rpg_int.h"
#include "universe.h"
#include <stdio.h>

namespace mantis {
namespace rpg {

const FactionDef FACTIONS[FA_N] = {
    {"", {"", "", "", ""}, ""},
    {"LANTERN WARDENS", {"WAYFARER", "FRIEND OF THE WATCH", "WARDEN", "LANTERN-CAPTAIN"}, "THE WATCH ON ROADS AND TOWN WALLS"},
    {"THE WAYFOLK",     {"STRANGER", "GUEST", "ROAD-KIN", "WAYMASTER"},           "TRADERS, FERRYFOLK, INNKEEPERS"},
    {"THE MOTH CHOIR",  {"LISTENER", "NOVICE", "CHORISTER", "CANTOR"},            "MYSTICS OF SHRINES AND STONES"},
    {"BARROW GUILD",    {"MARK", "RUNNER", "FENCE", "GRAVEKING"},                 "THIEVES, FENCES, TOMB-ROBBERS"},
    {"THE HOLLOW COURT",{"PREY", "THRALL", "COURTIER", "HOLLOW LORD"},            "THE NIGHTMARE HOST"},
    {"ORRIN'S CIRCLE",  {"VISITOR", "STUDENT", "ADEPT", "MAGISTER"},              "THE TOWER AND ITS SCHOLARS"},
};

//                 name          faction      look        trades
const RoleDef ROLES[RO_N] = {
    {"FARMER",    FA_NONE,    AK_FOLK,    false},
    {"MILLER",    FA_WAYFOLK, AK_FOLK,    false},
    {"SMITH",     FA_WARDENS, AK_MINER,   true},
    {"INNKEEPER", FA_WAYFOLK, AK_FOLK,    true},
    {"GUARD",     FA_WARDENS, AK_GUARD,   false},
    {"PRIEST",    FA_CHOIR,   AK_HERMIT,  true},
    {"HUNTER",    FA_NONE,    AK_FOLK,    false},
    {"MINER",     FA_NONE,    AK_MINER,   false},
    {"SCHOLAR",   FA_CIRCLE,  AK_FOLK,    false},
    {"MERCHANT",  FA_WAYFOLK, AK_PEDDLER, true},
    {"WEAVER",    FA_NONE,    AK_FOLK,    false},
    {"ELDER",     FA_NONE,    AK_FOLK,    false},
    {"FENCE",     FA_BARROW,  AK_CUTPURSE,true},
};

// who lives in a place, by slot: the role mix depends on the place
Person personAt(uint32_t placeSeed, uint8_t placeKind, float px, float py, int slot) {
    Person p;
    memset(&p, 0, sizeof p);
    p.id = h32(placeSeed ^ L->s.seed, (uint32_t)slot + 1u) | 1u;
    p.homeX = (int16_t)px; p.homeY = (int16_t)py; p.homeSeed = placeSeed; p.homeKind = placeKind; p.slot = (uint8_t)slot;
    uint32_t h = hash32(p.id);
    static const uint8_t TOWN[8] = {RO_INNKEEPER, RO_GUARD, RO_MERCHANT, RO_SMITH, RO_PRIEST, RO_SCHOLAR, RO_THIEF, RO_ELDER};
    static const uint8_t VILL[6] = {RO_FARMER, RO_WEAVER, RO_ELDER, RO_HUNTER, RO_MILLER, RO_FARMER};
    static const uint8_t FARM[3] = {RO_FARMER, RO_FARMER, RO_MILLER};
    // travellers: who sits at a fire, kneels at a shrine, copies a stone, or is passing through
    static const uint8_t TRAVEL[8] = {RO_HUNTER, RO_MERCHANT, RO_GUARD, RO_PRIEST, RO_SCHOLAR, RO_SMITH, RO_WEAVER, RO_THIEF};
    static const uint8_t PILGRIM[6] = {RO_PRIEST, RO_PRIEST, RO_ELDER, RO_WEAVER, RO_FARMER, RO_SCHOLAR};
    static const uint8_t STONEF[4] = {RO_SCHOLAR, RO_SCHOLAR, RO_PRIEST, RO_HUNTER};
    p.away = personIsAway(placeKind, slot) ? 1 : 0;
    if (p.away) {
        if (placeKind == ST_SHRINE) p.role = PILGRIM[(h >> 1) % 6u];
        else if (placeKind == ST_STONE) p.role = STONEF[(h >> 1) % 4u];
        else p.role = TRAVEL[(slot + (h >> 1)) % 8u];
        p.homeSeed = hash32(p.id ^ 0x40AEu); p.homeKind = ST_VILLAGE;    // from somewhere a long way back (a name, nothing near)
    } else switch (placeKind) {
        case ST_TOWN: p.role = TOWN[slot % 8]; break;
        case ST_FARM: p.role = FARM[slot % 3]; break;
        case ST_MINE: p.role = RO_MINER; break;
        default: p.role = VILL[(slot + (h & 1u)) % 6]; break;
    }
    p.faction = ROLES[p.role].faction;
    static const uint8_t T[8] = {TR_KIND, TR_GREEDY, TR_BRAVE, TR_PIOUS, TR_CURIOUS, TR_GRUFF, TR_ANXIOUS, TR_MERRY};
    p.traits = (uint8_t)(T[(h >> 4) & 7u] | T[(h >> 8) & 7u]);
    // what they want follows what they do (and a little chance)
    static const uint8_t WANT[RO_N][3] = {
        {WT_SUPPER, WT_THREAT, WT_DEER}, {WT_PARCEL, WT_SUPPER, WT_LOST}, {WT_LOST, WT_THREAT, WT_PARCEL}, {WT_SUPPER, WT_PARCEL, WT_KIN},
        {WT_BOUNTY, WT_THREAT, WT_BOUNTY}, {WT_SKY, WT_GLOW, WT_FACE}, {WT_THREAT, WT_DEER, WT_BOUNTY}, {WT_LOST, WT_THREAT, WT_KIN},
        {WT_FACE, WT_LOST, WT_SKY}, {WT_PARCEL, WT_LOST, WT_THREAT}, {WT_GLOW, WT_KIN, WT_FACE}, {WT_FEUD, WT_KIN, WT_FEUD}, {WT_LOST, WT_PARCEL, WT_LOST}};
    p.want = WANT[p.role][(h >> 12) % 3u];
    dressPerson(p);
    if (p.away && p.origin == OR_BORN && (h & 0x100u)) p.origin = OR_WAYFOLK;   // the road's own people
    personName(p.id, p.sex, p.culture, p.name, sizeof p.name);
    return p;
}
bool personIsAway(uint8_t placeKind, int slot) {
    return placeKind == ST_HEARTH || placeKind == ST_SHRINE || placeKind == ST_STONE || slot >= 6;
}

void setLookPerson(Actor& a, const Person& p) {
    kit::Look w = {p.id, p.role, p.traits, p.sex, p.age, p.culture, p.marks};
    a.look = kit::wardrobe(w); a.hasLook = true;
    kit::warm(p.id, a.look);
}
void setLook(Actor& a, uint32_t nameSeed, uint8_t role, uint8_t traits) {
    uint32_t h = hash32(nameSeed ^ 0xA9Eu);
    kit::Look w = {nameSeed, role, traits, sexOf(nameSeed), (uint8_t)(role == RO_ELDER ? 2 : (h % 6u) == 0 ? 0 : (h % 6u) == 5 ? 2 : 1), cultureAt(a.x, a.y), 0};
    a.look = kit::wardrobe(w); a.hasLook = true;
    kit::warm(nameSeed, a.look);
}

PersonMem* personMemById(uint32_t id) {
    for (int i = 0; i < L->s.nPeople; i++) if (L->s.people[i].id == id) return &L->s.people[i];
    return nullptr;
}
PersonMem* personMem(const Person& p, bool create) {
    PersonMem* m = personMemById(p.id);
    if (m || !create) return m;
    Save& s = L->s;
    if (s.nPeople >= MAX_PEOPLE) {                         // forget someone you only nodded to
        int drop = 0;
        for (int i = 0; i < s.nPeople; i++) if (!(s.people[i].flags & (PM_HELPED | PM_WRONGED | PM_OWES))) { drop = i; break; }
        for (int i = drop; i + 1 < s.nPeople; i++) s.people[i] = s.people[i + 1];
        s.nPeople--;
    }
    m = &s.people[s.nPeople++];
    memset(m, 0, sizeof *m);
    m->id = p.id; m->role = p.role; m->faction = p.faction;
    snprintf(m->name, sizeof m->name, "%s", p.name);
    int d = 0;
    if (p.traits & TR_KIND) d += 12;
    if (p.traits & TR_MERRY) d += 6;
    if (p.traits & TR_GRUFF) d -= 12;
    if (p.traits & TR_ANXIOUS) d -= 4;
    d += rep(p.faction) / 4;
    m->disp = (int8_t)(d < -100 ? -100 : d > 100 ? 100 : d);
    dirty();
    return m;
}
const char* traitWord(uint8_t t) {
    return (t & TR_GRUFF) ? "GRUFF" : (t & TR_GREEDY) ? "GRASPING" : (t & TR_ANXIOUS) ? "NERVOUS" : (t & TR_MERRY) ? "MERRY" :
           (t & TR_PIOUS) ? "PIOUS" : (t & TR_BRAVE) ? "BOLD" : (t & TR_CURIOUS) ? "CURIOUS" : "KINDLY";
}

void repChange(uint8_t f, int delta) {
    if (f == FA_NONE || f >= FA_N || !delta) return;
    int before = rep(f);
    int v = before + delta;
    L->s.rep[f] = (int8_t)(v < -100 ? -100 : v > 100 ? 100 : v);
    int rb = before < 15 ? 0 : before < 40 ? 1 : before < 75 ? 2 : 3, ra = rankOf(f) ? (rep(f) < 15 ? 0 : rep(f) < 40 ? 1 : rep(f) < 75 ? 2 : 3) : 0;
    if (ra > rb) note("THE %s: %s", FACTIONS[f].name, FACTIONS[f].ranks[ra]);
    dirty();
}
int rep(uint8_t f) { return f < FA_N ? L->s.rep[f] : 0; }
const char* rankOf(uint8_t f) {
    if (f == FA_NONE || f >= FA_N) return "";
    int r = rep(f);
    return FACTIONS[f].ranks[r < 15 ? 0 : r < 40 ? 1 : r < 75 ? 2 : 3];
}

// ------------------------------------------------------------------------------------------------ hooks
Hooks hooksFor(uint32_t placeSeed, uint8_t kind) {
    Hooks k;
    memset(&k, 0, sizeof k);
    uint32_t h = hash32(placeSeed ^ 0x400C5u);
    static const char KA[10][6] = {"GRUL", "VESK", "MORR", "SHAE", "TOLLE", "KRAI", "UTH", "NEBB", "ASHK", "RIM"};
    static const char KB[8][14] = {"THE MIRE-BORN", "THREE-FINGERS", "THE QUIET", "OF THE BARROW", "THE GREY", "THE HUNGRY", "LANTERN-EATER", "THE LAST"};
    snprintf(k.keeper, sizeof k.keeper, "%s %s", KA[h % 10u], KB[(h >> 5) % 8u]);
    static const char LOST[12][24] = {"A SILVER LOCKET", "THE MILL LEDGER", "A WEDDING RING", "GRANDFATHER'S COMPASS", "A CARVED FLUTE", "THE SHRINE BELL",
                                      "A LETTER, UNOPENED", "A CHILD'S SHOE", "THE DEED TO A FIELD", "A BLUE GLASS BEAD", "AN OLD SWORD", "A BOOK OF SONGS"};
    snprintf(k.lost, sizeof k.lost, "%s", LOST[(h >> 9) % 12u]);
    k.kinSeed = hash32(placeSeed ^ 0x4B1Du); k.rivalSeed = hash32(placeSeed ^ 0x2A1Eu);
    folkName(k.kinSeed, k.kinName, sizeof k.kinName);
    folkName(k.rivalSeed, k.rival, sizeof k.rival);
    k.keeperKind = kind == ST_LAIR ? ((h >> 13) & 1u ? AK_THORNWOLF : AK_MIREKNIGHT) : kind == ST_RUIN ? AK_CUTPURSE : kind == ST_CAVE ? AK_MOTHWRAITH : AK_HOLLOW;
    k.trouble = (uint8_t)((h >> 17) % 4u);
    return k;
}

}   // namespace rpg
}   // namespace mantis
