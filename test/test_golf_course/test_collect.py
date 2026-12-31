import csv
import tempfile
import unittest
from pathlib import Path

from tools.collect_greens import DATA, SNAPSHOT, collect, report, transect


class TestCollection(unittest.TestCase):
    def test_approach_direction_and_midpoint(self):
        ring = [(-.0001, -.0001), (-.0001, .0001), (.0001, .0001), (.0001, -.0001)]
        for direction in [-1, 1]:
            points, _, _ = transect([(0, -.001*direction), (0, .00003)], ring)
            self.assertAlmostEqual(points[0][1], -.0001*direction)
            self.assertAlmostEqual(points[1][1], 0)
            self.assertAlmostEqual(points[2][1], .0001*direction)

    def test_bad_approach(self):
        with self.assertRaises(ValueError):
            transect([(0, 0), (0, 0)], [])

    def test_snapshot_and_review(self):
        results = collect(SNAPSHOT)
        self.assertEqual(len(results), 18)
        self.assertEqual([n for n, row in results.items() if row[3] != "green"], [8, 11])
        with tempfile.TemporaryDirectory() as directory:
            out = Path(directory)
            rows = list(csv.reader(DATA.read_text().splitlines()))
            for i in range(1, 19):
                if i != 8:
                    rows[i] = [str(i)] + [""] * 8
            source = out / "source.csv"
            with source.open("w") as stream:
                csv.writer(stream).writerows(rows)
            before = source.read_bytes()
            report(results, source, out)
            self.assertEqual(before, source.read_bytes())
            draft = list(csv.reader((out / "draft.csv").read_text().splitlines()))
            self.assertEqual(draft[7][1], "4")
            self.assertIn("Hole 07 · Par 4", (out / "review.html").read_text())
            self.assertEqual(draft[8], rows[8])
            self.assertEqual(draft[11], rows[11])
            self.assertEqual(sum(bool(row[1]) for row in draft[1:]), 17)
            self.assertEqual((out / "review.html").read_text().count("<article "), 18)
