#pragma once
#include "esp_err.h"
typedef struct { float panel_c, ambient_c; bool panel_valid, ambient_valid; } temperature_reading_t;
esp_err_t temperature_sensors_init(void);
esp_err_t temperature_sensors_start_conversion(void);
esp_err_t temperature_sensors_read(temperature_reading_t *reading);
