/* Unit and fault-injection tests. No external test framework needed. */
#include "temp_sensor.h"

#include <stdio.h>

#define ADC_25C     2048U   /* about 25 degC  */
#define ADC_30C     1825U   /* exactly 30 degC (table point) */
#define ADC_40C     1419U   /* exactly 40 degC (table point) */
#define ADC_60C      815U   /* exactly 60 degC (table point) */
#define ADC_SHORT      0U
#define ADC_OPEN    4095U

static int checks;
static int failures;

#define CHECK(cond) do { checks++; if (!(cond)) { failures++; \
    printf("  FAIL %s:%d  %s\n", __func__, __LINE__, #cond); } } while (0)

static ts_output_t feed(ts_monitor_t *m, uint16_t adc, int n)
{
    ts_output_t out = {0, TS_STATUS_VALID};
    for (int i = 0; i < n; i++) { out = ts_step(m, adc); }
    return out;
}

static bool is_substitute(ts_output_t o)
{
    return (o.status == TS_STATUS_SUBSTITUTE) && (o.temp_deci_c == TS_SUBSTITUTE_DECI_C);
}

/* SR-01: ADC count is converted to temperature */
static void sr01_conversion(void)
{
    CHECK(ts_adc_to_deci_c(ADC_30C) == 300);
    CHECK(ts_adc_to_deci_c(ADC_60C) == 600);
    CHECK(ts_adc_to_deci_c(ADC_25C) >= 245 && ts_adc_to_deci_c(ADC_25C) <= 255);
    CHECK(ts_adc_to_deci_c(TS_ADC_OPEN_MIN) == -400);
    CHECK(ts_adc_to_deci_c(TS_ADC_SHORT_GND_MAX) == 1500);

    /* A higher count must never give a higher temperature */
    bool monotonic = true;
    for (uint16_t a = 1U; a <= 4095U; a++) {
        if (ts_adc_to_deci_c(a) > ts_adc_to_deci_c((uint16_t)(a - 1U))) { monotonic = false; }
    }
    CHECK(monotonic);
}

/* SR-02: short to ground, including both sides of the limit */
static void sr02_short_to_ground(void)
{
    ts_monitor_t m;
    ts_init(&m);
    (void)feed(&m, TS_ADC_SHORT_GND_MAX, 10);
    CHECK(!ts_is_confirmed(&m, TS_FAULT_SHORT_GND));

    ts_init(&m);
    (void)feed(&m, (uint16_t)(TS_ADC_SHORT_GND_MAX - 1U), 3);
    CHECK(ts_is_confirmed(&m, TS_FAULT_SHORT_GND));
    CHECK(!ts_is_confirmed(&m, TS_FAULT_OPEN));
}

/* SR-03: open wire, including both sides of the limit */
static void sr03_open_wire(void)
{
    ts_monitor_t m;
    ts_init(&m);
    (void)feed(&m, TS_ADC_OPEN_MIN, 10);
    CHECK(!ts_is_confirmed(&m, TS_FAULT_OPEN));

    ts_init(&m);
    (void)feed(&m, (uint16_t)(TS_ADC_OPEN_MIN + 1U), 3);
    CHECK(ts_is_confirmed(&m, TS_FAULT_OPEN));
    CHECK(!ts_is_confirmed(&m, TS_FAULT_SHORT_GND));
}

/* SR-04: signal that keeps jumping; one jump alone is not a fault */
static void sr04_erratic(void)
{
    ts_monitor_t m;
    ts_init(&m);
    (void)feed(&m, ADC_25C, 1);
    for (int i = 0; i < 2; i++) {
        (void)ts_step(&m, ADC_60C);
        (void)ts_step(&m, ADC_25C);
    }
    CHECK(ts_is_confirmed(&m, TS_FAULT_ERRATIC));

    ts_init(&m);
    (void)feed(&m, ADC_25C, 1);
    CHECK(ts_step(&m, ADC_60C).status == TS_STATUS_HOLD);   /* upward jump   */
    CHECK(ts_step(&m, ADC_60C).status == TS_STATUS_VALID);  /* now stable    */
    CHECK(ts_step(&m, ADC_25C).status == TS_STATUS_HOLD);   /* downward jump */
    CHECK(!ts_is_confirmed(&m, TS_FAULT_ERRATIC));

    /* Exactly 10.0 degC is allowed in both directions, slightly more is not */
    ts_init(&m);
    (void)feed(&m, ADC_30C, 1);
    CHECK(ts_step(&m, ADC_40C).status == TS_STATUS_VALID);
    CHECK(ts_step(&m, ADC_30C).status == TS_STATUS_VALID);
    CHECK(ts_step(&m, (uint16_t)(ADC_40C - 5U)).status == TS_STATUS_HOLD);

    /* First sample after a range fault has nothing to be compared with */
    ts_init(&m);
    (void)feed(&m, ADC_25C, 1);
    (void)feed(&m, ADC_OPEN, 1);
    CHECK(ts_step(&m, ADC_60C).status == TS_STATUS_VALID);
}

/* SR-05: confirm on the 3rd steady bad sample, not before; and catch
 * a loose connector that goes bad on every other sample */
static void sr05_debounce(void)
{
    ts_monitor_t m;
    ts_init(&m);
    (void)feed(&m, ADC_25C, 1);
    (void)feed(&m, ADC_OPEN, 2);
    CHECK(!ts_is_confirmed(&m, TS_FAULT_OPEN));
    (void)feed(&m, ADC_OPEN, 1);
    CHECK(ts_is_confirmed(&m, TS_FAULT_OPEN));

    ts_init(&m);
    for (int i = 0; i < 4; i++) {
        (void)ts_step(&m, ADC_OPEN);
        (void)ts_step(&m, ADC_25C);
    }
    CHECK(!ts_is_confirmed(&m, TS_FAULT_OPEN));
    (void)ts_step(&m, ADC_OPEN);
    CHECK(ts_is_confirmed(&m, TS_FAULT_OPEN));
}

/* SR-06: hold the last good value while a fault is only suspected */
static void sr06_hold(void)
{
    ts_monitor_t m;
    ts_init(&m);
    (void)feed(&m, ADC_30C, 1);
    ts_output_t o = feed(&m, ADC_SHORT, 2);
    CHECK(o.status == TS_STATUS_HOLD);
    CHECK(o.temp_deci_c == 300);
}

/* SR-07: hot substitute value once confirmed, or if never a good value */
static void sr07_substitute(void)
{
    ts_monitor_t m;
    CHECK(TS_SUBSTITUTE_DECI_C == 1200);   /* must stay on the hot side */
    ts_init(&m);
    (void)feed(&m, ADC_30C, 1);
    CHECK(is_substitute(feed(&m, ADC_SHORT, 3)));

    ts_init(&m);
    CHECK(is_substitute(feed(&m, ADC_OPEN, 1)));
}

/* SR-08: recover only after 6 good samples in a row */
static void sr08_healing(void)
{
    ts_monitor_t m;
    ts_init(&m);
    (void)feed(&m, ADC_OPEN, 50);    /* a long fault must not delay healing */
    CHECK(is_substitute(feed(&m, ADC_30C, 5)));
    ts_output_t o = feed(&m, ADC_30C, 1);
    CHECK(o.status == TS_STATUS_VALID);
    CHECK(o.temp_deci_c == 300);
    CHECK(!ts_is_confirmed(&m, TS_FAULT_OPEN));
}

/* SR-09: wrong use of the interface gives the safe answer */
static void sr09_bad_arguments(void)
{
    ts_monitor_t m;
    ts_init(NULL);
    ts_init(&m);
    CHECK(is_substitute(ts_step(NULL, ADC_25C)));
    CHECK(ts_is_confirmed(NULL, TS_FAULT_OPEN));
    CHECK(ts_is_confirmed(&m, TS_FAULT_COUNT));
}

int main(void)
{
    sr01_conversion();
    sr02_short_to_ground();
    sr03_open_wire();
    sr04_erratic();
    sr05_debounce();
    sr06_hold();
    sr07_substitute();
    sr08_healing();
    sr09_bad_arguments();
    printf("%d checks, %d failed\n", checks, failures);
    return (failures == 0) ? 0 : 1;
}
