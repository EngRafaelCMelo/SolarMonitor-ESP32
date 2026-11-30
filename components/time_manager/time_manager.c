#include "time_manager.h"
#include "ds3231.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "esp_log.h"
#include <sys/time.h>
static const char*TAG="time_manager";static ds3231_t rtc;static SemaphoreHandle_t lock;static bool valid;
bool time_manager_get_utc(time_t*out){if(!out||!lock)return false;xSemaphoreTake(lock,portMAX_DELAY);bool ok=valid;if(ok)*out=time(NULL);xSemaphoreGive(lock);return ok;}
static void task(void*arg){
 TickType_t last=xTaskGetTickCount();for(;;){ds3231_datetime_t d;bool good=false;esp_err_t e=ds3231_read_utc(&rtc,&d,&good);
   if(e==ESP_OK&&good){struct tm tm={.tm_year=d.year-1900,.tm_mon=d.month-1,.tm_mday=d.day,.tm_hour=d.hour,.tm_min=d.minute,.tm_sec=d.second};time_t epoch=timegm(&tm);struct timeval tv={.tv_sec=epoch,.tv_usec=0};settimeofday(&tv,NULL);xSemaphoreTake(lock,portMAX_DELAY);valid=true;xSemaphoreGive(lock);}
   else{xSemaphoreTake(lock,portMAX_DELAY);valid=false;xSemaphoreGive(lock);if(e!=ESP_OK)ESP_LOGW(TAG,"RTC read failed: %s",esp_err_to_name(e));else ESP_LOGW(TAG,"RTC time invalid (oscillator-stop flag or calendar range)");}
   vTaskDelayUntil(&last,pdMS_TO_TICKS(5000));
 }}
esp_err_t time_manager_start(i2c_master_bus_handle_t bus){if(!bus)return ESP_ERR_INVALID_ARG;lock=xSemaphoreCreateMutex();if(!lock)return ESP_ERR_NO_MEM;esp_err_t e=ds3231_init(&rtc,bus,0x68);if(e!=ESP_OK)return e;if(xTaskCreate(task,"solar_rtc",3072,NULL,2,NULL)!=pdPASS)return ESP_ERR_NO_MEM;return ESP_OK;}
