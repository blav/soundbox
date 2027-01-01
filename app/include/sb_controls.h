#pragma once
#include "sb_engine.h"
#include "sb_hal.h"

#define SB_CONTROL_PERIOD_MS 10

typedef struct {
  bool started;
  float filtered[SB_POT_COUNT], held[SB_POT_COUNT];
  bool mode_closed;
  uint8_t mode_count;
} sb_controls_t;

// Call every SB_CONTROL_PERIOD_MS.
sb_params_t sb_controls_update(sb_controls_t *c, const sb_raw_controls_t *raw);
// Raw ADC value that gives this output position on a knob that is not moving.
uint16_t sb_controls_raw_for(float position);
