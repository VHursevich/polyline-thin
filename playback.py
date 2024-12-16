"""Reconstruct the crossing at each original timestamp."""

import csv
import subprocess
from itertools import pairwise
from pathlib import Path


def compress(metric):
    raw = Path("crossing.csv").read_text()
    run = subprocess.run(
        ["./polyline-thin", "optimal", metric, "0.1", "2000"],
        input=raw,
        capture_output=True,
        text=True,
        check=True,
    )
    return list(csv.DictReader(run.stdout.splitlines()))


def east(rows, tick):
    for row in rows:
        if int(row["ms"]) == tick:
            return float(row["east_m"])
    for a, b in pairwise(rows):
        if int(a["ms"]) < tick < int(b["ms"]) and a["segment"] == b["segment"]:
            f = (tick - int(a["ms"])) / (int(b["ms"]) - int(a["ms"]))
            return (1 - f) * float(a["east_m"]) + f * float(b["east_m"])
    return None


if __name__ == "__main__":
    spatial, timed = compress("spatial"), compress("timed")
    print(f"kept {len(spatial)} spatial samples or {len(timed)} timed samples")
    print("seconds     recorded     spatial     timed")
    with Path("crossing.csv").open() as stream:
        for fix in csv.DictReader(stream):
            t = int(fix["ms"])
            print(
                f"{t / 1000:7.1f} {float(fix['east_m']):12.2f} {east(spatial, t):11.2f} {east(timed, t):9.2f}"
            )
