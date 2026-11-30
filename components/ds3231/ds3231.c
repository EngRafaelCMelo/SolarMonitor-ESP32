#include "ds3231.h"
#include <string.h>

#define RTC_REG_TIME 0x00
#define RTC_REG_STATUS 0x0F
static uint8_t bcd_to_bin(uint8_t b){return (uint8_t)((b>>4)*10+(b&15));}
static uint8_t bin_to_bcd(uint8_t n){return (uint8_t)(((n/10)<<4)|(n%10));}
static esp_err_t read_regs(ds3231_t*r,uint8_t reg,uint8_t*b,size_t n){return i2c_master_transmit_receive(r->handle,&reg,1,b,n,100);}
static esp_err_t write_regs(ds3231_t*r,uint8_t reg,const uint8_t*b,size_t n){uint8_t packet[8];if(n>sizeof(packet)-1)return ESP_ERR_INVALID_SIZE;packet[0]=reg;memcpy(packet+1,b,n);return i2c_master_transmit(r->handle,packet,n+1,100);}
static bool leap(int y){return y%4==0&&(y%100!=0||y%400==0);}
static int month_days(int y,int m){static const uint8_t days[]={31,28,31,30,31,30,31,31,30,31,30,31};return m==2?days[m-1]+leap(y):days[m-1];}
static bool valid_dt(const ds3231_datetime_t*d){return d&&d->year>=2000&&d->year<=2099&&d->month>=1&&d->month<=12&&d->day>=1&&d->day<=month_days(d->year,d->month)&&d->weekday>=1&&d->weekday<=7&&d->hour>=0&&d->hour<=23&&d->minute>=0&&d->minute<=59&&d->second>=0&&d->second<=59;}
esp_err_t ds3231_init(ds3231_t*r,i2c_master_bus_handle_t bus,uint8_t address){if(!r||!bus)return ESP_ERR_INVALID_ARG;memset(r,0,sizeof(*r));i2c_device_config_t c={.dev_addr_length=I2C_ADDR_BIT_LEN_7,.device_address=address,.scl_speed_hz=100000};return i2c_master_bus_add_device(bus,&c,&r->handle);}
esp_err_t ds3231_read_utc(ds3231_t*r,ds3231_datetime_t*d,bool*valid){
 if(!r||!d||!valid) return ESP_ERR_INVALID_ARG;
 uint8_t b[7],status;
 esp_err_t e=read_regs(r,RTC_REG_TIME,b,sizeof b);if(e!=ESP_OK)return e;if((e=read_regs(r,RTC_REG_STATUS,&status,1))!=ESP_OK)return e;
 int hour;if(b[2]&0x40){hour=bcd_to_bin(b[2]&0x1F)%12;if(b[2]&0x20)hour+=12;}else hour=bcd_to_bin(b[2]&0x3F);
 *d=(ds3231_datetime_t){.second=bcd_to_bin(b[0]&0x7F),.minute=bcd_to_bin(b[1]&0x7F),.hour=hour,.weekday=bcd_to_bin(b[3]&7),.day=bcd_to_bin(b[4]&0x3F),.month=bcd_to_bin(b[5]&0x1F),.year=2000+bcd_to_bin(b[6])};
 *valid=!(status&0x80)&&valid_dt(d);return ESP_OK;
}
esp_err_t ds3231_set_utc(ds3231_t*r,const ds3231_datetime_t*d){if(!r||!valid_dt(d))return ESP_ERR_INVALID_ARG;uint8_t b[7]={bin_to_bcd(d->second),bin_to_bcd(d->minute),bin_to_bcd(d->hour),bin_to_bcd(d->weekday),bin_to_bcd(d->day),bin_to_bcd(d->month),bin_to_bcd((uint8_t)(d->year-2000))};esp_err_t e=write_regs(r,RTC_REG_TIME,b,sizeof b);if(e!=ESP_OK)return e;uint8_t status;if((e=read_regs(r,RTC_REG_STATUS,&status,1))!=ESP_OK)return e;status&=0x7F;return write_regs(r,RTC_REG_STATUS,&status,1);}
