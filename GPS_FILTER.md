# Indoor GPS filter lab

Run `make test-gps` on the computer. Run `make check-course test` for all suites. The filter uses ordinary C++ and receives an explicit clock value, so the tests need no board or outdoor fix. Screen simulation still uses exact taps and 12.16 yard moves. It bypasses the filter to keep earlier tests reproducible.

## Follow a sample

1. In src/main.cpp a parsed GGA sentence supplies the position, time of day, fix status, satellite count and HDOP. Missing required fields invalidate the sample. Fixed-point degrees are converted to double. RMC does not count as a second update.
2. In src/GpsFilter.cpp an unusable fix immediately hides live distances. Initial thresholds are at least four satellites and an HDOP above zero and at most 3.0. HDOP describes satellite geometry and is not an error in meters.
3. Two plausible fixes are required at startup and after an outage. A repeated receiver timestamp cannot refresh the timer. Isolated jumps exceeding 6 m plus 12 m per elapsed second are discarded. The previous estimate can remain visible until 3.5 seconds after the last accepted sample.
4. Average the first pair, then apply an exponential moving average. Each update moves a fraction alpha of the way from the old estimate to the new fix. At one update per second this is about 28% for small offsets and 79% for offsets of at least 2.5 m. This is a displacement heuristic, not a measurement of walking speed.
5. The home screen, shot tracker, map and hazard engine share the resulting position.

## Reproduce and experiment

The stationary test starts at a known point and adds deterministic independent offsets up to 1.5 m per axis. It compares raw and filtered root mean square errors for the same 120 samples after the first seed. The walking test uses a separate noise-free 45 m walk over 30 seconds followed by six seconds at rest.

### Compare settings without reflashing

Run `make tune-gps` and then `./gps_sweep > results.csv` to save the table. The sweep runs the real filter with 60 parameter combinations. Change the loops at the end of tools/gps_sweep.cpp to explore other positive values. Firmware uses the unchanged defaults in include/GpsFilter.h. Use one change at a time.

1. Keep fastSeconds at 0.65 and switchMeters at 2.5. Compare slowSeconds of 1, 3 and 5. Longer time constants reduce the weight of individual readings.
2. Keep slowSeconds at 3 and fastSeconds at 0.65. Lower switchMeters from 2.5 to 2.0. Compare stationary RMS and walking RMS.
3. Change fastSeconds alone. Peak lag and RMS can move in opposite directions because the switch depends on the current estimate.

The two RMS columns pool 64 reproducible tracks per scenario with uniform noise of ±1.5 m per axis at 1 Hz. Stationary tracks score 120 samples after the seed. Walking tracks score 30 steps of 1.5 m after a stationary warmup. The last two columns use a separate noise-free 45 m walk. Settling is the number of seconds after stopping to get below 0.30 m error. Zero means the final walking sample was already within tolerance. These measurements differ from the single-seed regression test.

The thresholds are starting points. Slow drift, sustained bias and smaller jumps can still pass. The simulation does not model real satellite conditions. For field validation later, compare raw and filtered positions against a known stationary reference and measured walk. Battery-only logging is separate work. This change does not store location history.

### Golf stop experiment

Run `make tune-stops` or save the table with `make -s tune-stops > stops.csv`. Each setting sees the same 960 synthetic approaches (three speeds from 1 to 2 m/s, five walking durations from 27 to 31 seconds, 64 noise sequences per pair). Noise continues for 15 seconds after arrival. Column rms_0s_m measures position error at the instant of arrival. Each later column pools the errors at that second across all approaches. The separate stationary_rms_m column repeats the original long stationary test.

For this experiment within_yard_s is the first second when pooled RMS stays at or below 0.9144 m through second 15. This is a comparison criterion, not a per-shot accuracy guarantee. The previous clean walk used a different threshold, a single duration and no noise. Real GPS drift, obstructions and map errors are outside both models.
