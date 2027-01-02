// Pin assignment: keep in agreement with docs/pinout.md.
#pragma once

// GPIO4..7, in the order volume, A, B, C
#define BOARD_POT_CHANNELS {ADC_CHANNEL_3, ADC_CHANNEL_4, ADC_CHANNEL_5, ADC_CHANNEL_6}
// GPIO8, middle of a 2 x 100 kOhm divider on the cell
#define BOARD_BATTERY_CHANNEL ADC_CHANNEL_7
#define BOARD_BATTERY_RATIO 2
#define BOARD_MODE_SWITCH GPIO_NUM_15

#define BOARD_I2S_BCLK GPIO_NUM_16
#define BOARD_I2S_LRC GPIO_NUM_17
#define BOARD_I2S_DIN GPIO_NUM_18

#define BOARD_LCD_DC GPIO_NUM_9
#define BOARD_LCD_CS GPIO_NUM_10
#define BOARD_LCD_SDA GPIO_NUM_11
#define BOARD_LCD_SCL GPIO_NUM_12
#define BOARD_LCD_RES GPIO_NUM_14
#define BOARD_LCD_HZ (40 * 1000 * 1000)
