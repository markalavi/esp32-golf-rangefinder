from pathlib import Path
import sys
import unittest

sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"tools"))
import check_timing
import export_logs


class Timing(unittest.TestCase):
    def test_midnight_and_gap(self):
        def row(t,u,status):
            return dict(elapsed_ms=t,utc_ms=u,status=status,source="gps")
        rows = [row(100,86399000,"accepted"),row(5100,"","no_data"),
                row(5700,0,"waiting"),row(5745,1000,"accepted")]
        # Use the CSV field representation for midnight.
        for r in rows:
            r["utc_ms"] = str(r["utc_ms"])
        result = check_timing.summarize(rows)
        self.assertEqual(result["continuous_gaps"],1)
        self.assertEqual(result["max_ms"],5600)
        self.assertEqual(result["bursts"],1)
        self.assertEqual(result["utc_steps"],2)

    def test_split_listing(self):
        class Serial:
            lines=iter([b"noise\n", b"@FIL", b"E 3 1024\n", b"@END\r\n"])
            def write(self,cmd):
                assert cmd == b"!LIST\n"
            def readline(self):
                return next(self.lines)
        self.assertEqual(export_logs.sessions(Serial()),{3:1024})

    def test_bad_block(self):
        class Serial:
            lines=iter([b"@DATA 3 0 61\n",b"@DATA 3 0 6162\n"])
            def write(self,cmd):
                assert cmd == b"!GET 3 0\n"
            def readline(self):
                return next(self.lines)
        self.assertEqual(export_logs.download(Serial(),3,2),b"ab")


if __name__=="__main__":
    unittest.main()
