# Rangefinder field reports

Use Python 3.9 or later. Everything runs locally with the standard library. Export the CSV as described in LOGGING.md, then run the matching command from the repository root. The Feather can be disconnected.

## Indoor check

    python3 tools/analyze_logs.py gps_logs/GL000001.csv --known-yards 121.6
    open gps_logs/reports/GL000001.html

The known distance here assumes ten simulated moves of 12.16 yards each. Omit that argument for a different session. This checks the exported positions. Simulation bypasses GPS filtering.

The slider and arrow keys select a row, or point at a time plot. Each report includes a JSON summary next to the HTML file. Rerunning a file replaces those reports. Your CSV is read-only. The default gps_logs folder is ignored by Git. Plots use relative coordinates and embed data locally. Treat movement traces as private even without a latitude or longitude.

## Stationary session

For the first field test, leave the device still with a clear sky view. Wait for GPS FIX, start logging, then leave it untouched for five minutes. Stop and wait for SAVED. Download the session and substitute its actual filename.

    python3 tools/analyze_logs.py gps_logs/GL000002.csv --stationary

Only accepted fixes enter the paired comparison. Each radius is the distance from a position to its own track's mean, using an east/north plane in metres. RMS is the square root of the mean squared radius. P95 uses the nearest rank. The distribution shows the fraction of points within each radius. Smaller scatter can coexist with a large systematic error. To measure absolute error, add --reference LAT LON using an independently known latitude and longitude in signed decimal degrees. Reference points are not written into the reports.

## Walk and stop

    python3 tools/analyze_logs.py gps_logs/GL000003.csv --stop 60 90 --stop 120 150

Record the elapsed time at each stop with a stopwatch. Replace the example numbers with the actual start and end of each stationary window in seconds. Include at least ten seconds per window. If you did not time your stops, omit --stop and inspect the charts first. The row counter on the Feather is not a stopwatch.

The settling estimate uses the first of three consecutive accepted fixes within a yard of the mean filtered position during the final five seconds of the window. A gap over 1.5 s restarts the count. This estimates consistency with the eventual reading. It cannot prove true position or measure motion lag independently. Endpoints use the first and last accepted positions. Distance is straight-line displacement, not total travel. For a measured course add --known-yards followed by its length. Start and stop the log while stable on the two endpoints.

## Data quality

The report counts all logged statuses and highlights row intervals over 1.5 seconds. This is a timing warning, not a packet loss count. The interval chart includes no_data and other status rows. Elapsed time starts at the logging request, so the span from the first to last sample is normally shorter. Battery readings can repeat across rows. Do not extrapolate runtime from changes during USB charging.

Run make test-analysis for the analysis checks, or make test for all suites.
