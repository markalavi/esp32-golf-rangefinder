"""Turn a rangefinder CSV into an offline report and a JSON summary."""
import argparse
import csv
import json
import math
from collections import Counter
from html import escape
from pathlib import Path
from statistics import mean, median

COLUMNS = ("elapsed_ms,source,utc_ms,fix,status,raw_lat,raw_lon,filtered_lat,"
           "filtered_lon,satellites,hdop,battery_pct,battery_mv").split(",")
R = 6371000.0
YARD = 0.9144


def number(value, low, high):
    if value == "":
        return None
    x = float(value)
    if not low <= x <= high:
        raise ValueError(f"invalid number {value!r}")
    return x


def position(row, prefix):
    lat = number(row[prefix+"_lat"], -90, 90)
    lon = number(row[prefix+"_lon"], -180, 180)
    if (lat is None) != (lon is None):
        raise ValueError("incomplete coordinate pair")
    return None if lat is None else (lat, lon)


def read_log(path):
    rows = []
    with path.open(encoding="utf-8-sig", newline="") as f:
        reader = csv.DictReader(f)
        if reader.fieldnames != COLUMNS:
            raise ValueError("expected the 13-column rangefinder header")
        for line, r in enumerate(reader, 2):
            try:
                if None in r or None in r.values():
                    raise ValueError("wrong field count")
                ms = int(r["elapsed_ms"])
                if ms < 0 or (rows and ms < rows[-1]["ms"]):
                    raise ValueError("elapsed time went backwards")
                source, status = r["source"], r["status"]
                if source not in ("sim","gps") or (rows and source != rows[0]["source"]):
                    raise ValueError("unknown or mixed source")
                raw, point = position(r,"raw"), position(r,"filtered")
                if source == "sim":
                    if status != "simulated" or point is None:
                        raise ValueError("invalid simulation row")
                    raw = None
                elif status == "accepted":
                    if r["fix"] != "1" or raw is None or point is None:
                        raise ValueError("accepted row needs a fix and both positions")
                else:
                    raw = point = None  # Never compare rejected samples to stale fixes.
                rows.append(dict(ms=ms, source=source, status=status, raw=raw, point=point,
                                 sats=number(r["satellites"],0,255), hdop=number(r["hdop"],0,999),
                                 pct=number(r["battery_pct"],0,100), mv=number(r["battery_mv"],0,5000)))
            except ValueError as exc:
                raise ValueError(f"line {line}: {exc}") from exc
    if not rows:
        raise ValueError("session contains no samples")
    return rows


def distance(a, b):
    lat, lon = map(math.radians, a)
    end, east = map(math.radians, b)
    h = math.sin((lat-end)/2)**2 + math.cos(lat)*math.cos(end)*math.sin((lon-east)/2)**2
    return 2 * R * math.asin(math.sqrt(min(1,h)))


def local(p, origin):
    """Local east and north in metres, for golf-scale plots and scatter."""
    east = math.remainder(p[1]-origin[1],360)
    return (R * math.radians(east) * math.cos(math.radians(origin[0])),
            R * math.radians(p[0]-origin[0]))


def center(points):
    return tuple(map(mean,zip(*points)))


def stats(values):
    if not values:
        return None
    return dict(mean=mean(values), rms=math.sqrt(mean(v*v for v in values)),
                p95=sorted(values)[math.ceil(.95*len(values))-1], maximum=max(values))


def stop_metrics(rows, start, end):
    # The final five seconds approximate the eventual resting position.
    fixes = [r for r in rows if start <= r["ms"]/1000 <= end and r["point"]]
    tail = [r["xy"] for r in fixes if r["ms"]/1000 >= end-5]
    if end-start < 10 or len(tail)<4 or len(fixes)<8:
        raise ValueError("each stop needs at least 10 seconds and sufficient accepted fixes")
    target = center(tail)
    near = []
    for r in fixes:
        if math.dist(r["xy"],target) > YARD or (near and r["ms"]-near[-1] > 1500):
            near = []
        if math.dist(r["xy"],target) <= YARD:
            near.append(r["ms"])
        if len(near) == 3:
            return near[0]/1000-start
    return None


