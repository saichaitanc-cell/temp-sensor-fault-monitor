# Simple FMEA

A small learning example. It asks: what can go wrong, what would happen, and what does the code do about it? It has no severity ratings because there is no real vehicle behind it.

Assumed use: another function reduces power when the temperature is too high.

| Failure | Effect if not detected | Detection | Reaction |
|---|---|---|---|
| Signal shorted to ground | Reads very hot; power is reduced for no reason | Count below 40 (SR-02) | Hold, then 120.0 °C |
| Open wire or unplugged sensor | **Reads very cold; real overheating is missed** | Count above 4050 (SR-03) | Hold, then 120.0 °C |
| Loose connector | Reading switches between real and very cold | Up/down fault counter (SR-05) | Hold, then 120.0 °C |
| Electrical noise | Reading jumps around | Change above 10.0 °C per sample (SR-04) | Hold, then 120.0 °C |
| Sensor drifts slowly | Reading is wrong but looks normal | **Not detected** | None |
| Reading is stuck at a normal value | Real temperature change is missed | **Not detected** | None |

The last two rows are known gaps. Finding them needs a second source, such as another sensor or a temperature model.
