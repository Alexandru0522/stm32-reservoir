#include <stdio.h>
#include <stdint.h>
#include "tank_math.h"

#if defined(USE_HAL_DRIVER)
#include "stm32f4xx_hal.h"
extern ADC_HandleTypeDef hadc1;
extern IWDG_HandleTypeDef hiwdg;
#endif

typedef struct {
    uint16_t raw_bot;
    uint16_t raw_top;
    uint16_t raw_temp;
} Stm32RawChannels;

typedef struct {
    bool initialized;
    double v_bot;
    double v_top;
    double v_temp;
} Stm32FilterState;

static double stm32_raw_to_sensor_0_10v(uint16_t raw, uint16_t adc_max, double vref_pin_v, double divider_gain) {
    if (adc_max == 0U || divider_gain <= 0.0) {
        return 0.0;
    }
    double v_pin = ((double)raw / (double)adc_max) * vref_pin_v;
    return v_pin / divider_gain;
}

static void stm32_apply_filter(Stm32FilterState *st, double v_bot, double v_top, double v_temp, double alpha) {
    double a = tank_clamp(alpha, 0.01, 1.0);
    if (!st->initialized) {
        st->v_bot = v_bot;
        st->v_top = v_top;
        st->v_temp = v_temp;
        st->initialized = true;
        return;
    }
    st->v_bot = a * v_bot + (1.0 - a) * st->v_bot;
    st->v_top = a * v_top + (1.0 - a) * st->v_top;
    st->v_temp = a * v_temp + (1.0 - a) * st->v_temp;
}

static void stm32_read_raw_channels(Stm32RawChannels *ch) {
#if defined(USE_HAL_DRIVER)
    HAL_ADC_Start(&hadc1);
    if (HAL_ADC_PollForConversion(&hadc1, 10U) == HAL_OK) {
        ch->raw_bot = (uint16_t)HAL_ADC_GetValue(&hadc1);
    }
    if (HAL_ADC_PollForConversion(&hadc1, 10U) == HAL_OK) {
        ch->raw_top = (uint16_t)HAL_ADC_GetValue(&hadc1);
    }
    if (HAL_ADC_PollForConversion(&hadc1, 10U) == HAL_OK) {
        ch->raw_temp = (uint16_t)HAL_ADC_GetValue(&hadc1);
    }
    HAL_ADC_Stop(&hadc1);
#else
    ch->raw_bot = 1843U;
    ch->raw_top = 1228U;
    ch->raw_temp = 2048U;
#endif
}

static void stm32_kick_watchdog(void) {
#if defined(USE_HAL_DRIVER)
    HAL_IWDG_Refresh(&hiwdg);
#endif
}

static void stm32_delay_ms(uint32_t ms) {
#if defined(USE_HAL_DRIVER)
    HAL_Delay(ms);
#else
    volatile uint32_t spins = ms * 4000U;
    while (spins > 0U) {
        spins--;
    }
#endif
}

static void stm32_send_reading(const TankReading *r) {
    printf("{\"status\":%d,\"p_bot_bar\":%.4f,\"p_top_bar\":%.4f,\"dp_hydro_bar\":%.4f,\"temp_c\":%.2f,\"density_kg_l\":%.4f,\"height_cm\":%.2f,\"volume_l\":%.2f,\"ref_volume_l\":%.2f,\"error_l\":%.2f}\n",
           (int)r->status,
           r->p_bot_bar,
           r->p_top_bar,
           r->dp_hydro_bar,
           r->temp_c,
           r->density_kg_l,
           r->height_cm,
           r->volume_l,
           r->ref_volume_l,
           r->error_l);
}

int main(void) {
    TankConfig cfg = tank_default_config();
    Stm32HwConfig hw = stm32_default_hw_config();
    TankInputs in = tank_default_inputs();
    Stm32FilterState flt = {0};

    for (;;) {
        Stm32RawChannels raw = {0};
        stm32_read_raw_channels(&raw);

        double vb = stm32_raw_to_sensor_0_10v(raw.raw_bot, hw.adc_max, hw.vref_pin_v, hw.divider_gain_bot);
        double vt = stm32_raw_to_sensor_0_10v(raw.raw_top, hw.adc_max, hw.vref_pin_v, hw.divider_gain_top);
        double vm = stm32_raw_to_sensor_0_10v(raw.raw_temp, hw.adc_max, hw.vref_pin_v, hw.divider_gain_temp);

        stm32_apply_filter(&flt, vb, vt, vm, hw.filter_alpha);
        in.v_bot = flt.v_bot;
        in.v_top = flt.v_top;
        in.v_temp = flt.v_temp;

        TankReading r = tank_evaluate(&cfg, &in);
        stm32_send_reading(&r);
        stm32_kick_watchdog();
        stm32_delay_ms(hw.sample_period_ms);
    }
}
