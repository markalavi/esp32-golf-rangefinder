# Replay a recorded walk

Run from the PlatformIO project root with Python 3.9+, make and a C++17 compiler. No additional packages or hardware are required. The Python script runs make to build the desktop driver. It never flashes the board or changes a receiver setting.

## Reproduce Session 5

    make test-replay
    python3 tools/optimize_gps.py gps_logs/GL000005.csv --initial 30 --stop 60 90 --stop 120 end
    open gps_logs/reports/GL000005_replay.html

The opening standstill ends at 30 seconds. The first walk ends at 60, the second starts at 90 and the final standstill begins at 120. Use stopwatch times relative to START LOG. Use end for the last recorded sample. An end up to one second beyond the last sample is clamped to allow for 1 Hz sampling. Mark at least two stops and allow 20 seconds or more per stationary window.

The report includes the recorded route in relative metres, two stop curves, a training comparison and a sortable-by-column CSV you can open in a spreadsheet. The JSON summary includes the actual recorded filter metrics, replay metrics, walking separation from raw GPS and largest consecutive step. These are private movement data even though no absolute latitude or longitude is exported. Keep reports in gps_logs. Repeating the same mode and filename replaces its previous report.

## What the numbers mean

- The desktop program in tools/field_replay.cpp compiles the production src/GpsFilter.cpp and src/Distance.cpp. It replays at the logged elapsed times and passes the receiver UTC through for duplicate detection. There is no wall-clock wait. Each run starts with a fresh filter. The first fix seeds it, so Session 5 has 149 shared comparison points from 150 records.
- The baseline is the current GpsTuning defaults from include/GpsFilter.h. The original device was already running and can have a different starting state. Check baseline_check_rms_m, the RMS difference between replay and recorded positions after 30 seconds. If the defaults change, this is a different baseline.
- Only fixes shared by the recorded track and baseline are compared. The program stops if candidate acceptance changes, if a stationary window has a gap above 1.5 s, or if coverage is inadequate. A no_data row does not create a fake receiver fix.
- The opening window and all stops except the last are used for tuning. Stationary scatter is radial RMS about each track's own mean over the last 15 seconds of each window, combined with equal weight per window. Smaller scatter indicates greater precision. A perfectly still but displaced point can have zero scatter.
- Each stop uses the same reference for all settings, the mean raw position in the last five seconds. Settling is the start of the first run of three consecutive fixes within one yard of that reference. First-five-second RMS measures early separation from that same point. This reference is a proxy, not a surveyed location. The earlier report used each filtered track's own final mean. Its estimates can differ. Walk offset measures separation from raw GPS, not absolute error or speed.
- The sweep tries 10 slow time constants, 6 fast time constants and 7 switch distances. The defaults are included once. Change GRID in tools/optimize_gps.py for further experiments. Eligible settings must settle at all training stops. BAND treats scatter within 0.02 m of the lowest eligible value as tied to avoid ranking by millimetres on a short recording. This tolerance is a design choice. Within the band, rank by worst training settling time, then first-five-second RMS, then scatter. The last stop is scored separately. Results from one walk are exploratory, especially when only one stop is available for tuning.
- Route plots connect available positions. Check timing separately if GPS delivery has gaps. These logs cannot quantify absolute accuracy without an independent reference.

## Compare against the previous firmware preset

The production default is now 5.5 / 0.20 / 0.50. In the following command the candidate is the older 5.0 / 0.65 / 2.5 preset. Use another walk with the same receiver configuration and a known start and finish. Verify the static navigation threshold with !NAV? before recording. Use the same stopwatch plan, allow a few extra seconds at the end and substitute the real filename and times below. The example assumes the next session is 6.

    python3 tools/optimize_gps.py gps_logs/GL000006.csv --initial 30 --stop 60 90 --stop 120 end --candidate 5.0 0.65 2.5
    open gps_logs/reports/GL000006_validation.html

The preset is fixed even if it loses. Compare arrival delay and stationary scatter at both stops. Repeat in open sky and near obstructions before deciding whether to adopt it. There is no reason to reflash for these comparisons. To check absolute accuracy, log separate stationary recordings with known coordinates and use tools/analyze_logs.py --stationary --reference LAT LON.
