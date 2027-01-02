// Simulated hardware for the real firmware tasks: on Linux/macOS (IDF target "linux") and in QEMU.
// Time base: the samples that were queued. Audio goes to a model of the 20 ms DMA queue.
#include "hal_sim.h"

#include <math.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "hal_esp.h"
#include "sb_app.h"
#include "sdkconfig.h"
#if CONFIG_IDF_TARGET_LINUX
#include <time.h>
#else
#include "esp_system.h"
#include "esp_timer.h"
#endif

#define BLOCK_US (SB_BLOCK * 1000000 / SB_SAMPLE_RATE)
#define QUEUE_US (4 * BLOCK_US)
#define STACK_MARGIN 768 // bytes that each task must leave unused

// Each step is checked over its second half. hz 0: pitch not checked.
typedef struct {
  float seconds, volume, a_hz;
  bool xor, toggle;
  float hz, peak_min, peak_max;
} step_t;
static const step_t STEP[] = {
    {1.0f, 1.0f, 440, false, false, 440, 0.30f, 0.40f},
    {1.0f, 1.0f, 200, true, false, 0, 0.30f, SB_LIMIT - 0.01f},
    {0.5f, 0.0f, 200, true, false, 0, 0, 0},
    {1.0f, 0.5f, 300, false, true, 0, 0.02f, SB_LIMIT - 0.01f}, // mode changes all the time
    {1.0f, 1.0f, 880, false, false, 880, 0.30f, 0.40f},
};
#define STEPS (sizeof STEP / sizeof *STEP)

static struct {
  float peak;
  unsigned crossings, samples;
} heard[STEPS];
static atomic_uint played, step_index, underruns, frames, bad_frames;
static atomic_bool done;
static unsigned step_start;
static uint64_t queue_end_us;
static int16_t last_sample;

static uint64_t now_us(void *ctx) {
#if CONFIG_IDF_TARGET_LINUX
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return (uint64_t)t.tv_sec * 1000000 + (uint64_t)t.tv_nsec / 1000;
#else
  return (uint64_t)esp_timer_get_time();
#endif
}

static void listen(const int16_t *x, size_t n) {
  for (size_t i = 0; i < n; i++, atomic_fetch_add(&played, 1)) {
    unsigned s = atomic_load(&step_index);
    if (s == STEPS) return;
    unsigned length = (unsigned)(STEP[s].seconds * SB_SAMPLE_RATE), at = atomic_load(&played) - step_start;
    if (at >= length / 2) {
      heard[s].peak = fmaxf(heard[s].peak, fabsf((float)x[i] / 32768));
      heard[s].crossings += last_sample < 0 && x[i] >= 0;
      heard[s].samples++;
    }
    last_sample = x[i];
    if (at + 1 == length) {
      step_start += length;
      if (atomic_fetch_add(&step_index, 1) + 1 == STEPS) atomic_store(&done, true);
    }
  }
}

static void audio_write(void *ctx, const int16_t *x, size_t n) {
  uint64_t now = now_us(NULL);
  if (queue_end_us && now > queue_end_us) atomic_fetch_add(&underruns, 1);
  if (now > queue_end_us) queue_end_us = now;
  queue_end_us += BLOCK_US;
  listen(x, n);
  while (queue_end_us > now_us(NULL) + QUEUE_US) vTaskDelay(1);
}

static void controls_read(void *ctx, sb_raw_controls_t *out) {
  unsigned s = atomic_load(&step_index);
  const step_t *step = &STEP[s < STEPS ? s : STEPS - 1];
  out->mode_closed = step->toggle ? atomic_load(&played) / (SB_SAMPLE_RATE / 20) % 2 : step->xor;
  out->battery_mv = 3200; // almost empty: the symbol blinks during the whole test
  out->pot[SB_POT_VOLUME] = (uint16_t)(step->volume * SB_ADC_MAX);
  out->pot[SB_POT_A] = sb_controls_raw_for(sb_hz_to_position(SB_WAVE_A, step->a_hz));
  out->pot[SB_POT_B] = step->xor ? 2000 : 0;
  out->pot[SB_POT_C] = step->xor ? 1500 : 0;
}

// The transfer takes as long as on the 40 MHz SPI bus. A frame must contain the gauges.
static void display_push(void *ctx, int y, int rows, const uint16_t *px) {
  static unsigned lit;
  if (y == 0) lit = 0;
  for (int i = 0; i < rows * SB_LCD_SIZE; i++) lit += px[i] != 0;
  vTaskDelay(pdMS_TO_TICKS(2));
  if (y + rows < SB_LCD_SIZE) return;
  atomic_fetch_add(&frames, 1);
  if (lit < 12000 || lit > 30000) atomic_fetch_add(&bad_frames, 1);
}

sb_hal_t hal_esp_init(void) {
#if !CONFIG_IDF_TARGET_LINUX
  memory_nvs_init(); // before the audio, as in hal_esp.c: the first start erases flash pages
#endif
  return (sb_hal_t){.audio_write = audio_write, .controls_read = controls_read, .display_push = display_push, .now_us = now_us};
}

unsigned hal_esp_underruns(void) { return atomic_load(&underruns); }

static int check(bool ok, const char *what, double value) {
  printf("%s %s: %g\n", ok ? "ok  " : "FAIL", what, value);
  return !ok;
}

void hal_sim_report(void) {
  int failures = 0;
  for (int i = 0; i < 600 && !atomic_load(&done); i++) vTaskDelay(pdMS_TO_TICKS(100));
  failures += check(atomic_load(&done), "steps completed", atomic_load(&step_index));
  for (unsigned i = 0; i < atomic_load(&step_index); i++) {
    printf("step %u\n", i);
    failures += check(heard[i].peak >= STEP[i].peak_min && heard[i].peak <= STEP[i].peak_max, "peak", heard[i].peak);
    float hz = (float)heard[i].crossings * SB_SAMPLE_RATE / (float)heard[i].samples;
    if (STEP[i].hz > 0) failures += check(fabsf(hz - STEP[i].hz) < 0.02f * STEP[i].hz, "pitch", hz);
  }
  failures += check(atomic_load(&frames) >= 5, "screen frames", atomic_load(&frames));
  failures += check(atomic_load(&bad_frames) == 0, "wrong screen frames", atomic_load(&bad_frames));
#if !CONFIG_IDF_TARGET_LINUX
  // The real flash storage, in the emulated flash memory. Several saves, while the sound plays.
  for (uint32_t i = 1; i <= 20; i++) {
    memory_nvs_save(NULL, i);
    vTaskDelay(pdMS_TO_TICKS(20));
  }
  failures += check(memory_nvs_load(NULL) == 20, "flash storage", memory_nvs_load(NULL));
#endif
#if CONFIG_IDF_TARGET_LINUX
  // A loaded PC can miss a deadline: this is only information.
  printf("info underruns: %u\n", atomic_load(&underruns));
#else
  failures += check(atomic_load(&underruns) == 0, "underruns", atomic_load(&underruns));
  static const char *const TASK[] = {"audio", "control", "display"};
  for (int i = 0; i < 3; i++)
    failures += check(uxTaskGetStackHighWaterMark(xTaskGetHandle(TASK[i])) >= STACK_MARGIN, TASK[i],
                      uxTaskGetStackHighWaterMark(xTaskGetHandle(TASK[i]))); // unused stack, bytes
#endif
  printf("SIM %s\n", failures ? "FAIL" : "PASS");
  fflush(stdout);
#if CONFIG_IDF_TARGET_LINUX
  _Exit(failures != 0);
#else
  esp_restart(); // ends QEMU, which runs with -no-reboot
#endif
}
