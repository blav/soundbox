// First power-on test. Loops over: CPU load, screen, low-level tone, controls.
// Read the results on the serial monitor. The expected results are in docs/simulator.md.
#include <stdio.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "hal_esp.h"
#include "sb_app.h"

static sb_engine_t engine;
static int16_t block[SB_BLOCK];
static uint16_t strip[SB_LCD_SIZE * SB_STRIP_ROWS];

void hwtest_cpu_load(const sb_hal_t *hal) {
  for (unsigned oversample = 1; oversample <= SB_MAX_OVERSAMPLE; oversample *= 2)
    for (int mode = 0; mode < 2; mode++) {
      sb_engine_init(&engine, oversample);
      sb_engine_set_params(&engine, &(sb_params_t){0.5f, 0.5f, 0.5f, 0.5f, (sb_mode_t)mode});
      uint64_t t = hal->now_us(hal->ctx);
      for (int i = 0; i < 100; i++) sb_engine_render(&engine, block, SB_BLOCK); // 500 ms of sound
      unsigned us = (unsigned)(hal->now_us(hal->ctx) - t);
      printf("cpu: x%u %s: %u %% of one core\n", oversample, mode ? "xor" : "wave", us / 5000);
      vTaskDelay(1);
    }
}

// Full red, green, blue; then a white square at the top left and a red one at the top right.
static void screen(const sb_hal_t *hal) {
  const uint16_t color[] = {0xf800, 0x07e0, 0x001f, 0};
  const char *const name[] = {"red", "green", "blue", "white square top left, red square top right"};
  for (int c = 0; c < 4; c++) {
    printf("screen: %s\n", name[c]);
    for (int y = 0; y < SB_LCD_SIZE; y += SB_STRIP_ROWS) {
      for (int i = 0; i < SB_LCD_SIZE * SB_STRIP_ROWS; i++) {
        int x = i % SB_LCD_SIZE;
        bool row = c == 3 && y >= 60 && y < 100;
        strip[i] = row && x >= 60 && x < 100 ? 0xffff : row && x >= 140 && x < 180 ? 0xf800 : color[c];
      }
      hal->display_push(hal->ctx, y, SB_STRIP_ROWS, strip);
    }
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}

static void tone(const sb_hal_t *hal) {
  printf("audio: 440 Hz sine, low level, 2 s\n");
  sb_engine_init(&engine, 1);
  sb_params_t p = {0.3f, sb_hz_to_position(SB_WAVE_A, 440), 0, 0, SB_MODE_WAVE};
  sb_engine_set_params(&engine, &p);
  for (int i = 0; i < 420; i++) {
    if (i == 400) p.volume = 0, sb_engine_set_params(&engine, &p);
    sb_engine_render(&engine, block, SB_BLOCK);
    hal->audio_write(hal->ctx, block, SB_BLOCK);
  }
}

static void controls(const sb_hal_t *hal) {
  printf("controls: turn each knob end to end, operate the switch (20 s)\n");
  for (int s = 0; s < 40; s++) {
    uint16_t lo[SB_POT_COUNT], hi[SB_POT_COUNT];
    sb_raw_controls_t raw;
    for (int k = 0; k < 50; k++) {
      hal->controls_read(hal->ctx, &raw);
      for (int i = 0; i < SB_POT_COUNT; i++) {
        if (!k || raw.pot[i] < lo[i]) lo[i] = raw.pot[i];
        if (!k || raw.pot[i] > hi[i]) hi[i] = raw.pot[i];
      }
      vTaskDelay(pdMS_TO_TICKS(10));
    }
    printf("volume %4u +-%2u | A %4u +-%2u | B %4u +-%2u | C %4u +-%2u | mode %s | battery %u mV\n", raw.pot[0], (hi[0] - lo[0]) / 2, raw.pot[1],
           (hi[1] - lo[1]) / 2, raw.pot[2], (hi[2] - lo[2]) / 2, raw.pot[3], (hi[3] - lo[3]) / 2, raw.mode_closed ? "xor" : "wave", raw.battery_mv);
  }
}

void hwtest_run(const sb_hal_t *hal) {
  for (;;) {
    hwtest_cpu_load(hal);
    screen(hal);
    tone(hal);
    controls(hal);
  }
}
