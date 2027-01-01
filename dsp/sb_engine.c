#include "sb_engine.h"

#include <math.h>
#include <string.h>

#define PI_F 3.14159265358979f
#define CONTROL_PERIOD 16 // samples between two updates of the oscillator increments
#define FADE_STEP (1.0f / (0.010f * SB_SAMPLE_RATE))

const sb_range_t SB_WAVE_A = {40, 2000};
const sb_range_t SB_WAVE_C = {0.5f, 30};
const sb_range_t SB_XOR_RANGE[3] = {{20, 2000}, {20, 2000}, {0.5f, 100}};

static float clamp(float x, float lo, float hi) { return x < lo ? lo : x > hi ? hi : x; }

float sb_position_to_hz(sb_range_t r, float position) {
  return r.min_hz * powf(r.max_hz / r.min_hz, clamp(position, 0, 1));
}

float sb_hz_to_position(sb_range_t r, float hz) {
  return clamp(logf(hz / r.min_hz) / logf(r.max_hz / r.min_hz), 0, 1);
}

// All shapes start at zero and rise (the square starts high), so that their
// fundamentals are in phase and the crossfade does not cancel them.
static float shape(unsigned i, float p, float sine) {
  switch (i) {
    case 0: return sine;
    case 1: return p < 0.25f ? 4 * p : p < 0.75f ? 2 - 4 * p : 4 * p - 4;
    case 2: return p < 0.5f ? 2 * p : 2 * p - 2;
    default: return p < 0.5f ? 1 : -1;
  }
}

static float morphed(float p, float morph, float sine) {
  float x = clamp(morph, 0, 1) * 3;
  unsigned i = x >= 3 ? 2 : (unsigned)x;
  float t = x - (float)i;
  return shape(i, p, sine) * (1 - t) + shape(i + 1, p, sine) * t;
}

float sb_wave(float phase, float morph) { return morphed(phase, morph, sinf(2 * PI_F * phase)); }

static float table_sine(const sb_engine_t *e, uint32_t phase) {
  uint32_t i = phase >> 22;
  float t = (float)(phase & 0x3fffff) * (1.0f / 4194304);
  return e->sine[i] + (e->sine[i + 1] - e->sine[i]) * t;
}

// Blackman-windowed sinc, 20 kHz cut-off, unity gain at DC. Images above 28 kHz would fold below 20 kHz.
static void design_fir(sb_engine_t *e) {
  unsigned n = 32 * e->oversample;
  float fc = 20000.0f / (float)(SB_SAMPLE_RATE * e->oversample), sum = 0;
  for (unsigned i = 0; i < n; i++) {
    float x = (float)i - (float)(n - 1) / 2, w = 2 * PI_F * (float)i / (float)(n - 1);
    float sinc = sinf(2 * PI_F * fc * x) / (PI_F * x); // n is even: x is never 0
    e->fir[i] = sinc * (0.42f - 0.5f * cosf(w) + 0.08f * cosf(2 * w));
    sum += e->fir[i];
  }
  for (unsigned i = 0; i < n; i++) e->fir[i] /= sum;
}

void sb_engine_init(sb_engine_t *e, unsigned oversample) {
  memset(e, 0, sizeof *e);
  e->oversample = oversample < 1 ? 1 : oversample > SB_MAX_OVERSAMPLE ? SB_MAX_OVERSAMPLE : oversample;
  for (unsigned i = 0; i <= SB_SINE_SIZE; i++) e->sine[i] = sinf(2 * PI_F * (float)i / SB_SINE_SIZE);
  design_fir(e);
}

static float sane(float x) { return x >= 0 ? (x > 1 ? 1 : x) : 0; } // NaN becomes 0

void sb_engine_set_params(sb_engine_t *e, const sb_params_t *p) {
  e->target = (sb_params_t){sane(p->volume), sane(p->a), sane(p->b), sane(p->c),
                            p->mode == SB_MODE_XOR ? SB_MODE_XOR : SB_MODE_WAVE};
}

static uint32_t increment(const sb_engine_t *e, float hz) {
  return (uint32_t)(hz * (4294967296.0f / (float)(SB_SAMPLE_RATE * e->oversample)));
}

