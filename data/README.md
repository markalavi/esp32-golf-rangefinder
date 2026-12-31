# Jones Creek green targets

Edit [jones_creek.csv](jones_creek.csv). Leave an unknown hole blank. Each complete row needs a par, three distinct latitude/longitude pairs in decimal degrees and a source. West longitudes are negative. Pick front and back along the usual approach to the green. Use the green center regardless of the daily pin position.

Run `make course-data` to regenerate the headers, then `make check-course test`. Review and commit the CSV and generated header together. The generator checks the region and completeness, but cannot verify the points on the ground.

`JonesCreek::findGreen(number)` returns a pointer to the targets or `nullptr` for missing data. The UI starts on Hole 1 after course selection. All 18 holes have [detailed maps](../docs/MAP.md). Hole 8 keeps its original simulation anchor in the map manifest. If its center changes, update the manifest too and review the regenerated map.

## Collect green candidates from OpenStreetMap

Run `make review-course` from the project root, then open `reports/course/review.html`.
The offline snapshot includes 18 numbered routes. For each route the importer finds
the closed green way containing its endpoint. It intersects the last approach line
with the outline in a local metric plane. Front is the entry point, back is the
exit point and center is their midpoint. These are estimates along one fixed
direction. They do not track daily pin positions or change with player bearing.

Compare each card with the linked OSM ways and local knowledge. The diagrams show
the OSM estimates even for Hole 8. On 8 and 11, the route ends inside an outline
tagged tee. The importer shows these two specific outlines for inspection only.
It preserves existing complete CSV rows. Missing, shared or ambiguous outlines
stop the run. This importer handles closed ways, not relation-only greens.

Copy approved rows from `reports/course/draft.csv` into `data/jones_creek.csv`.
Keep the source column. Review files are overwritten on every run. Use
`make course-data` and `make check-course test` after editing the tracked CSV.
No review step writes to the firmware table.

### Source and refresh

[© OpenStreetMap contributors](https://www.openstreetmap.org/copyright).
The [reduced snapshot](osm/jones_creek.osm) and derived OSM coordinates are
available under [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/).
Retain attribution when distributing OSM data or displaying it in the device UI.

The original [Jones Creek XML export](https://api.openstreetmap.org/api/0.6/map?bbox=-82.119,33.543,-82.091,33.566)
covers the course and nearby streets. For an occasional update, save a fresh
OSM XML export outside the repository and run
`python3 tools/collect_greens.py --osm /path/to/export.osm`. Inspect the report
and compare `reports/course/snapshot.osm` with the tracked snapshot before replacing
it. If tags change, review the exception list and snapshot tests together.

## Jones Creek validation

The table includes all 18 holes. Keep every row populated for the full course check.
Run `make check-course` to check the generated files and compare the targets with
the offline snapshot. Each center must lie inside its assigned polygon, the points
must be ordered along the final approach, and depth must be between 5 and 80 m.
These bounds catch input mistakes. Agreement with the same source used to generate
a row cannot measure absolute accuracy.

Hole 8 retains the manual positions. On Hole 11, [route 1135823835](https://www.openstreetmap.org/way/1135823835)
ends inside [way 1135823833](https://www.openstreetmap.org/way/1135823833).
The polygon is tagged tee but appears as an inner ring of
[fairway relation 19803022](https://www.openstreetmap.org/relation/19803022)
next to a bunker. Its approach depth is about 30 yards. Treat the row as provisional.
The importer still refuses to turn arbitrary tee outlines into greens.

The [club describes a 2025 renovation](https://jonescreekgolfcourse.com/golf-course/).
Check the current boundaries in the field, especially 8 and 11. Hole 7 plays as
a par 4 per local confirmation. The importer overrides the par 5 in the original
OSM snapshot. Both nines total 36 for a course par of 72.
