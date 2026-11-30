#pragma once
#include "driver/i2c_master.h"
#include "esp_err.h"
#include <stdbool.h>
#include <time.h>
esp_err_t time_manager_start(i2c_master_bus_handle_t bus);
bool time_manager_get_utc(time_t *timestamp);
