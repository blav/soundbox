idf_build_get_property(target IDF_TARGET)
if(target STREQUAL "linux")
  idf_component_register(SRCS app_main.c hal_sim.c PRIV_REQUIRES soundbox)
  return()
endif()

if(CONFIG_SOUNDBOX_SIM)
  set(hal hal_sim.c)
else()
  set(hal hal_esp.c)
endif()
idf_component_register(
  SRCS app_main.c hwtest.c memory_nvs.c ${hal}
  PRIV_REQUIRES soundbox esp_lcd_gc9a01 esp_lcd esp_adc esp_driver_i2s esp_driver_gpio esp_driver_spi esp_timer nvs_flash)
