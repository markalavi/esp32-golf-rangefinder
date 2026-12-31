"""Build an offline Jones Creek review sheet. Never edit the firmware input CSV."""
import argparse
import csv
import math
import sys
from pathlib import Path
import xml.etree.ElementTree as ET

if __package__:
    from .build_greens import DATA, ROOT, read_targets
    from .import_hole import contains, read_xml
else:
    from build_greens import DATA, ROOT, read_targets
    from import_hole import contains, read_xml

SNAPSHOT = ROOT / "data/osm/jones_creek.osm"
OUT = ROOT / "reports/course"
# Explicit exceptions only. Never infer greens from arbitrary tee polygons.
EXCEPTIONS = {8: 1135820090, 11: 1135823833}
HOLES = range(1, 19)
# Local course corrections, independent of the archived OSM tags.
PAR_OVERRIDES = {7: "4"}


def reduce_xml(source, destination):
    """Strip unrelated streets, buildings and personal metadata from an OSM export."""
    root = ET.parse(source).getroot()
    keep = []
    ids = set()
    for way in root.findall("way"):
        tags = {t.get("k"): t.get("v") for t in way.findall("tag")}
        if tags.get("golf") not in ("hole", "green") and int(way.get("id")) not in EXCEPTIONS.values():
            continue
        keep.append(way)
        ids.update(nd.get("ref") for nd in way.findall("nd"))
    out = ET.Element("osm", version="0.6", generator="Jones Creek review",
                     copyright="OpenStreetMap contributors",
                     license="https://opendatacommons.org/licenses/odbl/1-0/")
    for obj in [n for n in root.findall("node") if n.get("id") in ids] + keep:
        element = ET.SubElement(out, obj.tag, {k: v for k, v in obj.items()
                                if k in ("id", "version", "timestamp", "lat", "lon")})
        for child in obj:
            if child.tag == "nd" or child.get("k") in ("golf", "par", "ref"):
                ET.SubElement(element, child.tag, child.attrib)
    ET.indent(out)
    ET.ElementTree(out).write(destination, encoding="utf-8", xml_declaration=True)


def transect(route, ring):
    """Local metric coordinates. Positive x points toward the back of the green."""
    lat, lon = route[-1]
    north = math.pi * 6371000 / 180
    east = north * math.cos(math.radians(lat))
    for a, b in reversed(route[:-1]):
        dx, dy = (lon - b) * east, (lat - a) * north
        length = math.hypot(dx, dy)
        if length >= 1:
            break
    else:
        raise ValueError("No approach direction")
    u, v = dx / length, dy / length

    def local(point):
        y, x = (point[0] - lat) * north, (point[1] - lon) * east
        return u*x + v*y, u*y - v*x

    polygon = list(map(local, ring))
    if not contains(polygon, (0, 0)):
        raise ValueError("Route endpoint outside green")
    hits = []
    for (x, y), (a, b) in zip(polygon, polygon[1:] + polygon[:1]):
        if (y > 0) != (b > 0):
            hits.append(x - y * (a - x) / (b - y))
    if len(hits) != 2 or not min(hits) < 0 < max(hits):
        raise ValueError("Ambiguous approach line")
    front, back = sorted(hits)
    if not 5 < back - front < 80:
        raise ValueError("Check green depth")
    offsets = [front, (front + back)/2, back]
    coords = [(lat + v*x/north, lon + u*x/east) for x in offsets]
    return coords, polygon, offsets


def collect(path):
    nodes, ways = read_xml(path)
    routes, rings = {}, {}
    for wid, (tags, refs, _) in ways.items():
        kind = tags.get("golf")
        if kind == "hole":
            number = int(tags["ref"])
            if number in routes or number not in HOLES or tags["par"] not in ("3", "4", "5"):
                raise ValueError(f"Check route {wid}, hole {number}")
            routes[number] = wid, tags["par"], [nodes[i] for i in refs]
        elif kind == "green" or wid in EXCEPTIONS.values():
            if len(set(refs)) >= 3 and refs[0] == refs[-1]:
                rings[wid] = kind, [nodes[i] for i in refs[:-1]]
    if set(routes) != set(HOLES) or routes[8][0] != 1135820093:
        raise ValueError("Expected Jones Creek holes 1–18 including route 1135820093")
    result, used = {}, set()
    for number in HOLES:
        route_id, par, route = routes[number]
        par = PAR_OVERRIDES.get(number, par)
        matches = [wid for wid, (kind, ring) in rings.items()
                   if (kind == "green" or (kind == "tee" and EXCEPTIONS.get(number) == wid))
                   and contains(ring, route[-1])]
        if len(matches) != 1 or matches[0] in used:
            raise ValueError(f"Hole {number} requires a unique outline, found {matches}")
        wid = matches[0]
        used.add(wid)
        tag, ring = rings[wid]
        result[number] = (route_id, par, wid, tag, *transect(route, ring))
    return result


