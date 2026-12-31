"""Replay a GPS walk against the firmware's GpsFilter. No device writes or packages."""

import argparse
import csv
import itertools
import json
import math
from pathlib import Path
import subprocess
import tempfile
from statistics import mean

from analyze_logs import COLUMNS, YARD, local, position, number

ROOT = Path(__file__).resolve().parents[1]
GRID = list(
    itertools.product(
        (1.5, 2, 2.5, 3, 3.5, 4, 4.5, 5, 5.5, 6),
        (0.2, 0.35, 0.5, 0.65, 0.8, 1),
        (0.5, 0.75, 1, 1.25, 1.5, 2, 2.5),
    )
)
BAND = 0.02  # Treat scatter within 2 cm of best as tied on this short test.


def read_walk(path):
    frames, recorded = [], []
    with path.open(encoding="utf-8-sig", newline="") as f:
        reader = csv.DictReader(f)
        if reader.fieldnames != COLUMNS:
            raise ValueError("Expected a rangefinder log")
        for line, r in enumerate(reader, 2):
            if None in r or None in r.values() or r["source"] != "gps":
                raise ValueError(f"Line {line}: use a complete live GPS log")
            if r["status"] == "no_data":
                continue  # No GGA arrived. The elapsed gap is preserved.
            try:
                t, utc, fix = int(r["elapsed_ms"]), int(r["utc_ms"]), int(r["fix"])
                if not (0 <= t < 2**32 and 0 <= utc < 86400000 and fix in (0, 1)):
                    raise ValueError("invalid time or fix")
                if frames and t <= frames[-1][0]:
                    raise ValueError("non-increasing timestamps")
                raw = position(r, "raw")
                sats = number(r["satellites"], 0, 255)
                hdop = number(r["hdop"], 0, 999)
                if fix and (
                    not raw or sats is None or not sats.is_integer() or hdop is None
                ):
                    raise ValueError("incomplete fix")
                filtered = (
                    position(r, "filtered") if r["status"] == "accepted" else None
                )
                if r["status"] == "accepted" and (not filtered or not fix):
                    raise ValueError("missing accepted position")
            except ValueError as exc:
                raise ValueError(f"Line {line}: {exc}") from exc
            frames.append((t, utc, fix, int(sats or 0), hdop or 0, *(raw or (0, 0))))
            recorded.append(filtered)
    if not frames or not any(recorded):
        raise ValueError("No accepted GPS fixes")
    return frames, recorded


def replays(frames, grid):
    # File-backed input keeps pipes one-directional even with long recordings.
    with tempfile.TemporaryFile(mode="w+") as inp:
        print(len(frames), file=inp)
        for row in itertools.chain(frames, grid):
            print(*row, file=inp)
        inp.seek(0)
        with subprocess.Popen(
            [str(ROOT / "field_replay")], stdin=inp, stdout=subprocess.PIPE, text=True
        ) as proc:
            try:
                count = 0
                for line in proc.stdout:
                    parts = line.split()
                    if len(parts) != 3 + 2 * len(frames):
                        raise ValueError("Incomplete C++ replay")
                    count += 1
                    yield (
                        tuple(map(float, parts[:3])),
                        [
                            None if x == "-" else (float(x), float(y))
                            for x, y in zip(parts[3::2], parts[4::2])
                        ],
                    )
                if proc.wait() or count != len(grid) + 1:
                    raise ValueError("C++ replay failed")
            finally:
                if proc.poll() is None:
                    proc.terminate()


def centroid(points):
    return tuple(sum(axis) / len(points) for axis in zip(*points))


def rms(values):
    return math.sqrt(sum(v * v for v in values) / len(values))


def windows(times, initial, stops):
    if len(stops) < 2:
        raise ValueError(
            "Provide at least two stops. The final stop is reserved for validation."
        )
    result = []
    for start, end in [(0, initial), *stops]:
        if end == "end":
            end = times[-1]
        start, end = float(start), float(end)
        # A 1 Hz log normally ends a fraction of a second before the stopwatch.
        if times[-1] < end <= times[-1] + 1:
            end = times[-1]
        if not 0 <= start < end <= times[-1] or end - start < 20:
            raise ValueError("Use stationary windows of at least 20 s inside the log")
        if result and start <= result[-1][1]:
            raise ValueError("Stops must be ordered and separated by a walk")
        result.append((start, end))
    return result


