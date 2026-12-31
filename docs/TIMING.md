# GPS timing experiment

## Baseline

Session 2 contained 257 timestamped GGA records and 43 no_data markers. Every receiver step was one second. On the Feather the median gap between processing those fixes was 45 ms and the maximum was 5684 ms. The earlier 5005 ms maximum included the inserted no_data rows. All 43 long GGA intervals crossed the 3500 ms reset threshold. A GPS timestamp tells us when a position was measured, not when the main loop processed it.

Run from the project root with the original local recording.

    make test-timing
    python3 tools/check_timing.py gps_logs/GL000002.csv
    ./timing_replay gps_logs/GL000002.csv

The replay starts with a fresh filter. The local clock reproduces the recorded decisions on Session 2. The receiver clock run uses the same coordinates but advances the filter by GPS measurement time. It estimates what this filter would do with evenly timed inputs. It cannot prove where a delay occurred or prove improved accuracy. The replay requires valid continuous fixes and may differ at startup if the device already had filter history.

## Short battery test

1. Keep SIMULATION_MODE false. Upload and Monitor with the GPS connected and the battery switched on. Disconnect USB, leaving the Feather running. Use the same power sequence and location as before.
2. Wait for a stable outdoor fix. Stay on the home screen, start a log and time 90 seconds on a separate clock. Tap STOP and wait for SAVED. Routine debug messages are suppressed while logging. The row count can include gaps.
3. Keep the switch ON. Do not reset the Feather, upload again, or start another session. Reconnect USB and close the PlatformIO monitor. Run the following command.

    ~/.platformio/penv/bin/python tools/check_timing.py gps_logs/GL000002.csv --fetch

The tool prints the baseline, requests the last run's RAM counters and copies the highest numbered session to gps_logs. Confirm it is the new session. If the board reset, loops=0 means only the persisted CSV is available. For manual inspection use tools/export_logs.py --list and run tools/check_timing.py with the downloaded filename.

## Interpretation

- For 1 Hz GGA, look for processing intervals clustered near 1000 ms, no recurring bursts below 250 ms, no 3500 ms gaps and no repeated waiting or no_data events. The receiver may occasionally deviate slightly from exact 1000 ms steps.
- @TIMING reports loop count, count of measured loops over 100 ms and maximum stage durations in whole milliseconds. It excludes the start and stop iterations. Peaks are independent and should not be added. GPS includes synchronous GGA logging. Storage measures the logging calls including the ten-row flash commit, so compare it with GPS. USB measures command servicing. Display includes redraws. Zero means under clock resolution or no work.
- If the gaps remain, compare the longest loop to the stage maxima. Short loops with long GGA gaps point toward delivery, buffering or parsing. A large loop with small stage maxima can indicate scheduling delays between measurements. The instrumentation does not record every individual pause.
- This patch suppresses routine USB diagnostics while logging, including button and battery messages. Outside logging, periodic messages are attempted only when the USB port appears connected with enough free buffer space. The GPS poll rate, filtering coefficients, timeout and storage cadence are unchanged. A clean recording supports the USB hypothesis but does not prove it.
