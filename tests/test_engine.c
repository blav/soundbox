#include <math.h>
#include <string.h>

#include "analysis.h"
#include "sb_engine.h"
#include "unity.h"

static sb_engine_t e;
static int16_t out[SB_SAMPLE_RATE * 2];

void setUp(void) { sb_engine_init(&e, SB_MAX_OVERSAMPLE); }
void tearDown(void) {}

static void play(sb_mode_t mode, float volume, float a, float b, float c, size_t n) {
  sb_engine_set_params(&e, &(sb_params_t){volume, a, b, c, mode});
  sb_engine_render(&e, out, n);
}

static void frequency_mapping_is_logarithmic_and_reversible(void) {
  sb_range_t r = {20, 2000};
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 20, sb_position_to_hz(r, 0));
  TEST_ASSERT_FLOAT_WITHIN(0.1f, 200, sb_position_to_hz(r, 0.5f));
  TEST_ASSERT_FLOAT_WITHIN(0.5f, 2000, sb_position_to_hz(r, 1));
  TEST_ASSERT_FLOAT_WITHIN(0.1f, 440, sb_position_to_hz(r, sb_hz_to_position(r, 440)));
}

static void wave_shapes_start_at_zero_and_stay_in_range(void) {
  for (float morph = 0; morph <= 1; morph += 1.0f / 12)
    for (float p = 0; p < 1; p += 0.01f) TEST_ASSERT_FLOAT_WITHIN(1.0001f, 0, sb_wave(p, morph));
  TEST_ASSERT_FLOAT_WITHIN(1e-5f, 1, sb_wave(0.25f, 0));
  TEST_ASSERT_FLOAT_WITHIN(1e-5f, 1, sb_wave(0.25f, 1.0f / 3));
  TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.5f, sb_wave(0.25f, 2.0f / 3));
  TEST_ASSERT_FLOAT_WITHIN(1e-5f, -1, sb_wave(0.75f, 1));
}

// Fixed phases and increments of zero: the output is the truth table of a ^ b ^ c.
static void xor_truth_table(void) {
  for (unsigned bits = 0; bits < 8; bits++) {
    sb_engine_init(&e, 1);
    play(SB_MODE_XOR, 1, 0, 0, 0, 1000);
    sb_engine_render(&e, out, 48000);
    for (int i = 0; i < 3; i++) e.phase[i] = bits >> i & 1 ? 0 : 1u << 31; // design rule: 1 in the first half
    int ones = (int)((bits & 1) + (bits >> 1 & 1) + (bits >> 2 & 1));
    sb_engine_render(&e, out, 2);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, ones & 1 ? 1 : -1, e.dc_x);
  }
}

static void sine_has_the_requested_pitch(void) {
  const float hz[] = {55, 440, 1760};
  for (int i = 0; i < 3; i++) {
    play(SB_MODE_WAVE, 1, sb_hz_to_position(SB_WAVE_A, hz[i]), 0, 0, SB_SAMPLE_RATE * 2);
    TEST_ASSERT_DOUBLE_WITHIN(hz[i] * 0.002, hz[i], an_freq(out + SB_SAMPLE_RATE, SB_SAMPLE_RATE));
  }
}

static void oversampling_reduces_aliasing(void) {
  double alias[2];
  for (int i = 0; i < 2; i++) {
    sb_engine_init(&e, i ? SB_MAX_OVERSAMPLE : 1);
    play(SB_MODE_WAVE, 1, sb_hz_to_position(SB_WAVE_A, 1234), 1, 0, SB_SAMPLE_RATE * 2);
    alias[i] = an_alias(out + SB_SAMPLE_RATE, SB_SAMPLE_RATE);
  }
  // Worst shape, high note. The edges of a naive square still fall on the 384 kHz grid,
  // which leaves about -37 dB in total whatever the filter.
  TEST_ASSERT_TRUE_MESSAGE(alias[1] < -35, "x8 must keep aliasing below -35 dB");
  TEST_ASSERT_TRUE_MESSAGE(alias[1] < alias[0] - 15, "x8 must beat direct generation by 15 dB");
}

static void output_never_clips_and_has_no_dc(void) {
  unsigned random = 1;
  for (int i = 0; i < 60; i++) {
    float v[3];
    for (int k = 0; k < 3; k++) random = random * 1664525u + 1013904223u, v[k] = (float)(random >> 16) / 65535;
    if (i % 5 == 0) v[1] = v[0]; // equal oscillators: constant XOR
    play(i % 2 ? SB_MODE_XOR : SB_MODE_WAVE, 1, v[0], v[1], v[2], SB_SAMPLE_RATE / 4);
    TEST_ASSERT_TRUE(an_peak(out, SB_SAMPLE_RATE / 4) < SB_LIMIT);
  }
  TEST_ASSERT_EQUAL_UINT32(0, e.clipped);
  play(SB_MODE_XOR, 1, 0.5f, 0.5f, 0, SB_SAMPLE_RATE * 2);
  TEST_ASSERT_DOUBLE_WITHIN(0.01, 0, an_dc(out, SB_SAMPLE_RATE * 2));
}

static void zero_volume_is_silent_and_start_is_muted(void) {
  play(SB_MODE_XOR, 1, 0.7f, 0.6f, 0.5f, 48);
  TEST_ASSERT_TRUE(an_peak(out, 48) < 0.02); // first millisecond
  play(SB_MODE_XOR, 0, 0.7f, 0.6f, 0.5f, SB_SAMPLE_RATE);
  TEST_ASSERT_EQUAL_INT16(0, out[SB_SAMPLE_RATE - 1]);
  TEST_ASSERT_TRUE(an_peak(out + SB_SAMPLE_RATE / 2, SB_SAMPLE_RATE / 2) == 0);
}

static void invalid_parameters_are_contained(void) {
  play((sb_mode_t)7, NAN, INFINITY, -3, 9, 4800);
  TEST_ASSERT_TRUE(an_peak(out, 4800) == 0);
}

static void output_does_not_depend_on_the_block_size(void) {
  static int16_t other[4800];
  play(SB_MODE_XOR, 1, 0.4f, 0.5f, 0.6f, 4800);
  setUp();
  sb_engine_set_params(&e, &(sb_params_t){1, 0.4f, 0.5f, 0.6f, SB_MODE_XOR});
  for (size_t i = 0; i < 4800; i += 100) sb_engine_render(&e, other + i, 100);
  TEST_ASSERT_EQUAL_INT16_ARRAY(out, other, 4800);
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(frequency_mapping_is_logarithmic_and_reversible);
  RUN_TEST(wave_shapes_start_at_zero_and_stay_in_range);
  RUN_TEST(xor_truth_table);
  RUN_TEST(sine_has_the_requested_pitch);
  RUN_TEST(oversampling_reduces_aliasing);
  RUN_TEST(output_never_clips_and_has_no_dc);
  RUN_TEST(zero_volume_is_silent_and_start_is_muted);
  RUN_TEST(invalid_parameters_are_contained);
  RUN_TEST(output_does_not_depend_on_the_block_size);
  return UNITY_END();
}
