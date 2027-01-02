// Application logic. Each step is called by one task; the tasks share only the mailbox.
#pragma once
#include <stdatomic.h>

#include "sb_battery.h"
#include "sb_controls.h"
#include "sb_hal.h"
#include "sb_ui.h"

#define SB_BLOCK 240          // 5 ms
#define SB_DISPLAY_PERIOD_MS 50
#define SB_MEMORY_PERIOD_MS 10000
#define SB_STRIP_ROWS 20
#define SB_BLINK_STEPS 10     // display steps in each half of the 1 Hz blinking

// Single-writer snapshot of the controls. Never blocks the reader.
typedef struct {
  atomic_uint sequence;
  atomic_uint word[5];
} sb_mailbox_t;

void sb_mailbox_write(sb_mailbox_t *m, const sb_params_t *p);
bool sb_mailbox_read(sb_mailbox_t *m, sb_params_t *p); // false: busy, p is unchanged

typedef struct {
  sb_hal_t hal;
  sb_mailbox_t mailbox;
  // control task
  sb_controls_t controls;
  sb_battery_t battery;
  atomic_int battery_level;   // read by the display task
  atomic_uint battery_memory; // read by the supervisor
  // audio task
  sb_engine_t engine;
  sb_params_t audio_params;
  int16_t block[SB_BLOCK];
  uint64_t last_write_us;
  atomic_uint loudness; // mean square of the last block, 65536 = full scale; read by the control task
  // display task
  sb_screen_t shown;
  bool drawn;
  unsigned display_steps;
  // supervisor
  uint32_t saved_memory;
  uint16_t strip[SB_LCD_SIZE * SB_STRIP_ROWS];
  // statistics, written by the audio task
  atomic_uint late_blocks;   // rendering took longer than the block lasts
  atomic_uint max_render_us;
} sb_app_t;

void sb_app_init(sb_app_t *a, const sb_hal_t *hal, unsigned oversample); // also does the first control step
void sb_app_control_step(sb_app_t *a);  // every SB_CONTROL_PERIOD_MS
void sb_app_audio_step(sb_app_t *a);    // continuously; audio_write sets the pace
bool sb_app_display_step(sb_app_t *a);  // every SB_DISPLAY_PERIOD_MS; true if it drew
bool sb_app_memory_step(sb_app_t *a);   // every SB_MEMORY_PERIOD_MS; true if it saved
