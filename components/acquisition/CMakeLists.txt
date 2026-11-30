idf_component_register(SRCS "acquisition.c" INCLUDE_DIRS "include" REQUIRES solar_core ina219 temperature_sensors esp_driver_i2c esp_timer nvs_flash)
