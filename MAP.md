# Jones Creek · Hole 8

This project opens in simulation. Start with the HOME screen, then tap HOLE MAP. The view is rotated so the white tee is on the left and the center of the green is on the right. North is not up. No new hardware or libraries are needed.

## Quick hardware check

1. Upload with PlatformIO. At startup, expect 473 / 487 / 502 on the home screen.
2. Open HOLE MAP. The blue dot marks the simulated player and the flag symbol marks the fixed center of the green. The two white dots near it represent front and back. The default reading is 487 yards.
3. Tap halfway down the line, just above the 200 and 300 labels and between them. The display shows the two straight-line legs of a possible layup. Exactly halfway is (258,146) on the display and gives 243 yards for each leg. Finger placement will vary.
4. Return with BACK. Open TRACK SHOT, mark, and tap + MOVE ten times. Expect 121.6 yards. Return to HOLE MAP. The yellow target remains anchored, the player moves and the second leg stays the same. An exact midpoint gives 122 yards remaining to the target. RESET removes the custom target and restores AUTO. CLEAR in the shot tracker clears the shot only.
5. To use live positioning, set SIMULATION_MODE to false in src/main.cpp and upload with the PA1010D connected. An unavailable fix hides the player and player distance. Outside the fixed map bounds the player dot disappears but valid distances remain available.

## Hybrid zoom

AUTO starts enabled. The camera switches to 2× at 220 yards and 4× at 95 yards remaining. On the way out the limits are 110 and 240 yards. Sideways approaches may use a wider view to keep the green and player visible. When the GPS expires, AUTO shows the whole hole and hides the player. A manual camera stays in place.

- Tap and release on the map to pick a target. A drag of 10 pixels or more cancels the tap. The bottom credit line ignores taps.
- Use + and − to change levels. Zooming in prioritizes a visible target. With no target the first + centers the green. At 2× and 4× drag the terrain to look around. At 1× the entire hole is visible and panning is disabled.
- AUTO keeps the target, RESET clears it. Both resume following the player. Neither clears your tracked shot. BACK preserves manual zoom, selected target and pan.
- Full-hole markers show distances to center. Closer views have a scale bar. The provisional green outline is not a surveyed boundary.

### Simulation walkthrough

1. Tap RESET on the map, then tap the line halfway to the green. Note both yardages. Zoom and drag. The numbers should hold and the crosshair should move with the terrain. AUTO restores framing.
2. In TRACK SHOT press CLEAR then RESET GPS. Return to the map and tap RESET. Expect 1× and 487 yards to center.
3. In TRACK SHOT tap + MOVE 22 times from that starting position. Return to HOLE MAP for 2× and about 219 yards. Add 11 more moves to see 4× and about 85 yards. If you tap too quickly a press may be ignored. The simulated step is 12.16 yards.
4. To test with the PA1010D set SIMULATION_MODE to false and re-upload. Verify that one tap selects, a drag pans, and measurements resume when a fix is regained.

## How it works

- src/HoleMap.cpp rotates the local east/north plane onto the tee-to-center line and converts coordinates in both directions. The 480 by 188 map starts 48 pixels below the top of the display. The midpoint is (258,98) in map pixels.
- src/MapDisplay.cpp draws the scene in four strips to limit RAM usage. It stores a tap in fixed map coordinates, separate from the player's coordinates. The custom target survives screen changes until RESET or reboot. All distances use the existing Haversine implementation.
- src/main.cpp routes input and GPS updates. Simulation moves about 12.16 yards toward center per press and stops at center. No GPS samples are written to disk.
- Run make test-map for just the new checks, or make test for all suites. The native tests do not exercise the touchscreen or display.

## Limits

The tee and three green coordinates come from manually selected map points. The fairway and bunker are mapped OSM features. The green outline is provisional. See data/hole8/README.md. The flag is not a daily pin location. At 1x map scale is about 1.28 yards per pixel, so a 5-pixel touch offset can shift the target by about 6.4 yards even before GPS error. The map layer is fixed to Hole 8. A future accurately drawn outline needs georeferenced points along each boundary.
