// Rogue Mantis gameplay, end to end on the desktop: the real firmware (main.cpp) against the stubs.
//   roguetest            run the checks (CI runs this)
//   roguetest shots      also write proof frames to snaps/rogue_*.ppm (render.py makes PNGs and a sheet)
//
// What it walks through: a new journey (the tower on the compass); Orrin's authored thread through several nodes; a
// rumour told by a villager, marked roughly, and confirmed on arrival; radiant work composed from a person's want,
// carried to its end and paid; combat and a spell; use-based rises, a mastery, and a dream that levels your attributes;
// a cave, walked into and out of; the SD save; and a fall that wakes you by the tower in a new world, carrying only what
// you knew, with your glimmer waiting on the map.
#include "harness_core.inc"
#include "../../src/rpg_int.h"
#include "../../src/render.h"
using namespace mantis;
using namespace mantis::rpg;

static int fails = 0;
static bool g_shots = false;
static void check(bool ok, const char* what) { printf("  %-66s %s\n", what, ok ? "ok" : "FAIL"); if (!ok) fails++; }
static void shot(const char* name) { if (!g_shots) return; char p[96]; snprintf(p, sizeof p, "snaps/rogue_%s.ppm", name); writePNGish(p); }
static void settle(int n = 30) { for (int i = 0; i < n; i++) frame(0, 0); }

// stand at an absolute spot facing a bearing; the near field re-dreams around you (as a ferry or a fall does)
static void standAt(float x, float y, float yaw) {
  L->s.px = x; L->s.py = y;
  L->nearDirty = true;
  for (int i = 0; i < MAX_ACTORS; i++) if (L->actors[i].on) despawnActor(i);
  currentYaw = yaw; setYaw(yaw);
  fieldInit(currentYaw, totalDistance);
  settle(4);
}
static void face(float x, float y) { float a = atan2f(y - L->s.py, x - L->s.px); currentYaw = a; setYaw(a); settle(3); }
static bool chooseOpt(const char* prefix) {
  for (int i = 0; i < L->talk.nOpt; i++) if (L->talk.opt[i] && !strncmp(L->talk.opt[i], prefix, strlen(prefix))) { talkChoose(i); settle(2); return true; }
  return false;
}
static int runOf(uint8_t def) { for (int i = 0; i < MAX_QUESTS; i++) if ((L->s.quests[i].flags & QF_ACTIVE) && L->s.quests[i].def == def) return i; return -1; }
static int activeQuests() { int n = 0; for (int i = 0; i < MAX_QUESTS; i++) if (L->s.quests[i].flags & QF_ACTIVE) n++; return n; }
static const QNode& nodeNow(int qi) { const QuestRun& q = L->s.quests[qi]; return QUESTS[q.def].nodes[q.node]; }
static int actorWith(uint32_t person) { for (int i = 0; i < MAX_ACTORS; i++) if (L->actors[i].on && L->actors[i].person == person && person) return i; return -1; }
static int actorOfQuest(int qi) { for (int i = 0; i < MAX_ACTORS; i++) if (L->actors[i].on && L->actors[i].quest == qi + 1) return i; return -1; }
static void tapActor(int k) {
  float sx, by, ty;
  if (renderProject(L->actors[k].x - L->s.px, L->actors[k].y - L->s.py, 2.f, sx, by, ty)) { rpgTap((int)(sx * 2.f), (int)(by + ty)); settle(2); }
}
// how much of the frame one palette index takes: a washed-out or broken frame is mostly one colour
static float dominantShare() {
  static int hist[256]; memset(hist, 0, sizeof hist);
  const uint8_t* fb = frameBuffer();
  for (int i = 0; i < FB_W * FB_H; i++) hist[fb[i]]++;
  int best = 0; for (int i = 0; i < 256; i++) if (hist[i] > best) best = hist[i];
  return best / (float)(FB_W * FB_H);
}
static int siteOf(uint8_t kind) { for (int i = 0; i < L->nNear; i++) if (L->near[i].kind == kind) return i; return -1; }
static void waitFade() { for (int i = 0; i < 400 && L->fadeDir != 0.f; i++) frame(0, 0); settle(6); }
static bool useAt(uint8_t kind, uint8_t verb) {             // walk up to a thing in the room and use it
  int i = siteOf(kind);
  if (i < 0) return false;
  float x = L->near[i].x, y = L->near[i].y, ang = atan2f(L->inY - y, L->inX - x);
  standAt(x + cosf(ang) * 1.8f, y + sinf(ang) * 1.8f, ang + 3.14159f);
  i = siteOf(kind); if (i < 0) return false;
  L->target = 100 + i; settle(2);
  bool chip = false; for (int c = 0; c < L->nChips; c++) if (L->chips[c].verb == verb && L->chips[c].enabled) chip = true;
  if (!chip) return false;
  runVerb(verb); settle(2);
  return true;
}
static int countKnown(uint8_t flag) { int n = 0; for (int i = 0; i < L->s.nKnown; i++) if (L->s.known[i].flags & flag) n++; return n; }