def settle(times, distances):
    """First of three consecutive readings within one yard."""
    run = 0
    for i, d in enumerate(distances):
        if i and times[i] - times[i - 1] > 1.5:
            run = 0
        run = run + 1 if d <= YARD else 0
        if run == 3:
            return times[i - 2]
    return None


def measure(times, track, sections):
    scatter, settled, early = [], [], []
    for j, (start, end, idx, ref) in enumerate(sections):
        late = [track[i] for i in idx if times[i] > end - 15]
        middle = centroid(late)
        scatter.append(rms([math.dist(p, middle) for p in late]))
        if j:
            dt = [times[i] - start for i in idx]
            distances = [math.dist(track[i], ref) for i in idx]
            settled.append(settle(dt, distances))
            early.append(rms([v for t, v in zip(dt, distances) if t <= 5]))
    return dict(
        train_rms_m=rms(scatter[:-1]),
        train_worst_s=(max(settled[:-1]) if None not in settled[:-1] else None),
        train_first5_m=mean(early[:-1]),
        test_rms_m=scatter[-1],
        test_settle_s=settled[-1],
        test_first5_m=early[-1],
    )


def select(results):
    # Never use the reserved stop in eligibility, scoring or tie breaks.
    eligible = [r for r in results if r["train_worst_s"] is not None]
    if not eligible:
        raise ValueError("No setting settled in every training stop")
    limit = min(r["train_rms_m"] for r in eligible) + BAND

    def rank(r):
        scatter, delay = r["train_rms_m"], r["train_worst_s"]
        if delay is None:
            return (2, scatter)
        if scatter > limit:
            return (1, scatter, delay)
        return (0, delay, r["train_first5_m"], scatter)

    return sorted(results, key=rank), limit


def evaluate(path, initial, stops, grid=GRID, candidate=None):
    if candidate is not None:
        candidate = tuple(candidate)
        if (
            len(candidate) != 3
            or not all(math.isfinite(x) and x > 0 for x in candidate)
            or candidate[1] > candidate[0]
        ):
            raise ValueError(
                "Use positive slow, fast and switch values, with slow >= fast"
            )
        grid = [candidate]
    frames, recorded = read_walk(path)
    times = [f[0] / 1000 for f in frames]
    spans = windows(times, initial, stops)
    origin = next(p for p in recorded if p)

    def project(track):
        return [local(p, origin) if p else None for p in track]

    raw = project([f[5:] if f[2] else None for f in frames])
    observed = project(recorded)
    stream = replays(frames, grid)
    defaults, baseline = next(stream)
    baseline = project(baseline)
    keep = [bool(r and b) for r, b in zip(recorded, baseline)]
    sections = []
    for start, end in spans:
        idx = [i for i, t in enumerate(times) if start <= t <= end and keep[i]]
        tail = [raw[i] for i in idx if times[i] > end - 5]
        if (
            len(tail) < 4
            or len(idx) < 0.8 * (end - start)
            or times[idx[0]] - start > 2
            or end - times[idx[-1]] > 2
            or any(times[b] - times[a] > 1.5 for a, b in zip(idx, idx[1:]))
        ):
            stream.close()
            raise ValueError(
                f"Insufficient continuous fixes at {start:g}–{end:g} s. Check timing first."
            )
        sections.append((start, end, idx, centroid(tail)))

    def score(track):
        return measure(times, track, sections)

    results = []
    seen = set()
    # Keep memory bounded. Only the selected track is replayed again for display.
    for settings, track in itertools.chain([(defaults, None)], stream):
        if settings in seen:
            continue
        seen.add(settings)
        xy = baseline if track is None else project(track)
        if any(bool(a) != bool(b) for a, b in zip(xy, baseline)):
            raise ValueError(
                "Acceptance mask changed. Cannot compare on equal samples."
            )
        results.append(
            dict(zip(("slow_s", "fast_s", "switch_m"), settings), **score(xy))
        )
    if candidate is None:
        ranked, limit = select(results)
    else:
        # The requested candidate stays selected even if it loses every comparison.
        ranked, limit = list(reversed(results)), None
    chosen = tuple(ranked[0][k] for k in ("slow_s", "fast_s", "switch_m"))
    selected = project(list(replays(frames, [chosen]))[-1][1])
    walking = [
        i
        for i, t in enumerate(times)
        if keep[i] and any(a[1] < t < b[0] for a, b in zip(spans, spans[1:]))
    ]
    tracks = [raw, baseline, selected]
    track_stats = []
    for tr in tracks:
        steps = [
            math.dist(tr[i], tr[i - 1])
            for i in range(1, len(times))
            if keep[i] and keep[i - 1] and times[i] - times[i - 1] <= 1.5
        ]
        track_stats.append(
            dict(
                peak_step_m=max(steps),
                walk_offset_m=rms([math.dist(tr[i], raw[i]) for i in walking])
                if walking
                else None,
            )
        )
    curves = []
    for start, end, idx, ref in sections[1:]:
        curves.append(
            [
                [round(times[i] - start, 3)]
                + [round(math.dist(tr[i], ref), 4) for tr in tracks]
                for i in idx
            ]
        )
    late = [
        math.dist(observed[i], baseline[i])
        for i, t in enumerate(times)
        if keep[i] and t >= 30
    ]
    summary = dict(
        locked=candidate is not None,
        defaults=defaults,
        selected=chosen,
        settings_count=len(ranked),
        windows=spans,
        matched=sum(keep),
        rows=len(times),
        band_limit_m=limit,
        baseline_check_rms_m=rms(late),
        raw=score(raw),
        recorded=score(observed),
        baseline=results[0],
        candidate=ranked[0],
        track_stats=track_stats,
    )
    route = [
        [round(times[i], 3)] + [round(v, 3) for tr in tracks for v in tr[i]]
        for i in range(len(times))
        if keep[i]
    ]
    return summary, ranked, curves, route


