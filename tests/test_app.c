#include <pthread.h>
#include <string.h>

#include "sb_app.h"
#include "unity.h"

static sb_controls_t c;
static sb_raw_controls_t raw;

void setUp(void) { memset(&c, 0, sizeof c), memset(&raw, 0, sizeof raw); }
void tearDown(void) {}

static sb_params_t settle(uint16_t value) {
  for (int i = 0; i < SB_POT_COUNT; i++) raw.pot[i] = value;
  sb_params_t p = {0};
  for (int i = 0; i < 100; i++) p = sb_controls_update(&c, &raw);
  return p;
}

static void knobs_reach_both_ends_even_with_short_travel(void) {
  TEST_ASSERT_EQUAL_FLOAT(0, settle(100).a);
  TEST_ASSERT_EQUAL_FLOAT(1, settle(3920).a);
  TEST_ASSERT_EQUAL_FLOAT(0, settle(100).volume);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.5f, settle(2010).c);
}

static void raw_value_matches_the_position(void) {
  TEST_ASSERT_FLOAT_WITHIN(0.0005f, 0.3f, settle(sb_controls_raw_for(0.3f)).volume);
}

static void adc_noise_does_not_move_a_still_knob(void) {
  sb_params_t first = settle(2000);
  for (int i = 0; i < 500; i++) {
    raw.pot[SB_POT_A] = (uint16_t)(2000 + (i * 7919) % 31 - 15);
    TEST_ASSERT_EQUAL_FLOAT(first.a, sb_controls_update(&c, &raw).a);
  }
}

static void mode_switch_is_debounced(void) {
  TEST_ASSERT_EQUAL(SB_MODE_WAVE, sb_controls_update(&c, &raw).mode);
  for (int i = 0; i < 20; i++) { // bounce
    raw.mode_closed = i % 3 == 0;
    TEST_ASSERT_EQUAL(SB_MODE_WAVE, sb_controls_update(&c, &raw).mode);
  }
  raw.mode_closed = true;
  sb_controls_update(&c, &raw), sb_controls_update(&c, &raw);
  TEST_ASSERT_EQUAL(SB_MODE_XOR, sb_controls_update(&c, &raw).mode);
}

static void mode_is_known_at_power_on(void) {
  raw.mode_closed = true;
  TEST_ASSERT_EQUAL(SB_MODE_XOR, sb_controls_update(&c, &raw).mode);
}

static sb_mailbox_t box;
static void *writer(void *stop) {
  for (unsigned i = 0; !atomic_load((atomic_bool *)stop); i++) {
    float v = (float)(i % 1000);
    sb_mailbox_write(&box, &(sb_params_t){v, v, v, v, (sb_mode_t)(i % 1000 % 2)});
  }
  return NULL;
}

static void mailbox_never_gives_a_mixed_snapshot(void) {
  atomic_bool stop = false;
  pthread_t t;
  sb_params_t p = {0};
  int reads = 0;
  TEST_ASSERT_EQUAL(0, pthread_create(&t, NULL, writer, &stop));
  for (int i = 0; i < 2000000; i++) {
    reads += sb_mailbox_read(&box, &p);
    if (p.volume != p.a || p.a != p.b || p.b != p.c || (int)p.mode != (int)p.a % 2) break;
  }
  atomic_store(&stop, true);
  pthread_join(t, NULL);
  TEST_ASSERT_EQUAL_FLOAT(p.volume, p.c);
  TEST_ASSERT_EQUAL((int)p.a % 2, p.mode);
  TEST_ASSERT_GREATER_THAN(0, reads);
}

static void mailbox_reader_does_not_wait_for_an_interrupted_writer(void) {
  sb_params_t p = {.a = 0.25f};
  atomic_store(&box.sequence, 1);
  TEST_ASSERT_FALSE(sb_mailbox_read(&box, &p));
  TEST_ASSERT_EQUAL_FLOAT(0.25f, p.a);
}

