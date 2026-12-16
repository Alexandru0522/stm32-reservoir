#include "tank_math.h"
#include <stddef.h>
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define FUEL_REF_TEMP_C    15.0
#define GRAVITY_M_S2       9.80665
#define PA_PER_BAR         100000.0
#define KG_M3_PER_KG_L     1000.0
#define CM3_PER_LITER      1000.0
#define MIN_FUEL_DENSITY   0.50

double tank_clamp(double x, double lo, double hi) {
    if (x < lo) {
        return lo;
    }
    if (x > hi) {
        return hi;
    }
    return x;
}

double tank_voltage_to_linear(double voltage_v, double out_min, double out_max) {
    double v = tank_clamp(voltage_v, 0.0, 10.0);
    return out_min + (v / 10.0) * (out_max - out_min);
}

static double base_density_by_octane(FuelOctane octane) {
    switch (octane) {
        case FUEL_OCTANE_95:
            return 0.745;
        case FUEL_OCTANE_98:
            return 0.752;
        case FUEL_OCTANE_100:
            return 0.758;
        default:
            return 0.750;
    }
}

double tank_fuel_density_kg_l(FuelOctane octane, double temp_c, double alpha_per_c) {
    double rho0 = base_density_by_octane(octane);
    double denom = 1.0 + alpha_per_c * (temp_c - FUEL_REF_TEMP_C);
    if (denom <= 0.1) {
        return MIN_FUEL_DENSITY;
    }
    double rho = rho0 / denom;
    return (rho > MIN_FUEL_DENSITY) ? rho : MIN_FUEL_DENSITY;
}

double tank_calc_bot_sensor_max_bar(const TankConfig *cfg) {
    if (cfg == NULL || cfg->radius_cm <= 0.0) {
        return 0.0;
    }
    if (cfg->p_bot_max_bar > 0.0) {
        return cfg->p_bot_max_bar;
    }
    double max_density_kg_l = tank_fuel_density_kg_l(FUEL_OCTANE_100, cfg->temp_min_c, cfg->thermal_coeff_per_c);
    double max_height_m = (2.0 * cfg->radius_cm) / 100.0;
    double max_hydro_bar = (max_density_kg_l * KG_M3_PER_KG_L * GRAVITY_M_S2 * max_height_m) / PA_PER_BAR;
    return max_hydro_bar + cfg->p_top_max_bar;
}

double tank_height_from_dp_bar(double dp_bar, double density_kg_l) {
    if (dp_bar <= 0.0 || density_kg_l <= 0.0) {
        return 0.0;
    }
    double dp_pa = dp_bar * PA_PER_BAR;
    double rho_kg_m3 = density_kg_l * KG_M3_PER_KG_L;
    double h_m = dp_pa / (rho_kg_m3 * GRAVITY_M_S2);
    return h_m * 100.0;
}

double tank_cap_half_volume_cm3(double radius_cm, double cap_depth_cm, double height_cm) {
    double diam_cm = 2.0 * radius_cm;
    if (radius_cm <= 0.0 || cap_depth_cm <= 0.0 || height_cm <= 0.0) {
        return 0.0;
    }
    double h = tank_clamp(height_cm, 0.0, diam_cm);
    double factor = (3.0 * radius_cm - h) / (3.0 * radius_cm * radius_cm);
    return M_PI * cap_depth_cm * h * h * factor;
}

double tank_volume_l(const TankConfig *cfg, double height_cm) {
    if (cfg == NULL || cfg->radius_cm <= 0.0) {
        return 0.0;
    }
    double r = cfg->radius_cm;
    double diam_cm = 2.0 * r;
    double h = tank_clamp(height_cm, 0.0, diam_cm);
    if (h <= 0.0) {
        return 0.0;
    }

    double cyl_vol_cm3 = 0.0;
    if (cfg->cyl_length_cm > 0.0) {
        if (h >= diam_cm) {
            cyl_vol_cm3 = M_PI * r * r * cfg->cyl_length_cm;
        } else {
            double cos_theta = tank_clamp((r - h) / r, -1.0, 1.0);
            double theta = 2.0 * acos(cos_theta);
            double seg_area_cm2 = 0.5 * r * r * (theta - sin(theta));
            cyl_vol_cm3 = seg_area_cm2 * cfg->cyl_length_cm;
        }
    }

    double caps_vol_cm3 = 2.0 * tank_cap_half_volume_cm3(r, cfg->cap_depth_cm, h);
    return (cyl_vol_cm3 + caps_vol_cm3) / CM3_PER_LITER;
}

TankReading tank_evaluate(const TankConfig *cfg, const TankInputs *in) {
    TankReading out = {0};
    if (cfg == NULL || in == NULL) {
        out.status = TANK_STATUS_INVALID_ARG;
        return out;
    }

    bool out_of_range = (in->v_bot < 0.0 || in->v_bot > 10.0) ||
                        (in->v_top < 0.0 || in->v_top > 10.0) ||
                        (in->v_temp < 0.0 || in->v_temp > 10.0);

    out.v_bot = tank_clamp(in->v_bot, 0.0, 10.0);
    out.v_top = tank_clamp(in->v_top, 0.0, 10.0);
    out.v_temp = tank_clamp(in->v_temp, 0.0, 10.0);

    double p_bot_max = tank_calc_bot_sensor_max_bar(cfg);
    double p_bot = tank_voltage_to_linear(out.v_bot, cfg->p_bot_min_bar, p_bot_max);
    double p_top = tank_voltage_to_linear(out.v_top, cfg->p_top_min_bar, cfg->p_top_max_bar);
    double temp_c = tank_voltage_to_linear(out.v_temp, cfg->temp_min_c, cfg->temp_max_c);
    double density = tank_fuel_density_kg_l(in->octane, temp_c, cfg->thermal_coeff_per_c);
    double max_vol_l = tank_volume_l(cfg, 2.0 * cfg->radius_cm);

    out.p_bot_max_calc_bar = p_bot_max;
    out.p_bot_bar = p_bot;
    out.p_top_bar = p_top;
    out.temp_c = temp_c;
    out.density_kg_l = density;
    out.max_volume_l = max_vol_l;
    out.ref_volume_l = in->ref_volume_l;

    if (out_of_range) {
        out.status = TANK_STATUS_SENSOR_OUT_OF_RANGE;
        out.error_l = -in->ref_volume_l;
        return out;
    }

    if (p_bot < p_top) {
        out.status = TANK_STATUS_INVALID_PRESSURE;
        out.error_l = -in->ref_volume_l;
        return out;
    }

    out.status = TANK_STATUS_OK;
    double dp_bar = p_bot - p_top;
    double h_cm = tank_clamp(tank_height_from_dp_bar(dp_bar, density), 0.0, 2.0 * cfg->radius_cm);
    double vol_l = tank_volume_l(cfg, h_cm);

    out.dp_hydro_bar = dp_bar;
    out.height_cm = h_cm;
    out.volume_l = vol_l;
    out.error_l = vol_l - in->ref_volume_l;
    return out;
}
