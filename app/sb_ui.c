#include "sb_ui.h"

#include <math.h>
#include <stdio.h>

#define RGB(r, g, b) (uint16_t)(((r) >> 3) << 11 | ((g) >> 2) << 5 | (b) >> 3)
#define CENTER ((SB_LCD_SIZE - 1) / 2.0f)
#define WAVE_HALF_WIDTH 62
#define WAVE_HEIGHT 24
#define WAVE_Y 112

// Same colours as the wires: volume, A, B, C.
static const uint16_t COLOR[4] = {RGB(255, 140, 0), RGB(50, 205, 90), RGB(60, 130, 255), RGB(190, 90, 255)};
static const uint16_t TRACK = RGB(40, 44, 52), INK = RGB(255, 255, 255);

// Outline 44 x 18, terminal at the right, one bar for each level. 0: nothing to draw.
static uint16_t battery_pixel(int level, int x, int y) {
  static const uint16_t SHADE[SB_BATTERY_LEVELS + 1] = {RGB(255, 40, 30), RGB(255, 40, 30), RGB(255, 140, 0), RGB(50, 205, 90),
                                                        RGB(50, 205, 90)};
  x -= SB_LCD_SIZE / 2 - 24, y -= SB_UI_BATTERY_Y + 1;
  if (level < 0 || x < 0 || x >= 48 || y < 0 || y >= 18) return 0;
  if (x >= 44) return y >= 5 && y < 13 ? SHADE[level] : 0;
  if (x < 2 || x >= 42 || y < 2 || y >= 16) return SHADE[level];
  int bar = (x - 4) / 9;
  return x >= 4 && (x - 4) % 9 < 7 && y >= 4 && y < 14 && bar < level ? SHADE[level] : 0;
}

// 5x7 glyphs, one byte per column, bit 0 at the top.
static const struct { char c; uint8_t col[5]; } FONT[] = {
    {'0', {62, 81, 73, 69, 62}}, {'1', {0, 66, 127, 64, 0}},   {'2', {66, 97, 81, 73, 70}},
    {'3', {33, 65, 69, 75, 49}}, {'4', {24, 20, 18, 127, 16}}, {'5', {39, 69, 69, 69, 57}},
    {'6', {60, 74, 73, 73, 48}}, {'7', {1, 113, 9, 5, 3}},     {'8', {54, 73, 73, 73, 54}},
    {'9', {6, 73, 73, 41, 30}},  {'.', {0, 96, 96, 0, 0}},     {'H', {127, 8, 8, 8, 127}},
    {'z', {68, 100, 84, 76, 68}}, {'O', {62, 65, 65, 65, 62}}, {'N', {127, 4, 8, 16, 127}},
    {'D', {127, 65, 65, 34, 28}}, {'E', {127, 73, 73, 73, 65}}, {'X', {99, 20, 8, 20, 99}},
    {'R', {127, 9, 25, 41, 70}},
};

typedef struct {
  char text[12];
  int y, scale;
  uint16_t color;
} label_t;

static int text_width(const label_t *l) {
  int n = 0;
  while (l->text[n]) n++;
  return (6 * n - 1) * l->scale;
}

static int text_pixel(const label_t *l, int width, int x, int y) {
  int row = y - l->y, column = x - (SB_LCD_SIZE - width) / 2;
  if (row < 0 || row >= 7 * l->scale || column < 0 || column >= width) return 0;
  column /= l->scale;
  if (column % 6 == 5) return 0;
  for (size_t i = 0; i < sizeof FONT / sizeof *FONT; i++)
    if (FONT[i].c == l->text[column / 6]) return FONT[i].col[column % 6] >> (row / l->scale) & 1;
  return 0;
}

static void hz_label(label_t *l, float hz, int y, uint16_t color) {
  *l = (label_t){.y = y, .scale = 2, .color = color};
  snprintf(l->text, sizeof l->text, hz < 10 ? "%.1f Hz" : "%.0f Hz", (double)hz);
}

