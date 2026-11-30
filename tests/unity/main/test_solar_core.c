#include "unity.h"
#include "solar_core.h"
#include <math.h>

TEST_CASE("potencia e calibração linear", "[solar_core]") {
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 24.0f, solar_power(12.0f, 2.0f));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 13.0f, solar_calibrate(10.0f, (solar_calibration_t){1.2f, 1.0f}));
    TEST_ASSERT_TRUE(isnan(solar_power(NAN, 2.0f)));
}

TEST_CASE("média móvel inicializa com amostras realmente observadas", "[solar_core]") {
    solar_moving_average_t f; float out;
    TEST_ASSERT_TRUE(solar_filter_init(&f, 3));
    TEST_ASSERT_TRUE(solar_filter_push(&f, 1.0f, true, &out)); TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f, out);
    TEST_ASSERT_TRUE(solar_filter_push(&f, 2.0f, true, &out)); TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.5f, out);
    TEST_ASSERT_FALSE(solar_filter_push(&f, 100.0f, false, &out));
    TEST_ASSERT_TRUE(solar_filter_push(&f, 3.0f, true, &out)); TEST_ASSERT_FLOAT_WITHIN(0.001f, 2.0f, out);
    TEST_ASSERT_FALSE(solar_filter_init(&f, SOLAR_FILTER_MAX + 1));
}

TEST_CASE("energia trapezoidal respeita intervalo monotônico irregular", "[solar_core]") {
    solar_energy_t e; solar_energy_reset(&e);
    solar_energy_integrate(&e, 1.0f, 2.0f, 1000000, true);
    solar_energy_integrate(&e, 3.0f, -2.0f, 1500000, true);
    TEST_ASSERT_DOUBLE_WITHIN(1e-8, 1.0 / 3600.0, e.generated_wh);
    TEST_ASSERT_DOUBLE_WITHIN(1e-8, 0.5 / 3600.0, e.charged_wh);
    TEST_ASSERT_DOUBLE_WITHIN(1e-8, 0.5 / 3600.0, e.discharged_wh);
}

TEST_CASE("intervalo com amostra inválida não é integrado", "[solar_core]") {
    solar_energy_t e; solar_energy_reset(&e);
    solar_energy_integrate(&e, 10.0f, 2.0f, 1000000, true);
    solar_energy_integrate(&e, 10.0f, 2.0f, 2000000, false);
    solar_energy_integrate(&e, 20.0f, 4.0f, 3000000, true);
    TEST_ASSERT_DOUBLE_WITHIN(1e-12, 0.0, e.generated_wh);
    solar_energy_integrate(&e, 20.0f, 4.0f, 4000000, true);
    TEST_ASSERT_DOUBLE_WITHIN(1e-8, 20.0 / 3600.0, e.generated_wh);
}

void app_main(void) { unity_run_menu(); }
