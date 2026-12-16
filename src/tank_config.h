#ifndef TANK_CONFIG_H
#define TANK_CONFIG_H

#include <stdint.h>

typedef enum {
    FUEL_OCTANE_95 = 95,
    FUEL_OCTANE_98 = 98,
    FUEL_OCTANE_100 = 100
} FuelOctane;

typedef struct {
    double radius_cm;
    double cyl_length_cm;
    double cap_depth_cm;
    double thermal_coeff_per_c;
    double p_top_min_bar;
    double p_top_max_bar;
    double p_bot_min_bar;
    double p_bot_max_bar;
    double temp_min_c;
    double temp_max_c;
} TankConfig;

typedef struct {
    double v_bot;
    double v_top;
    double v_temp;
    FuelOctane octane;
    double ref_volume_l;
} TankInputs;

typedef struct {
    uint16_t adc_max;
    double vref_pin_v;
    double divider_gain_bot;
    double divider_gain_top;
    double divider_gain_temp;
    double filter_alpha;
    uint32_t sample_period_ms;
} Stm32HwConfig;

static inline TankConfig tank_default_config(void) {
    TankConfig cfg = {
        .radius_cm = 150.0,
        .cyl_length_cm = 800.0,
        .cap_depth_cm = 75.0,
        .thermal_coeff_per_c = 0.00095,
        .p_top_min_bar = 0.0,
        .p_top_max_bar = 0.1,
        .p_bot_min_bar = 0.0,
        .p_bot_max_bar = 0.0,
        .temp_min_c = -20.0,
        .temp_max_c = 50.0
    };
    return cfg;
}

static inline TankInputs tank_default_inputs(void) {
    TankInputs in = {
        .v_bot = 4.50,
        .v_top = 3.00,
        .v_temp = 5.00,
        .octane = FUEL_OCTANE_95,
        .ref_volume_l = 30000.0
    };
    return in;
}

static inline Stm32HwConfig stm32_default_hw_config(void) {
    Stm32HwConfig hw = {
        .adc_max = 4095U,
        .vref_pin_v = 3.3,
        .divider_gain_bot = 0.3,
        .divider_gain_top = 0.3,
        .divider_gain_temp = 0.3,
        .filter_alpha = 0.25,
        .sample_period_ms = 1000U
    };
    return hw;
}

#endif
