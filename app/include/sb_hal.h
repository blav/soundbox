// The only boundary between portable code and hardware.
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define SB_ADC_MAX 4095
enum { SB_POT_VOLUME, SB_POT_A, SB_POT_B, SB_POT_C, SB_POT_COUNT };

typedef struct {
  uint16_t pot[SB_POT_COUNT]; // 0..SB_ADC_MAX
  bool mode_closed;           // switch to GND: closed = XOR
  uint16_t battery_mv;        // cell voltage; 0 if it is not measured
} sb_raw_controls_t;

typedef struct {
  void *ctx;
  // Blocks until the samples are queued. Mono, signed 16 bits, 48 kHz.
  void (*audio_write)(void *ctx, const int16_t *samples, size_t n);
  void (*controls_read)(void *ctx, sb_raw_controls_t *out);
  // RGB565, native byte order. The buffer is free again on return.
  void (*display_push)(void *ctx, int y, int rows, const uint16_t *pixels);
  uint64_t (*now_us)(void *ctx);
  // One word that survives a power cut; 0 if nothing was saved. Optional: both can be NULL.
  uint32_t (*memory_load)(void *ctx);
  void (*memory_save)(void *ctx, uint32_t word);
} sb_hal_t;
