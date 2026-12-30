# Temperature Sensor Fault Monitor

A small C module that reads a temperature sensor, notices when the sensor is faulty, and switches to a safe value. It comes with unit tests and fault-injection tests.

## Why it matters

If a sensor wire breaks, the reading looks very cold. A system that trusts it would miss real overheating. This module detects the fault and reports a hot value (120.0 °C) instead, so the system protects itself.

## How it works

1. **Check:** is the reading shorted, open, or jumping too fast?
2. **Count:** a bad sample adds 2 to a counter and a good sample removes 1. At 6 the fault is confirmed, so one noisy sample is not enough.
3. **React:** hold the last good value while unsure, then use the substitute value once the fault is confirmed.
4. **Recover:** go back to the measured value when the counter returns to 0.

## Run it

Needs GCC and Make.

```
make test
make coverage
```

The tests cover 100% of lines and branches in `src/temp_sensor.c`.

## Files

| Path | Content |
|---|---|
| `src/` | The module |
| `test/` | Unit and fault-injection tests |
| `docs/requirements.md` | Requirements, each linked to its test |
| `docs/fmea.md` | Simple FMEA, including faults it does not detect |

## Limits

This is a learning project, not production code. It has not been run on hardware and does not claim ISO 26262 or MISRA compliance. The sensor is a generic 10 kΩ NTC, and all limits are example values. It contains no employer or client material.
