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

Try changing only the slow time constant from 3.0 s to 5.0 s in GpsFilter.cpp. Run make test-gps again and compare stationary error with walking lag and settling error. A failing assertion indicates a missed test goal. Restore 3.0 s for the baseline.

The thresholds are starting points. Slow drift, sustained bias and smaller jumps can still pass. The simulation does not model real satellite conditions. For field validation later, compare raw and filtered positions against a known stationary reference and measured walk. Battery-only logging is separate work. This change does not store location history.
