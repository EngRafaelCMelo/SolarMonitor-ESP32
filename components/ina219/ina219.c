#include "ina219.h"
#include <math.h>
#include <string.h>
#define REG_CONFIG 0x00
#define REG_SHUNT 0x01
#define REG_BUS 0x02
#define REG_POWER 0x03
#define REG_CURRENT 0x04
#define REG_CAL 0x05
static esp_err_t wr16(ina219_t *d, uint8_t reg, uint16_t val) {
    uint8_t b[3] = {reg, (uint8_t)(val >> 8), (uint8_t)val}; return i2c_master_transmit(d->handle, b, sizeof b, 50);
}
static esp_err_t rd16(ina219_t *d, uint8_t reg, uint16_t *out) {
    uint8_t b[2]; esp_err_t e = i2c_master_transmit_receive(d->handle, &reg, 1, b, 2, 50);
    if (e == ESP_OK) *out = ((uint16_t)b[0] << 8) | b[1];
    return e;
}
esp_err_t ina219_init(ina219_t *d, i2c_master_bus_handle_t bus, uint8_t addr, float shunt, float max_a) {
    if (!d || !bus || shunt <= 0 || max_a <= 0) return ESP_ERR_INVALID_ARG;
    memset(d, 0, sizeof(*d)); d->shunt_ohms = shunt;
    i2c_device_config_t cfg = {.dev_addr_length=I2C_ADDR_BIT_LEN_7, .device_address=addr, .scl_speed_hz=400000};
    esp_err_t e = i2c_master_bus_add_device(bus, &cfg, &d->handle); if (e != ESP_OK) return e;
    d->current_lsb_a = max_a / 32768.0f;
    uint16_t cal = (uint16_t)(0.04096f / (d->current_lsb_a * shunt));
    if ((e = wr16(d, REG_CONFIG, 0x399F)) != ESP_OK) return e; /* 32 V, gain 8, 12 bit, continuous */
    return wr16(d, REG_CAL, cal);
}
esp_err_t ina219_read(ina219_t *d, float *bus_v, float *shunt_mv, float *current_a, float *power_w) {
    if (!d || !bus_v || !shunt_mv || !current_a || !power_w) return ESP_ERR_INVALID_ARG;
    uint16_t raw; esp_err_t e;
    if ((e=rd16(d, REG_BUS, &raw)) != ESP_OK) return e;
    *bus_v = (raw >> 3) * 0.004f;
    if ((e=rd16(d, REG_SHUNT, &raw)) != ESP_OK) return e;
    *shunt_mv = (int16_t)raw * 0.01f;
    if ((e=rd16(d, REG_CURRENT, &raw)) != ESP_OK) return e;
    *current_a = (int16_t)raw * d->current_lsb_a;
    if ((e=rd16(d, REG_POWER, &raw)) != ESP_OK) return e;
    *power_w = raw * (20.0f * d->current_lsb_a); return ESP_OK;
}