def analyze(rows, stationary=False, reference=None, stops=(), known=None):
    sim = rows[0]["source"] == "sim"
    if sim and (stationary or reference or stops):
        raise ValueError("stationary and stop analyses require live GPS data")
    if reference and not stationary:
        raise ValueError("use --stationary with --reference")
    if stationary and (known is not None or stops):
        raise ValueError("use separate stationary and movement analyses")
    if reference and not (-90 <= reference[0] <= 90 and -180 <= reference[1] <= 180):
        raise ValueError("invalid reference latitude or longitude")
    fixes = [r for r in rows if r["point"]]
    if stationary and len(fixes)<2:
        raise ValueError("stationary analysis needs at least two accepted fixes")
    intervals = [b["ms"]-a["ms"] for a,b in zip(rows,rows[1:])]
    summary = dict(source=rows[0]["source"], samples=len(rows), usable=len(fixes),
                   statuses=dict(Counter(r["status"] for r in rows)),
                   last_elapsed_s=rows[-1]["ms"]/1000,
                   span_s=(rows[-1]["ms"]-rows[0]["ms"])/1000,
                   mean_interval_ms=mean(intervals) if intervals else None,
                   max_interval_ms=max(intervals,default=None),
                   gaps_over_1500ms=sum(t>1500 for t in intervals),
                   displacement_yd=None, stationary=stationary)
    for key in ("mv","pct","sats","hdop"):
        values = [r[key] for r in rows if r[key] is not None]
        if values:
            summary[key] = dict(first=values[0],last=values[-1],minimum=min(values),
                                maximum=max(values),median=median(values))
    if fixes:
        origin = fixes[0]["point"]
        for r in fixes:
            r["xy"] = local(r["point"],origin)
            r["yd"] = distance(origin,r["point"])/YARD
            if r["raw"]:
                r["raw_xy"] = local(r["raw"],origin)
                r["raw_yd"] = distance(origin,r["raw"])/YARD
        if len(fixes)>1:
            summary["displacement_yd"] = fixes[-1]["yd"]
    if known is not None:
        if not math.isfinite(known) or known<=0 or len(fixes)<2:
            raise ValueError("supply positive known yards and at least two positions")
        summary["known_yd"] = known
        summary["signed_error_yd"] = summary["displacement_yd"] - known
    if stationary:
        for key, coord in (("raw","raw_xy"),("point","xy")):
            middle = center(r[coord] for r in fixes)
            for r in fixes:
                r[key+"_radius"] = math.dist(r[coord],middle)
            summary[key+"_scatter_m"] = stats([r[key+"_radius"] for r in fixes])
            if reference:
                summary[key+"_reference_m"] = stats([distance(reference,r[key]) for r in fixes])
        base = summary["raw_scatter_m"]["rms"]
        summary["scatter_reduction_pct"] = 100*(1-summary["point_scatter_m"]["rms"]/base) if base>1e-9 else None
    summary["stops"] = []
    for start,end in stops:
        if not 0 <= start < end <= summary["last_elapsed_s"]:
            raise ValueError("stop window outside session")
        summary["stops"].append(dict(start=start,end=end,settling_s=stop_metrics(rows,start,end)))
    return summary


def write_report(path, output, summary, rows):
    # Export only relative coordinates, even when a surveyed reference is used.
    samples = []
    for r in rows:
        item = {k:v for k,v in r.items() if k not in ("point","raw","source")}
        item["dt"] = r["ms"]-samples[-1]["ms"] if samples else None
        item["v"] = r["mv"]/1000 if r["mv"] is not None else None
        samples.append(item)
    data = json.dumps([summary,samples],separators=(",",":"),allow_nan=False).replace("<","\\u003c")
    template = Path(__file__).with_name("report_template.html").read_text(encoding="utf-8")
    html = template.replace("__SESSION__",escape(path.stem)).replace("__PAYLOAD__",data)
    output.mkdir(parents=True,exist_ok=True)
    (output/(path.stem+".html")).write_text(html,encoding="utf-8")
    (output/(path.stem+".json")).write_text(json.dumps(summary,indent=2,allow_nan=False)+"\n",encoding="utf-8")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("file",type=Path)
    parser.add_argument("--stationary",action="store_true",help="Entire live recording was stationary")
    parser.add_argument("--reference",nargs=2,type=float,metavar=("LAT","LON"))
    parser.add_argument("--stop",nargs=2,type=float,action="append",default=[],metavar=("START_S","END_S"))
    parser.add_argument("--known-yards",type=float,help="Independent straight-line endpoint distance")
    args = parser.parse_args()
    try:
        rows = read_log(args.file)
        s = analyze(rows,args.stationary,args.reference,args.stop,args.known_yards)
        output = args.file.parent / "reports"
        write_report(args.file,output,s,rows)
    except (OSError,ValueError,csv.Error) as exc:
        parser.error(str(exc))
    print(f"{s['source']} | {s['samples']} rows | {s['usable']} usable | {s['span_s']:.3f} s between first and last")
    if s["displacement_yd"] is not None:
        print(f"Endpoint displacement: {s['displacement_yd']:.2f} yd")
    if args.stationary:
        print(f"Radial scatter RMS: {s['raw_scatter_m']['rms']:.3f} m raw, {s['point_scatter_m']['rms']:.3f} m filtered")
    print(output/(args.file.stem+".html"))
    print(output/(args.file.stem+".json"))


if __name__ == "__main__":
    main()
