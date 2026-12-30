# Requirements and test traceability

Each requirement has one test function in `test/test_temp_sensor.c`.

| ID | Requirement | Test |
|---|---|---|
| SR-01 | Convert the ADC count to temperature. A higher count never gives a higher temperature. | `sr01_conversion` |
| SR-02 | Treat a count below 40 as a short to ground. | `sr02_short_to_ground` |
| SR-03 | Treat a count above 4050 as an open wire. | `sr03_open_wire` |
| SR-04 | Treat a change of more than 10.0 °C between two samples as erratic. One jump alone does not confirm a fault. | `sr04_erratic` |
| SR-05 | Confirm a steady fault on the 3rd bad sample. Also confirm a fault that appears on every other sample. | `sr05_debounce` |
| SR-06 | Hold the last good value while a fault is suspected but not confirmed. | `sr06_hold` |
| SR-07 | Output 120.0 °C once a fault is confirmed, or if there has never been a good value. | `sr07_substitute` |
| SR-08 | After a confirmed steady range fault (SR-02, SR-03), return to the measured value after 6 good samples in a row. | `sr08_healing` |
| SR-09 | Give the safe answer if the interface is used wrongly (null pointer, unknown fault). | `sr09_bad_arguments` |
