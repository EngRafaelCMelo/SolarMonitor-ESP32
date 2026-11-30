#include "web_server.h"
#include "esp_http_server.h"
#include "esp_timer.h"
#include "esp_ota_ops.h"
#include "esp_log.h"
#include "cJSON.h"
#include "acquisition.h"
#include "storage.h"
#include "solar_core.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <time.h>

extern solar_sample_t g_latest;
extern solar_energy_t g_energy;
extern SemaphoreHandle_t g_state_mutex;
extern uint64_t g_started_us;
static const char *TAG="web";
extern const uint8_t index_html_start[] asm("_binary_index_html_start");
extern const uint8_t index_html_end[] asm("_binary_index_html_end");
extern const uint8_t app_js_start[] asm("_binary_app_js_start");
extern const uint8_t app_js_end[] asm("_binary_app_js_end");
extern const uint8_t style_css_start[] asm("_binary_style_css_start");
extern const uint8_t style_css_end[] asm("_binary_style_css_end");
static esp_err_t static_file(httpd_req_t *r,const uint8_t *a,const uint8_t *b,const char *type){httpd_resp_set_type(r,type);return httpd_resp_send(r,(const char*)a,b-a);}
static esp_err_t root(httpd_req_t*r){return static_file(r,index_html_start,index_html_end,"text/html; charset=utf-8");}
static esp_err_t js(httpd_req_t*r){return static_file(r,app_js_start,app_js_end,"text/javascript; charset=utf-8");}
static esp_err_t css(httpd_req_t*r){return static_file(r,style_css_start,style_css_end,"text/css; charset=utf-8");}
static void timestamp_json(const solar_sample_t*s,char*out,size_t cap){if(!s->time_valid){strncpy(out,"null",cap);return;}time_t t=(time_t)s->timestamp_epoch_s;struct tm tm;if(!gmtime_r(&t,&tm)){strncpy(out,"null",cap);return;}snprintf(out,cap,"\"%04d-%02d-%02dT%02d:%02d:%02dZ\"",tm.tm_year+1900,tm.tm_mon+1,tm.tm_mday,tm.tm_hour,tm.tm_min,tm.tm_sec);}
static esp_err_t telemetry(httpd_req_t*r){
 solar_sample_t s;solar_energy_t e; xSemaphoreTake(g_state_mutex,portMAX_DELAY);s=g_latest;e=g_energy;xSemaphoreGive(g_state_mutex);
 char stamp[32];timestamp_json(&s,stamp,sizeof stamp);
 if(!s.valid){
   char invalid[750];int m=snprintf(invalid,sizeof invalid,"{\"source\":\"%s\",\"valid\":false,\"time_valid\":%s,\"timestamp_utc\":%s,\"sequence\":%llu,\"monotonic_us\":%llu,\"uptime_s\":%.1f,\"pv\":{\"voltage_v\":null,\"current_a\":null,\"power_w\":null},\"battery\":{\"voltage_v\":null,\"current_a\":null,\"power_w\":null},\"temperature\":{\"panel_c\":null,\"ambient_c\":null},\"energy\":{\"generated_wh\":%.5f,\"charged_wh\":%.5f,\"discharged_wh\":%.5f},\"load\":{\"state\":\"unavailable\",\"power_w\":null},\"sensors\":{\"ina219_panel\":%s,\"ina219_battery\":%s,\"ds18b20\":%s,\"ds3231\":%s}}",s.source==SOLAR_MODE_SIMULATION?"simulation":"real",s.time_valid?"true":"false",stamp,(unsigned long long)s.sequence,(unsigned long long)s.monotonic_us,(esp_timer_get_time()-g_started_us)/1000000.0,e.generated_wh,e.charged_wh,e.discharged_wh,s.panel_sensor_valid?"true":"false",s.battery_sensor_valid?"true":"false",(s.source==SOLAR_MODE_REAL&&s.temperature_valid)?"true":"false",s.time_valid?"true":"false");
   httpd_resp_set_type(r,"application/json");return httpd_resp_send(r,invalid,m);
 }
 char panel_temp[24],ambient_temp[24];if(isfinite(s.panel_temp_c))snprintf(panel_temp,sizeof panel_temp,"%.2f",s.panel_temp_c);else strcpy(panel_temp,"null");if(isfinite(s.ambient_temp_c))snprintf(ambient_temp,sizeof ambient_temp,"%.2f",s.ambient_temp_c);else strcpy(ambient_temp,"null");
 char b[1150];int n=snprintf(b,sizeof b,"{\"source\":\"%s\",\"valid\":%s,\"time_valid\":%s,\"timestamp_utc\":%s,\"sequence\":%llu,\"monotonic_us\":%llu,\"uptime_s\":%.1f,\"pv\":{\"voltage_v\":%.3f,\"current_a\":%.3f,\"power_w\":%.3f},\"battery\":{\"voltage_v\":%.3f,\"current_a\":%.3f,\"power_w\":%.3f},\"temperature\":{\"panel_c\":%s,\"ambient_c\":%s},\"energy\":{\"generated_wh\":%.5f,\"charged_wh\":%.5f,\"discharged_wh\":%.5f},\"load\":{\"state\":\"unavailable\",\"power_w\":null},\"sensors\":{\"ina219_panel\":%s,\"ina219_battery\":%s,\"ds18b20\":%s,\"ds3231\":%s}}",
 s.source==SOLAR_MODE_SIMULATION?"simulation":"real",s.valid?"true":"false",s.time_valid?"true":"false",stamp,(unsigned long long)s.sequence,(unsigned long long)s.monotonic_us,(esp_timer_get_time()-g_started_us)/1000000.0,s.pv_voltage_v,s.pv_current_a,s.pv_power_w,s.battery_voltage_v,s.battery_current_a,s.battery_power_w,panel_temp,ambient_temp,e.generated_wh,e.charged_wh,e.discharged_wh,s.panel_sensor_valid?"true":"false",s.battery_sensor_valid?"true":"false",(s.source==SOLAR_MODE_REAL&&s.temperature_valid)?"true":"false",s.time_valid?"true":"false");
 httpd_resp_set_type(r,"application/json");return httpd_resp_send(r,b,n);
}
static esp_err_t status(httpd_req_t*r){char b[400];snprintf(b,sizeof b,"{\"firmware\":\"0.1.0\",\"idf\":\"ESP-IDF 6.1\",\"mode\":\"%s\",\"wifi\":\"AP\",\"mqtt\":\"configured\",\"fs\":\"LittleFS\",\"heap_free\":%lu,\"heap_min\":%lu}",acquisition_get_mode()==SOLAR_MODE_SIMULATION?"simulation":"real",(unsigned long)esp_get_free_heap_size(),(unsigned long)esp_get_minimum_free_heap_size());httpd_resp_set_type(r,"application/json");return httpd_resp_sendstr(r,b);}
static esp_err_t simulation(httpd_req_t*r){char body[1024];int len=r->content_len;if(len<=0||len>=sizeof body)return httpd_resp_send_err(r,HTTPD_400_BAD_REQUEST,"invalid body size");int got=httpd_req_recv(r,body,len);if(got!=len)return httpd_resp_send_err(r,HTTPD_400_BAD_REQUEST,"incomplete body");body[len]=0;cJSON*j=cJSON_Parse(body);if(!j)return httpd_resp_send_err(r,HTTPD_400_BAD_REQUEST,"invalid JSON");
 solar_sim_config_t c;acquisition_get_sim_config(&c);cJSON*x;
 if((x=cJSON_GetObjectItem(j,"irradiance_w_m2"))&&cJSON_IsNumber(x))c.irradiance_w_m2=x->valuedouble;
 if((x=cJSON_GetObjectItem(j,"ambient_c"))&&cJSON_IsNumber(x))c.ambient_c=x->valuedouble;
 if((x=cJSON_GetObjectItem(j,"load_w"))&&cJSON_IsNumber(x))c.load_w=x->valuedouble;
 if((x=cJSON_GetObjectItem(j,"battery_soc"))&&cJSON_IsNumber(x))c.battery_soc=x->valuedouble;
 if((x=cJSON_GetObjectItem(j,"shade"))&&cJSON_IsBool(x))c.shade=cJSON_IsTrue(x);
 if((x=cJSON_GetObjectItem(j,"sensor_fault"))&&cJSON_IsBool(x))c.sensor_fault=cJSON_IsTrue(x);
 esp_err_t e=acquisition_set_sim_config(&c);cJSON_Delete(j);if(e!=ESP_OK)return httpd_resp_send_err(r,HTTPD_400_BAD_REQUEST,"out of range");httpd_resp_set_status(r,"204 No Content");return httpd_resp_sendstr(r,"");}
