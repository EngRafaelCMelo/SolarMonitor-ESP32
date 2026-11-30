#include "solar_core.h"
#include <math.h>
#include <string.h>

float solar_calibrate(float raw, solar_calibration_t c) {
    return isfinite(raw) && isfinite(c.gain) && isfinite(c.offset) ? c.gain * raw + c.offset : NAN;
}
bool solar_filter_init(solar_moving_average_t *f, size_t window) {
    if (!f || window < 1 || window > SOLAR_FILTER_MAX) return false;
    memset(f, 0, sizeof(*f)); f->capacity = window; return true;
}
bool solar_filter_push(solar_moving_average_t *f, float value, bool valid, float *out) {
    if (!f || !out || !f->capacity || !valid || !isfinite(value)) return false;
    if (f->count == f->capacity) f->sum -= f->values[f->next]; else f->count++;
    f->values[f->next] = value; f->sum += value; f->next = (f->next + 1) % f->capacity;
    *out = (float)(f->sum / f->count); return true;
}
void solar_energy_reset(solar_energy_t *e) { if (e) memset(e, 0, sizeof(*e)); }
void solar_energy_integrate(solar_energy_t *e, float gen, float batt, uint64_t now, bool valid) {
    if (!e || !valid || !isfinite(gen) || !isfinite(batt)) { if (e) e->have_previous = false; return; }
    if (e->have_previous && now > e->previous_us) {
        const double hours = (double)(now - e->previous_us) / 3600000000.0;
        e->generated_wh += ((double)e->previous_generation_w + gen) * 0.5 * hours;
        const double prev_charge = fmax(0.0, e->previous_battery_w), charge = fmax(0.0, batt);
        const double prev_discharge = fmax(0.0, -e->previous_battery_w), discharge = fmax(0.0, -batt);
        e->charged_wh += (prev_charge + charge) * 0.5 * hours;
        e->discharged_wh += (prev_discharge + discharge) * 0.5 * hours;
    }
    e->previous_generation_w = gen; e->previous_battery_w = batt; e->previous_us = now; e->have_previous = true;
}
float solar_power(float v, float i) { return isfinite(v) && isfinite(i) ? v * i : NAN; }
