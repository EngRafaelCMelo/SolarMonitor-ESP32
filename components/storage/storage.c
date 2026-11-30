#include "storage.h"
#include "esp_littlefs.h"
#include "esp_log.h"
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
static const char *TAG="storage";
static const char *CSV_SIM="/littlefs/data/simulation/telemetry.csv";
static const char *CSV_REAL="/littlefs/data/real/telemetry.csv";
static const char *HEADER="sequence,monotonic_us,source,valid,pv_voltage_v,pv_current_a,pv_power_w,battery_voltage_v,battery_current_a,battery_power_w,panel_temp_c,ambient_temp_c\n";
esp_err_t storage_init(void){
 esp_vfs_littlefs_conf_t conf={.base_path="/littlefs",.partition_label="storage",.format_if_mount_failed=false,.dont_mount=false};
 esp_err_t e=esp_vfs_littlefs_register(&conf); if(e!=ESP_OK){ESP_LOGE(TAG,"LittleFS mount failed (%s); preserving partition",esp_err_to_name(e));return e;}
 mkdir("/littlefs/data",0775);mkdir("/littlefs/data/simulation",0775);mkdir("/littlefs/data/real",0775);
 const char *paths[]={CSV_SIM,CSV_REAL};
 for(size_t i=0;i<2;i++){FILE *f=fopen(paths[i],"r");if(!f){f=fopen(paths[i],"w");if(!f)return ESP_FAIL;fputs(HEADER,f);}fclose(f);}
 return ESP_OK;
}
esp_err_t storage_append(const solar_sample_t *s){
 if(!s) return ESP_ERR_INVALID_ARG;
 FILE *f=fopen(s->source==SOLAR_MODE_SIMULATION?CSV_SIM:CSV_REAL,"a");
 if(!f) return ESP_FAIL;
 int n=fprintf(f,"%llu,%llu,%s,%u,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.2f,%.2f\n",(unsigned long long)s->sequence,(unsigned long long)s->monotonic_us,s->source==SOLAR_MODE_SIMULATION?"simulation":"real",s->valid,s->pv_voltage_v,s->pv_current_a,s->pv_power_w,s->battery_voltage_v,s->battery_current_a,s->battery_power_w,s->panel_temp_c,s->ambient_temp_c);
 bool failed=n<0||fclose(f)!=0; return failed?ESP_FAIL:ESP_OK;
}
esp_err_t storage_read_csv(const char *source,char *b,size_t cap,size_t *written){ if(!b||!cap||!written||!source)return ESP_ERR_INVALID_ARG;const char *path=!strcmp(source,"simulation")?CSV_SIM:!strcmp(source,"real")?CSV_REAL:NULL;if(!path)return ESP_ERR_INVALID_ARG;FILE *f=fopen(path,"r");if(!f)return ESP_FAIL;*written=fread(b,1,cap-1,f);b[*written]=0;bool eof=feof(f);fclose(f);return eof?ESP_OK:ESP_ERR_NO_MEM; }
