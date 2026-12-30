"""Check exported shortcut meshes and travel envelopes in metres."""

import json
import sys
from pathlib import Path

import numpy as np

here = Path(__file__).resolve().parent
sys.path.insert(0, str(here.parent))
from packed_mesh import inspect, read_glb

lines = json.loads((here.parents[2] / "content/map/routes.json").read_text())["lines"]
models = {
    n: inspect(n, here)
    for n in [
        "rim",
        "duct",
        "press",
        "cat",
        "slot",
        "fish",
        "boiler",
        "shutter",
        "smiles",
        "maze",
        "washing",
        "market",
        "balcony",
        "festoon",
    ]
}


def clear(name, width, height):
    for node, tri in models[name].items():
        section = tri[:, :, [0, 2]]
        half = np.array([width, height]) / 2 - 1e-4
        overlap = (section.min(axis=1) < half) & (section.max(axis=1) > -half)
        assert not overlap.all(axis=1).any(), (name, node)


paths = list((here.parents[1] / "vehicles/cabs").glob("*/*_body_v01.glb"))
assert len(paths) == 7
for path in paths:
    bounds = np.array(list(read_glb(path)[1].values()))
    _, width, height = bounds.max((0, 1)) - bounds.min((0, 1))
    assert width < 5 and height < 5
    if path.parent.name == "wasp":
        assert width < 1.8
    else:
        assert width > 2.2

for line in lines:
    if line["kind"] == "chute":
        assert line["width_m"] == line["height_m"] == 5
        if "cycle_s" in line:
            assert line["cycle_s"] == {"open": 5, "closed": 3}
    if line.get("type") == "slot":
        assert line["min_width_m"] == (1.8 if line["name"] == "The Cat Door" else 2.2)
    if line.get("type") == "laundry_run":
        assert line["min_width_m"] == 6

for name in ("rim", "duct", "press"):
    clear(name, 5, 5)
for name, w in [
    ("cat", 1.8),
    ("slot", 2.2),
    ("fish", 7),
    ("boiler", 7),
    ("balcony", 6),
]:
    clear(name, w, 5)
    for d in (-1, 1):
        points = np.concatenate(list(models[name].values())).reshape(-1, 3)
        inner = points[(points[:, 0] * d > 0) & (abs(points[:, 2]) < 2.5), 0] * d
        assert np.isclose(inner.min(), w / 2, atol=0.04), (name, inner.min())

# At each tooth centre, close both jaws and check the remaining seam.
left = models["press"]["Jaw L"] + [2.86, 0, 0]
right = models["press"]["Jaw R"] - [2.86, 0, 0]
for z in np.arange(10) * 0.49 - 2.205:

    def at(tri, z=z):
        return tri[(tri[:, :, 2].min(1) < z) & (tri[:, :, 2].max(1) > z), :, 0]

    gap = at(right).min() - at(left).max()
    assert 0 < gap < 0.01, gap
cap = models["smiles"]["Gold cap"]
assert np.allclose(cap, models["smiles"]["Replaceable tooth"] - [0, 0.16, 0])
assert np.ptp(cap[:, :, 0]) < 10
assert len(models["washing"]) == 6
print("Shortcut checks passed")
