#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_task_wdt.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "hal_esp.h"
#include "sb_app.h"

static sb_app_t app;

static void audio_task(void *arg) {
  ESP_ERROR_CHECK(esp_task_wdt_add(NULL));
  for (;;) {
    sb_app_audio_step(&app);
    esp_task_wdt_reset();
  }
}

static void control_task(void *arg) {
  ESP_ERROR_CHECK(esp_task_wdt_add(NULL));
  for (TickType_t wake = xTaskGetTickCount();;) {
    sb_app_control_step(&app);
    esp_task_wdt_reset();
    xTaskDelayUntil(&wake, pdMS_TO_TICKS(SB_CONTROL_PERIOD_MS));
  }
}

static void display_task(void *arg) {
  for (;;) {
    sb_app_display_step(&app);
    vTaskDelay(pdMS_TO_TICKS(SB_DISPLAY_PERIOD_MS));
  }
}

static void start(TaskFunction_t task, const char *name, int priority, int core) {
  if (xTaskCreatePinnedToCore(task, name, 4096, NULL, priority, NULL, core) != pdPASS) abort();
}

void app_main(void) {
  sb_hal_t hal = hal_esp_init();
#if CONFIG_SOUNDBOX_HWTEST
  hwtest_run(&hal);
#endif
  sb_app_init(&app, &hal, CONFIG_SOUNDBOX_OVERSAMPLE);
  start(audio_task, "audio", 20, 1); // alone on core 1
  start(control_task, "control", 10, 0);
  start(display_task, "display", 3, 0);
  for (;;) { // supervisor
    vTaskDelay(pdMS_TO_TICKS(10000));
    ESP_LOGI("soundbox", "render max %u us of %u, late %u, underruns %u, free heap %u",
             atomic_load(&app.max_render_us), SB_BLOCK * 1000000u / SB_SAMPLE_RATE, atomic_load(&app.late_blocks),
             hal_esp_underruns(), (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
  }
}
