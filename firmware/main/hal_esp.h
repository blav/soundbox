#pragma once
#include "sb_hal.h"

sb_hal_t hal_esp_init(void);
unsigned hal_esp_underruns(void); // DMA buffers played without new data
void hwtest_cpu_load(const sb_hal_t *hal);
void hwtest_run(const sb_hal_t *hal);
