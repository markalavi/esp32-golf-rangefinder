# Jones Creek · Round navigation

Home opens the course list through **Select course**. Selecting Jones Creek starts at Hole 1. **Prev** and **Next** stop at the ends of the course. **Holes** opens a grid with the current hole highlighted. Back cancels a grid selection or returns from the overview to the course list. Returning from the shot tracker keeps the selected hole.

All 18 overviews use compiled OpenStreetMap polygons rotated with play toward the upper right. The dashed path follows the mapped route. The flag marks the stored center. Yardages use the GPS position and three fixed targets, independent of the route. The overview is illustrative and may omit hazards. A missing fix hides distances and the blue player marker. The top bar reports simulation, no fix or the satellite count. Recording controls and detailed GPS status are on Home.

## Interactive maps

Tap any overview to expand it. The starting position is on the left and the green is on the right. North varies by hole. At 1× the muted dashed route shows the hole layout. The white line shows your direct aim, which can cross a hazard even if the route goes around it. Front and carry refer to the nearest mapped hazard on that direct line. The target-to-center leg is separate.

Changing holes clears the target, pan, zoom and bunker selection. Moving between the same hole’s overview, shot tracker and detail retains them. With no fix you can still inspect the map and select a target. Distances from the player return when a valid fix arrives.

Tap **BUNKER** to aim inside the first mapped bunker. **NEXT** cycles through the remaining bunkers in source order. **CENTER** restores center aim. The index describes the aim point. The nearest hazard on the line could be water or a different bunker. Hole 14 has no bunker shortcut. Blue stream lines show a watercourse with no mapped width. Only closed water polygons supply carry yardages.

### Indoor checks across holes

Use simulation and a cleared shot tracker for the following checks.

| Hole | Action | Expected result |
| --- | --- | --- |
| 2 | Expand the overview | Center 214, water front 145 and carry 191 yards |
| 2 | Tap the line well before the pond | Two legs and no water crossing |
| 9 | Tap BUNKER, then NEXT | Six available bunker aims, then CENTER |
| 11 | Switch from Hole 9 and open the map | Fresh automatic view with a dogleg and water, no old crosshair |
| 14 | Tap, zoom and drag | Stable target yardages and no bunker shortcut |
| 18 | Return to the overview | Hole 18 stays selected |

### Rebuilding the data

Run `make course-data` and `make check-course test` offline. The overview and interactive headers come from the same feature groups in `data/osm/jones_maps.osm`. The detail renderer projects geographic coordinates stored as integers in units of 0.0000001 degrees. It keeps two vertex buffers for one hole and one display strip in RAM. Zoom never changes the geometry used to measure a shot.

To refresh the extract, first review the way groups in `tools/build_overviews.py` against the full [course XML](../data/README.md). Run `python3 tools/build_details.py --extract /path/to/full.osm` to replace the subset and regenerate both map headers. Review the diff and tests before committing. The smaller green-only snapshot and legacy Hole 8 fixture serve separate validation tasks. The map source is © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright), ODbL 1.0. The map is illustrative and may omit hazards.

## Hole 8 regression walkthrough

Use `SIMULATION_MODE = true` in `src/main.cpp`. HOLE MAP below means tapping the overview on Hole 8. No new hardware or libraries are needed.

## Quick hardware check

1. Upload with PlatformIO. Select course → Jones Creek. Expect 400 / 417 / 434 on Hole 1. Tap Holes → 8 for 473 / 487 / 502. In simulation, changing holes moves the simulated position to that hole’s anchor unless a shot is being tracked.
2. Open HOLE MAP. The blue dot marks the simulated player and the flag symbol marks the fixed center of the green. The two white dots near it represent front and back. The default reading is 487 yards.
3. Tap halfway down the line, just above the 200 and 300 labels and between them. The display shows the two straight-line legs of a possible layup. Exactly halfway is (258,146) on the display and gives 243 yards for each leg. Finger placement will vary.
4. Return with BACK. Open TRACK SHOT, mark, and tap + MOVE ten times. Expect 121.6 yards. Return to HOLE MAP. The yellow target remains anchored, the player moves and the second leg stays the same. An exact midpoint gives 122 yards remaining to the target. RESET removes the custom target and restores AUTO. CLEAR in the shot tracker clears the shot only.
5. To use live positioning, set SIMULATION_MODE to false in src/main.cpp and upload with the PA1010D connected. An unavailable fix hides the player and player distance. Outside the fixed map bounds the player dot disappears but valid distances remain available.