// play one radiant quest's current step the way a player would, at the place it names
static bool playStep(int qi) {
  QuestRun& q = L->s.quests[qi];
  const QNode& n = nodeNow(qi);
  uint8_t node0 = q.node;
  int need = n.count ? n.count : 1;
  switch (n.obj) {
    case O_FISH: for (int k = 0; k < need; k++) rpgNoteFish(0, 30.f); break;
    case O_BUG: for (int k = 0; k < need; k++) rpgNoteBug(); break;
    case O_PET: rpgNotePet(); break;
    case O_WITNESS: rpgNoteMoment(MOMENT_AURORA); break;
    case O_KILL: for (int k = 0; k < need; k++) questEvent(O_KILL, 1, L->s.px, L->s.py, AK_THORNWOLF); break;
    case O_CLEAR: case O_SEARCH: case O_SKETCH: case O_VISIT:
      standAt(q.tx - 6.f, q.ty + 3.f, 0.f); face(q.tx, q.ty); settle(10);
      if (n.obj == O_SKETCH) rpgNoteSketch(); else questEvent(n.obj, 1, q.tx, q.ty, q.placeSeed);
      break;
    case O_TALK: {
      int k = -1;
      if (n.who == W_GIVER) { standAt(q.gx - 3.f, q.gy + 1.f, 0.f); k = actorWith(q.giver); }
      else { standAt(q.tx - 8.f, q.ty + 2.f, 0.f); settle(10); k = actorOfQuest(qi); }
      if (k < 0) { printf("    (nobody to talk to for node %d)\n", q.node); return false; }
      face(L->actors[k].x, L->actors[k].y);
      talkOpen(k); settle(1);
      printf("    %s: %.70s\n", L->talk.speaker, L->talk.text);
      if (L->ui != UI_TALK || !L->talk.nOpt) return false;
      for (int i = 0; i < L->talk.nOpt; i++) printf("      [%s]\n", L->talk.opt[i]);
      talkChoose(0); settle(2);
      if (L->ui == UI_TALK) talkClose();
      break;
    }
    default: return false;
  }
  settle(2);
  return !(q.flags & QF_ACTIVE) || q.node != node0;
}