def save(path, summary, ranked, curves, route):
    folder = path.parent / "reports"
    folder.mkdir(exist_ok=True)
    stem = folder / (path.stem + ("_validation" if summary["locked"] else "_replay"))
    with stem.with_suffix(".csv").open("w", newline="") as f:
        writer = csv.DictWriter(f, fieldnames=ranked[0].keys())
        writer.writeheader()
        writer.writerows(ranked)
    stem.with_suffix(".json").write_text(
        json.dumps(summary, indent=2, allow_nan=False) + "\n"
    )
    tpl = Path(__file__).with_name("replay_template.html").read_text(encoding="utf-8")
    payload = json.dumps(
        [summary, ranked, curves, route], allow_nan=False, separators=(",", ":")
    )
    stem.with_suffix(".html").write_text(
        tpl.replace("__DATA__", payload), encoding="utf-8"
    )
    return stem


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("file", type=Path)
    ap.add_argument(
        "--initial", type=float, default=30, help="end of opening standstill in seconds"
    )
    ap.add_argument(
        "--stop", nargs=2, action="append", required=True, metavar=("START", "END")
    )
    ap.add_argument(
        "--candidate",
        nargs=3,
        type=float,
        metavar=("SLOW", "FAST", "SWITCH"),
        help="Validate one preset without retuning",
    )
    args = ap.parse_args()
    try:
        subprocess.run(["make", "-s", "field_replay"], cwd=ROOT, check=True)
        result = evaluate(args.file, args.initial, args.stop, candidate=args.candidate)
        s = result[0]
        stem = save(args.file, *result)
    except (OSError, ValueError, subprocess.CalledProcessError, csv.Error) as e:
        ap.error(str(e))
    print(
        f"{s['settings_count']} settings | {s['matched']}/{s['rows']} shared GPS samples"
    )
    print(
        "Defaults -> candidate (slow s, fast s, switch m):",
        s["defaults"],
        "->",
        s["selected"],
    )
    for name in ("raw", "baseline", "candidate"):
        r = s[name]
        delay = r["test_settle_s"]
        text = "not reached" if delay is None else f"{delay:.2f} s"
        print(
            f"{name:10} training scatter {r['train_rms_m']:.3f} m | final scatter {r['test_rms_m']:.3f} m | final settling {text}"
        )
    print(stem.with_suffix(".html"))


if __name__ == "__main__":
    main()
