#ifndef TANK_MATH_H
#define TANK_MATH_H

#include <stdbool.h>
#include "tank_config.h"

typedef enum {
    TANK_STATUS_OK = 0,
    TANK_STATUS_INVALID_ARG = 1,
    TANK_STATUS_SENSOR_OUT_OF_RANGE = 2,
    TANK_STATUS_INVALID_PRESSURE = 3
} TankStatus;

typedef struct {
    TankStatus status;
    double v_bot;
    double v_top;
    double v_temp;
    double p_bot_max_calc_bar;
    double p_bot_bar;
    double p_top_bar;
    double dp_hydro_bar;
    double temp_c;
    double density_kg_l;
    double height_cm;
    double max_volume_l;
    double volume_l;
    double ref_volume_l;
    double error_l;
} TankReading;

double tank_clamp(double x, double lo, double hi);
double tank_voltage_to_linear(double voltage_v, double out_min, double out_max);
double tank_fuel_density_kg_l(FuelOctane octane, double temp_c, double alpha_per_c);
double tank_calc_bot_sensor_max_bar(const TankConfig *cfg);
double tank_height_from_dp_bar(double dp_bar, double density_kg_l);
double tank_cap_half_volume_cm3(double radius_cm, double cap_depth_cm, double height_cm);
double tank_volume_l(const TankConfig *cfg, double height_cm);
TankReading tank_evaluate(const TankConfig *cfg, const TankInputs *in);

#endif
