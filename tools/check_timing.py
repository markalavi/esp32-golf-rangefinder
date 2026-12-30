"""Compare GPS UTC cadence with local GGA processing times, without printing locations."""
import argparse
import csv
from collections import Counter
from pathlib import Path
from statistics import median
import time

DAY = 86400000


def summarize(rows):
    samples = [r for r in rows if r["source"] == "gps" and r["utc_ms"]]
    if len(samples) < 2:
        raise ValueError("Need two or more live fixes with UTC")
    utc = [int(r["utc_ms"]) for r in samples]
    local = [int(r["elapsed_ms"]) for r in samples]
    receiver = [(b-a) % DAY for a,b in zip(utc,utc[1:])]
    arrival = [b-a for a,b in zip(local,local[1:])]
    if min(arrival) < 0:
        raise ValueError("Elapsed timestamps out of order")
    result = Counter(r["status"] for r in rows)
    return dict(samples=len(samples), accepted=result["accepted"],
                no_data=result["no_data"], waiting=result["waiting"], jump=result["jump"],
                median_ms=median(arrival), max_ms=max(arrival),
                bursts=sum(x<250 for x in arrival), gaps=sum(x>1500 for x in arrival),
                timeout_gaps=sum(x>=3500 for x in arrival),
                utc_steps=sum(x==1000 for x in receiver),
                continuous_gaps=sum(a>=3500 and u==1000 for a,u in zip(arrival,receiver)))


def report(path):
    with path.open(newline="",encoding="utf-8-sig") as f:
        r = summarize(list(csv.DictReader(f)))
    print(f"\n{path.name} | {r['samples']} timestamped GPS rows | {r['accepted']} accepted")
    print(f"Receiver steps exactly 1 s: {r['utc_steps']}/{r['samples']-1}")
    print(f"Processing intervals: median {r['median_ms']:g} ms, maximum {r['max_ms']} ms")
    print(f"Under 250 ms: {r['bursts']} | Over 1500 ms: {r['gaps']} | At least 3500 ms: {r['timeout_gaps']}")
    print(f"Timeout-length gaps with 1 s receiver step: {r['continuous_gaps']}")
    print(f"no_data: {r['no_data']} | waiting: {r['waiting']} | jump: {r['jump']}")


def fetch(port):
    import serial
    from serial.tools import list_ports
    import export_logs as usb
    if not port:
        ports = [p.device for p in list_ports.comports()
                 if p.device.startswith(("/dev/cu.usbmodem","/dev/ttyACM"))]
        if len(ports) != 1:
            raise ValueError(f"Use --port to select a Feather. Found {ports}")
        port = ports[0]
    with serial.Serial(port,115200,timeout=1,write_timeout=3) as link:
        time.sleep(1)
        link.reset_input_buffer()
        link.write(b"!TIMING\n")
        frame = next((line for line in usb.replies(link) if line.startswith(b"@TIMING ")),None)
        if frame is None:
            raise RuntimeError("No timing reply. Check firmware and close Serial Monitor.")
        print("Most recent recording in RAM (durations in ms):")
        print(frame.decode("ascii"))
        if b"loops=0 " in frame:
            print("No loop timings retained after restart. CSV timing still available.")
        files = usb.sessions(link)
        if not files:
            raise ValueError("No saved sessions")
        number = max(files)
        data = usb.download(link,number,files[number])
        folder = Path("gps_logs")
        usb.save(folder,number,data)
        return folder/f"GL{number:06}.csv"


if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("files",type=Path,nargs="*")
    ap.add_argument("--fetch",action="store_true",help="Read loop maxima and copy the highest numbered CSV")
    ap.add_argument("--port")
    args = ap.parse_args()
    if not args.fetch and not args.files:
        ap.error("provide a live CSV or use --fetch")
    try:
        for path in args.files:
            report(path)
        if args.fetch:
            report(fetch(args.port))
    except (ValueError,KeyError,OSError,RuntimeError) as exc:
        raise SystemExit(f"Timing check stopped: {exc}")