## Hybrid zoom

AUTO starts enabled. The camera switches to 2× at 220 yards and 4× at 95 yards remaining. On the way out the limits are 110 and 240 yards. Short holes and sideways approaches may use a wider view to keep the green and player visible. When the GPS expires, AUTO shows the whole hole and hides the player. A manual camera stays in place.

- Tap and release on the map to pick a target. A drag of 10 pixels or more cancels the tap. The bottom credit line ignores taps.
- Use + and − to change levels. Zooming in prioritizes a visible target. With no target the first + centers the green. At 2× and 4× drag the terrain to look around. At 1× the entire hole is visible and panning is disabled.
- AUTO keeps the target, RESET clears it. Both resume following the player. Neither clears your tracked shot. BACK preserves manual zoom, selected target and pan.
- Where space allows, full-hole markers show distances to center. Other views have a scale bar. The provisional green outline is not a surveyed boundary.

### Simulation walkthrough

1. Tap RESET on the map, then tap the line halfway to the green. Note both yardages. Zoom and drag. The numbers should hold and the crosshair should move with the terrain. AUTO restores framing.
2. In TRACK SHOT press CLEAR then RESET GPS. Return to the map and tap RESET. Expect 1× and 487 yards to center.
3. In TRACK SHOT tap + MOVE 22 times from that starting position. Return to HOLE MAP for 2× and about 219 yards. Add 11 more moves to see 4× and about 85 yards. If you tap too quickly a press may be ignored. The simulated step is 12.16 yards.
4. To test with the PA1010D set SIMULATION_MODE to false and re-upload. Verify that one tap selects, a drag pans, and measurements resume when a fix is regained.

## How it works

- src/HoleMap.cpp rotates the local east/north plane onto the tee-to-center line and converts coordinates in both directions. The 480 by 188 map starts 48 pixels below the top of the display. On Hole 8 the midpoint is (258,98) in map pixels.
- src/MapDisplay.cpp draws the scene in four strips to limit RAM usage. It stores a tap in fixed map coordinates, separate from the player's coordinates. The custom target survives screen changes until a hole change, RESET or reboot. All distances use the existing Haversine implementation.
- src/main.cpp routes input and GPS updates. Simulation moves about 12.16 yards toward center per press and stops at center. Logging is controlled from Home.
- Run make test-map for just the new checks, or make test for all suites. The native tests do not exercise the touchscreen or display.

## Limits

The tee and three green coordinates come from manually selected map points. The fairway and bunker are mapped OSM features. The green outline is provisional. See data/hole8/README.md. The flag is not a daily pin location. At 1x map scale is about 1.28 yards per pixel, so a 5-pixel touch offset can shift the target by about 6.4 yards even before GPS error. A future accurately drawn outline needs georeferenced points along each boundary.

## Hazard distances

The map checks the straight line from the player to green center or to the selected target. A tap short of a hazard leaves the normal yardages in place. A tap inside a hazard extends the calculation to its far edge along the same line. The second leg to green center is displayed separately and is never included in this check.

FRONT is the distance to the first entry rounded down. CARRY is the distance to the far edge rounded up. Both are measured from the player in yards. White and orange dots mark the two crossings and can overlap at low zoom. The nearest crossed mapped bunker or water polygon wins. Hole 8 currently has one bunker and no mapped water. AT/IN means the line starts in the hazard or enters immediately. EDGE flags less than two yards through the polygon. This threshold is a visual warning only. These estimates include no safety margin, elevation correction or ball flight model.

### Simulation check

1. From a fresh boot select Jones Creek, choose Hole 8 and tap its map. Look for CENTER 487, FRONT 467 and CARRY 468 with an EDGE warning.
2. Tap BUNKER for a repeatable aim inside the bunker. Expect FRONT 462 and CARRY 473. Tap CENTER to restore the center line.
3. Tap the fairway halfway to the green. The hazard numbers should disappear.
4. From the initial tee position use + MOVE 33 times in TRACK SHOT. Reopen the map and select BUNKER. Expect TARGET 66, FRONT 61 and CARRY 72. Zoom and pan to verify the numbers remain stable.
5. Run make test-hazard for the geometry and course checks. Rerun after importing new course geometry. Updated polygons can change these expected readings.
