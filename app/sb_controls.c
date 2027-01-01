#include "sb_controls.h"

// Travel used by the knobs. The margins absorb pots that do not reach the rails
// and the top of the ESP32-S3 ADC range, which saturates below 3.3 V.
#define RAW_LO 120.0f
#define RAW_HI 3900.0f
#define SMOOTHING 0.25f   // at 100 Hz: about 35 ms
#define DEADBAND 0.004f   // noise below this never moves the output
#define DEBOUNCE_COUNT 3

sb_params_t sb_controls_update(sb_controls_t *c, const sb_raw_controls_t *raw) {
  float out[SB_POT_COUNT];
  for (int i = 0; i < SB_POT_COUNT; i++) {
    float x = ((float)raw->pot[i] - RAW_LO) / (RAW_HI - RAW_LO);
    x = x < 0 ? 0 : x > 1 ? 1 : x;
    if (!c->started) c->filtered[i] = c->held[i] = x;
    c->filtered[i] += SMOOTHING * (x - c->filtered[i]);
    // Backlash rather than steps: once the knob moves, the output follows continuously.
    if (c->filtered[i] > c->held[i] + DEADBAND) c->held[i] = c->filtered[i] - DEADBAND;
    if (c->filtered[i] < c->held[i] - DEADBAND) c->held[i] = c->filtered[i] + DEADBAND;
    x = (c->held[i] - 2 * DEADBAND) / (1 - 4 * DEADBAND); // both ends stay reachable
    out[i] = x < 0 ? 0 : x > 1 ? 1 : x;
  }
  if (!c->started) c->mode_closed = raw->mode_closed;
  c->started = true;
  c->mode_count = raw->mode_closed == c->mode_closed ? 0 : c->mode_count + 1;
  if (c->mode_count >= DEBOUNCE_COUNT) {
    c->mode_closed = raw->mode_closed;
    c->mode_count = 0;
  }
  return (sb_params_t){out[SB_POT_VOLUME], out[SB_POT_A], out[SB_POT_B], out[SB_POT_C],
                       c->mode_closed ? SB_MODE_XOR : SB_MODE_WAVE};
}

uint16_t sb_controls_raw_for(float position) {
  float x = position * (1 - 4 * DEADBAND) + 2 * DEADBAND;
  return (uint16_t)(RAW_LO + x * (RAW_HI - RAW_LO) + 0.5f);
}
