/*
 * Temperature sensor fault monitor (learning project).
 * Call ts_step() once per ADC sample.
 */
#ifndef TEMP_SENSOR_H
#define TEMP_SENSOR_H

#include <stdbool.h>
#include <stdint.h>

/* Electrical limits, 12-bit ADC counts */
#define TS_ADC_SHORT_GND_MAX   40U    /* below this: shorted to ground      */
#define TS_ADC_OPEN_MIN        4050U  /* above this: open wire / no sensor  */

/* Largest believable change between two samples, in 0.1 degC */
#define TS_MAX_STEP_DECI_C     100

/* Fault counter: a bad sample adds 2, a good sample removes 1 */
#define TS_COUNT_FAIL_STEP     2U
#define TS_COUNT_PASS_STEP     1U
#define TS_COUNT_CONFIRM       6U     /* fault confirmed at this value      */

/* Used when the sensor cannot be trusted. It is deliberately hot, so that
 * an overheat protection using it reduces power instead of ignoring heat. */
#define TS_SUBSTITUTE_DECI_C   1200

typedef enum {
    TS_FAULT_SHORT_GND = 0,
    TS_FAULT_OPEN,
    TS_FAULT_ERRATIC,
    TS_FAULT_COUNT
} ts_fault_t;

typedef enum {
    TS_STATUS_VALID = 0,   /* measured value                               */
    TS_STATUS_HOLD,        /* suspicious sample, last good value is held   */
    TS_STATUS_SUBSTITUTE   /* sensor not trusted, substitute value is used */
} ts_status_t;

typedef struct {
    uint8_t count[TS_FAULT_COUNT];
    bool    confirmed[TS_FAULT_COUNT];
    int16_t previous_deci_c;   /* previous in-range sample */
    bool    has_previous;
    int16_t last_good_deci_c;
    bool    has_last_good;
} ts_monitor_t;

typedef struct {
    int16_t     temp_deci_c;
    ts_status_t status;
} ts_output_t;

void        ts_init(ts_monitor_t *mon);
ts_output_t ts_step(ts_monitor_t *mon, uint16_t adc);
bool        ts_is_confirmed(const ts_monitor_t *mon, ts_fault_t fault);
int16_t     ts_adc_to_deci_c(uint16_t adc);

#endif
