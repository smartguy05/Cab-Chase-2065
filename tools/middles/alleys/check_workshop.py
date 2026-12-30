"""Inspect the exported booth, interchangeable fascias and street props."""

import json
import struct
import sys
from pathlib import Path

import numpy as np

here = Path(__file__).resolve().parent
sys.path.insert(0, str(here.parent))
from packed_mesh import inspect, read_glb


def origins(name):
    data = (here / f"{name}.glb").read_bytes()
    size = struct.unpack_from("<I", data, 12)[0]
    doc = json.loads(data[20 : 20 + size])
    result = {}
    for ob in doc["nodes"]:
        x, z, y = ob.get("translation", [0, 0, 0])
        result[ob["name"]] = np.array([x, -y, z])
    return result


board = inspect("shop_signs", here)
places = json.loads((here.parents[2] / "content/map/places.json").read_text())["places"]
assert set(board) == {p["id"] for p in places if p["kind"] == "respray_booth"}
offsets = origins("shop_signs")
for key, tri in board.items():
    p = tri - offsets[key] + [0, -0.863, 7.68]
    assert abs(p[:, :, 0]).max() < 5.3 and p[:, :, 2].min() > 6.5, key

props = inspect("clutter", here)
assert len(props) == 20
offsets = origins("clutter")
for key, tri in props.items():
    p = tri - offsets[key]
    assert abs(p[:, :, 2].min()) < 0.005, key
    assert np.abs(p[:, :, :2]).max() < 1, key

hardware = inspect("booth", here)


def clear(tri, low, high, key):
    assert not ((tri.min(1) < high) & (tri.max(1) > low)).all(1).any(), key


fleet = list((here.parents[1] / "vehicles/cabs").glob("*/*_body_v01.glb"))
assert len(fleet) == 7
length, width, height = np.max(
    [np.abs(list(read_glb(p)[1].values())).max((0, 1)) for p in fleet], axis=0
)
origin = origins("booth")
assert np.allclose(origin["Turntable"], [0, 5.54, 0])
base = 0.255
radius = np.hypot(length, width)
assert radius < 4.56
for key, tri in hardware.items():
    # Back in along Y, with both spray heads free to move in their normal range.
    clear(tri, [-width, -12, base], [width, 5.54 + length, base + height], key)
    if key.startswith("Spray "):
        for y in [1.84, 10.94]:
            pose = tri + [0, y - origin[key][1], 0]
            assert pose[:, :, 1].min() > 0.84 and pose[:, :, 1].max() < 12
        tri = pose
    # Turn only after parking the spray assemblies at the back of the bay.
    clear(
        tri, [-radius, 5.54 - radius, base], [radius, 5.54 + radius, base + height], key
    )
print("Sign coverage, prop origins and seven-cab approach and rotation checks passed")