// Drawing by strips must give the same image as drawing at once, inside the buffer (ASan checks it).
static void screen_strips_match_the_full_image(void) {
  static uint16_t full[SB_LCD_SIZE * SB_LCD_SIZE], strip[SB_LCD_SIZE * SB_STRIP_ROWS];
  const float ends[] = {0, 0.37f, 1};
  for (int i = 0; i < 6; i++) {
    sb_screen_t p = {{ends[i % 3], ends[i % 3], ends[i % 3], ends[i % 3], i < 3 ? SB_MODE_WAVE : SB_MODE_XOR}, i - 1, true};
    sb_ui_render(&p, 0, SB_LCD_SIZE, full);
    for (int y = 0; y < SB_LCD_SIZE; y += SB_STRIP_ROWS) {
      sb_ui_render(&p, y, SB_STRIP_ROWS, strip);
      TEST_ASSERT_EQUAL_MEMORY(full + y * SB_LCD_SIZE, strip, sizeof strip);
    }
  }
}

static int battery_after(sb_battery_t *b, uint16_t mv, int steps) {
  int level = SB_BATTERY_ABSENT;
  for (int i = 0; i < steps; i++) level = sb_battery_update(b, mv, 0);
  return level;
}

static void battery_level_follows_the_voltage(void) {
  const struct { uint16_t mv; int level; } expected[] = {{0, SB_BATTERY_ABSENT}, {2400, SB_BATTERY_ABSENT}, {3000, 0}, {3299, 0}, {3300, 1},
                                                         {3600, 2}, {3800, 3}, {4200, 4}, {5000, SB_BATTERY_ABSENT}};
  for (size_t i = 0; i < sizeof expected / sizeof *expected; i++) {
    sb_battery_t b;
    sb_battery_init(&b, 0);
    TEST_ASSERT_EQUAL(expected[i].level, sb_battery_update(&b, expected[i].mv, 0)); // known at the first reading
  }
}

static void battery_level_ignores_short_drops_and_does_not_oscillate(void) {
  sb_battery_t b;
  sb_battery_init(&b, 0);
  TEST_ASSERT_EQUAL(3, battery_after(&b, 3750, 100));
  TEST_ASSERT_EQUAL(3, battery_after(&b, 3500, 50));  // 0.5 s of loud sound
  TEST_ASSERT_EQUAL(2, battery_after(&b, 3650, 3000));
  TEST_ASSERT_EQUAL(2, battery_after(&b, 3740, 3000)); // recovers a little: no change
  TEST_ASSERT_EQUAL(3, battery_after(&b, 3800, 3000)); // charged
}

// One charge and one discharge of a cell that this device measures between empty and full.
// Each part takes 10 minutes. The device restarts between them, as in real use.
static uint32_t cycle(uint32_t memory, float empty, float full) {
  sb_battery_t b;
  for (int part = 0; part < 2; part++) {
    sb_battery_init(&b, memory);
    for (int i = 0; i <= 60000; i++) {
      float t = (float)i / 60000, v = empty + (full - empty) * (part ? 1 - t : t);
      sb_battery_update(&b, (uint16_t)(v + (float)((i * 7919) % 31 - 15)), 0);
    }
    memory = sb_battery_memory(&b);
  }
  return memory;
}

static void assert_learned(float empty, float full, float tolerance, int cycles) {
  uint32_t memory = 0;
  for (int i = 0; i < cycles; i++) memory = cycle(memory, empty, full);
  sb_battery_t b;
  sb_battery_init(&b, memory);
  TEST_ASSERT_FLOAT_WITHIN(tolerance, empty, b.empty_mv);
  TEST_ASSERT_FLOAT_WITHIN(tolerance, full, b.full_mv);
}

static void battery_limits_are_learned(void) {
  assert_learned(3000, 4180, 15, 2);  // wider than the defaults: known after the first cycles
  assert_learned(3180, 4040, 25, 8);  // narrower, like a worn cell or a wrong measurement: corrected slowly
}

static void battery_limits_ignore_partial_use_and_stay_safe(void) {
  sb_battery_t b;
  uint32_t memory = 0;
  for (int i = 0; i < 20; i++) memory = cycle(memory, 3500, 3900);
  sb_battery_init(&b, memory);
  TEST_ASSERT_FLOAT_WITHIN(1, 3100, b.empty_mv);
  TEST_ASSERT_FLOAT_WITHIN(1, 4100, b.full_mv);
  for (int i = 0; i < 20; i++) memory = cycle(memory, 2600, 4390); // absurd values
  sb_battery_init(&b, memory);
  TEST_ASSERT_FLOAT_WITHIN(1, 2900, b.empty_mv);
  TEST_ASSERT_FLOAT_WITHIN(1, 4250, b.full_mv);
  for (uint32_t word = 1; word; word <<= 1) { // damaged memory
    sb_battery_init(&b, 1u << 31 | word * 3);
    TEST_ASSERT_TRUE(b.empty_mv >= 2900 && b.empty_mv <= 3250 && b.full_mv >= 4000 && b.full_mv <= 4250);
  }
}

