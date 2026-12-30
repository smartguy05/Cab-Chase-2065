"""Verify the exported route models in metres, Z up."""

import json
import struct
import sys
from pathlib import Path

import numpy as np

here = Path(__file__).resolve().parent
maps = here.parents[2] / "content/map"
sys.path[:0] = [str(here.parent), str(maps)]
from map_shapes import path_of
from packed_mesh import inspect, read_glb

routes = json.loads((maps / "routes.json").read_text())
tune = json.loads((maps.parent / "tuning.json").read_text())["ramps"]


def nodes(name):
    data = (here / f"{name}.glb").read_bytes()
    size = struct.unpack_from("<I", data, 12)[0]
    return json.loads(data[20 : 20 + size])["nodes"]


def passage(parts, low, high):
    for name, tri in parts.items():
        overlap = (tri.min(axis=1) < high) & (tri.max(axis=1) > low)
        assert not overlap.all(axis=1).any(), name


fleet = list((here.parents[1] / "vehicles/cabs").glob("*/*_body_v01.glb"))
assert len(fleet) == 7
bounds = [list(read_glb(path)[1].values()) for path in fleet]
length, width, height = np.max([np.abs(b).max(axis=(0, 1)) for b in bounds], axis=0)
lift = inspect("freight_lift", here)
assert {f"Door {side}{i}" for i in (1, 2, 3) for side in "LR"} <= lift.keys()
assert 5.7 - length > 0.3
passage(lift, (-width, -12, 0.15), (width, 5.7 + length, 0.15 + height))
signs = inspect("signs", here)
districts = json.loads((maps / "districts.json").read_text())["districts"]
assert {"End " + d["id"] for d in districts} == {
    n for n in signs if n.startswith("End ")
}
for x in [-3, 3]:
    passage(
        {"frame": signs["Lane frame"]},
        (x - width, -2, -height / 2),
        (x + width, 2, height / 2),
    )

for name, w, count in [
    ("drop", 160, 16),
    ("overflow", 60, 5),
    ("service_spine", 12, 1),
]:
    for suffix in ["", "_simple"]:
        parts = inspect(name + suffix, here)
        assert len(parts) == 4 * count
        for side, normal in enumerate([[0, 1], [-1, 0], [0, -1], [1, 0]]):
            for j in range(count):
                p = parts[f"Side {side} panel {j:02}"].reshape(-1, 3)
                assert (p[:, :2] @ normal).min() >= w / 2 - 0.001
                assert np.allclose(
                    [p[:, 2].min(), p[:, 2].max()], [0, 35], atol=0.001
                ), name


def share(distance):
    t = np.clip(
        (distance - tune["rise_hold_m"]) / (tune["rise_ease_m"] - tune["rise_hold_m"]),
        0,
        1,
    )
    return 1 - t * t * (3 - 2 * t)


for line in routes["lines"]:
    if line["kind"] != "ramp":
        continue
    name = "ramp_" + line["id"]
    inspect(name, here)
    markers = nodes(name)
    path = np.asarray(path_of(routes)(line), dtype=float)
    path -= path[0]
    dist = np.r_[0, np.cumsum(np.linalg.norm(np.diff(path, axis=0), axis=1))]
    s = np.arange(0, line["length_m"], 100)
    centre = np.column_stack([np.interp(s, dist, a) for a in path.T])
    for part, radius, z in [
        ("Induction vane", line["width_m"] / 2 + 1.06, 0),
        ("Rise arrow", line["width_m"] / 4, -3.78),
    ]:
        points = np.array(
            [
                (x, -y, h)
                for n in markers
                if n["name"].startswith(part)
                for x, h, y in [n["translation"]]
            ]
        )
        assert len(points) == 2 * len(s)
        # Group each direction by distance along the path, independent of export order.
        for i, p in enumerate(centre):
            delta = points - p
            pair = delta[np.argsort(np.linalg.norm(delta, axis=1))[:2]]
            assert np.allclose(
                np.linalg.norm(pair[:, :2], axis=1), radius, atol=0.015
            ), (name, i, pair)
            assert np.linalg.norm(pair[:, :2].sum(axis=0)) < 0.015
            heights = [
                z + a * share(s[i]) + b * share(dist[-1] - s[i])
                for a, b in line["rise_m"].values()
            ]
            assert np.allclose(sorted(pair[:, 2]), sorted(heights), atol=0.015), (
                name,
                i,
                pair,
                heights,
            )
