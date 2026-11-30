idf_component_register(SRCS "main.c" INCLUDE_DIRS "." REQUIRES solar_core acquisition storage web_server connectivity temperature_sensors time_manager nvs_flash esp_event esp_netif)
littlefs_create_partition_image(storage "${PROJECT_DIR}/littlefs" FLASH_IN_PROJECT)
