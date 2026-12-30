"""Copy stopped rangefinder sessions over USB. Never deletes device files."""
import argparse
import csv
import io
from pathlib import Path
import time
import re

HEADER = "elapsed_ms,source,utc_ms,fix,status,raw_lat,raw_lon,filtered_lat,filtered_lon,satellites,hdop,battery_pct,battery_mv"


def replies(port, timeout=5):
    """Wait for whole frames. USB reads can split a line across timeouts."""
    deadline = time.monotonic() + timeout
    pending = bytearray()
    while time.monotonic() < deadline:
        pending.extend(port.readline())
        if len(pending) > 8192:
            pending.clear()
        while b"\n" in pending:
            line, _, pending = pending.partition(b"\n")
            line = bytes(line).strip(b"\r\x00 ")
            # Ignore boot/diagnostic text before a protocol marker.
            index = line.find(b"@")
            if index < 0:
                continue
            frame = line[index:]
            if frame.startswith(b"@ERR"):
                raise RuntimeError(frame.decode(errors="replace"))
            yield frame


def sessions(port):
    last = "no complete listing"
    for attempt in range(3):
        if attempt:
            time.sleep(.25)
            port.reset_input_buffer()
        port.write(b"!LIST\n")
        items = {}
        for frame in replies(port):
            if frame == b"@END":
                return items
            m = re.fullmatch(rb"@FILE\s+(\d+)\s+(\d+)",frame)
            if not m:
                last = "unexpected frame " + repr(frame[:45])
                break
            number, size = map(int,m.groups())
            items[number] = size
    raise ValueError("Listing failed after three attempts: " + last)


def read_block(port, number, offset, expected):
    last = "no matching response"
    for _ in range(3):
        port.write(f"!GET {number} {offset}\n".encode())
        for frame in replies(port):
            if not frame.startswith(b"@DATA"):
                continue
            parts = frame.split()
            if len(parts) != 4:
                last = "malformed data frame"
                break
            if parts[1:3] != [str(number).encode(),str(offset).encode()]:
                continue
            if len(parts[3]) != 2 * expected or not re.fullmatch(rb"[0-9a-fA-F]+",parts[3]):
                last = "incorrect block length or non-hex data"
                break
            return bytes.fromhex(parts[3].decode("ascii"))
    raise ValueError(f"Session {number} at byte {offset}: {last}. Device copy unchanged.")


def download(port, number, size):
    data = bytearray()
    while len(data) < size:
        data.extend(read_block(port, number, len(data), min(512, size-len(data))))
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
    parser.add_argument("--size", type=int, help="Use the size reported by --list and skip listing")
    args = parser.parse_args()
    if args.size is not None and (not args.id or args.list or not 0 < args.size <= 983040):
        parser.error("--size needs --id and the listed byte count, without --list")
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
        files = {args.id: args.size} if args.size is not None else sessions(link)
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
                data = download(link, number, size)
                if args.size is not None:
                    if not data.startswith(HEADER.encode() + b"\n") or not data.endswith(b"\n"):
                        raise ValueError("Incomplete session or unexpected CSV header. Check the listed size.")
                    rows = list(csv.reader(io.StringIO(data.decode("ascii"))))
                    if len(rows) < 2 or any(len(row) != 13 for row in rows):
                        raise ValueError("Unexpected CSV row count or fields. Device copy unchanged.")
                save(Path("gps_logs"), number, data)


if __name__ == "__main__":
    try:
        main()
    except (OSError, RuntimeError, ValueError) as exc:
        raise SystemExit(f"Export stopped: {exc}")
