#include "temperature_sensors.h"
#include "onewire_bus.h"
#include "ds18b20.h"
#include "esp_log.h"
#include <math.h>

#define ONEWIRE_GPIO 4
#define MAX_DS18B20 2
static const char *TAG="temperature";
static onewire_bus_handle_t bus;
static ds18b20_device_handle_t devices[MAX_DS18B20];
static int count;

esp_err_t temperature_sensors_init(void){
 onewire_bus_config_t bus_cfg={.bus_gpio_num=ONEWIRE_GPIO,.flags={.en_pull_up=true}};
 onewire_bus_rmt_config_t rmt_cfg={.max_rx_bytes=10};
 esp_err_t e=onewire_new_bus_rmt(&bus_cfg,&rmt_cfg,&bus);if(e!=ESP_OK){ESP_LOGW(TAG,"1-Wire init failed: %s",esp_err_to_name(e));return e;}
 onewire_device_iter_handle_t iter=NULL;onewire_device_t found;
 if((e=onewire_new_device_iter(bus,&iter))!=ESP_OK)return e;
 while(count<MAX_DS18B20&&(e=onewire_device_iter_get_next(iter,&found))==ESP_OK){
   ds18b20_config_t cfg={};if(ds18b20_new_device_from_enumeration(&found,&cfg,&devices[count])==ESP_OK){
     onewire_device_address_t addr=0;ds18b20_get_device_address(devices[count],&addr);ESP_LOGI(TAG,"DS18B20[%d] address=%016llX",count,(unsigned long long)addr);count++;
   }
 }
 onewire_del_device_iter(iter);ESP_LOGI(TAG,"temperature sensors found=%d",count);return count?ESP_OK:ESP_ERR_NOT_FOUND;
}
esp_err_t temperature_sensors_start_conversion(void){if(!bus||!count)return ESP_ERR_INVALID_STATE;return ds18b20_trigger_temperature_conversion_for_all(bus);}
esp_err_t temperature_sensors_read(temperature_reading_t *r){
 if(!r)return ESP_ERR_INVALID_ARG;
 *r=(temperature_reading_t){.panel_c=NAN,.ambient_c=NAN};
 if(!count)return ESP_ERR_NOT_FOUND;
 float t;esp_err_t first=ESP_OK;
 if(ds18b20_get_temperature(devices[0],&t)==ESP_OK&&isfinite(t)){r->panel_c=t;r->panel_valid=true;}else first=ESP_FAIL;
 if(count>1){if(ds18b20_get_temperature(devices[1],&t)==ESP_OK&&isfinite(t)){r->ambient_c=t;r->ambient_valid=true;}else first=ESP_FAIL;}
 return first;
}