static void battery_memory_survives_coding_and_limits_the_writes(void) {
  sb_battery_t b, copy;
  sb_battery_init(&b, 0);
  uint32_t saved = 0;
  int writes = 0;
  for (int i = 0; i <= 360000; i++) { // one hour, from full to empty
    sb_battery_update(&b, (uint16_t)(4150 - 1150 * i / 360000), 0);
    if (i % 1000 || !sb_battery_worth_saving(saved, sb_battery_memory(&b))) continue;
    saved = sb_battery_memory(&b);
    writes++;
  }
  TEST_ASSERT_INT_WITHIN(25, 35, writes);
  sb_battery_init(&copy, sb_battery_memory(&b));
  TEST_ASSERT_EQUAL_UINT32(sb_battery_memory(&b), sb_battery_memory(&copy));
  TEST_ASSERT_FLOAT_WITHIN(1, b.extreme_mv, copy.extreme_mv);
  TEST_ASSERT_EQUAL(b.rising, copy.rising);
}

static void loud_sound_does_not_lower_the_battery_level(void) {
  sb_battery_t b;
  sb_battery_init(&b, 0);
  TEST_ASSERT_EQUAL(3, battery_after(&b, 3740, 100));
  for (int i = 0; i < 6000; i++) TEST_ASSERT_EQUAL(3, sb_battery_update(&b, 3680, 0.1225f)); // loudest XOR: 60 mV lower
}

static int pushed_rows;
static uint16_t hal_battery_mv;
static void count_push(void *ctx, int y, int rows, const uint16_t *px) { (void)ctx, (void)y, (void)px, pushed_rows += rows; }
static void fixed_controls(void *ctx, sb_raw_controls_t *out) {
  (void)ctx;
  *out = (sb_raw_controls_t){.pot = {2000, 2000, 2000, 2000}, .battery_mv = hal_battery_mv};
}

static int rows_in_two_seconds(uint16_t battery_mv) {
  static sb_app_t app;
  hal_battery_mv = battery_mv;
  sb_app_init(&app, &(sb_hal_t){.controls_read = fixed_controls, .display_push = count_push}, 1);
  sb_app_display_step(&app);
  pushed_rows = 0;
  for (int i = 0; i < 2000 / SB_DISPLAY_PERIOD_MS; i++) sb_app_display_step(&app);
  return pushed_rows;
}

static void only_an_empty_battery_blinks_and_it_redraws_one_strip(void) {
  TEST_ASSERT_EQUAL(0, rows_in_two_seconds(3800));
  TEST_ASSERT_EQUAL(4 * SB_STRIP_ROWS, rows_in_two_seconds(3200)); // 1 Hz: four changes in 2 s
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(knobs_reach_both_ends_even_with_short_travel);
  RUN_TEST(raw_value_matches_the_position);
  RUN_TEST(adc_noise_does_not_move_a_still_knob);
  RUN_TEST(mode_switch_is_debounced);
  RUN_TEST(mode_is_known_at_power_on);
  RUN_TEST(mailbox_never_gives_a_mixed_snapshot);
  RUN_TEST(mailbox_reader_does_not_wait_for_an_interrupted_writer);
  RUN_TEST(screen_strips_match_the_full_image);
  RUN_TEST(battery_level_follows_the_voltage);
  RUN_TEST(battery_level_ignores_short_drops_and_does_not_oscillate);
  RUN_TEST(battery_limits_are_learned);
  RUN_TEST(battery_limits_ignore_partial_use_and_stay_safe);
  RUN_TEST(battery_memory_survives_coding_and_limits_the_writes);
  RUN_TEST(loud_sound_does_not_lower_the_battery_level);
  RUN_TEST(only_an_empty_battery_blinks_and_it_redraws_one_strip);
  return UNITY_END();
}
