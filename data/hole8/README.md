# Offline map data · Jones Creek 8

The Python importer uses only the standard library. Run these commands at the project root with Python 3.9 or newer.

    python3 tools/import_hole.py --list
    make course-data
    open data/hole8/preview.svg
    make check-course
    make test

The two review messages are intentional. The generated header goes into firmware. The source XML, JSON manifest and SVG stay on your computer. The preview shows the geographic layer, not the pixel-exact device interface. See [the map guide](../../docs/MAP.md) for device checks.

## What the data says

[Hole 8](https://www.openstreetmap.org/way/1135820093) has ref 8 and par 5. Its endpoint and the manually supplied green center both lie in [way 1135820090](https://www.openstreetmap.org/way/1135820090). That object carries golf=tee. The local manifest draws it as a provisional green and preserves the original tag. The [surrounding fairway](https://www.openstreetmap.org/relation/19803011) is a relation with an outer apron and that inner ring. The inner shape is drawn last. Your back point falls just outside the provisional outline, within the apron. These mapped boundaries may predate the renovation. No upstream edits were made.

Four tee polygons, a fairway, an apron, one bunker and the provisional green are shown. No water was identified for this hole in the selected extract. Do not assume all hazards are mapped. The flag represents the stored center. Changing the background cannot change the front, center or back calculations. The projection moved 21 pixels right to fit the rearmost tee while preserving scale. Tap the middle of the line near screen (258,146) for two approximately 243-yard legs in simulation.

## Reproduce or inspect

jones.osm is a reduced XML extract of [this OSM API bounding box](https://api.openstreetmap.org/api/0.6/map?bbox=-82.1040,33.5508,-82.0992,33.5561). Only selected ways, their nodes, and the apron relation were retained. Copy a fresh OSM XML export to a separate file for comparison. Do not overwrite your snapshot before review.

    python3 tools/import_hole.py --osm fresh.osm --list
    python3 tools/import_hole.py --osm fresh.osm --header /tmp/test.h --preview /tmp/test.svg

Use --spec to pass a different manifest. The spec stores coordinates as [latitude, longitude], bounding box as west, south, east, north. Choose IDs explicitly and order features back to front. There is no automatic assignment to a hole, nor general multipolygon stitching. Choose closed outer and inner ways explicitly. Review differences before treating an outline as a green. The layer uses E7 integers (degrees times 10 million). The ESP32 projects them once, then fills between pairs of edge crossings on each horizontal row, in four 47-row strips. The renderer uses the existing projection for touch and GPS. For another hole, change both the preview anchors and the firmware course coordinates, select a new output header and wire its layer into that screen.

## Data license

© OpenStreetMap contributors. The OpenStreetMap extract and its derived geometry database (including the generated header data) are distributed under the [Open Database License 1.0](https://opendatacommons.org/licenses/odbl/1-0/). [OpenStreetMap copyright and attribution](https://www.openstreetmap.org/copyright). Keep these credits, the source extract and the conversion instructions with the data when sharing. The geographic anchors in spec.json are user-supplied reference points. The firmware code and map data are separate.
