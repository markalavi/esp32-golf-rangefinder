"""Run real recorder and export code with host storage and simulated USB."""
import csv
import io
from pathlib import Path
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(root / "tools"))
import export_logs as usb


class Link:
    def __init__(self, process):
        self.p = process

    def write(self, data):
        self.p.stdin.write(data)
        self.p.stdin.flush()

    def readline(self):
        line = self.p.stdout.readline()
        if not line:
            raise RuntimeError("Recorder exited")
        return line


with tempfile.TemporaryDirectory() as directory:
    folder = Path(directory)
    with subprocess.Popen([str(root / "logger_tests")], cwd=folder,
                          stdin=subprocess.PIPE, stdout=subprocess.PIPE) as proc:
        try:
            port = Link(proc)
            port.write(b"!TIMING\n")
            assert port.readline().startswith(b"Battery gauge")
            assert port.readline().startswith(b"@TIMING loops=")
            sizes = usb.sessions(port)
            assert sorted(sizes) == [1, 2]
            for number, size in sorted(sizes.items()):
                data = usb.download(port, number, size)
                assert data == (folder / f"GL{number:06}.CSV").read_bytes()
                usb.save(folder / "export", number, data)
                rows = list(csv.DictReader(io.StringIO(data.decode())))
                assert all(None not in row and len(row) == 13 for row in rows)
                if number == 1:
                    assert len(rows) == 23 and rows[0]["elapsed_ms"] == "1000"
                    assert rows[-1]["source"] == "sim" and not rows[-1]["raw_lat"]
                else:
                    assert len(rows) == 4
                    assert rows[0]["filtered_lon"] == "-82.1000000"
                    assert rows[0]["battery_mv"] == "3830"
                    assert rows[1]["raw_lat"] and not rows[1]["filtered_lat"]
                    assert not rows[2]["raw_lon"] and not rows[2]["battery_pct"]
                    assert rows[3]["status"] == "no_data" and not rows[3]["utc_ms"]
        finally:
            proc.stdin.close()
        assert proc.wait(timeout=3) == 0
print("Logger session and USB round-trip checks passed.")
