import csv
import random
import subprocess
import unittest
from itertools import combinations, pairwise
from math import dist, hypot
from pathlib import Path

from playback import compress, east


def error(a, b, c, metric):
    ta, x, y, _ = a
    tb, bx, by, _ = b
    tc, cx, cy, _ = c
    u, v = bx - x, by - y
    dx, dy = cx - x, cy - y
    if metric == "timed":
        f = (tc - ta) / (tb - ta)
        return dist((cx, cy), (x + f * u, y + f * v))
    if u * dx + v * dy <= 0:
        return hypot(dx, dy)
    if u * (cx - bx) + v * (cy - by) >= 0:
        return hypot(cx - bx, cy - by)
    return abs(u * dy - v * dx) / hypot(u, v)


def legal(track, indices, metric):
    required = {0, len(track) - 1}
    for i, (t, _, _, pin) in enumerate(track):
        if pin:
            required.add(i)
        if i and t - track[i - 1][0] > 10:
            required.update((i - 1, i))
    if not required.issubset(indices):
        return False
    return all(
        error(track[a], track[b], sample, metric) <= 1.225
        for a, b in pairwise(indices)
        for sample in track[a + 1 : b]
    )


def minimum(track, metric):
    for count in range(2, len(track) + 1):
        for middle in combinations(range(1, len(track) - 1), count - 2):
            subset = (0, *middle, len(track) - 1)
            if legal(track, subset, metric):
                return count
    raise AssertionError("all samples must be feasible")


def execute(raw, mode, metric, tolerance="1.225", gap="10", check=True):
    return subprocess.run(
        ["./polyline-thin", mode, metric, tolerance, gap],
        text=True,
        input=raw,
        capture_output=True,
        check=check,
    )


class TrackTests(unittest.TestCase):
    def test_wait(self):
        a, b = compress("spatial"), compress("timed")
        self.assertEqual((len(a), len(b)), (2, 4))
        self.assertEqual(east(a, 3000), 4.5)
        self.assertEqual(east(b, 3000), 9)

    def test_pin_and_gap(self):
        rows = {}
        for mode in ["greedy", "optimal"]:
            run = execute(Path("survey.csv").read_text(), mode, "timed", ".6", "2000")
            rows[mode] = list(csv.DictReader(run.stdout.splitlines()))
            self.assertIsNone(east(rows[mode], 8500))
            self.assertIsNotNone(east(rows[mode], 3500))
            self.assertIn("2100", [row["ms"] for row in rows[mode]])
        self.assertEqual((len(rows["optimal"]), len(rows["greedy"])), (6, 8))

    def test_enumerated(self):
        rng = random.Random(136)
        for _ in range(80):
            samples = []
            t = x = y = 0
            for _ in range(9):
                t += rng.choice([1, 1, 1, 3, 7, 12])
                x += rng.randrange(-1, 3)
                y += rng.randrange(-1, 2)
                samples.append((t, x, y, int(rng.random() < 0.1)))
            ids = {r[0]: i for i, r in enumerate(samples)}
            source = "ms,east_m,north_m,pin\n" + "\n".join(
                ",".join(map(str, row)) for row in samples
            )
            for metric in ("spatial", "timed"):
                expected = minimum(samples, metric)
                for mode in ("greedy", "optimal"):
                    job = execute(source, mode, metric)
                    out = list(csv.DictReader(job.stdout.splitlines()))
                    selected = [ids[int(row["ms"])] for row in out]
                    self.assertTrue(legal(samples, selected, metric))
                    if mode == "optimal":
                        self.assertEqual(len(selected), expected)

    def test_bad_tracks(self):
        for lines in ["", "0,0,0,2", "1,0,0,0\n1,0,1,0", "0,0,nan,0", "3,2,1,0,0"]:
            job = execute(
                "ms,east_m,north_m,pin\n" + lines, "greedy", "spatial", check=False
            )
            self.assertEqual(job.returncode, 2)
            self.assertFalse(job.stdout)


if __name__ == "__main__":
    unittest.main()
