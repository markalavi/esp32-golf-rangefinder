import csv
import json
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
import optimize_gps as lab


class Replay(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.path = Path(temp.name) / "walk.csv"
        self.stops = [(60, 90), (120, "end")]
        self.grid = [(2, 0.5, 1), (5, 0.65, 2.5), (6, 0.35, 1.25)]
        self.write_walk()

    def write_walk(self, change_final=False, missing=False, source="gps"):
        with self.path.open("w", newline="") as f:
            writer = csv.writer(f)
            writer.writerow(lab.COLUMNS)
            for t in range(150):
                if missing and t == 75:
                    continue
                n = min(30, max(0, t - 30)) - min(30, max(0, t - 90))
                if change_final and t >= 120:
                    n += (t % 4) * 0.4
                lat = 33.1234567 + (n + (0.05 if t % 2 else -0.05)) / 111195
                writer.writerow(
                    [
                        1000 * t + 350,
                        source,
                        1000 * t,
                        1,
                        "accepted",
                        lat,
                        -80.2,
                        lat,
                        -80.2,
                        10,
                        1,
                        60,
                        3810,
                    ]
                )

    def test_grid(self):
        self.assertEqual(len(set(lab.GRID)), 420)
        self.assertTrue(all(s >= f > 0 and m > 0 for s, f, m in lab.GRID))

    def test_real_cpp_driver(self):
        frames = [
            (0, 0, 1, 9, 1, 0, 0),
            (1000, 1000, 1, 9, 1, 0, 0),
            (2000, 2000, 1, 9, 1, 0.001, 0),
            (6000, 6000, 1, 9, 1, 0.001, 0),
            (7000, 7000, 1, 9, 1, 0.001, 0),
        ]
        defaults, track = list(lab.replays(frames, []))[0]
        self.assertEqual(track, [None, (0, 0), None, None, (0.001, 0)])
        self.assertGreater(defaults[0], 0)

    def test_holdout_never_selects(self):
        a = lab.evaluate(self.path, 30, self.stops, self.grid)
        self.write_walk(change_final=True)
        b = lab.evaluate(self.path, 30, self.stops, self.grid)
        self.assertEqual(a[0]["selected"], b[0]["selected"])
        self.assertEqual(
            [x["train_rms_m"] for x in a[1]], [x["train_rms_m"] for x in b[1]]
        )
        self.assertNotEqual(
            a[0]["candidate"]["test_rms_m"], b[0]["candidate"]["test_rms_m"]
        )

    def test_settling_needs_three_and_resets_on_gap(self):
        self.assertAlmostEqual(lab.settle([0.2, 1.2, 4.2, 5.2, 6.2], [0] * 5), 4.2)
        self.assertIsNone(lab.settle([0, 1, 2, 3, 4], [0, 0, 1, 0, 0]))

    def test_rank(self):
        def record(scatter, settle):
            return dict(train_rms_m=scatter, train_worst_s=settle, train_first5_m=0)

        best = record(0.05, 2)
        ranked, _ = lab.select(
            [record(0.04, 3), record(0.11, 0), record(0, None), best]
        )
        self.assertIs(ranked[0], best)

    def test_fail_closed(self):
        self.write_walk(missing=True)
        with self.assertRaisesRegex(ValueError, "continuous"):
            lab.evaluate(self.path, 30, self.stops, self.grid)
        self.write_walk(source="sim")
        with self.assertRaisesRegex(ValueError, "live GPS"):
            lab.read_walk(self.path)

    def test_windows(self):
        self.assertEqual(
            lab.windows([0.35, 149.35], 30, [(60, 90), (120, 150)])[-1][1], 149.35
        )
        for stops in [[(60, 90)], [(28, 65), (120, 149)], [(60, 90), (120, 155)]]:
            with self.assertRaises(ValueError):
                lab.windows([0.35, 149.35], 30, stops)

    def test_locked_candidate(self):
        candidate = (6, 0.8, 3.0)
        data = lab.evaluate(self.path, 30, self.stops, candidate=candidate)
        self.assertTrue(data[0]["locked"])
        self.assertEqual(data[0]["selected"], candidate)
        self.assertEqual(len(data[1]), 2)
        with self.assertRaises(ValueError):
            lab.evaluate(self.path, 30, self.stops, candidate=(2, 0, 1))

    def test_report(self):
        data = lab.evaluate(self.path, 30, self.stops, self.grid)
        stem = lab.save(self.path, *data)
        self.assertEqual(
            json.loads(stem.with_suffix(".json").read_text())["matched"], 149
        )
        html = stem.with_suffix(".html").read_text()
        self.assertNotIn("33.123", html)
        self.assertNotIn("__DATA__", html)
        self.assertEqual(
            len(stem.with_suffix(".csv").read_text().splitlines()), len(data[1]) + 1
        )


if __name__ == "__main__":
    unittest.main()
