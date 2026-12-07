// Host tool: sample the footpath from spawn to the wizard tower and dump frames.
#include "harness_core.inc"
#include "../../src/world.h"
using namespace mantis;

// Expose a way to force absolute player position for the demo.
// world.cpp keeps s_pos static; we advance by calling worldMove along the heading.

static void shot(const char* name) {
  char p[96];
  snprintf(p, sizeof p, "snaps/%s.ppm", name);
  writePNGish(p);
  const PlayerPos& pp = worldPlayer();
  printf("%-28s  pos (%.1f, %.1f)  distToTower %.1f  yaw %.2f  D %.1f\n",
         name, pp.x, pp.y, worldDistToSite(0), currentYaw, totalDistance);
}

// Advance absolute position and journey distance along a world heading by `metres`.
static void advanceAlong(float worldAng, float metres) {
  const float step = 0.5f;
  float left = metres;
  while (left > 1e-4f) {
    float ds = left > step ? step : left;
    // Move absolute world
    worldMove(worldAng, ds);
    // Keep totalDistance in sync for biome/journey
    totalDistance += ds;
    journeyUpdate(totalDistance, worldAng, ds);
    left -= ds;
  }
  currentYaw = worldAng;
  setYaw(currentYaw);
  fieldInit(currentYaw, totalDistance);
  worldUpdateField(currentYaw, totalDistance);
  // A few settled frames so render/scene catch up
  for (int i = 0; i < 6; i++) frame(0.f, 0.f);
}

int main() {
  system("mkdir -p snaps && rm -f snaps/path_*.ppm snaps/path_*.png snaps/tower_*.ppm snaps/tower_*.png snaps/pathsheet.png");
  setup();

  const Site* s = worldSites();
  const float tx = s[0].x, ty = s[0].y;
  const float pathLen = sqrtf(tx * tx + ty * ty);
  const float pathAng = atan2f(ty, tx);
  printf("Tower at (%.1f, %.1f)  pathLen %.1f  bearing %.2f rad\n", tx, ty, pathLen, pathAng);

  // Sample along the path at fixed distances from spawn
  const float samples[] = {0.f, 25.f, 55.f, 90.f, 120.f, 145.f, 155.f};
  const int N = (int)(sizeof(samples) / sizeof(samples[0]));
  float cursor = 0.f;
  for (int i = 0; i < N; i++) {
    float target = samples[i];
    float need = target - cursor;
    if (need > 0.f) advanceAlong(pathAng, need);
    cursor = target;
    // Face along the path
    currentYaw = pathAng;
    setYaw(currentYaw);
    worldUpdateField(currentYaw, totalDistance);
    for (int k = 0; k < 4; k++) frame(0.f, 0.f);
    char name[64];
    snprintf(name, sizeof name, "path_%02d_at%.0fm", i, target);
    shot(name);
  }

  // Close-up on tower: move to ~12 m from tower, face it
  {
    float d = worldDistToSite(0);
    if (d > 12.f) advanceAlong(pathAng, d - 12.f);
    currentYaw = pathAng;
    setYaw(currentYaw);
    worldUpdateField(currentYaw, totalDistance);
    for (int k = 0; k < 8; k++) frame(0.f, 0.f);
    shot("tower_01_close");
  }

  // Even closer for wizard silhouette
  {
    float d = worldDistToSite(0);
    if (d > 7.f) advanceAlong(pathAng, d - 7.f);
    currentYaw = pathAng;
    setYaw(currentYaw);
    worldUpdateField(currentYaw, totalDistance);
    for (int k = 0; k < 8; k++) frame(0.f, 0.f);
    shot("tower_02_wizard");
  }

  // Dialogue overlay
  worldTalkToWizard();
  for (int k = 0; k < 3; k++) frame(0.f, 0.f);
  worldDrawOverlay();
  shot("tower_03_dialogue");

  printf("\nFinal pos (%.1f, %.1f) distToTower %.1f\n",
         worldPlayer().x, worldPlayer().y, worldDistToSite(0));
  return 0;
}
