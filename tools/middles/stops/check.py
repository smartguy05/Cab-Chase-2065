"""Test cab approach, rank parking, running clearance and modular assembly."""

import sys
from pathlib import Path

import numpy as np

here = Path(__file__).resolve().parent
sys.path.insert(0, str(here.parent))
from packed_mesh import inspect, read_glb

vehicles = here.parents[1] / "vehicles"


def vehicle_bounds(path):
    _, parts = read_glb(path)
    return np.abs(np.asarray(list(parts.values()))).max(axis=(0, 1))


fleet = list((vehicles / "cabs").glob("*/*_body_v01.glb"))
assert len(fleet) == 7
length, width, height = np.max([vehicle_bounds(p) for p in fleet], axis=0)
print("Fleet half length, half width and height", length, width, height)


def clear(parts, lo, hi, axes=(0, 2)):
    axes = list(axes)
    for name, tri in parts.items():
        overlaps = ((tri.min(axis=1) < hi) & (tri.max(axis=1) > lo)).all(axis=1)
        if not overlaps.any():
            continue
        # A sloping brace can have overlapping bounds while clearing the car.
        # Project into the plane normal to travel and test every triangle edge.
        centre = (np.asarray(lo) + hi)[axes] / 2
        half = (np.asarray(hi) - lo)[axes] / 2
        section = tri[overlaps][:, :, axes] - centre
        hits = np.ones(len(section), dtype=bool)
        for edge in (section - np.roll(section, 1, axis=1)).transpose(1, 0, 2):
            normal = edge[:, ::-1] * [1, -1]
            proj = (section * normal[:, None, :]).sum(axis=2)
            extent = np.abs(normal) @ half
            hits &= (proj.min(axis=1) <= extent) & (proj.max(axis=1) >= -extent)
        assert not hits.any(), (name, lo, hi)


rank = inspect("cab_rank", here)
for bay in range(10):
    assert f"Bay {bay + 1:02}" in rank
    x = 4 * bay - 18
    # Nose towards -Y, datum 4.8 m from lip. Test the entire backing manoeuvre.
    clear(rank, (x - width, -12, 0.15), (x + width, 4.8 + length, 0.15 + height))

west = inspect("west", here)
for name, offset in [
    ("tram_platform", (0, 0, 0)),
    ("shelter", (0, 3.52, 0)),
    ("posts", (0, 8.79, 3.54)),
    ("overhead", (0, 8.79, 3.54)),
]:
    for node, tri in inspect(name, here).items():
        assert np.allclose(tri + offset, west[node], atol=1e-5), node
_, radius, roof = vehicle_bounds(vehicles / "transit/vehicles/meridian/meridian.glb")
clear(
    west,
    (-25, 8.79 - radius, 3.54 - roof),
    (25, 8.79 + radius, 3.54 - 1e-5),
    axes=(1, 2),
)
for name in ["balcony", "steps", "platform", "west"]:
    parts = west if name == "west" else inspect(name, here)
    clear(parts, (-length, -12, 0.15), (length, -1.95 + width, 0.15 + height))
assert "Line 9 fracture" in inspect("broken_end", here)