def diagram(polygon, offsets):
    # Rotate the last approach straight up, with a common scale for all holes.
    points = " ".join(f"{-y:.2f},{-x:.2f}" for x, y in polygon)
    dots = "".join(f'<circle cx="0" cy="{-x}" r="1.2" fill="#fff"/>'
                   f'<text x="2.5" y="{1-x}" font-size="3.3">{label}</text>'
                   for x, label in zip(offsets, ["F", "C", "B"]))
    return f"""<svg viewBox="-42 -42 84 84" role="img" aria-label="Approach from bottom">
    <polygon points="{points}" fill="#498562" stroke="#acf388" stroke-width=".6"/>
    <path d="M0 37V-37" stroke="#fff" stroke-width=".4" stroke-dasharray="1 1"/>
    <path d="M-2 34L0 31 2 34" fill="none" stroke="white" stroke-width=".6"/>
    <g fill="white">{dots}</g><circle r=".9" fill="#ffc24b"/>
    <path d="M-38 37h10" stroke="white" stroke-width=".5"/>
    <text x="-38" y="35" font-size="3" fill="white">10 m</text></svg>"""


def report(results, data, out):
    existing, _ = read_targets(data)
    with data.open(encoding="utf-8-sig", newline="") as f:
        rows = list(csv.reader(f))
    cards = []
    for n, (route, par, wid, tag, coords, poly, offsets) in results.items():
        if n in existing:
            par = existing[n][0]
        status = "Existing row retained" if n in existing else "Draft"
        if tag != "green":
            status += " · Check tee tag"
        elif n not in existing:
            values = [f"{x:.7f}" for pair in coords for x in pair]
            rows[n] = [str(n), par, *values, f"OSM way {wid} / route {route} / estimated"]
        depth = (offsets[-1] - offsets[0]) / .9144
        color = "warn" if tag != "green" else ""
        points = "".join(f"<div>{label} &nbsp; {a:.7f}, {b:.7f}</div>"
                         for label, (a, b) in zip("FCB", coords))
        cards.append(f"""<article class="{color}"><b>Hole {n:02} · Par {par}</b>
        <span>{depth:.1f} yd deep</span><p>{status}</p>{diagram(poly, offsets)}
        <section>{points}</section><a href="https://www.openstreetmap.org/way/{route}">Route</a>
        · <a href="https://www.openstreetmap.org/way/{wid}">Outline ({tag})</a></article>""")
    out.mkdir(parents=True, exist_ok=True)
    draft = out / "draft.csv"
    with draft.open("w", newline="") as f:
        csv.writer(f, lineterminator="\n").writerows(rows)
    checked, _ = read_targets(draft)
    page = """<!doctype html><meta charset="utf-8"><meta name="viewport" content="width=device-width">
    <title>Jones Creek | Green review</title><style>
    body{font:16px system-ui;color:#142f2c;background:#f1f5ef;margin:4% auto;width:92%;max-width:1150px}
    main{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(300px,100%),1fr));gap:15px}
    article{background:white;border-radius:14px;padding:18px;break-inside:avoid}
    article p{margin:6px 0 12px;color:#246044}.warn{background:#fff0d2}.warn p{color:#963c00}
    span{float:right;font-size:14px}svg{width:100%;background:#103b34;border-radius:8px}
    section{font:14px/1.6 monospace;margin:10px 0}a{color:#046359}p{line-height:1.5}
    </style><h1>Jones Creek · Green review</h1>
    <p>Approach from the bottom. White points show estimated front, midpoint and back.
    Gold marks the route endpoint. Depth is measured along the final approach.
    These diagrams always show OSM estimates, even when the CSV keeps a manual row.</p>
    <p>Amber cards need review. Tee outlines never supply new draft rows.
    <a href="https://www.openstreetmap.org/copyright">© OpenStreetMap contributors · ODbL 1.0</a></p>
    <main>""" + "".join(cards) + "</main>"
    (out / "review.html").write_text(page, encoding="utf-8")
    print(f"{len(results)} routes | {len(checked)-len(existing)} new rows | {len(existing)} retained")
    print("Blank holes:", sorted(set(HOLES) - checked.keys()))
    print(out / "review.html")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--osm", type=Path, default=SNAPSHOT)
    args = parser.parse_args()
    try:
        results = collect(args.osm)
        if args.osm.resolve() != SNAPSHOT.resolve():
            OUT.mkdir(parents=True, exist_ok=True)
            reduce_xml(args.osm, OUT / "snapshot.osm")
        report(results, DATA, OUT)
    except (ValueError, KeyError, OSError, ET.ParseError, IndexError) as error:
        sys.exit(f"Review stopped: {error}")
