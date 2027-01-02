#include "hal_esp.h"

#include <stdatomic.h>

#include "board_config.h"
#include "driver/gpio.h"
#include "driver/i2s_std.h"
#include "driver/spi_master.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_heap_caps.h"
#include "esp_lcd_gc9a01.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "sb_app.h"

#define ADC_AVERAGE 8

static const adc_channel_t POT[SB_POT_COUNT] = BOARD_POT_CHANNELS;
static i2s_chan_handle_t i2s;
static adc_oneshot_unit_handle_t adc;
static adc_cali_handle_t battery_calibration;
static esp_lcd_panel_handle_t lcd;
static SemaphoreHandle_t lcd_done;
static uint16_t *lcd_buffer;
static atomic_uint underruns;

static void audio_write(void *ctx, const int16_t *x, size_t n) {
  size_t written;
  ESP_ERROR_CHECK(i2s_channel_write(i2s, x, n * sizeof *x, &written, portMAX_DELAY));
}

static int adc_average(adc_channel_t channel) {
  int sum = 0;
  for (int k = 0; k < ADC_AVERAGE; k++) {
    int raw = 0;
    ESP_ERROR_CHECK(adc_oneshot_read(adc, channel, &raw));
    sum += raw;
  }
  return sum / ADC_AVERAGE;
}

static void controls_read(void *ctx, sb_raw_controls_t *out) {
  for (int i = 0; i < SB_POT_COUNT; i++) out->pot[i] = (uint16_t)adc_average(POT[i]);
  int mv = 0;
  ESP_ERROR_CHECK(adc_cali_raw_to_voltage(battery_calibration, adc_average(BOARD_BATTERY_CHANNEL), &mv));
  out->battery_mv = (uint16_t)(mv * BOARD_BATTERY_RATIO);
  out->mode_closed = gpio_get_level(BOARD_MODE_SWITCH) == 0;
}

static void display_push(void *ctx, int y, int rows, const uint16_t *px) {
  for (int i = 0; i < rows * SB_LCD_SIZE; i++) lcd_buffer[i] = __builtin_bswap16(px[i]);
  ESP_ERROR_CHECK(esp_lcd_panel_draw_bitmap(lcd, 0, y, SB_LCD_SIZE, y + rows, lcd_buffer));
  xSemaphoreTake(lcd_done, portMAX_DELAY);
}

static uint64_t now_us(void *ctx) { return (uint64_t)esp_timer_get_time(); }

static bool IRAM_ATTR on_lcd_done(esp_lcd_panel_io_handle_t io, esp_lcd_panel_io_event_data_t *data, void *ctx) {
  BaseType_t woken = pdFALSE;
  xSemaphoreGiveFromISR(lcd_done, &woken);
  return woken;
}

static bool IRAM_ATTR on_underrun(i2s_chan_handle_t channel, i2s_event_data_t *event, void *ctx) {
  atomic_fetch_add(&underruns, 1);
  return false;
}

static void init_audio(void) {
  i2s_chan_config_t channel = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_AUTO, I2S_ROLE_MASTER);
  channel.dma_desc_num = 4; // 20 ms in total
  channel.dma_frame_num = SB_BLOCK;
  channel.auto_clear = true; // silence, not a repeated block, after an underrun
  ESP_ERROR_CHECK(i2s_new_channel(&channel, &i2s, NULL));
  // Mono data goes to both slots: the MAX98357A works whatever its SD level selects.
  const i2s_std_config_t std = {
      .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(SB_SAMPLE_RATE),
      .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO),
      .gpio_cfg = {.mclk = I2S_GPIO_UNUSED, .bclk = BOARD_I2S_BCLK, .ws = BOARD_I2S_LRC, .dout = BOARD_I2S_DIN, .din = I2S_GPIO_UNUSED},
  };
  ESP_ERROR_CHECK(i2s_channel_init_std_mode(i2s, &std));
  const i2s_event_callbacks_t callbacks = {.on_send_q_ovf = on_underrun};
  ESP_ERROR_CHECK(i2s_channel_register_event_callback(i2s, &callbacks, NULL));
  ESP_ERROR_CHECK(i2s_channel_enable(i2s));
}

static void init_controls(void) {
  ESP_ERROR_CHECK(adc_oneshot_new_unit(&(adc_oneshot_unit_init_cfg_t){.unit_id = ADC_UNIT_1}, &adc));
  const adc_oneshot_chan_cfg_t config = {.atten = ADC_ATTEN_DB_12, .bitwidth = ADC_BITWIDTH_12};
  for (int i = 0; i < SB_POT_COUNT; i++) ESP_ERROR_CHECK(adc_oneshot_config_channel(adc, POT[i], &config));
  ESP_ERROR_CHECK(adc_oneshot_config_channel(adc, BOARD_BATTERY_CHANNEL, &config));
  const adc_cali_curve_fitting_config_t calibration = {.unit_id = ADC_UNIT_1, .atten = config.atten, .bitwidth = config.bitwidth};
  ESP_ERROR_CHECK(adc_cali_create_scheme_curve_fitting(&calibration, &battery_calibration));
  const gpio_config_t mode = {.pin_bit_mask = 1ull << BOARD_MODE_SWITCH, .mode = GPIO_MODE_INPUT, .pull_up_en = GPIO_PULLUP_ENABLE};
  ESP_ERROR_CHECK(gpio_config(&mode));
}

static void init_display(void) {
  const size_t bytes = SB_LCD_SIZE * SB_STRIP_ROWS * sizeof(uint16_t);
  lcd_done = xSemaphoreCreateBinary();
  lcd_buffer = heap_caps_malloc(bytes, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
  assert(lcd_done && lcd_buffer);
  const spi_bus_config_t bus = GC9A01_PANEL_BUS_SPI_CONFIG(BOARD_LCD_SCL, BOARD_LCD_SDA, bytes);
  ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO));
  esp_lcd_panel_io_spi_config_t io_config = GC9A01_PANEL_IO_SPI_CONFIG(BOARD_LCD_CS, BOARD_LCD_DC, on_lcd_done, NULL);
  io_config.pclk_hz = BOARD_LCD_HZ;
  esp_lcd_panel_io_handle_t io;
  ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)SPI2_HOST, &io_config, &io));
  const esp_lcd_panel_dev_config_t panel = {
      .reset_gpio_num = BOARD_LCD_RES, .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_BGR, .bits_per_pixel = 16};
  ESP_ERROR_CHECK(esp_lcd_new_panel_gc9a01(io, &panel, &lcd));
  ESP_ERROR_CHECK(esp_lcd_panel_reset(lcd));
  ESP_ERROR_CHECK(esp_lcd_panel_init(lcd));
  ESP_ERROR_CHECK(esp_lcd_panel_invert_color(lcd, true));
  ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(lcd, true));
}

sb_hal_t hal_esp_init(void) {
  memory_nvs_init();
  init_controls();
  init_display();
  init_audio();
  return (sb_hal_t){.audio_write = audio_write, .controls_read = controls_read, .display_push = display_push, .now_us = now_us,
                    .memory_load = memory_nvs_load, .memory_save = memory_nvs_save};
}

unsigned hal_esp_underruns(void) { return atomic_load(&underruns); }
