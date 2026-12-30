#include "temp_sensor.h"

#include <stddef.h>

typedef struct {
    uint16_t adc;
    int16_t  deci_c;
} ts_point_t;

/* Generic 10 kOhm NTC (B = 3950) with a 10 kOhm pull-up, 12-bit ADC.
 * Calculated from the B-parameter equation. Hot sensor = low count. */
static const ts_point_t ts_table[] = {
    { 3996U,  -400 },
    { 3900U,  -300 },
    { 3740U,  -200 },
    { 3495U,  -100 },
    { 3156U,     0 },
    { 2738U,   100 },
    { 2278U,   200 },
    { 1825U,   300 },
    { 1419U,   400 },
    { 1081U,   500 },
    {  815U,   600 },
    {  613U,   700 },
    {  462U,   800 },
    {  350U,   900 },
    {  267U,  1000 },
    {  206U,  1100 },
    {  160U,  1200 },
    {  126U,  1300 },
    {  100U,  1400 },
    {   80U,  1500 },
};

#define TS_TABLE_SIZE  (sizeof(ts_table) / sizeof(ts_table[0]))

int16_t ts_adc_to_deci_c(uint16_t adc)
{
    size_t i = 1U;

    if (adc >= ts_table[0].adc) {
        return ts_table[0].deci_c;                    /* clamp cold end */
    }
    if (adc <= ts_table[TS_TABLE_SIZE - 1U].adc) {
        return ts_table[TS_TABLE_SIZE - 1U].deci_c;   /* clamp hot end */
    }
    while (adc < ts_table[i].adc) {
        i++;
    }

    /* Straight line between the two neighbouring table points */
    const int32_t span_adc  = (int32_t)ts_table[i - 1U].adc - (int32_t)ts_table[i].adc;
    const int32_t span_temp = (int32_t)ts_table[i].deci_c - (int32_t)ts_table[i - 1U].deci_c;
    const int32_t offset    = (int32_t)ts_table[i - 1U].adc - (int32_t)adc;

    return (int16_t)((int32_t)ts_table[i - 1U].deci_c + ((offset * span_temp) / span_adc));
}

/* Count up on a bad sample, down on a good one. */
static void ts_debounce(ts_monitor_t *mon, ts_fault_t fault, bool failed)
{
    uint8_t count = mon->count[fault];

    if (failed) {
        count = (uint8_t)(count + TS_COUNT_FAIL_STEP);
        if (count >= TS_COUNT_CONFIRM) {
            count = TS_COUNT_CONFIRM;
            mon->confirmed[fault] = true;
        }
    } else if (count > 0U) {
        count = (uint8_t)(count - TS_COUNT_PASS_STEP);
        if (count == 0U) {
            mon->confirmed[fault] = false;   /* healed */
        }
    } else {
        /* good sample, nothing to count down */
    }

    mon->count[fault] = count;
}

void ts_init(ts_monitor_t *mon)
{
    if (mon != NULL) {
        *mon = (ts_monitor_t){0};
    }
}

bool ts_is_confirmed(const ts_monitor_t *mon, ts_fault_t fault)
{
    if ((mon == NULL) || ((unsigned int)fault >= (unsigned int)TS_FAULT_COUNT)) {
        return true;   /* cannot tell, so assume the worse case */
    }
    return mon->confirmed[fault];
}

ts_output_t ts_step(ts_monitor_t *mon, uint16_t adc)
{
    ts_output_t out = { TS_SUBSTITUTE_DECI_C, TS_STATUS_SUBSTITUTE };

    if (mon == NULL) {
        return out;
    }

    const bool short_gnd = (adc < TS_ADC_SHORT_GND_MAX);
    const bool open_wire = (adc > TS_ADC_OPEN_MIN);
    bool sample_ok = false;

    ts_debounce(mon, TS_FAULT_SHORT_GND, short_gnd);
    ts_debounce(mon, TS_FAULT_OPEN, open_wire);

    if (short_gnd || open_wire) {
        /* No real temperature here, so the jump check cannot run. */
        mon->has_previous = false;
    } else {
        const int16_t temp = ts_adc_to_deci_c(adc);
        bool erratic = false;

        if (mon->has_previous) {
            const int32_t step = (int32_t)temp - (int32_t)mon->previous_deci_c;
            erratic = (step > TS_MAX_STEP_DECI_C) || (step < -TS_MAX_STEP_DECI_C);
        }
        ts_debounce(mon, TS_FAULT_ERRATIC, erratic);

        mon->previous_deci_c = temp;
        mon->has_previous = true;

        if (!erratic) {
            mon->last_good_deci_c = temp;
            mon->has_last_good = true;
            sample_ok = true;
        }
    }

    const bool any_confirmed = mon->confirmed[TS_FAULT_SHORT_GND]
                            || mon->confirmed[TS_FAULT_OPEN]
                            || mon->confirmed[TS_FAULT_ERRATIC];

    if ((!any_confirmed) && mon->has_last_good) {
        out.temp_deci_c = mon->last_good_deci_c;
        out.status = sample_ok ? TS_STATUS_VALID : TS_STATUS_HOLD;
    }

    return out;
}
