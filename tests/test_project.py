import json
import math
import subprocess
import sys
import unittest
from itertools import permutations
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BIN = Path(sys.argv.pop(1)).resolve() if len(sys.argv) > 1 else ROOT / "build"


def run(name, *args, stdin="", success=True):
    p = subprocess.run(
        [BIN / name, *map(str, args)],
        check=False,
        input=stdin,
        capture_output=True,
        text=True,
        timeout=15,
    )
    if (success and p.returncode != 0) or (not success and p.returncode != 1):
        raise AssertionError(f"{name} status {p.returncode}: {p.stderr}")
    return p


class RouteOrderTests(unittest.TestCase):
    def test_route_against_all_permutations(self):
        raw = (ROOT / "stops.txt").read_text()
        out = json.loads(run("routeorder", stdin=raw).stdout)
        points = {}
        for row in raw.splitlines():
            name, lat, lon = row.split()
            points[name] = (float(lon), float(lat))

        def distance(a, b):
            lon, lat = map(math.radians, points[a])
            x, y = map(math.radians, points[b])
            return 6371 * math.acos(
                math.cos(lat) * math.cos(y) * math.cos(lon - x)
                + math.sin(lat) * math.sin(y)
            )

        def cost(path):
            return sum(distance(path[i - 1], path[i]) for i in range(1, len(path)))

        best = min(
            cost(("Depot", *seq, "Depot")) for seq in permutations(list(points)[1:])
        )
        order = out["properties"]["order"]
        self.assertEqual(order[0], order[-1])
        self.assertEqual(order[0], "Depot")
        self.assertCountEqual(order[:-1], points.keys())
        self.assertAlmostEqual(cost(order), best, places=5)
        self.assertAlmostEqual(out["properties"]["route_km"], best, places=5)
        self.assertEqual(
            out["geometry"]["coordinates"], [list(points[n]) for n in order]
        )

    def test_invalid_stop(self):
        run("routeorder", stdin="A 0 0\nB 100 0", success=False)
        run("routeorder", stdin="A 0 0\nA 1 1", success=False)


if __name__ == "__main__":
    unittest.main(verbosity=2)
