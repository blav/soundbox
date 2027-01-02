#include "sb_app.h"

#include <math.h>
#include <string.h>

_Static_assert(offsetof(sb_params_t, mode) == 16, "the mailbox copies four floats, then the mode");

_Static_assert(SB_UI_BATTERY_Y % SB_STRIP_ROWS == 0, "the battery symbol must fit in one strip");

void sb_mailbox_write(sb_mailbox_t *m, const sb_params_t *p) {
  uint32_t bits[4];
  memcpy(bits, p, sizeof bits);
  unsigned s = atomic_load_explicit(&m->sequence, memory_order_relaxed);
  atomic_store_explicit(&m->sequence, s + 1, memory_order_relaxed); // odd: write in progress
  atomic_thread_fence(memory_order_release);
  for (int i = 0; i < 4; i++) atomic_store_explicit(&m->word[i], bits[i], memory_order_relaxed);
  atomic_store_explicit(&m->word[4], p->mode, memory_order_relaxed);
  atomic_store_explicit(&m->sequence, s + 2, memory_order_release);
}

bool sb_mailbox_read(sb_mailbox_t *m, sb_params_t *p) {
  uint32_t bits[4];
  // Bounded: on one core, a reader that preempts the writer must not wait for it.
  for (int attempt = 0; attempt < 3; attempt++) {
    unsigned s = atomic_load_explicit(&m->sequence, memory_order_acquire);
    if (s & 1) continue;
    for (int i = 0; i < 4; i++) bits[i] = atomic_load_explicit(&m->word[i], memory_order_relaxed);
    unsigned mode = atomic_load_explicit(&m->word[4], memory_order_relaxed);
    atomic_thread_fence(memory_order_acquire);
    if (atomic_load_explicit(&m->sequence, memory_order_relaxed) != s) continue;
    memcpy(p, bits, sizeof bits);
    p->mode = (sb_mode_t)mode;
    return true;
  }
  return false;
}

void sb_app_init(sb_app_t *a, const sb_hal_t *hal, unsigned oversample) {
  memset(a, 0, sizeof *a);
  a->hal = *hal;
  sb_engine_init(&a->engine, oversample);
  a->saved_memory = hal->memory_load ? hal->memory_load(hal->ctx) : 0;
  sb_battery_init(&a->battery, a->saved_memory);
  sb_app_control_step(a);
}

void sb_app_control_step(sb_app_t *a) {
  sb_raw_controls_t raw;
  a->hal.controls_read(a->hal.ctx, &raw);
  sb_params_t p = sb_controls_update(&a->controls, &raw);
  sb_mailbox_write(&a->mailbox, &p);
  atomic_store(&a->battery_level, sb_battery_update(&a->battery, raw.battery_mv, (float)atomic_load(&a->loudness) / 65536));
  atomic_store(&a->battery_memory, sb_battery_memory(&a->battery));
}

void sb_app_audio_step(sb_app_t *a) {
  sb_mailbox_read(&a->mailbox, &a->audio_params);
  sb_engine_set_params(&a->engine, &a->audio_params);
  sb_engine_render(&a->engine, a->block, SB_BLOCK);
  uint64_t squares = 0;
  for (int i = 0; i < SB_BLOCK; i++) squares += (uint64_t)((int32_t)a->block[i] * a->block[i]);
  atomic_store(&a->loudness, (unsigned)(squares / SB_BLOCK >> 14));
  uint64_t now = a->hal.now_us(a->hal.ctx);
  if (a->last_write_us) {
    unsigned elapsed = (unsigned)(now - a->last_write_us);
    if (elapsed > atomic_load(&a->max_render_us)) atomic_store(&a->max_render_us, elapsed);
    if (elapsed > SB_BLOCK * 1000000ull / SB_SAMPLE_RATE) atomic_fetch_add(&a->late_blocks, 1);
  }
  a->hal.audio_write(a->hal.ctx, a->block, SB_BLOCK);
  a->last_write_us = a->hal.now_us(a->hal.ctx);
}

static bool same_screen(const sb_params_t *p, const sb_params_t *q) {
  const float step = 0.002f;
  return p->mode == q->mode && fabsf(p->volume - q->volume) < step && fabsf(p->a - q->a) < step &&
         fabsf(p->b - q->b) < step && fabsf(p->c - q->c) < step;
}

bool sb_app_display_step(sb_app_t *a) {
  sb_screen_t s = {.battery = atomic_load(&a->battery_level)};
  s.battery_lit = s.battery != 0 || a->display_steps++ / SB_BLINK_STEPS % 2 == 0;
  if (!sb_mailbox_read(&a->mailbox, &s.params)) return false;
  bool all = !a->drawn || !same_screen(&s.params, &a->shown.params);
  if (!all && s.battery == a->shown.battery && s.battery_lit == a->shown.battery_lit) return false;
  // A change of the battery symbol alone costs one strip.
  int first = all ? 0 : SB_UI_BATTERY_Y, end = all ? SB_LCD_SIZE : SB_UI_BATTERY_Y + SB_STRIP_ROWS;
  if (!all) s.params = a->shown.params;
  for (int y = first; y < end; y += SB_STRIP_ROWS) {
    sb_ui_render(&s, y, SB_STRIP_ROWS, a->strip);
    a->hal.display_push(a->hal.ctx, y, SB_STRIP_ROWS, a->strip);
  }
  a->shown = s;
  a->drawn = true;
  return true;
}

bool sb_app_memory_step(sb_app_t *a) {
  uint32_t memory = atomic_load(&a->battery_memory);
  if (!a->hal.memory_save || atomic_load(&a->battery_level) == SB_BATTERY_ABSENT || !sb_battery_worth_saving(a->saved_memory, memory)) return false;
  a->hal.memory_save(a->hal.ctx, memory);
  a->saved_memory = memory;
  return true;
}
