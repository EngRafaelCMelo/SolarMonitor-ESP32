#pragma once
#include "driver/i2c_master.h"
#include "esp_err.h"
#include <stdbool.h>
typedef struct { i2c_master_dev_handle_t handle; } ds3231_t;
typedef struct { int year, month, day, weekday, hour, minute, second; } ds3231_datetime_t;
esp_err_t ds3231_init(ds3231_t *rtc, i2c_master_bus_handle_t bus, uint8_t address);
esp_err_t ds3231_read_utc(ds3231_t *rtc, ds3231_datetime_t *datetime, bool *valid);
esp_err_t ds3231_set_utc(ds3231_t *rtc, const ds3231_datetime_t *datetime);
