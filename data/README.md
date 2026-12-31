# Jones Creek green targets

Edit [jones_creek.csv](jones_creek.csv). Leave an unknown hole blank. Each complete row needs a par, three distinct latitude/longitude pairs in decimal degrees and a source. West longitudes are negative. Pick front and back along the usual approach to the green. Use the green center regardless of the daily pin position.

Run `make course-data` to regenerate the headers, then `make check-course test`. Review and commit the CSV and generated header together. The generator checks the region and completeness, but cannot verify the points on the ground.

`JonesCreek::findGreen(number)` returns a pointer to the targets or `nullptr` for missing data. The current UI still opens Hole 8. Only Hole 8 has [map geometry](hole8/README.md). Its existing simulation anchor stays in the map manifest. If its center changes, update the manifest too and review the regenerated map.
