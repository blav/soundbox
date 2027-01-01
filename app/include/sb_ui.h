#pragma once
#include "sb_engine.h"

#define SB_LCD_SIZE 240

// Draws lines y..y+rows-1 of the screen for the given controls. Pure function.
void sb_ui_render(const sb_params_t *p, int y, int rows, uint16_t *pixels);
