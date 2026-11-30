#pragma once
#include "solar_core.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "esp_err.h"
#include "driver/i2c_master.h"
i2c_master_bus_handle_t acquisition_i2c_bus(void);
typedef struct { solar_mode_t mode; float irradiance_w_m2, ambient_c, load_w, battery_soc; bool shade, sensor_fault; uint32_t seed; } solar_sim_config_t;
esp_err_t acquisition_start(QueueHandle_t output);
void acquisition_set_mode(solar_mode_t mode);
solar_mode_t acquisition_get_mode(void);
void acquisition_get_sim_config(solar_sim_config_t *config);
esp_err_t acquisition_set_sim_config(const solar_sim_config_t *config);
