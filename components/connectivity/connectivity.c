#include "connectivity.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "mqtt_client.h"
#include "nvs.h"
#include <string.h>
static const char *TAG="connectivity";
static esp_mqtt_client_handle_t mqtt;
static void event(void *arg,esp_event_base_t base,int32_t id,void *data){
 if(base==WIFI_EVENT&&id==WIFI_EVENT_STA_DISCONNECTED){ESP_LOGW(TAG,"Wi-Fi disconnected; retrying");esp_wifi_connect();}
 if(base==WIFI_EVENT&&id==WIFI_EVENT_AP_START)ESP_LOGI(TAG,"Setup AP SolarMonitor-ESP32 started");
}
static void mqtt_event(void *arg,esp_event_base_t base,int32_t id,void *data){
 esp_mqtt_event_handle_t e=data; if(e->event_id==MQTT_EVENT_CONNECTED){ESP_LOGI(TAG,"MQTT connected");esp_mqtt_client_publish(mqtt,"solar/solarmonitor/status","{\"online\":true}",0,1,true);} else if(e->event_id==MQTT_EVENT_DISCONNECTED)ESP_LOGW(TAG,"MQTT offline");
}
esp_err_t connectivity_start(void){
 ESP_ERROR_CHECK(esp_netif_init()); ESP_ERROR_CHECK(esp_event_loop_create_default()); esp_netif_create_default_wifi_ap(); esp_netif_create_default_wifi_sta();
 wifi_init_config_t init=WIFI_INIT_CONFIG_DEFAULT(); ESP_ERROR_CHECK(esp_wifi_init(&init));
 ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT,ESP_EVENT_ANY_ID,event,NULL));
 wifi_config_t ap={.ap={.ssid="SolarMonitor-ESP32",.ssid_len=18,.channel=1,.max_connection=4,.authmode=WIFI_AUTH_WPA2_PSK,.password="SolarSetup-2026"}};
 nvs_handle_t h;char ssid[33]={0},pass[65]={0};bool station=false;
 if(nvs_open("wifi",NVS_READONLY,&h)==ESP_OK){size_t a=sizeof ssid,b=sizeof pass;if(nvs_get_str(h,"ssid",ssid,&a)==ESP_OK&&nvs_get_str(h,"pass",pass,&b)==ESP_OK&&ssid[0])station=true;nvs_close(h);}
 wifi_mode_t mode=station?WIFI_MODE_APSTA:WIFI_MODE_AP; ESP_ERROR_CHECK(esp_wifi_set_mode(mode)); ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP,&ap));
 if(station){wifi_config_t sta={0};strncpy((char*)sta.sta.ssid,ssid,sizeof sta.sta.ssid-1);strncpy((char*)sta.sta.password,pass,sizeof sta.sta.password-1);ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA,&sta));}
 ESP_ERROR_CHECK(esp_wifi_start());if(station)esp_wifi_connect();
 esp_mqtt_client_config_t cfg={.broker.address.uri="mqtt://192.168.4.2:1883",.credentials.client_id="solarmonitor-esp32",.session.last_will.topic="solar/solarmonitor/status",.session.last_will.msg="{\"online\":false}",.session.last_will.qos=1,.session.last_will.retain=true};
 mqtt=esp_mqtt_client_init(&cfg);if(mqtt){esp_mqtt_client_register_event(mqtt,ESP_EVENT_ANY_ID,mqtt_event,NULL);esp_mqtt_client_start(mqtt);}return ESP_OK;
}
