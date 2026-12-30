"""Copy stopped rangefinder sessions over USB. Never deletes device files."""
import argparse
import csv
import io
from pathlib import Path
import time

HEADER = "elapsed_ms,source,utc_ms,fix,status,raw_lat,raw_lon,filtered_lat,filtered_lon,satellites,hdop,battery_pct,battery_mv"


def reply(port):
    deadline = time.monotonic() + 8
    while time.monotonic() < deadline:
        line = port.readline()
        if line.startswith(b"@ERR"):
            raise RuntimeError(line.decode(errors="replace").strip())
        if line.startswith(b"@"):
            return line.decode("ascii").strip().split()
    raise RuntimeError("No reply. Stop recording and close PlatformIO Serial Monitor.")


def sessions(port):
    port.write(b"!LIST\n")
    items = {}
    while True:
        words = reply(port)
        if words == ["@END"]:
            return items
        if len(words) != 3 or words[0] != "@FILE":
            raise ValueError("Invalid file listing")
        items[int(words[1])] = int(words[2])


def download(port, number, size):
    data = bytearray()
    while len(data) < size:
        offset = len(data)
        port.write(f"!GET {number} {offset}\n".encode())
        words = reply(port)
        if len(words) != 4 or words[:3] != ["@DATA", str(number), str(offset)]:
            raise ValueError("Unexpected block. Retry with recording stopped.")
        block = bytes.fromhex(words[3])
        if not block or offset + len(block) > size:
            raise ValueError("Wrong byte count")
        data.extend(block)
    return bytes(data)


def save(folder, number, data):
    folder.mkdir(exist_ok=True)
    path = folder / f"GL{number:06}.csv"
    if path.exists():
        if path.read_bytes() != data:
            raise RuntimeError(f"Local {path} differs. Move it before retrying.")
    else:
        with path.open("xb") as out:
            out.write(data)
    try:
        rows = csv.reader(io.StringIO(data.decode("ascii")))
        if next(rows, []) != HEADER.split(",") or not data.endswith(b"\n"):
            raise ValueError
        count = 0
        for row in rows:
            if len(row) != 13:
                raise ValueError
            count += 1
    except (ValueError, csv.Error):
        print(f"{path}: incomplete or damaged CSV, original bytes preserved")
        return
    print(f"{path}: {count} rows, {len(data)} bytes")


def main():
    import serial
    from serial.tools import list_ports
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", help="Serial port, e.g. /dev/cu.usbmodem101")
    parser.add_argument("--id", type=int, help="Copy only this session number")
    parser.add_argument("--list", action="store_true", help="Only list files")
    args = parser.parse_args()
    candidates = [p.device for p in list_ports.comports()
                  if p.device.startswith(("/dev/cu.usbmodem", "/dev/ttyACM"))]
    port = args.port
    if not port:
        if len(candidates) != 1:
            parser.error(f"Specify --port. Detected {candidates}")
        port = candidates[0]
    with serial.Serial(port, 115200, timeout=1, write_timeout=3) as link:
        time.sleep(1)
        link.reset_input_buffer()
        files = sessions(link)
        if not files:
            print("No recorded sessions.")
        if args.id is not None and args.id not in files:
            parser.error("Session not found")
        for number, size in sorted(files.items()):
            if args.id is not None and args.id != number:
                continue
            if args.list:
                print(f"Session {number}: {size} bytes")
            else:
                save(Path("gps_logs"), number, download(link, number, size))


if __name__ == "__main__":
    try:
        main()
    except (OSError, RuntimeError, ValueError) as exc:
        raise SystemExit(f"Export stopped: {exc}")