static float square(float phase) { return phase - floorf(phase) < 0.5f ? 1 : -1; }

// Trace height, -1..1, for t in 0..1 across the screen.
static float trace(const sb_params_t *p, float t) {
  if (p->mode == SB_MODE_WAVE) {
    float cycles = 1 + 4 * p->a, phase = t * cycles;
    return sb_wave(phase - floorf(phase), p->b);
  }
  return square(t * (1 + 9 * p->a)) * square(t * (1 + 9 * p->b)) * square(t * (0.5f + 2 * p->c));
}

// Four concentric gauges, 270 degrees, open at the bottom.
static uint16_t ring_pixel(const float value[4], float dx, float dy) {
  float r2 = dx * dx + dy * dy;
  if (r2 > 119 * 119 || r2 < 76 * 76) return 0;
  float offset = 119 - sqrtf(r2);
  int ring = (int)(offset / 11);
  if (ring > 3 || offset - 11 * (float)ring > 8) return 0;
  float turn = atan2f(-dx, dy) / 6.2831853f; // 0 at the bottom, clockwise
  if (turn < 0) turn += 1;
  if (turn < 0.125f || turn > 0.875f) return 0;
  return (turn - 0.125f) / 0.75f <= value[ring] && value[ring] > 0 ? COLOR[ring] : TRACK;
}

void sb_ui_render(const sb_screen_t *screen, int y0, int rows, uint16_t *pixels) {
  const sb_params_t *p = &screen->params;
  const float value[4] = {p->volume, p->a, p->b, p->c};
  label_t label[4] = {{.text = "ONDE", .y = 62, .scale = 3, .color = INK}};
  int labels = 2, width[4];
  if (p->mode == SB_MODE_XOR) {
    label[0] = (label_t){.text = "XOR", .y = 62, .scale = 3, .color = INK};
    const float position[3] = {p->a, p->b, p->c};
    for (int i = 0; i < 3; i++)
      hz_label(&label[i + 1], sb_position_to_hz(SB_XOR_RANGE[i], position[i]), 142 + 18 * i, COLOR[i + 1]);
    labels = 4;
  } else {
    hz_label(&label[1], sb_position_to_hz(SB_WAVE_A, p->a), 150, COLOR[1]);
  }
  for (int i = 0; i < labels; i++) width[i] = text_width(&label[i]);

  // Vertical span of the trace in each column, so that steep edges stay connected.
  int8_t top[2 * WAVE_HALF_WIDTH], bottom[2 * WAVE_HALF_WIDTH];
  float previous = trace(p, 0);
  for (int i = 0; i < 2 * WAVE_HALF_WIDTH; i++) {
    float v = trace(p, (float)i / (2 * WAVE_HALF_WIDTH));
    top[i] = (int8_t)lrintf(-fmaxf(v, previous) * WAVE_HEIGHT - 1);
    bottom[i] = (int8_t)lrintf(-fminf(v, previous) * WAVE_HEIGHT + 1);
    previous = v;
  }

  for (int y = y0; y < y0 + rows; y++) {
    for (int x = 0; x < SB_LCD_SIZE; x++, pixels++) {
      *pixels = ring_pixel(value, (float)x - CENTER, (float)y - CENTER);
      int column = x - (SB_LCD_SIZE / 2 - WAVE_HALF_WIDTH), row = y - WAVE_Y;
      if (column >= 0 && column < 2 * WAVE_HALF_WIDTH && row >= top[column] && row <= bottom[column]) *pixels = INK;
      for (int i = 0; i < labels; i++)
        if (text_pixel(&label[i], width[i], x, y)) *pixels = label[i].color;
      uint16_t battery = screen->battery_lit ? battery_pixel(screen->battery, x, y) : 0;
      if (battery) *pixels = battery;
    }
  }
}
