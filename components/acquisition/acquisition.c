#include "acquisition.h"
#include "ina219.h"
#include "temperature_sensors.h"
#include "driver/i2c_master.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "freertos/semphr.h"
#include "nvs.h"
#include "math.h"
#include <string.h>

#define SDA_GPIO 21
#define SCL_GPIO 22
static const char *TAG="acquisition";
static QueueHandle_t samples;
static solar_mode_t mode=SOLAR_MODE_SIMULATION;
static portMUX_TYPE mode_mux=portMUX_INITIALIZER_UNLOCKED;
static solar_sim_config_t sim={.mode=SOLAR_MODE_SIMULATION,.irradiance_w_m2=800,.ambient_c=25,.load_w=8,.battery_soc=.65f,.seed=12345};
static SemaphoreHandle_t sim_mutex;
static SemaphoreHandle_t temperature_mutex;
static temperature_reading_t temperatures={.panel_c=NAN,.ambient_c=NAN};
static float sim_phase;
static ina219_t pv, battery;
static bool real_ready;
static i2c_master_bus_handle_t shared_i2c_bus;
i2c_master_bus_handle_t acquisition_i2c_bus(void){return shared_i2c_bus;}
static void load_mode(void) { nvs_handle_t h; uint8_t m=SOLAR_MODE_SIMULATION; if(nvs_open("solar",NVS_READONLY,&h)==ESP_OK){ nvs_get_u8(h,"mode",&m); nvs_close(h); } if(m<=SOLAR_MODE_SIMULATION) mode=sim.mode=(solar_mode_t)m; }
static void save_mode(void) { nvs_handle_t h; if(nvs_open("solar",NVS_READWRITE,&h)==ESP_OK){ nvs_set_u8(h,"mode",(uint8_t)mode); nvs_commit(h); nvs_close(h); } }
void acquisition_set_mode(solar_mode_t m) { if(m<=SOLAR_MODE_SIMULATION){portENTER_CRITICAL(&mode_mux);mode=m;portEXIT_CRITICAL(&mode_mux);sim.mode=m;save_mode();} }
solar_mode_t acquisition_get_mode(void) { solar_mode_t m;portENTER_CRITICAL(&mode_mux);m=mode;portEXIT_CRITICAL(&mode_mux);return m; }
void acquisition_get_sim_config(solar_sim_config_t *c) { if(c){if(sim_mutex)xSemaphoreTake(sim_mutex,portMAX_DELAY);*c=sim;if(sim_mutex)xSemaphoreGive(sim_mutex);} }
esp_err_t acquisition_set_sim_config(const solar_sim_config_t *c) {
 if(!c || !isfinite(c->irradiance_w_m2)||c->irradiance_w_m2<0||c->irradiance_w_m2>1400||!isfinite(c->ambient_c)||c->ambient_c< -30||c->ambient_c>80||!isfinite(c->load_w)||c->load_w<0||c->load_w>1000||!isfinite(c->battery_soc)||c->battery_soc<0||c->battery_soc>1)return ESP_ERR_INVALID_ARG;
 if(sim_mutex) xSemaphoreTake(sim_mutex,portMAX_DELAY);
 sim=*c;
 sim_phase=(float)(sim.seed%1000u)*0.0062831853f;
 if(sim_mutex) xSemaphoreGive(sim_mutex);
 return ESP_OK;
}
static void init_i2c(void) {
 i2c_master_bus_config_t cfg={.i2c_port=I2C_NUM_0,.sda_io_num=SDA_GPIO,.scl_io_num=SCL_GPIO,.clk_source=I2C_CLK_SRC_DEFAULT,.glitch_ignore_cnt=7,.flags.enable_internal_pullup=true};
 if(i2c_new_master_bus(&cfg,&shared_i2c_bus)!=ESP_OK){ESP_LOGE(TAG,"I2C bus init failed");return;}
 esp_err_t a=ina219_init(&pv,shared_i2c_bus,0x40,.1f,3.2f), b=ina219_init(&battery,shared_i2c_bus,0x41,.1f,3.2f);
 real_ready=(a==ESP_OK&&b==ESP_OK); ESP_LOGI(TAG,"REAL sensors %s",real_ready?"ready":"unavailable");
}
static void temperature_task(void *arg){
 TickType_t last=xTaskGetTickCount();bool ready=temperature_sensors_init()==ESP_OK;
 if(!ready)ESP_LOGW(TAG,"DS18B20 not detected; temperature remains unavailable");
 for(;;){vTaskDelayUntil(&last,pdMS_TO_TICKS(1000));if(!ready)continue;
   if(temperature_sensors_start_conversion()!=ESP_OK)continue;
   vTaskDelay(pdMS_TO_TICKS(800));temperature_reading_t r;
   temperature_sensors_read(&r);
   xSemaphoreTake(temperature_mutex,portMAX_DELAY);temperatures=r;xSemaphoreGive(temperature_mutex);
 }
}
static void task(void *arg) {
 TickType_t last=xTaskGetTickCount(); solar_sample_t s={0}; uint64_t n=0;
 for(;;){ vTaskDelayUntil(&last,pdMS_TO_TICKS(100)); solar_mode_t current_mode=acquisition_get_mode();s=(solar_sample_t){.monotonic_us=(uint64_t)esp_timer_get_time(),.sequence=++n,.source=current_mode,.time_valid=false};
   if(current_mode==SOLAR_MODE_SIMULATION){
     xSemaphoreTake(sim_mutex,portMAX_DELAY);sim_phase+=.00175f; float phase=sim_phase;float daylight=fmaxf(0,sinf(phase)); float clouds=.82f+.18f*sinf(phase*.23f); float irradiance=sim.irradiance_w_m2*daylight*clouds*(sim.shade?.42f:1.f);
     float temp=sim.ambient_c+25.f*(irradiance/1000.f); float pv_v=irradiance>5?18.f*(.94f-.0015f*(temp-25.f)):0;
     float pv_w=irradiance*0.012f; float pv_i=pv_v>0?pv_w/pv_v:0;
     float batt_v=11.2f+sim.battery_soc*1.4f; float net=pv_w-sim.load_w; float batt_i=net/batt_v;
     s.pv_voltage_v=pv_v; s.pv_current_a=pv_i; s.pv_power_w=pv_w;
     s.battery_voltage_v=batt_v; s.battery_current_a=batt_i; s.battery_power_w=batt_i*batt_v;
     s.panel_temp_c=temp;s.ambient_temp_c=sim.ambient_c;s.temperature_valid=!sim.sensor_fault;s.panel_sensor_valid=false;s.battery_sensor_valid=false;s.valid=!sim.sensor_fault;
     if(net>0)sim.battery_soc=fminf(1,sim.battery_soc+net/(batt_v*3600.f)*.1f);else sim.battery_soc=fmaxf(0,sim.battery_soc+net/(batt_v*3600.f)*.1f);
     xSemaphoreGive(sim_mutex);
   } else if(current_mode==SOLAR_MODE_REAL&&real_ready){
     float psv,psh,psi,psp,bsv,bsh,bsi,bsp; int64_t start=esp_timer_get_time();
     esp_err_t pe=ina219_read(&pv,&psv,&psh,&psi,&psp); esp_err_t be=ina219_read(&battery,&bsv,&bsh,&bsi,&bsp);
     s.panel_sensor_valid=pe==ESP_OK;s.battery_sensor_valid=be==ESP_OK;s.valid=(pe==ESP_OK&&be==ESP_OK); if(s.valid){s.pv_voltage_v=psv;s.pv_current_a=psi;s.pv_power_w=psp;s.battery_voltage_v=bsv;s.battery_current_a=bsi;s.battery_power_w=bsp;}else{s.pv_voltage_v=s.pv_current_a=s.pv_power_w=s.battery_voltage_v=s.battery_current_a=s.battery_power_w=NAN;}
     xSemaphoreTake(temperature_mutex,portMAX_DELAY);s.panel_temp_c=temperatures.panel_c;s.ambient_temp_c=temperatures.ambient_c;s.temperature_valid=temperatures.panel_valid;xSemaphoreGive(temperature_mutex);
     (void)start; /* paired INA reads occur in the same 100 ms cycle */
   }
   if(xQueueSend(samples,&s,0)!=pdTRUE) ESP_LOGW(TAG,"sample queue full; sample %llu dropped",(unsigned long long)n);
 }
}
esp_err_t acquisition_start(QueueHandle_t output){ if(!output)return ESP_ERR_INVALID_ARG; samples=output;sim_mutex=xSemaphoreCreateMutex();temperature_mutex=xSemaphoreCreateMutex();if(!sim_mutex||!temperature_mutex)return ESP_ERR_NO_MEM;load_mode();sim_phase=(float)(sim.seed%1000u)*0.0062831853f;init_i2c();if(xTaskCreate(temperature_task,"solar_temperature",3072,NULL,3,NULL)!=pdPASS)return ESP_ERR_NO_MEM;if(xTaskCreate(task,"solar_sample",4096,NULL,5,NULL)!=pdPASS)return ESP_ERR_NO_MEM; return ESP_OK; }
