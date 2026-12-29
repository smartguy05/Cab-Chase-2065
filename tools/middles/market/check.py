"""Check packed market modules and the 12 m wide approach in the assembled GLB."""

import json
import struct
import sys
from pathlib import Path

import numpy as np
from PIL import Image

here = Path(__file__).resolve().parent
sys.path.insert(0, str(here.parents[1] / "vehicles"))
from check_vehicle import node_matrix, read_glb


def check_lane(doc, blob):
    def array(i):
        a = doc["accessors"][i]
        v = doc["bufferViews"][a["bufferView"]]
        dtype = {5123: "<u2", 5125: "<u4", 5126: "<f4"}[a["componentType"]]
        width = {"SCALAR": 1, "VEC3": 3}[a["type"]]
        return np.ndarray(
            (a["count"], width),
            dtype,
            blob,
            v.get("byteOffset", 0) + a.get("byteOffset", 0),
            strides=(
                v.get("byteStride", width * np.dtype(dtype).itemsize),
                np.dtype(dtype).itemsize,
            ),
        )

    clearance = 100
    for node in doc["nodes"]:
        assert not node.get("children")
        matrix = np.asarray(node_matrix(node))
        for prim in doc["meshes"][node["mesh"]]["primitives"]:
            pos = array(prim["attributes"]["POSITION"])
            world = pos @ matrix[:3, :3].T + matrix[:3, 3]
            assert np.isfinite(world).all()
            tri = world[array(prim["indices"]).reshape(-1, 3)]
            low, high = tri.min(axis=1), tri.max(axis=1)
            band = (high[:, 1] >= 0) & (low[:, 1] <= 4.5)
            if band.any():
                gap = np.maximum(low[band, 0], -high[band, 0]).min()
                assert gap >= 6, (node["name"], gap)
                clearance = min(clearance, gap)
    print(f"Centred clear width {2 * clearance:.3f} m")


total = 0
for key in [
    "watches",
    "fruit",
    "lamps",
    "spices",
    "fish",
    "pots",
    "flowers",
    "radios",
    "gate",
    "market",
]:
    path = here / f"{key}.glb"
    count, _ = read_glb(path)
    print(key, count)
    with path.open("rb") as f:
        f.seek(12)
        (size,) = struct.unpack("<I4x", f.read(8))
        doc = json.loads(f.read(size))
        assert all("bufferView" in im for im in doc["images"])
        assert all(
            "NORMAL" in p["attributes"] and "TEXCOORD_0" in p["attributes"]
            for m in doc["meshes"]
            for p in m["primitives"]
        )
        if key == "market":
            assert count > total and len(doc["nodes"]) == 26
            f.read(8)
            check_lane(doc, f.read())
        else:
            total += count
            if key != "gate":
                assert {n["name"].split()[0] for n in doc["nodes"]} == {
                    "Deck",
                    "Awning",
                    "Stock",
                }

if "--geometry" not in sys.argv:
    for state in ["gate", "lane", "front", "light", "landing", "salvage", "watch"]:
        with Image.open(here / f"market_{state}.jpg") as im:
            assert im.size == (3200, 2000)
            im.verify()
