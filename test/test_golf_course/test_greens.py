import csv
import tempfile
import unittest
from pathlib import Path

from tools.build_greens import DATA, generate


class GreenTableTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.path = Path(temp.name) / "test.csv"
        with DATA.open() as stream:
            self.rows = list(csv.reader(stream))
        for i in range(1, 19):
            if i != 8:
                self.rows[i] = [str(i)] + [""] * 8

    def render(self):
        with self.path.open("w") as stream:
            csv.writer(stream).writerows(self.rows)
        return generate(self.path)

    def test_blank_and_added_hole(self):
        self.assertNotIn("{1, 4,", self.render())
        self.rows[1] = ["1", "4", "33.55", "-82.1", "33.5501", "-82.1",
                        "33.5502", "-82.1", "fixture"]
        self.assertIn("{1, 4,", self.render())

    def test_invalid_rows(self):
        duplicate = ["1"] + self.rows[8][1:]
        for index, value in [(0, "2"), (1, ""), (2, "nan"), (3, "82.1"), (8, ""), (0, "1")]:
            self.rows[1] = duplicate.copy()
            self.rows[1][index] = value
            with self.subTest(index=index, value=value), self.assertRaises(ValueError):
                self.render()