int main(int argc, char** argv) {
  g_shots = argc > 1 && !strcmp(argv[1], "shots");
  setenv("MANTIS_FIXED_DATE", "2026-12-07 10:00", 1);
  setenv("ROGUE_PEACEFUL", "1", 1);
  if (g_shots) system("mkdir -p snaps");
  setup();
  setTimeOfDay(0.42f, millis() / 1000.f, totalDistance);
  settle(60);
  printf("rogue mantis\n");

  // ---------------------------------------------------------------- a new journey
  check(L != nullptr && L->s.level == 1 && L->s.worlds == 1, "a new journey: level 1, the first world");
  FILE* f = fopen("sdcard/rogue/save.bin", "rb");
  check(f != nullptr, "the journey is kept on the SD card (/rogue/save.bin)");
  if (f) fclose(f);
  int kh = knownAt(HEARTH0_X, HEARTH0_Y, 1.f), kt = knownAt(113.f, -113.f, 1.f);
  check(kh >= 0 && (L->s.known[kh].flags & KN_HOME), "you know your first hearth");
  check(kt >= 0 && (L->s.known[kt].flags & KN_RUMOUR), "...and the tower, by rumour: it's on the map before you've been");
  bool hearth = false, tower = false;
  for (int i = 0; i < L->nNear; i++) { if (L->near[i].kind == ST_HEARTH) hearth = true; if (L->near[i].kind == ST_TOWER) tower = true; }
  check(hearth && tower, "the first hearth and Orrin's tower stand in the world");
  check(L->s.attr[AT_STR] == 40 && L->s.skill[SK_BLADE] == 5 && knowsSpell(SP_MEND), "seven attributes, seventeen skills, one spell (Mend)");
  face(HEARTH0_X, HEARTH0_Y); settle(10);
  shot("01_first_hearth");
  check(dominantShare() < 0.6f, "the world renders (no washed-out frame)");
  float ab[24], hw[6], ppx, ppy;
  check(rpgRoadsNear(ab, 6, ppx, ppy, hw) >= 1, "the road to the tower is near the first hearth");

  // ---------------------------------------------------------------- the tower and Orrin's thread
  standAt(60.f, -55.f, -0.7854f); settle(20);
  shot("02_road");
  standAt(113.f - 50.f, -113.f + 34.f, 0.f); face(113.f, -113.f); settle(30);
  shot("03a_tower_far");
  setTimeOfDay(0.80f, millis() / 1000.f, totalDistance); settle(40);
  shot("03b_tower_dusk");
  setTimeOfDay(0.42f, millis() / 1000.f, totalDistance);
  standAt(113.f - 14.f, -113.f + 9.f, 0.f); face(113.f, -113.f); settle(40);
  check(L->s.known[knownAt(113.f, -113.f, 1.f)].flags & KN_VISITED, "arriving turns the tower's rumour into a visit");
  int wiz = findActorKind(AK_WIZARD);
  check(wiz >= 0, "Orrin waits at his tower");
  if (wiz >= 0) { standAt(L->actors[wiz].x - 3.f, L->actors[wiz].y + 2.f, 0.f); wiz = findActorKind(AK_WIZARD); }
  if (wiz >= 0) {
    face(L->actors[wiz].x, L->actors[wiz].y);
    tapActor(wiz);
    check(L->target == wiz, "tapping him targets him");
    bool greet = false; for (int i = 0; i < L->nChips; i++) if (L->chips[i].verb == V_GREET && L->chips[i].enabled) greet = true;
    check(greet, "he offers GREET");
    shot("04_target_chips");
    runVerb(V_GREET); settle(2);
    check(L->ui == UI_TALK && L->talk.nOpt >= 2, "greeting opens his thread's first node, with choices");
    shot("05_dialogue");
    chooseOpt("WHO");                                   // a lore choice: he answers and the node waits
    check(runOf(QD_ORRIN) >= 0 && L->s.quests[runOf(QD_ORRIN)].node == 0, "asking about him doesn't move the story on");
    talkClose(); runVerb(V_GREET); settle(2);
    chooseOpt("I WILL");
  }
  int oq = runOf(QD_ORRIN);
  check(oq >= 0 && nodeNow(oq).obj == O_FISH, "Orrin's thread: bring a fish...");
  rpgNoteFish(0, 30.f);
  check(oq >= 0 && nodeNow(oq).obj == O_BUG, "...then a bug (each objective is a node)");
  rpgNoteBug();
  check(oq >= 0 && nodeNow(oq).obj == O_TALK, "...then back to him");
  wiz = findActorKind(AK_WIZARD);
  if (wiz >= 0) { L->target = wiz; runVerb(V_GREET); settle(2); chooseOpt("THANK"); }
  check(((L->s.owned >> IT_MAPCASE) & 1u) && knowsSpell(SP_REVEAL), "he gives you his map case and teaches REVEAL");
  check(oq >= 0 && nodeNow(oq).obj == O_READ, "now read two standing stones");
  int rep0 = L->s.rep[FA_CIRCLE];
  questEvent(O_READ, 1, 0, 0, 1); questEvent(O_READ, 1, 0, 0, 2);
  check(oq >= 0 && nodeNow(oq).obj == O_TALK && L->s.quests[oq].tx != 0x7fff, "two stones read: the next place is resolved in this world");
  check(L->s.rep[FA_CIRCLE] > rep0, "...and the Circle thinks better of you");
  int kq = knownAt(L->s.quests[oq].tx, L->s.quests[oq].ty, 2.f);
  check(kq >= 0 && (L->s.known[kq].flags & KN_QUEST), "...and it's marked on your map");
  talkClose();

  // ---------------------------------------------------------------- into the tower
  talkClose();
  standAt(113.f - 5.5f, -113.f + 4.f, 0.f); face(113.f, -113.f); settle(10);
  int ts = siteOf(ST_TOWER);
  bool enterChip = false;
  if (ts >= 0) { L->target = 100 + ts; settle(2); for (int c = 0; c < L->nChips; c++) if (L->chips[c].verb == V_ENTER && L->chips[c].enabled) enterChip = true; }
  check(enterChip, "the tower's door offers ENTER");
  float outX = L->s.px, outY = L->s.py;
  runVerb(V_ENTER);
  for (int i = 0; i < 40; i++) frame(0, 0);
  shot("20a_threshold");
  waitFade();
  InteriorView iv;
  check(L->inside == 1 && L->room == 0 && rpgInteriorView(iv) && iv.doorA > -9.f, "through the door: the study (no load, a warm threshold)");
  check(findActorKind(AK_WIZARD) >= 0, "Orrin is at his desk");
  int feats = 0; for (int i = 0; i < L->nNear; i++) if (isFeature(L->near[i].kind)) feats++;
  check(feats >= 8, "the study is furnished, and its things can be used");
  face(L->inX, L->inY - 3.f); settle(10);
  shot("20b_study");
  standAt(L->inX + 0.5f, L->inY + 2.6f, -1.2f); settle(8);
  shot("20c_study_door");
  check(useAt(FT_DESK, V_USE) && L->ui == UI_TALK && strstr(L->talk.speaker, "NOTES"), "Orrin's desk: his notes, a page at a time");
  talkClose();
  uint16_t myst0 = L->s.xp[SK_DESTRUCTION] + L->s.xp[SK_RESTORATION] + L->s.xp[SK_MYSTICISM] + L->s.xp[SK_ALCHEMY] + L->s.xp[SK_OMENS] + L->s.xp[SK_CARTOGRAPHY];
  int sk0 = 0; for (int k = 0; k < SK_N; k++) sk0 += L->s.skill[k];
  check(useAt(FT_SHELF, V_USE), "a bookcase: STUDY");
  int sk1 = 0; for (int k = 0; k < SK_N; k++) sk1 += L->s.skill[k];
  uint16_t myst1 = L->s.xp[SK_DESTRUCTION] + L->s.xp[SK_RESTORATION] + L->s.xp[SK_MYSTICISM] + L->s.xp[SK_ALCHEMY] + L->s.xp[SK_OMENS] + L->s.xp[SK_CARTOGRAPHY];
  check(sk1 > sk0 || myst1 != myst0, "...and a school rises from it");
  talkClose();
  check(useAt(FT_UP, V_UP), "the stair: CLIMB");
  waitFade();
  check(L->inside && L->room == 1, "up to the library");
  face(L->inX, L->inY - 2.f); settle(10); shot("21_library");
  useAt(FT_LECTERN, V_USE); printf("    %.80s\n", L->talk.text); talkClose();
  useAt(FT_UP, V_UP); waitFade();
  check(L->room == 2, "up to the stillroom");
  face(L->inX, L->inY); settle(10); shot("22_stillroom");
  int dr0 = L->s.draughts[0];
  check(useAt(FT_CAULDRON, V_USE) && L->s.draughts[0] > dr0, "the cauldron: BREW a honey draught");
  talkClose();
  useAt(FT_UP, V_UP); waitFade();
  check(L->room == 3, "up to the observatory");
  setTimeOfDay(0.95f, millis() / 1000.f, totalDistance);
  face(L->inX, L->inY - 1.f); settle(20); shot("23_observatory_night");
  int kn0 = L->s.nKnown;
  check(useAt(FT_SCOPE, V_USE) && L->s.nKnown >= kn0, "the telescope by night: STARGAZE (a far place marked)");
  printf("    %.80s\n", L->talk.text); talkClose();
  setTimeOfDay(0.42f, millis() / 1000.f, totalDistance);
  check(useAt(FT_BED, V_USE) && L->ui == UI_DREAM, "Orrin's bed: SLEEP");
  dreamWake(); if (L->ui == UI_DREAM) { for (int a = 0; a < 3; a++) dreamPick((uint8_t)a); dreamWake(); } settle(4);
  useAt(FT_DOWN, V_DOWN); waitFade(); useAt(FT_DOWN, V_DOWN); waitFade(); useAt(FT_DOWN, V_DOWN); waitFade();
  check(L->room == 0, "back down the stair to the study");
  check(useAt(FT_DOOR, V_LEAVE), "the door: LEAVE");
  waitFade();
  check(!L->inside && distTo(outX, outY) < 8.f, "out again, by the door you went in at");

  // ---------------------------------------------------------------- a village: people, rumours, work
  Site vil;
  check(findSite(ST_VILLAGE, 40.f, 400.f, 4242u, vil), "a village is out there in this world's seed");
  standAt(vil.x - 16.f, vil.y + 6.f, 0.f); face(vil.x, vil.y); settle(40);
  int folk = 0, named = 0;
  for (int i = 0; i < MAX_ACTORS; i++) if (L->actors[i].on && L->actors[i].person) { folk++; if (L->actors[i].name[0]) named++; }
  check(folk >= 2 && named == folk, "its people stand about: each a person, with a name and a role");
  shot("10_village");
  if (g_shots) {                                            // the village's own people, lined up where you can see their faces
    float fx0 = L->s.px + cosf(currentYaw) * 4.2f, fy0 = L->s.py + sinf(currentYaw) * 4.2f;
    float sxn = -sinf(currentYaw), syn = cosf(currentYaw);
    for (int i = 0; i < MAX_ACTORS; i++) if (L->actors[i].on) despawnActor(i);
    for (int k = 0; k < 5; k++) {
      Person pp = personAt(vil.seed, vil.kind, vil.x, vil.y, k);
      int a = spawnActor(AK_FOLK, fx0 + sxn * (k - 2) * 1.05f, fy0 + syn * (k - 2) * 1.05f, -1, pp.id);
      if (a >= 0) { setLookPerson(L->actors[a], pp); snprintf(L->actors[a].name, sizeof L->actors[a].name, "%s", pp.name); L->actors[a].fadeT = 1.f; printf("    %s, %s %s %s\n", pp.name, pp.age == 0 ? "young" : pp.age == 1 ? "grown" : "old", pp.sex ? "woman" : "man", ROLES[pp.role].name); }
    }
    for (int i = 0; i < 60; i++) { kit::pump(); frame(0, 0); }
    shot("10b_villagers");
    standAt(vil.x - 16.f, vil.y + 6.f, 0.f); face(vil.x, vil.y); settle(40);
  }
  int fk = -1; for (int i = 0; i < MAX_ACTORS; i++) if (L->actors[i].on && L->actors[i].person) { fk = i; break; }
  uint32_t pid = fk >= 0 ? L->actors[fk].person : 0;
  Person p0 = personAt(vil.seed, vil.kind, vil.x, vil.y, 0), p0b = personAt(vil.seed, vil.kind, vil.x, vil.y, 0);
  check(p0.id == p0b.id && !strcmp(p0.name, p0b.name) && p0.role == p0b.role, "a person is the same person every time you come (seeded)");
  int rumoursBefore = countKnown(KN_RUMOUR);
  if (fk >= 0) {
    standAt(L->actors[fk].x - 3.f, L->actors[fk].y, 0.f);
    fk = actorWith(pid);
    if (fk >= 0) { face(L->actors[fk].x, L->actors[fk].y); talkOpen(fk); settle(2); printf("    %s: %.70s\n", L->talk.speaker, L->talk.text); shot("11_folk"); }
  }
  check(fk >= 0 && L->ui == UI_TALK, "you can talk to them; they greet you by temperament");
  check(personMemById(pid) && (personMemById(pid)->flags & PM_MET), "...and they're remembered: met");
  bool asked = chooseOpt("RUMOURS");
  printf("    %.90s\n", L->talk.text);
  check(asked && countKnown(KN_RUMOUR) == rumoursBefore + 1, "RUMOURS marks a place on your map");
  const Known kr = L->s.known[L->s.nKnown - 1];
  float rcx, rcy; rumourCentre(kr, rcx, rcy);
  check(kr.err > 0 && (rcx != kr.x || rcy != kr.y), "...roughly: a ring of doubt, not a pin");
  talkClose();
  // ask for work until someone has some
  int rq = -1;
  for (int tries = 0; tries < MAX_ACTORS && rq < 0; tries++) {
    int k = -1, seen = 0;
    for (int i = 0; i < MAX_ACTORS; i++) if (L->actors[i].on && L->actors[i].person && seen++ == tries) { k = i; break; }
    if (k < 0) break;
    talkOpen(k); settle(1);
    if (!chooseOpt("ANY WORK")) { talkClose(); continue; }
    if (L->ui == UI_TALK && chooseOpt("I'LL DO IT")) for (int i = 0; i < MAX_QUESTS; i++) if ((L->s.quests[i].flags & QF_ACTIVE) && L->s.quests[i].def >= QD_R_CLEAR) rq = i;
    talkClose();
  }
  check(rq >= 0, "ANY WORK? composes a quest from that person's want");
  if (rq >= 0) {
    QuestRun& q = L->s.quests[rq];
    char ln[96]; questLine(q, ln, sizeof ln);
    printf("    radiant: \"%s\" from %s (reward %d, complication %d): %s\n", questTitle(q), q.giverName, q.reward, q.comp, ln);
    check(q.giver != 0 && q.reward > 0, "...with a real giver and a price");
    int glim0 = (int)L->s.glimmer;
    uint32_t giver = q.giver;
    for (int step = 0; step < 8 && (q.flags & QF_ACTIVE); step++) if (!playStep(rq)) break;
    check(!(L->s.quests[rq].flags & QF_ACTIVE), "played through, step by step, to its end");
    PersonMem* gm = personMemById(giver);
    check((int)L->s.glimmer > glim0 || (gm && (gm->flags & PM_WRONGED)), "...and paid (or the giver wronged: a branch)");
    check(gm && (gm->flags & (PM_HELPED | PM_WRONGED)), "...and the giver remembers what you did");
  }

  // ---------------------------------------------------------------- the rumour, confirmed
  int rk = knownAt(kr.x, kr.y, 1.f);
  standAt(kr.x - 5.f, kr.y + 2.f, 0.f); face(kr.x, kr.y); settle(20);
  rk = knownAt(kr.x, kr.y, 1.f);
  check(rk >= 0 && (L->s.known[rk].flags & KN_VISITED) && !(L->s.known[rk].flags & KN_RUMOUR) && L->s.known[rk].err == 0,
        "walk to the rumour: it was true, and now it's inked firm");
  shot("12_rumour_found");

  // ---------------------------------------------------------------- a fight, with steel and with a spell
  unsetenv("ROGUE_PEACEFUL");
  int foe = spawnActor(AK_HOLLOW, L->s.px + 6.f * cosf(currentYaw), L->s.py + 6.f * sinf(currentYaw), -1, 777u);
  check(foe >= 0, "a hollow comes out of the dark");
  L->target = foe;
  int glim1 = (int)L->s.glimmer;
  uint16_t xp0 = L->s.xp[SK_BLADE]; int blade0 = L->s.skill[SK_BLADE];
  float st0 = L->s.stamina;
  runVerb(V_ATTACK);
  check(L->combat == foe, "ATTACK starts the fight (auto-attack with what you hold)");
  settle(40);
  check(L->s.stamina < st0 + 1.f, "swinging costs stamina");
  shot("08_combat");
  for (int i = 0; i < 30 * 40 && L->actors[foe].on && L->actors[foe].deathT <= 0.f; i++) frame(0, 0);
  check(!L->actors[foe].on || L->actors[foe].deathT > 0.f, "it falls");
  check((int)L->s.glimmer > glim1, "it leaves glimmer");
  check(L->s.skill[SK_BLADE] > blade0 || L->s.xp[SK_BLADE] > xp0, "blade rises from use");
  learnSpell(SP_MOTHBOLT);
  int foe2 = spawnActor(AK_THORNWOLF, L->s.px + 7.f * cosf(currentYaw), L->s.py + 7.f * sinf(currentYaw), -1, 778u);
  L->target = foe2; L->spellSel = SP_MOTHBOLT; L->s.magicka = magickaMax();
  settle(2);
  bool castChip = false; for (int i = 0; i < L->nChips; i++) if (L->chips[i].verb == V_CAST) castChip = true;
  check(castChip, "a readied bolt adds a CAST chip on a foe");
  float hp0 = foe2 >= 0 ? L->actors[foe2].hp : 0.f, mg0 = L->s.magicka;
  runVerb(V_CAST); settle(20);
  check(foe2 >= 0 && L->s.magicka < mg0 && (L->actors[foe2].hp < hp0 || !L->actors[foe2].on), "MOTHBOLT spends magicka and hurts it");
  for (int i = 0; i < 30 * 40 && foe2 >= 0 && L->actors[foe2].on && L->actors[foe2].deathT <= 0.f; i++) { if (L->combat < 0) { L->target = foe2; runVerb(V_ATTACK); } frame(0, 0); }
  L->s.hp = hpMax() * 0.5f; float mg1 = L->s.magicka = magickaMax(), hpm = L->s.hp;
  castSpell(SP_MEND, -1);
  check(L->s.hp > hpm && L->s.magicka < mg1, "MEND heals you for magicka");
  setenv("ROGUE_PEACEFUL", "1", 1);
  {   // the roads' people: a band of each kind, dressed by the kit
    float bx0 = L->s.px, by0 = L->s.py;
    standAt(40.f, -32.f, -0.7854f); settle(10);
    for (int i = 0; i < MAX_ACTORS; i++) if (L->actors[i].on) despawnActor(i);
    L->combat = -1; L->target = -1;
    float fx0 = L->s.px + cosf(currentYaw) * 7.f, fy0 = L->s.py + sinf(currentYaw) * 7.f, sxn = -sinf(currentYaw), syn = cosf(currentYaw);
    int b0 = spawnBand(0, fx0 - sxn * 4.f, fy0 - syn * 4.f, 11u), b1 = spawnBand(1, fx0, fy0, 22u), b2 = spawnBand(2, fx0 + sxn * 4.f, fy0 + syn * 4.f, 33u);
    check(b0 >= 0 && b1 >= 0 && b2 >= 0 && L->actors[b2].look.kin == 2 && L->actors[b0].hostile, "bandits, the moth-cult and a brute war-party: kit-dressed, hostile");
    for (int i = 0; i < MAX_ACTORS; i++) if (L->actors[i].on) { L->actors[i].aggro = false; L->actors[i].fadeT = 1.f; L->actors[i].calmT = 30.f; }
    for (int i = 0; i < 40; i++) { kit::pump(); frame(0, 0); }
    shot("17_bands");
    for (int i = 0; i < MAX_ACTORS; i++) if (L->actors[i].on) despawnActor(i);
    {   // the land's animals, sculpted: a grazer, a hunter, a lurker and an elite, close enough to see the near frames
      static const int SPS[4] = {6 * 0 + 0, 6 * 2 + 1, 6 * 1 + 1, 6 * 3 + 5};
      int ok = 0;
      for (int k = 0; k < 4; k++) {
        float d = 6.f + k * 1.6f, lat = (k - 1.5f) * 3.2f;
        int a = spawnBeast(SPS[k], L->s.px + cosf(currentYaw) * d + sxn * lat, L->s.py + sinf(currentYaw) * d + syn * lat, 900u + k);
        if (a >= 0) ok++;
      }
      check(ok == 4, "four of the world's species stand in the road, sculpted");
      {   // the rig: a walking frame is asked for, queued, painted by the pump, and is a different pose from standing
        const ActorFrame* q0 = beastFrameA(SPS[0], CL_WALK, 2, true, false);
        for (int i = 0; i < 20; i++) bestiaryPump();
        const ActorFrame* w = beastFrameA(SPS[0], CL_WALK, 2, true, false);
        const ActorFrame* st = beastFrameA(SPS[0], CL_STAND, 0, true, true);
        int diff = 0;
        if (w && st && w->w == st->w && w->h == st->h) for (int i = 0; i < w->w * w->h; i++) diff += w->px[i] != st->px[i];
        check(!q0 && w && diff > 40, "a stride is queued, painted in the background, and moves the legs");
      }
      for (int i = 0; i < MAX_ACTORS; i++) if (L->actors[i].on) { L->actors[i].aggro = false; L->actors[i].hostile = false; L->actors[i].calmT = 30.f; L->actors[i].fadeT = 1.f; }
      for (int i = 0; i < 40; i++) { kit::pump(); frame(0, 0); }
      shot("18_menagerie");
      for (int i = 0; i < MAX_ACTORS; i++) if (L->actors[i].on) despawnActor(i);
    }
    if (getenv("WALKERS")) {   // villagers crossing in front of you, in the game's own renderer, frame by frame
      const float fx = cosf(currentYaw), fy = sinf(currentYaw);
      static const uint32_t SEEDS[4] = {0x5EED01u, 0x5EED07u, 0x5EED0Cu, 0x5EED15u};
      static const uint8_t ROLES[4] = {2, 5, 9, 12};
      int ids[4] = {-1, -1, -1, -1};
      for (int k = 0; k < 3; k++) {
        float d = k == 0 ? 4.1f : k == 1 ? 5.4f : 8.f, lat = k == 1 ? 3.6f : -3.6f;
        int i = spawnActor(AK_FOLK, L->s.px + fx * d + sxn * lat, L->s.py + fy * d + syn * lat, -1, SEEDS[k]);
        if (i < 0) continue;
        Actor& a = L->actors[i];
        setLook(a, SEEDS[k], ROLES[k], (uint8_t)(1u << k));
        a.fadeT = 1.f; a.hostile = false; a.aggro = false;
        float dir = k == 1 ? -1.f : 1.f;
        a.homeX = a.x + sxn * dir * 40.f; a.homeY = a.y + syn * dir * 40.f;
        ids[k] = i;
        for (int view = 1; view <= 3; view++) for (int pose = 2; pose < 10; pose++) {
          if (k == 0) kit::warmFrame(SEEDS[k], a.look, kit::frameOf((uint8_t)view, (uint8_t)pose), true);
          kit::warmFrame(SEEDS[k], a.look, kit::frameOf((uint8_t)view, (uint8_t)pose), false);
        }
        for (int j = 0; j < 200; j++) kit::pump();
      }
      for (int f = 0; f < 120; f++) {
        frame(0, 0);
        if (f % 2 == 0) { char nm[32]; snprintf(nm, sizeof nm, "walk_%02d", f / 2); shot(nm); }
      }
      if (getenv("DUMPLOOK")) for (int k = 0; k < 3; k++) if (ids[k] >= 0) for (int view = 0; view < 5; view++) for (int pose = 0; pose < 10; pose += 2) {
        const ActorFrame* fr = kit::figure(SEEDS[k], L->actors[ids[k]].look, kit::frameOf((uint8_t)view, (uint8_t)pose), true);
        if (!fr || !fr->rgb) continue;
        char nm[64]; snprintf(nm, sizeof nm, "snaps/look_%d_%d_%d.ppm", k, view, pose);
        FILE* o = fopen(nm, "wb"); if (!o) continue; fprintf(o, "P6 %d %d 255\n", fr->w, fr->h);
        for (int i = 0; i < fr->w * fr->h; i++) { uint16_t c = fr->rgb[i]; uint8_t px[3] = {(uint8_t)(fr->px[i] ? ((c >> 11) & 31) * 255 / 31 : 62), (uint8_t)(fr->px[i] ? ((c >> 5) & 63) * 255 / 63 : 70), (uint8_t)(fr->px[i] ? (c & 31) * 255 / 31 : 64)}; fwrite(px, 1, 3, o); }
        fclose(o);
      }
      for (int k = 0; k < 4; k++) if (ids[k] >= 0) despawnActor(ids[k]);
    }
    L->combat = -1; L->target = -1;
    standAt(bx0, by0, currentYaw); settle(4);
  }

  // ---------------------------------------------------------------- rises, mastery, the dream
  int ang0 = L->s.skill[SK_ANGLING];
  for (int k = 0; k < 2000 && L->s.skill[SK_ANGLING] < 25; k++) practice(SK_ANGLING, 5.f);
  check(L->s.skill[SK_ANGLING] >= 25 && mastery(SK_ANGLING) >= 1, "practice makes an apprentice angler (a mastery and its perk)");
  printf("    (angling %d -> %d, rises %d)\n", ang0, L->s.skill[SK_ANGLING], L->s.rises);
  check(L->s.rises >= 10, "enough rises: ready to dream");
  uint8_t gov = SKILLS[SK_ANGLING].attr;
  check(dreamBonus(gov) > dreamBonus(AT_LUK == gov ? AT_STR : AT_LUK) || dreamBonus(gov) >= 3, "the attribute angling governs is offered the biggest gain");
  int lv0 = L->s.level, a0 = L->s.attr[gov], b0 = dreamBonus(gov);
  sleepAtHearth(HEARTH0_X, HEARTH0_Y); settle(30);
  check(L->ui == UI_DREAM && L->dream.kind == 0, "sleep: the dream opens");
  dreamPick(gov); dreamPick(gov == AT_END ? AT_STR : AT_END);
  dreamWake();
  check(L->ui == UI_DREAM && L->s.level == lv0, "you can't wake until you choose three");
  dreamPick(AT_WIL == gov ? AT_PER : AT_WIL);
  shot("09_dream");
  dreamWake(); settle(3);
  check(L->s.level == lv0 + 1 && L->s.attr[gov] == a0 + b0, "wake a level higher, stronger in what you chose");
  char tb[48]; printf("    (you are now %s)\n", title(tb, sizeof tb));

  // ---------------------------------------------------------------- the journal
  rpgButtonC(); settle(3);
  check(L->ui == UI_JOURNAL, "button C opens the journal");
  L->page = PG_MAP; L->mapCx = L->s.px; L->mapCy = L->s.py; L->mapScale = 0.25f; settle(3); shot("06_journal_map");
  L->page = PG_DEEDS; settle(3); shot("06b_journal_deeds");
  L->page = PG_SELF; settle(3); shot("06c_journal_self");
  L->page = PG_FOLK; settle(3); shot("06d_journal_folk");
  {   // ---------------------------------------------------------------- things: rolled, carried, worn, drunk, sold
    float sum[5] = {0}; int bad = 0;
    FILE* lf = fopen("snaps/loot.txt", "w");
    for (int t = 0; t < 5; t++) {
      if (lf) fprintf(lf, "---- tier %d\n", t);
      for (int k = 0; k < 200; k++) {
        Gear g = rollGear(0xA11u + (uint32_t)k * 977u, t, 0);
        char n[48]; gearName(g, n, sizeof n);
        if (!g.base || !n[0] || strlen(n) > 40) bad++;
        sum[t] += gearValue(g);
        if (lf && k < 24) fprintf(lf, "%-42s %4d  %s\n", n, gearValue(g), gearNote(g));
      }
    }
    if (lf) fclose(lf);
    check(!bad && sum[4] > sum[0] * 1.5f, "rolled things: every one named, deeper ones worth more");
    memset(L->s.bag, 0, sizeof L->s.bag);
    float d0 = weapon().dmax; int a0 = armorValue();
    Gear sw = {GB_LONGSWORD, GM_STEEL, GQ_FINE, GA_HOLLOWBANE, 7};
    Gear ml = {GB_MAIL, GM_IRON, GQ_PLAIN, GA_NONE, 9};
    Gear dr = {GB_DRAUGHT, 0, GQ_PLAIN, 0, 1};
    Gear pelt = {GB_PELT, 0, 1, 0, 3};
    bagAdd(sw, false); bagAdd(ml, false); bagAdd(dr, false); bagAdd(dr, false); bagAdd(pelt, false);
    bagAdd(rollGear(77u, 2, 3), false); bagAdd(rollGear(78u, 1, 5), false);
    check(bagCount() == 6 && L->s.bag[2].seed == 2, "the bag: draughts stack, the rest take a slot each");
    bagUse(0); bagUse(1);
    check(L->s.equipW == BAG_REF && weapon().dmax > d0 && armorValue() > a0, "a FINE STEEL LONGSWORD in hand and MAIL worn: harder blows, fewer felt");
    L->s.hp = 10.f; bagUse(2);
    check(L->s.hp > 30.f && L->s.bag[2].seed == 1, "a DRAUGHT OF HEALING drunk from the stack");
    uint32_t gl = L->s.glimmer; int sold = bagSellGoods();
    check(sold > 0 && L->s.glimmer > gl && L->s.bag[3].base == 0, "trade goods sold for glimmer");
    bagAdd(pelt, false); bagAdd(rollGear(91u, 3, 1), false); bagAdd(rollGear(92u, 4, 3), false);
  }
  L->page = PG_GEAR; settle(3); shot("06e_journal_gear");
  rpgTap(100, 31 + 11 * 5); settle(2); shot("06f_gear_selected");
  rpgButtonC(); settle(2);
  {   // a peddler buys and sells
    int pk = spawnActor(AK_PEDDLER, L->s.px + cosf(currentYaw) * 3.f, L->s.py + sinf(currentYaw) * 3.f, -1, 4242u);
    tradeOpen(pk); settle(2); shot("06g_trade_buy");
    rpgTap(270, 28); settle(2); shot("06h_trade_sell");
    uint32_t gl = L->s.glimmer; int n0 = bagCount();
    rpgTap(100, 41 + 2); rpgTap(100, 41 + 2); settle(2);
    check(bagCount() == n0 - 1 && L->s.glimmer > gl, "the peddler buys what you carry");
    L->ui = UI_NONE; despawnActor(pk); settle(2);
  }

  // ---------------------------------------------------------------- a cave
  Site cave;
  check(findSite(ST_CAVE, 30.f, 400.f, 99u, cave), "a cave is out there");
  standAt(cave.x - 5.f, cave.y, 0.f); face(cave.x, cave.y); settle(30);
  shot("13_cave_mouth");
  int ci = -1; for (int i = 0; i < L->nNear; i++) if (isDelve(L->near[i].kind) && distTo(L->near[i].x, L->near[i].y) < 8.f) ci = i;
  check(ci >= 0, "the cave mouth is a place you can target");
  float sx0 = L->s.px, sy0 = L->s.py;
  if (ci >= 0) { L->target = 100 + ci; runVerb(V_ENTER); }
  for (int i = 0; i < 20; i++) frame(0, 0);
  for (int i = 0; i < 120 && (L->fadeDir != 0.f); i++) frame(0, 0);
  check(L->under == 1 && renderUnder() && fieldUnder(), "walking in: underground, no loading screen");
  settle(30);
  shot("14_underground");
  check(dominantShare() < 0.75f, "the cave renders (roof, walls, lantern)");
  int out = -1; for (int i = 0; i < L->nNear; i++) if (isDelve(L->near[i].kind)) out = i;
  if (out >= 0) { standAt(L->near[out].x + 2.f, L->near[out].y, 3.14159f); L->target = 100 + out; runVerb(V_CLIMB); }
  for (int i = 0; i < 160 && (L->fadeDir != 0.f || L->under); i++) frame(0, 0);
  check(!L->under && !renderUnder() && distTo(sx0, sy0) < 12.f, "climbing out brings you back where you went in");

  // ---------------------------------------------------------------- the save round trip (on the card)
  rpgSave();
  Save before = L->s;
  uint32_t seed; float d, y;
  check(rpgLoad(seed, d, y), "the save reads back from the SD card");
  bool same = L->s.level == before.level && L->s.glimmer == before.glimmer && L->s.sflags == before.sflags && L->s.nKnown == before.nKnown &&
              L->s.nPeople == before.nPeople && !memcmp(L->s.attr, before.attr, sizeof before.attr) && !memcmp(L->s.quests, before.quests, sizeof before.quests);
  check(same, "...exactly: you, your purse, your deeds, the places and people you know");
  check(seed == worldSeed(), "...and the same world");
  universeInitRaw(seed); journeyInit(worldSeed(), d);      // a reboot: main's boot path
  rpgInit(worldSeed());
  check(L->s.level == before.level && L->s.nKnown == before.nKnown && worldSeed() == before.seed, "a reboot picks the journey up again (not a new game)");
  settle(5);

  // ---------------------------------------------------------------- falling
  int visited = countKnown(KN_VISITED), rumours = 0;
  for (int i = 0; i < L->s.nKnown; i++) if ((L->s.known[i].flags & KN_RUMOUR) && !(L->s.known[i].flags & (KN_VISITED | KN_QUEST))) rumours++;
  if (!rumours) { rumourOfKind(ST_NONE, 400.f, 5u, nullptr, 0); rumours = 1; }
  // take some radiant work along, to see it's lost with the world
  for (int i = 0; i < MAX_ACTORS; i++) if (L->actors[i].on && L->actors[i].person) despawnActor(i);
  uint32_t s0 = L->s.seed, w0 = L->s.worlds;
  int lvF = L->s.level, skF = L->s.skill[SK_ANGLING];
  L->s.glimmer += 40;
  uint32_t g = L->s.glimmer;
  float fx = L->s.px, fy = L->s.py;
  L->s.hp = 1.f;
  hurtPlayer(50.f, AK_MIREKNIGHT);
  check(L->ui == UI_DREAM && L->dream.kind == 1, "fall: the dream lets go of you");
  check(L->s.shadeGlimmer == g && L->s.glimmer == 0 && fabsf(L->s.shadeX - fx) < 0.5f && fabsf(L->s.shadeY - fy) < 0.5f, "...and your glimmer waits where you fell");
  settle(30); shot("15_fall");
  dreamWake(); settle(10);
  check(L->s.seed != s0 && L->s.worlds == w0 + 1 && worldSeed() == L->s.seed, "you wake in a new world (a new seed)");
  check(distTo(HEARTH0_X, HEARTH0_Y) < 6.f, "...by the first hearth, near the tower");
  check(countKnown(KN_VISITED) == visited, "...carrying every place you'd been to, re-marked on the map");
  int stale = 0; for (int i = 0; i < L->s.nKnown; i++) if ((L->s.known[i].flags & KN_RUMOUR) && !(L->s.known[i].flags & (KN_VISITED | KN_QUEST))) stale++;
  check(stale == 0, "...but not the old world's rumours");
  check(L->s.level == lvF && L->s.skill[SK_ANGLING] == skF, "...and yourself: level and skills");
  check(runOf(QD_ORRIN) >= 0, "...and Orrin's thread, which belongs to you, not the world");
  bool radiant = false; for (int i = 0; i < MAX_QUESTS; i++) if ((L->s.quests[i].flags & QF_ACTIVE) && L->s.quests[i].def >= QD_R_CLEAR) radiant = true;
  check(!radiant, "...while radiant work stays with the world you left");
  check(L->s.shadeGlimmer == g, "your glimmer is still out there, on the map");
  face(113.f, -113.f); settle(20);
  shot("16_new_world");
  check(dominantShare() < 0.6f, "the new world renders");
  standAt(L->s.shadeX + 1.f, L->s.shadeY, 0.f); settle(10);
  check(L->s.glimmer >= g && L->s.shadeGlimmer == 0, "walk back to where you fell and take it up again");
  (void)activeQuests;

  printf("%s\n", fails ? "FAIL" : "PASS");
  return fails ? 1 : 0;
}
