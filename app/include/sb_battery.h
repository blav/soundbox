// Battery level with learned limits: the real "empty" and "full" voltages of this cell,
// as this device measures them.
#pragma once
#include <stdbool.h>
#include <stdint.h>

#define SB_BATTERY_ABSENT (-1)
#define SB_BATTERY_LEVELS 4

typedef struct {
  float empty_mv, full_mv;
  float extreme_mv; // highest voltage since the last discharge, or lowest since the last charge
  bool rising;      // true: extreme_mv is a highest voltage
  float filtered_mv; // 0: no measurement yet
  unsigned steps;    // since the battery was detected
  int level;
} sb_battery_t;

// saved: last value of sb_battery_memory(), or 0 to start from the default limits.
void sb_battery_init(sb_battery_t *b, uint32_t saved);

// Call every SB_CONTROL_PERIOD_MS with the cell voltage and the mean square of the sound (0..1).
// Returns SB_BATTERY_ABSENT, or 0 (almost empty) to SB_BATTERY_LEVELS (full).
int sb_battery_update(sb_battery_t *b, uint16_t cell_mv, float loudness);

// What was learned, in one word: it can go to another task and to the flash memory in one operation.
uint32_t sb_battery_memory(const sb_battery_t *b);
// Limits the number of flash writes: about 30 for each full cycle.
bool sb_battery_worth_saving(uint32_t saved, uint32_t current);
