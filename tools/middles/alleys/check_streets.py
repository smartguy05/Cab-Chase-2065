"""Verify path offsets, fixed clearances and moving gate pockets in the GLBs."""

import json
import sys
from pathlib import Path

import numpy as np

here = Path(__file__).resolve().parent
maps = here.parents[2] / "content/map"
sys.path[:0] = [str(here.parent), str(maps)]
from map_shapes import path_of
from packed_mesh import inspect, read_glb

routes = json.loads((maps / "routes.json").read_text())
lines = {
    l["name"]: l
    for l in routes["lines"]
    if l.get("type") in ("chimney", "zigzag", "street", "closing_gap")
}
fleet = list((here.parents[1] / "vehicles/cabs").glob("*/*_body_v01.glb"))
assert len(fleet) == 7
length, width, height = np.max(
    [np.abs(list(read_glb(p)[1].values())).max((0, 1)) for p in fleet], axis=0
)
assert length < 5 and width < 2 and height < 5

for name, title in [
    ("stairs", "The Back Stairs"),
    ("fins", "The Cooling Fins"),
    ("signal", "Signal Tower"),
]:
    line = lines[title]
    parts = inspect(name, here)
    for d in (-1, 1):
        side = parts[f"Gallery {d}"].reshape(-1, 3)
        end = parts[f"End {d}"].reshape(-1, 3)
        assert np.isclose((d * side[:, 0]).min(), line["min_width_m"] / 2)
        assert (d * end[:, 1]).min() >= line["height_m"] / 2
        assert np.allclose([end[:, 2].min(), end[:, 2].max()], [0, 17.5], atol=0.001)

for name, title in [
    ("rope", "Rope Walk"),
    ("vault", "Vault Alley"),
    ("drum", "Drum Alley"),
]:
    line = lines[title]
    path = np.array(path_of(routes)(line), float)
    path -= path[0]
    parts = inspect(name, here)
    assert len(parts) == 2 * (len(path) - 1)
    for i, delta in enumerate(np.diff(path, axis=0)):
        right = np.array([delta[1], -delta[0]])
        right /= np.linalg.norm(right)
        for d in (-1, 1):
            p = parts[f"Leg {i + 1} side {d}"].reshape(-1, 3)
            distance = (p[:, :2] - path[i, :2]) @ right * d
            assert np.isclose(distance.min(), line["min_width_m"] / 2, atol=0.001), (
                name,
                i,
                d,
                distance.min(),
            )
            assert np.allclose(
                [p[:, 2].min(), p[:, 2].max()],
                [min(path[i : i + 2, 2]) - 5, max(path[i : i + 2, 2]) + 5],
                atol=0.001,
            )

for name, title in [
    ("deposit", "Night Deposit"),
    ("loading", "Loading Bay"),
    ("strainer", "The Strainer"),
    ("velvet", "The Velvet Rope"),
]:
    line = lines[title]
    w = line["min_width_m"] / 2
    h = line["height_m"] / 2
    parts = inspect(name, here)
    for key, tri in parts.items():
        xz = tri[:, :, [0, 2]]
        limit = np.array([w, h]) - 0.001
        assert not ((xz.min(1) < limit) & (xz.max(1) > -limit)).all(1).any(), key
    # The door travel passes between the two faces of the housing.
    housing = parts.pop("Housing")
    for key, tri in parts.items():
        closed = tri.copy()
        if key == "Vertical":
            closed[:, :, 2] -= 10.14
        else:
            closed[:, :, 0] -= int(key.split()[1]) * w
        swept = np.concatenate([tri, closed]).reshape(-1, 3)
        assert (
            not (
                (housing.min(1) < swept.max(0) - 0.001)
                & (housing.max(1) > swept.min(0) + 0.001)
            )
            .all(1)
            .any()
        ), key
        parts[key] = closed
    shut = np.concatenate(list(parts.values())).reshape(-1, 3)
    assert np.allclose(
        [shut.min(0)[[0, 2]], shut.max(0)[[0, 2]]], [[-w, -h], [w, h]], atol=0.01
    )

for name, title in [
    ("halo", "The Promenade"),
    ("glassline", "Marble Street"),
    ("kettle", "Kettle Cut"),
    ("broom", "Broom Street"),
    ("shade", "Valve Street"),
    ("sump", "Shoe Lane"),
]:
    parts = inspect(name, here)
    for d in [-1, 1]:
        p = parts[f"Block {d}"].reshape(-1, 3)
        assert (d * p[:, 0]).min() >= lines[title]["min_width_m"] / 2
        assert np.allclose([p[:, 1].min(), p[:, 1].max()], [-10, 10], atol=0.001)
print("All street and shortcut checks passed")
