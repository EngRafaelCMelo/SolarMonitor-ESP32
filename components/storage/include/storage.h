#pragma once
#include "solar_core.h"
#include "esp_err.h"
esp_err_t storage_init(void);
esp_err_t storage_append(const solar_sample_t *sample);
esp_err_t storage_read_csv(const char *source, char *buffer, size_t capacity, size_t *written);
