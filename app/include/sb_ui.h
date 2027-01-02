#pragma once
#include "sb_battery.h"
#include "sb_engine.h"

#define SB_LCD_SIZE 240

#define SB_UI_BATTERY_Y 200 // the battery symbol is inside lines 200..219: one strip

typedef struct {
  sb_params_t params;
  int battery;       // level from sb_battery_update()
  bool battery_lit;  // false: symbol hidden, for blinking
} sb_screen_t;

// Draws lines y..y+rows-1 of the screen. Pure function.
void sb_ui_render(const sb_screen_t *screen, int y, int rows, uint16_t *pixels);
