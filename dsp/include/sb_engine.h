// Portable synthesis engine: no ESP-IDF, no FreeRTOS, no allocation, no I/O.
#pragma once
#include <stddef.h>
#include <stdint.h>

#define SB_SAMPLE_RATE 48000
#define SB_MAX_OVERSAMPLE 8
#define SB_FIR_TAPS (32 * SB_MAX_OVERSAMPLE)
#define SB_SINE_SIZE 1024
// Full-volume amplitude. The worst-case DC-blocked XOR signal stays below SB_LIMIT.
#define SB_MAX_GAIN 0.35f
#define SB_LIMIT 0.9f

typedef enum { SB_MODE_WAVE = 0, SB_MODE_XOR = 1 } sb_mode_t;

// Control positions, all in 0..1.
typedef struct {
  float volume, a, b, c;
  sb_mode_t mode;
} sb_params_t;

typedef struct {
  float min_hz, max_hz;
} sb_range_t;

extern const sb_range_t SB_WAVE_A;     // fundamental
extern const sb_range_t SB_WAVE_C;     // vibrato rate
extern const sb_range_t SB_XOR_RANGE[3];
#define SB_VIBRATO_OFF 0.05f           // below this position of C, no vibrato
#define SB_VIBRATO_OCTAVES (4.0f / 12) // vibrato depth, each side

typedef struct {
  sb_params_t target;
  sb_mode_t mode;     // mode currently heard; follows target.mode after a fade-out
  float a, b, c;      // smoothed positions
  float gain, fade;
  uint32_t phase[3], inc[3], lfo, lfo_inc;
  float vibrato;      // smoothed depth, octaves
  float dc_x, dc_y;
  unsigned oversample, countdown, fir_pos;
  uint32_t clipped;   // samples that reached SB_LIMIT
  float fir[SB_FIR_TAPS];
  float history[2 * SB_FIR_TAPS];
  float sine[SB_SINE_SIZE + 1];
} sb_engine_t;

// oversample: 1 (direct generation) up to SB_MAX_OVERSAMPLE.
void sb_engine_init(sb_engine_t *e, unsigned oversample);
void sb_engine_set_params(sb_engine_t *e, const sb_params_t *p);
void sb_engine_render(sb_engine_t *e, int16_t *out, size_t n);

float sb_position_to_hz(sb_range_t r, float position);
float sb_hz_to_position(sb_range_t r, float hz);
// Waveform shape: morph 0 = sine, 1/3 = triangle, 2/3 = saw, 1 = square. phase in 0..1.
float sb_wave(float phase, float morph);
