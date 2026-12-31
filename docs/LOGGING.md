# Portable GPS recording

## Indoor check

1. Finish any battery discharge test before plugging in USB. Set SIMULATION_MODE to true. Run make check-course test and use PlatformIO Upload and Monitor. No new Arduino libraries, flash layout changes or filesystem image uploads are needed.
2. Tap START LOG on the home screen. The first mount may take a moment. STOP and a row count should appear in red.
3. Leave the battery switch on and disconnect USB. Select Jones Creek, visit Track shot, use + MOVE a few times, and return. The logger continues while other screens are open. Keep recording for about 30 seconds.
4. Return to Home using Back. Tap STOP and wait for SAVED. The count is rows, not seconds. After three seconds START LOG returns. Power-cycle on battery to test persistence. Reconnect USB and close the PlatformIO serial monitor with Ctrl+C in its terminal.
5. From the repository root on the Mac run the following.

```sh
~/.platformio/penv/bin/python tools/export_logs.py --list
~/.platformio/penv/bin/python tools/export_logs.py
```

The exporter uses the pyserial installation that comes with PlatformIO. If there are multiple ports, add --port followed by the Feather's current port from ls /dev/cu.usbmodem*. Use --id 2 to download just session 2. Stop logging before exporting and leave the screen alone until transfer completes.

Open gps_logs/GL000001.csv for the first session. Check the sim source, elapsed times, position changes and battery fields. A short indoor run should have roughly one row per second. Simulation stores the displayed position in the filtered columns as a transport check. It bypasses the filter. No raw or satellite fields are invented.

## Field check

Set SIMULATION_MODE to false in src/main.cpp, connect the PA1010D while powered off and upload the live firmware. Verify the home screen shows a satellite count outdoors. Disconnect USB with battery on before recording. Log a stationary session for five minutes, stop and save, then make a separate walk-and-stop recording. Note the time when you stop walking for later comparison. A stationary track by itself measures scatter. Absolute accuracy requires a known reference point.

The logger uses each parsed GGA sentence, normally one per second. UTC is receiver milliseconds since midnight and can wrap. Use elapsed_ms for plots. UTC is not reliable without a fix. Battery readings refresh every five seconds and repeat between updates. To compare positions use only source=gps and status=accepted. Keep jump, poor_quality, duplicate and waiting rows to diagnose rejections. Rows without a usable raw fix have blank position and quality fields. If no GGA arrives for 2.5 seconds, no_data marks the gap. Filtered coordinates are blank when the filter did not accept a new fix.

## Storage and privacy

Each session creates a new GLnnnnnn.CSV on the existing 960 KiB ffat partition. Only a completely blank partition is eligible for first-use initialization. FLASH FULL or LOG ERROR stops recording. Do not erase flash or upload a filesystem image to troubleshoot before backing up files. The recorder reserves 32 KiB and commits every ten rows and on STOP. Sudden power loss may lose buffered rows or damage a file. Always wait for SAVED before switching off.

USB export copies files and leaves originals on the device. This version does not delete recordings or reclaim space. Existing local files with different contents are protected from overwrite. Logs contain precise locations in plain text. Keep them in the Git-ignored gps_logs/ folder, and keep your board and exported data private.
