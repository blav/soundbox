idf_component_register(
  SRCS app_main.c hal_esp.c hwtest.c
  PRIV_REQUIRES soundbox esp_lcd_gc9a01 esp_lcd esp_adc esp_driver_i2s esp_driver_gpio esp_driver_spi esp_timer)
