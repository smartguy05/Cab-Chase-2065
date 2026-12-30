"""Check the exported Tramway Cross assemblies in metres, Z up."""

import sys
from math import cos, pi, sin
from pathlib import Path

import numpy as np

here = Path(__file__).resolve().parent
vehicles = here.parents[1] / "vehicles"
sys.path.insert(0, str(vehicles))
from check_vehicle import read_glb

sys.path.insert(0, str(here.parent))
from packed_mesh import inspect


def check_lamps(name, lit):
    if name.startswith("Votive "):
        assert lit == (name != "Votive 114")


clock = inspect("stopped_clock", here)
for hand, angle in [("Hour", 8 * 30 + 14 / 2), ("Minute", 14 * 6)]:
    pts = clock[hand + " hand"].reshape(-1, 3)[:, [0, 2]] - [0, 13.76]
    distances = np.linalg.norm(pts, axis=1)
    tip = np.unique(pts[distances > distances.max() - 0.06], axis=0).mean(axis=0)
    assert abs(np.degrees(np.arctan2(*tip)) % 360 - angle) < 1
for tri in clock.values():
    lo, hi = tri.min(axis=1), tri.max(axis=1)
    assert not ((lo[:, 0] < 2) & (hi[:, 0] > -2) & (lo[:, 2] < 4.3)).any()
    assert not (
        (lo[:, 0] < 3)
        & (hi[:, 0] > -3)
        & (hi[:, 1] > 2.4)
        & (lo[:, 2] < 11)
        & (hi[:, 2] > 8.1)
    ).any()

wall = inspect("line_9_memorial", here, check_lamps)
lights = {k: v for k, v in wall.items() if k.startswith("Votive")}
assert set(lights) == {f"Votive {i:03}" for i in range(1, 213)}
assert [key for key, t in lights.items() if t[:, :, 1].min() < -0.97] == ["Votive 114"]
_, bounds = read_glb(vehicles / "transit/vehicles/meridian/meridian.glb")
radius = max(abs(point[1]) for box in bounds.values() for point in box)
height = max(point[2] for box in bounds.values() for point in box)
star = inspect("star", here)
assert sum(k.startswith("Running line") for k in star) == 6
# Conservative swept rectangular envelope, ignoring contact exactly at wheel height.
for j in range(3):
    a = j * pi / 3
    for key, t in star.items():
        z = t[:, :, 2] - 8 * j
        band = (z.min(1) < -1e-5) & (z.max(1) > -height)
        y = t[band, :, 1] * cos(a) - t[band, :, 0] * sin(a)
        for d in [-1, 1]:
            assert not (
                (y.min(1) < 3.55 * d + radius) & (y.max(1) > 3.55 * d - radius)
            ).any(), (j, key)
gap = 7.1 - 2 * radius
assert gap >= 4
print(f"Meridian pair clearance {gap:.3f} m")