static void update_controls(sb_engine_t *e) {
  const float k = 0.0165f; // 20 ms time constant at 3 kHz
  // While the fade-out runs, keep the old sound: the knobs already belong to the new mode.
  if (e->fade <= 0) {
    e->a = e->target.a, e->b = e->target.b, e->c = e->target.c;
  } else if (e->mode == e->target.mode) {
    e->a += k * (e->target.a - e->a);
    e->b += k * (e->target.b - e->b);
    e->c += k * (e->target.c - e->c);
  }
  if (e->mode == SB_MODE_XOR) {
    e->inc[0] = increment(e, sb_position_to_hz(SB_XOR_RANGE[0], e->a));
    e->inc[1] = increment(e, sb_position_to_hz(SB_XOR_RANGE[1], e->b));
    e->inc[2] = increment(e, sb_position_to_hz(SB_XOR_RANGE[2], e->c));
    return;
  }
  float depth = e->c < SB_VIBRATO_OFF ? 0 : SB_VIBRATO_OCTAVES;
  e->vibrato += k * (depth - e->vibrato);
  float rate = sb_position_to_hz(SB_WAVE_C, (e->c - SB_VIBRATO_OFF) / (1 - SB_VIBRATO_OFF));
  e->lfo += (uint32_t)(rate * (4294967296.0f * CONTROL_PERIOD / SB_SAMPLE_RATE));
  e->inc[0] = increment(e, sb_position_to_hz(SB_WAVE_A, e->a) * exp2f(e->vibrato * table_sine(e, e->lfo)));
}

static float next_raw(sb_engine_t *e) {
  e->phase[0] += e->inc[0];
  if (e->mode == SB_MODE_XOR) {
    e->phase[1] += e->inc[1];
    e->phase[2] += e->inc[2];
    return (e->phase[0] ^ e->phase[1] ^ e->phase[2]) >> 31 ? -1.0f : 1.0f;
  }
  float p = (float)(e->phase[0] >> 8) * (1.0f / 16777216);
  return morphed(p, e->b, table_sine(e, e->phase[0]));
}

// One 48 kHz sample: generate at the internal rate, filter, keep one of N.
static float next_sample(sb_engine_t *e) {
  if (e->oversample == 1) return next_raw(e);
  unsigned taps = 32 * e->oversample;
  for (unsigned i = 0; i < e->oversample; i++) {
    float x = next_raw(e);
    e->history[e->fir_pos] = e->history[e->fir_pos + taps] = x;
    if (++e->fir_pos == taps) e->fir_pos = 0;
  }
  const float *h = e->history + e->fir_pos;
  float y = 0;
  for (unsigned i = 0; i < taps; i += 4)
    y += e->fir[i] * h[i] + e->fir[i + 1] * h[i + 1] + e->fir[i + 2] * h[i + 2] + e->fir[i + 3] * h[i + 3];
  return y;
}

void sb_engine_render(sb_engine_t *e, int16_t *out, size_t n) {
  for (size_t i = 0; i < n; i++) {
    if (e->mode != e->target.mode) {
      e->fade -= FADE_STEP;
      if (e->fade <= 0) {
        e->fade = 0;
        e->mode = e->target.mode;
        e->countdown = 0;
      }
    } else if (e->fade < 1) {
      // Hold at zero until update_controls() has loaded the positions of the new mode.
      e->fade = e->countdown || e->fade > 0 ? fminf(1, e->fade + FADE_STEP) : 0;
    }
    if (e->countdown == 0) {
      update_controls(e);
      e->countdown = CONTROL_PERIOD;
    }
    e->countdown--;

    float x = next_sample(e);
    // 10 Hz DC blocker: the XOR of equal or very slow oscillators is a constant.
    e->dc_y = x - e->dc_x + 0.99869f * e->dc_y;
    e->dc_x = x;

    float volume = e->target.volume * e->target.volume * SB_MAX_GAIN;
    e->gain += 0.002f * (volume - e->gain);
    if (e->gain < 1e-6f) e->gain = 0;
    float y = e->dc_y * e->gain * e->fade;
    if (fabsf(y) >= SB_LIMIT) e->clipped++;
    out[i] = (int16_t)lrintf(clamp(y, -SB_LIMIT, SB_LIMIT) * 32767);
  }
}
