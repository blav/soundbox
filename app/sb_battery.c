#include "sb_battery.h"

#include <math.h>

#define PRESENT_MV 2500 // below: no battery, or the measurement wire is not connected
#define INVALID_MV 4400 // above: broken divider
#define SMOOTHING 0.002f // at 100 Hz: 5 s
#define HYSTERESIS_MV 60
#define SETTLE_STEPS 1000 // 10 s: the start of the device must not teach anything

// The voltage of a cell drops when the amplifier takes current. Estimate for 0.2 ohm in total
// (cell, protection, holder, wires): 60 mV for the loudest XOR sound. To adjust on the real device.
#define DROP_MV 490.0f

// Learning. A turn of the voltage by TURN_MV ends a charge or a discharge.
#define TURN_MV 100
#define LEARNING_RATE 0.25f
#define EMPTY_DEFAULT 3100
#define EMPTY_MIN 2900 // the SW6106 stops here
#define EMPTY_MAX 3250 // a cell above this still has charge: recharging it then says nothing about "empty"
#define FULL_DEFAULT 4100
#define FULL_MIN 4000 // same idea: a charge that stopped below this was not complete
#define FULL_MAX 4250

static float clamp(float x, float lo, float hi) { return x < lo ? lo : x > hi ? hi : x; }

// Word: bit 31 set, rising (1 bit), extreme (12 bits), full - FULL_MIN (8 bits), empty - EMPTY_MIN (9 bits).
uint32_t sb_battery_memory(const sb_battery_t *b) {
  uint32_t extreme = (uint32_t)(b->extreme_mv - PRESENT_MV), full = (uint32_t)(b->full_mv - FULL_MIN), empty = (uint32_t)(b->empty_mv - EMPTY_MIN);
  return 1u << 31 | (uint32_t)b->rising << 29 | extreme << 17 | full << 9 | empty;
}

void sb_battery_init(sb_battery_t *b, uint32_t saved) {
  *b = (sb_battery_t){.empty_mv = EMPTY_DEFAULT, .full_mv = FULL_DEFAULT, .extreme_mv = PRESENT_MV, .rising = true, .level = SB_BATTERY_ABSENT};
  if (!(saved >> 31)) return;
  b->empty_mv = clamp((float)(EMPTY_MIN + (saved & 511)), EMPTY_MIN, EMPTY_MAX);
  b->full_mv = clamp((float)(FULL_MIN + (saved >> 9 & 255)), FULL_MIN, FULL_MAX);
  b->extreme_mv = clamp((float)(PRESENT_MV + (saved >> 17 & 4095)), PRESENT_MV, INVALID_MV);
  b->rising = saved >> 29 & 1;
}

bool sb_battery_worth_saving(uint32_t saved, uint32_t current) {
  sb_battery_t a, b;
  sb_battery_init(&a, saved);
  sb_battery_init(&b, current);
  float step = b.extreme_mv < EMPTY_MAX + 50 ? 10 : 50; // finer near the end: the power can stop at any time
  return !(saved >> 31) || a.rising != b.rising || fabsf(a.empty_mv - b.empty_mv) >= 10 || fabsf(a.full_mv - b.full_mv) >= 10 ||
         fabsf(a.extreme_mv - b.extreme_mv) >= step;
}

static void learn(sb_battery_t *b) {
  float v = b->filtered_mv;
  // Outside the known limits: they were wrong.
  if (v < b->empty_mv) b->empty_mv = clamp(v, EMPTY_MIN, EMPTY_MAX);
  if (v > b->full_mv) b->full_mv = clamp(v, FULL_MIN, FULL_MAX);
  // Inside: correct them slowly at the end of each complete charge or discharge.
  if (b->rising) {
    b->extreme_mv = fmaxf(b->extreme_mv, v);
    if (v > b->extreme_mv - TURN_MV) return;
    if (b->extreme_mv >= FULL_MIN) b->full_mv += LEARNING_RATE * (fminf(b->extreme_mv, FULL_MAX) - b->full_mv);
  } else {
    b->extreme_mv = fminf(b->extreme_mv, v);
    if (v < b->extreme_mv + TURN_MV) return;
    if (b->extreme_mv <= EMPTY_MAX) b->empty_mv += LEARNING_RATE * (fmaxf(b->extreme_mv, EMPTY_MIN) - b->empty_mv);
  }
  b->rising = !b->rising;
  b->extreme_mv = v;
}

// Lowest voltage of a level: 1/5 of the learned range for each.
static float level_mv(const sb_battery_t *b, int level) {
  return b->empty_mv + (b->full_mv - b->empty_mv) * (float)level / (SB_BATTERY_LEVELS + 1);
}

int sb_battery_update(sb_battery_t *b, uint16_t cell_mv, float loudness) {
  if (cell_mv < PRESENT_MV || cell_mv > INVALID_MV) {
    b->filtered_mv = 0;
    b->steps = 0;
    return b->level = SB_BATTERY_ABSENT;
  }
  float v = (float)cell_mv + DROP_MV * loudness;
  bool first = b->steps == 0;
  b->filtered_mv = first ? v : b->filtered_mv + SMOOTHING * (v - b->filtered_mv);
  if (b->steps < SETTLE_STEPS) b->steps++;
  else learn(b);

  if (first) b->level = 0;
  float margin = first ? 0 : HYSTERESIS_MV;
  while (b->level < SB_BATTERY_LEVELS && b->filtered_mv >= level_mv(b, b->level + 1) + margin) b->level++;
  while (b->level > 0 && b->filtered_mv < level_mv(b, b->level)) b->level--;
  return b->level;
}
