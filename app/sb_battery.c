#include "sb_battery.h"

#define PRESENT_MV 2500   // below: no battery, or the measurement wire is not connected
#define SMOOTHING 0.002f  // at 100 Hz: 5 s, so that loud notes do not move the level
#define HYSTERESIS_MV 60  // the voltage recovers when the sound stops

// Loaded cell, to adjust on the real battery. The SW6106 stops near 2900 mV.
static const float LEVEL_MV[SB_BATTERY_LEVELS] = {3300, 3500, 3700, 3900};

int sb_battery_update(sb_battery_t *b, uint16_t cell_mv) {
  if (cell_mv < PRESENT_MV) {
    *b = (sb_battery_t){.level = SB_BATTERY_ABSENT};
    return b->level;
  }
  bool first = b->filtered_mv <= 0;
  b->filtered_mv = first ? cell_mv : b->filtered_mv + SMOOTHING * ((float)cell_mv - b->filtered_mv);
  if (first) b->level = 0;
  float margin = first ? 0 : HYSTERESIS_MV;
  while (b->level < SB_BATTERY_LEVELS && b->filtered_mv >= LEVEL_MV[b->level] + margin) b->level++;
  while (b->level > 0 && b->filtered_mv < LEVEL_MV[b->level - 1]) b->level--;
  return b->level;
}
