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
  for (int i = 0; i < steps; i++) level = sb_battery_update(b, mv);
  return level;
}

static void battery_level_follows_the_voltage(void) {
  const struct { uint16_t mv; int level; } expected[] = {{0, SB_BATTERY_ABSENT}, {2400, SB_BATTERY_ABSENT}, {3000, 0}, {3299, 0}, {3300, 1},
                                                         {3600, 2}, {3800, 3}, {4200, 4}};
  for (size_t i = 0; i < sizeof expected / sizeof *expected; i++) {
    sb_battery_t b = {0};
    TEST_ASSERT_EQUAL(expected[i].level, sb_battery_update(&b, expected[i].mv)); // known at the first reading
  }
}

static void battery_level_ignores_short_drops_and_does_not_oscillate(void) {
  sb_battery_t b = {0};
  TEST_ASSERT_EQUAL(3, battery_after(&b, 3750, 100));
  TEST_ASSERT_EQUAL(3, battery_after(&b, 3500, 50));  // 0.5 s of loud sound
  TEST_ASSERT_EQUAL(2, battery_after(&b, 3650, 3000));
  TEST_ASSERT_EQUAL(2, battery_after(&b, 3740, 3000)); // recovers a little: no change
  TEST_ASSERT_EQUAL(3, battery_after(&b, 3800, 3000)); // charged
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
  RUN_TEST(only_an_empty_battery_blinks_and_it_redraws_one_strip);
  return UNITY_END();
}
