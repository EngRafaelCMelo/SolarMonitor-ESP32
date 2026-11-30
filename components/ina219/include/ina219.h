#pragma once
#include "driver/i2c_master.h"
#include "esp_err.h"
#include <stdint.h>
typedef struct { i2c_master_dev_handle_t handle; float current_lsb_a; float shunt_ohms; } ina219_t;
esp_err_t ina219_init(ina219_t *dev, i2c_master_bus_handle_t bus, uint8_t address, float shunt_ohms, float max_current_a);
esp_err_t ina219_read(ina219_t *dev, float *bus_v, float *shunt_mv, float *current_a, float *power_w);
