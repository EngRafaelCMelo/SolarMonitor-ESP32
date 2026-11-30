#include "acquisition.h"
#include "storage.h"
#include "web_server.h"
#include "connectivity.h"
#include "time_manager.h"
#include "solar_core.h"
#include "nvs_flash.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include <string.h>

solar_sample_t g_latest={0};
solar_energy_t g_energy={0};
SemaphoreHandle_t g_state_mutex;
uint64_t g_started_us;
static QueueHandle_t sample_queue;
static const char *TAG="solar_main";
static void processor(void *arg){ solar_sample_t sample;TickType_t last_store=xTaskGetTickCount();
 for(;;){if(xQueueReceive(sample_queue,&sample,portMAX_DELAY)==pdTRUE){
   time_t utc;if(time_manager_get_utc(&utc)){sample.time_valid=true;sample.timestamp_epoch_s=(int64_t)utc;}else{sample.time_valid=false;sample.timestamp_epoch_s=0;}
   xSemaphoreTake(g_state_mutex,portMAX_DELAY);
   solar_energy_integrate(&g_energy,sample.pv_power_w,sample.battery_power_w,sample.monotonic_us,sample.valid);
   sample.generated_wh=(float)g_energy.generated_wh;sample.charged_wh=(float)g_energy.charged_wh;sample.discharged_wh=(float)g_energy.discharged_wh;g_latest=sample;
   xSemaphoreGive(g_state_mutex);
   if((xTaskGetTickCount()-last_store)>=pdMS_TO_TICKS(5000)){if(storage_append(&sample)!=ESP_OK)ESP_LOGE(TAG,"CSV append failed");last_store=xTaskGetTickCount();}
 }} }
void app_main(void){
 g_started_us=esp_timer_get_time();
 esp_err_t nvs=nvs_flash_init(); if(nvs==ESP_ERR_NVS_NO_FREE_PAGES||nvs==ESP_ERR_NVS_NEW_VERSION_FOUND){ESP_LOGE(TAG,"NVS unavailable (%s); not erasing stored configuration",esp_err_to_name(nvs));return;} ESP_ERROR_CHECK(nvs);
 g_state_mutex=xSemaphoreCreateMutex();sample_queue=xQueueCreate(8,sizeof(solar_sample_t));if(!g_state_mutex||!sample_queue){ESP_LOGE(TAG,"failed to allocate synchronization objects");return;}
 esp_err_t fs=storage_init();if(fs!=ESP_OK)ESP_LOGW(TAG,"persistent history unavailable; acquisition will continue");
 ESP_ERROR_CHECK(connectivity_start());ESP_ERROR_CHECK(acquisition_start(sample_queue));
 if(acquisition_i2c_bus()) { esp_err_t te=time_manager_start(acquisition_i2c_bus());if(te!=ESP_OK)ESP_LOGW(TAG,"RTC time manager unavailable: %s",esp_err_to_name(te)); }
 if(xTaskCreate(processor,"solar_process",4096,NULL,4,NULL)!=pdPASS){ESP_LOGE(TAG,"processor task creation failed");return;}
 ESP_ERROR_CHECK(web_server_start());ESP_LOGI(TAG,"SolarMonitor ready; mode=%s",acquisition_get_mode()==SOLAR_MODE_SIMULATION?"SIMULATION":"REAL");
}
