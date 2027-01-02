#pragma once
#include "sb_hal.h"

sb_hal_t hal_esp_init(void);
unsigned hal_esp_underruns(void); // DMA buffers played without new data
// Flash storage for sb_hal_t (memory_nvs.c).
void memory_nvs_init(void);
uint32_t memory_nvs_load(void *ctx);
void memory_nvs_save(void *ctx, uint32_t word);
void hwtest_cpu_load(const sb_hal_t *hal);
void hwtest_run(const sb_hal_t *hal);
