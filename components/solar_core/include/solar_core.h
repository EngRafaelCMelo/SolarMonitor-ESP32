#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define SOLAR_FILTER_MAX 32
typedef enum { SOLAR_MODE_REAL = 0, SOLAR_MODE_SIMULATION = 1 } solar_mode_t;
typedef struct {
    float pv_voltage_v, pv_current_a, pv_power_w;
    float battery_voltage_v, battery_current_a, battery_power_w;
    float panel_temp_c, ambient_temp_c;
    float generated_wh, charged_wh, discharged_wh;
    uint64_t monotonic_us, sequence;
    int64_t timestamp_epoch_s;
    bool valid, time_valid, panel_sensor_valid, battery_sensor_valid, temperature_valid;
    solar_mode_t source;
} solar_sample_t;
typedef struct { float gain, offset; } solar_calibration_t;
typedef struct {
    float values[SOLAR_FILTER_MAX];
    size_t capacity, count, next;
    double sum;
} solar_moving_average_t;
typedef struct {
    double generated_wh, charged_wh, discharged_wh;
    float previous_generation_w, previous_battery_w;
    uint64_t previous_us;
    bool have_previous;
} solar_energy_t;

float solar_calibrate(float raw, solar_calibration_t calibration);
bool solar_filter_init(solar_moving_average_t *filter, size_t window);
bool solar_filter_push(solar_moving_average_t *filter, float value, bool valid, float *filtered);
void solar_energy_reset(solar_energy_t *energy);
void solar_energy_integrate(solar_energy_t *energy, float generation_w, float battery_w,
                            uint64_t monotonic_us, bool valid);
float solar_power(float voltage_v, float current_a);
