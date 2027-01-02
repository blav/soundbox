#pragma once
#include <stdbool.h>
#include <stdint.h>

#define SB_BATTERY_ABSENT (-1)
#define SB_BATTERY_LEVELS 4

typedef struct {
  float filtered_mv; // 0: no measurement yet
  int level;
} sb_battery_t;

// Call every SB_CONTROL_PERIOD_MS with the cell voltage. Returns SB_BATTERY_ABSENT,
// or 0 (almost empty) to SB_BATTERY_LEVELS (full).
int sb_battery_update(sb_battery_t *b, uint16_t cell_mv);
