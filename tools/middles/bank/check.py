"""Verify exported bank states against The Withdrawal and measure door clearance."""

import json
import struct
import sys
from pathlib import Path

from PIL import Image

here = Path(__file__).resolve().parent
sys.path.insert(0, str(here.parents[1] / "vehicles"))
from check_vehicle import read_glb

content = here.parents[2] / "content"
start = json.loads((content / "missions/M03.json").read_text())["start"]
assert (start["place"], start["time_of_day"], start["weather"]) == (
    "bank_middles",
    "17:30",
    "clear",
)
places = json.loads((content / "map/places.json").read_text())["places"]
bank = next(p for p in places if p["id"] == start["place"])
assert (bank["district"], bank["floor"]) == ("tramway_cross", 465)


def door_edge(doc, data, door, side):
    """Innermost X of this leaf including its pulls. Hinges rotate about glTF Y."""
    x, y, z, w = door.get("rotation", [0, 0, 0, 1])
    assert x == z == 0 and side * y >= 0
    coords = []
    for primitive in doc["meshes"][door["mesh"]]["primitives"]:
        acc = doc["accessors"][primitive["attributes"]["POSITION"]]
        view = doc["bufferViews"][acc["bufferView"]]
        assert acc["componentType"] == 5126
        offset = view.get("byteOffset", 0) + acc.get("byteOffset", 0)
        for i in range(acc["count"]):
            u, _, v = struct.unpack_from(
                "<fff", data, offset + i * view.get("byteStride", 12)
            )
            coords.append(
                side * (door["translation"][0] + (1 - 2 * y * y) * u + 2 * y * w * v)
            )
    return min(coords)


for state in ("bell", "ringing", "open", "shut"):
    path = here / (state + ".glb")
    triangles, _ = read_glb(path)
    print(state, triangles, "triangles")
    with path.open("rb") as f:
        f.seek(12)
        (size,) = struct.unpack("<I4x", f.read(8))
        doc = json.loads(f.read(size))
        f.read(8)
        data = f.read()
    nodes = {n["name"]: n for n in doc["nodes"]}
    assert doc["images"] and all("bufferView" in i for i in doc["images"])
    for name in ("Portable bell", "Striker"):
        assert (name in nodes) == (state != "open")
    assert bool(doc.get("animations")) == (state == "ringing")
    if state == "bell":
        assert len(nodes) == 2
        continue
    if state == "ringing":
        (clip,) = doc["animations"]
        (channel,) = clip["channels"]
        assert channel["target"]["path"] == "rotation"
        assert doc["nodes"][channel["target"]["node"]]["name"] == "Striker"
    assert ("Alarm beacon pair" in nodes) == (state != "shut")
    assert ("Unlit beacon pair" in nodes) == (state == "shut")
    assert ("Dropped deposit slips" in nodes) == (state == "open")
    gap = sum(door_edge(doc, data, nodes[f"Hinge {side}"], side) for side in (-1, 1))
    print(f"Door gap {gap:.3f} m")
    assert gap > 1.6 if state == "open" else abs(gap) < 0.05
    with Image.open(here / f"bank_{state}.jpg") as image:
        assert image.size == (3200, 2000)
        image.verify()
