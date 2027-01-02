#include "esp_log.h"
#include "hal_esp.h"
#include "nvs.h"
#include "nvs_flash.h"

#define SPACE "soundbox"
#define KEY "battery"

// A storage error must not stop the instrument: the battery gauge then uses its default limits.
void memory_nvs_init(void) {
  esp_err_t error = nvs_flash_init();
  if (error == ESP_ERR_NVS_NO_FREE_PAGES || error == ESP_ERR_NVS_NEW_VERSION_FOUND) {
    nvs_flash_erase();
    error = nvs_flash_init();
  }
  if (error) ESP_LOGE(SPACE, "flash storage: %s", esp_err_to_name(error));
}

uint32_t memory_nvs_load(void *ctx) {
  nvs_handle_t nvs;
  uint32_t word = 0;
  if (nvs_open(SPACE, NVS_READONLY, &nvs) != ESP_OK) return 0;
  nvs_get_u32(nvs, KEY, &word); // unchanged if the key does not exist
  nvs_close(nvs);
  return word;
}

void memory_nvs_save(void *ctx, uint32_t word) {
  nvs_handle_t nvs;
  esp_err_t error = nvs_open(SPACE, NVS_READWRITE, &nvs);
  if (!error) {
    error = nvs_set_u32(nvs, KEY, word);
    if (!error) error = nvs_commit(nvs);
    nvs_close(nvs);
  }
  if (error) ESP_LOGE(SPACE, "flash storage: %s", esp_err_to_name(error));
}
