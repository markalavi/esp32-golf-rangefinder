"""Compare the reviewed target table with the offline Jones Creek geometry."""
import math
import sys

if __package__:
    from .build_greens import DATA, read_targets
    from .collect_greens import HOLES, SNAPSHOT, collect
    from .import_hole import read_xml, contains
else:
    from build_greens import DATA, read_targets
    from collect_greens import HOLES, SNAPSHOT, collect
    from import_hole import read_xml, contains


def vector(origin, point):
    scale = math.pi * 6371000 / 180
    return ((point[1] - origin[1]) * scale * math.cos(math.radians(origin[0])),
            (point[0] - origin[0]) * scale)


def check_points(points, route, ring):
    origin = route[-1]
    dx, dy = vector(route[-2], origin)
    length = math.hypot(dx, dy)
    if length < 1:
        raise ValueError("Approach too short to check")
    xyz = [vector(origin, point) for point in points]
    front, center, back = [(x*dx + y*dy)/length for x, y in xyz]
    if not front < center < back:
        raise ValueError("Front, center and back out of approach order")
    if not contains(ring, points[1]):
        raise ValueError("Center outside mapped outline")
    depth = math.dist(xyz[0], xyz[2])
    if not 5 < depth < 80:
        raise ValueError("Check green depth")
    return depth, math.hypot(*xyz[1])


def validate(path=DATA):
    targets, _ = read_targets(path)
    if set(targets) != set(HOLES):
        raise ValueError(f"Missing holes {sorted(set(HOLES) - targets.keys())}")
    nodes, ways = read_xml(SNAPSHOT)
    rows = {}
    for number, (route, _, wid, tag, estimated, _, _) in collect(SNAPSHOT).items():
        points = targets[number][1]
        line = [nodes[i] for i in ways[route][1]]
        ring = [nodes[i] for i in ways[wid][1][:-1]]
        try:
            depth, offset = check_points(points, line, ring)
        except ValueError as exc:
            raise ValueError(f"Hole {number}: {exc}") from exc
        differences = [math.hypot(*vector(a, b)) for a, b in zip(points, estimated)]
        rows[number] = depth, offset, differences, tag
    return rows


if __name__ == "__main__":
    try:
        results = validate()
    except ValueError as exc:
        sys.exit(str(exc))
    print("Hole | Depth yd | Center to route end m | Front/center/back vs OSM m | Tag")
    for n, (depth, offset, differences, tag) in results.items():
        errors = " / ".join(f"{d:.1f}" for d in differences)
        print(f"{n:4} | {depth/.9144:8.1f} | {offset:21.1f} | {errors:>26} | {tag}")
    print("18 holes checked against the map. Field accuracy remains unverified.")
