#include <stdio.h>
#include "../src/tank_math.h"

static void print_reading(const TankReading *r) {
    printf("\n"
           "  Tensiuni (V)     : jos=%.2f V | sus=%.2f V | temp=%.2f V\n"
           "  Range senzor jos : 0.0000 - %.4f bar\n"
           "  Presiune jos     : %.4f bar\n"
           "  Presiune sus     : %.4f bar\n"
           "  Presiune hidro   : %.4f bar\n"
           "  Temperatura      : %.2f C\n"
           "  Densitate        : %.4f kg/L\n"
           "  Inaltime lichid  : %.2f cm (max 300.00 cm)\n"
           "  Volum calculat   : %.2f L (max %.2f L)\n"
           "  Volum referinta  : %.2f L\n"
           "  Eroare volum     : %+.2f L\n",
           r->v_bot,
           r->v_top,
           r->v_temp,
           r->p_bot_max_calc_bar,
           r->p_bot_bar,
           r->p_top_bar,
           r->dp_hydro_bar,
           r->temp_c,
           r->density_kg_l,
           r->height_cm,
           r->volume_l,
           r->max_volume_l,
           r->ref_volume_l,
           r->error_l);

    if (r->status == TANK_STATUS_INVALID_PRESSURE) {
        printf("  ATENTIE          : Presiunea de jos (%.4f bar) este mai mica decat presiunea de sus (%.4f bar)!\n",
               r->p_bot_bar, r->p_top_bar);
    } else if (r->status == TANK_STATUS_SENSOR_OUT_OF_RANGE) {
        printf("  ATENTIE          : Cel putin o tensiune este in afara intervalului 0-10 V!\n");
    }
    printf("\n");
}

int main(void) {
    TankConfig cfg = tank_default_config();

    TankInputs in = {
        .v_bot = 4.50,
        .v_top = 3.00,
        .v_temp = 7.00,
        .octane = FUEL_OCTANE_95,
        .ref_volume_l = 30000.0
    };

    TankReading r = tank_evaluate(&cfg, &in);
    print_reading(&r);
    return 0;
}
