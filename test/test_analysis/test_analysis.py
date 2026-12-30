import csv
import json
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"tools"))
import analyze_logs as lab


def sample(t, raw=0, filtered=0, status="accepted"):
    def coords(m):
        return ["",""] if m is None else [m/111194.92664456,0]
    return [t*1000,"gps",t*1000,1,status,*coords(raw),*coords(filtered),9,0.9,60,3810]


class Analysis(unittest.TestCase):
    def setUp(self):
        tmp=tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.path=Path(tmp.name)/"test.csv"

    def read(self,records):
        with self.path.open("w",newline="") as f:
            csv.writer(f).writerows([lab.COLUMNS,*records])
        return lab.read_log(self.path)

    def test_sim(self):
        def sim(t,x):
            return [t,"sim","","","simulated","","",x,0,"","",60,3810]
        rows=self.read([sim(1000,0),sim(2000,.001)])
        s=lab.analyze(rows,known=121.6)
        self.assertAlmostEqual(s["signed_error_yd"],0,delta=.01)
        self.assertEqual(s["mean_interval_ms"],1000)
        with self.assertRaises(ValueError):
            lab.analyze(rows,stationary=True)

    def test_scatter_does_not_equal_accuracy(self):
        rows=self.read([sample(1,-2,9),sample(2,2,11)])
        s=lab.analyze(rows,stationary=True,reference=(0,0))
        self.assertAlmostEqual(s["raw_scatter_m"]["rms"],2)
        self.assertAlmostEqual(s["point_scatter_m"]["p95"],1)
        self.assertAlmostEqual(s["scatter_reduction_pct"],50)
        self.assertAlmostEqual(s["point_reference_m"]["rms"],101**.5)

    def test_rejections(self):
        rows=self.read([sample(1),sample(2,100,None,"jump"),sample(5)])
        s=lab.analyze(rows,stationary=True)
        self.assertEqual(s["usable"],2)
        self.assertIsNone(s["scatter_reduction_pct"])
        self.assertEqual(s["gaps_over_1500ms"],1)
        self.assertEqual(s["raw_scatter_m"]["rms"],0)

    def test_no_fix(self):
        s=lab.analyze(self.read([[2500,"gps","","","no_data","","","","","","","",""]]))
        self.assertIsNone(s["displacement_yd"])
        self.assertIsNone(s["max_interval_ms"])

    def test_stop(self):
        rows=self.read([sample(t,0,max(0,3-t)) for t in range(13)])
        self.assertEqual(lab.analyze(rows,stops=[(0,12)])["stops"][0]["settling_s"],3)
        with self.assertRaises(ValueError):
            lab.analyze(rows,stops=[(0,16)])

    def test_errors(self):
        for records in ([], [sample(1)[:-1]], [sample(2),sample(1)],
                        [sample(1,float("nan"))], [sample(1,None,0)]):
            with self.assertRaises(ValueError):
                self.read(records)

    def test_report(self):
        records=[sample(t) for t in range(4)]
        for r in records:
            r[5]=r[7]=33.1234567
        rows=self.read(records)
        s=lab.analyze(rows,stationary=True)
        lab.write_report(self.path,self.path.parent,s,rows)
        html=self.path.with_suffix(".html").read_text()
        self.assertNotIn("33.1234567",html)
        self.assertNotIn("__PAYLOAD__",html)
        self.assertEqual(json.loads(self.path.with_suffix(".json").read_text())["usable"],4)


if __name__=="__main__":
    unittest.main()