static esp_err_t mode_put(httpd_req_t*r){char b[100];int n=r->content_len;if(n<=0||n>=sizeof b)return httpd_resp_send_err(r,400,"bad body");if(httpd_req_recv(r,b,n)!=n)return httpd_resp_send_err(r,400,"incomplete");b[n]=0;if(strstr(b,"simulation"))acquisition_set_mode(SOLAR_MODE_SIMULATION);else if(strstr(b,"real"))acquisition_set_mode(SOLAR_MODE_REAL);else return httpd_resp_send_err(r,400,"mode must be real or simulation");httpd_resp_set_status(r,"204 No Content");return httpd_resp_sendstr(r,"");}
static esp_err_t history(httpd_req_t*r){char *b=malloc(12000);if(!b)return httpd_resp_send_err(r,500,"out of memory");size_t n=0;const char *source=acquisition_get_mode()==SOLAR_MODE_SIMULATION?"simulation":"real";esp_err_t e=storage_read_csv(source,b,12000,&n);if(e!=ESP_OK&&e!=ESP_ERR_NO_MEM){free(b);return httpd_resp_send_err(r,404,"history unavailable");}httpd_resp_set_type(r,"text/csv");httpd_resp_set_hdr(r,"Content-Disposition",source[0]=='s'?"attachment; filename=telemetry_simulation.csv":"attachment; filename=telemetry_real.csv");esp_err_t out=httpd_resp_send(r,b,n);free(b);return out;}
esp_err_t web_server_start(void){httpd_config_t c=HTTPD_DEFAULT_CONFIG();c.max_uri_handlers=12;c.stack_size=8192;httpd_handle_t s=NULL;ESP_ERROR_CHECK(httpd_start(&s,&c));
 httpd_uri_t uris[]={{.uri="/",.method=HTTP_GET,.handler=root},{.uri="/app.js",.method=HTTP_GET,.handler=js},{.uri="/style.css",.method=HTTP_GET,.handler=css},{.uri="/api/v1/telemetry",.method=HTTP_GET,.handler=telemetry},{.uri="/api/v1/status",.method=HTTP_GET,.handler=status},{.uri="/api/v1/simulation",.method=HTTP_PUT,.handler=simulation},{.uri="/api/v1/mode",.method=HTTP_PUT,.handler=mode_put},{.uri="/api/v1/export",.method=HTTP_GET,.handler=history}};
 for(size_t i=0;i<sizeof uris/sizeof uris[0];i++) {
   ESP_ERROR_CHECK(httpd_register_uri_handler(s,&uris[i]));
 }
 ESP_LOGI(TAG,"dashboard on http://192.168.4.1/");
 return ESP_OK;
}
