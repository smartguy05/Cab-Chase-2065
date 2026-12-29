"""Check the assembly and the rotating envelope of every player cab."""

import json
import struct
import sys
from math import hypot
from pathlib import Path

from PIL import Image

here = Path(__file__).resolve().parent
sys.path.insert(0, str(here.parents[1] / "vehicles"))
from check_vehicle import read_glb

counts = {}
for name in ("garage", "office", "last_call"):
    counts[name], bounds = read_glb(here / f"{name}.glb")
    assert counts[name] > 0 and bounds
assert counts["garage"] + counts["office"] == counts["last_call"]
with (here / "last_call.glb").open("rb") as stream:
    stream.seek(12)
    size, kind = struct.unpack("<I4s", stream.read(8))
    assert kind == b"JSON"
    gltf = json.loads(stream.read(size))
assert all("bufferView" in im for im in gltf["images"])
materials = {m["name"]: m for m in gltf["materials"]}
for title in ["timber", "alloy", "baize", "enamel", "print", "keepsakes"]:
    assert "baseColorTexture" in materials[title]["pbrMetallicRoughness"]
    if title not in ("print", "keepsakes"):
        assert "metallicRoughnessTexture" in materials[title]["pbrMetallicRoughness"]
        assert "normalTexture" in materials[title]
models = {m["name"]: m for m in gltf["meshes"]}
for name in (
    "Dispatch files",
    "Banker lamp",
    "Office chair",
    "Dispatch key wall",
    "Rotary telephone",
    "Receiver",
    "Open drawer with fare key",
    "Scalloped awning",
    "Counter service",
):
    for primitive in models[name]["primitives"]:
        assert {"NORMAL", "POSITION", "TEXCOORD_0"} <= primitive["attributes"].keys(), (
            name
        )
for view in ("office", "shelf", "detail", "hook", "drawer", "front", "detail_clay"):
    with Image.open(here / f"{view}.jpg") as im:
        assert im.size == (3200, 2000), view
        im.verify()
print(counts)
cabs = list((here.parents[1] / "vehicles/cabs").glob("*/*_body_v01.glb"))
assert len(cabs) >= 7
for cab in sorted(cabs):
    _, boxes = read_glb(cab)
    radius = max(
        hypot(x, y)
        for lo, hi in boxes.values()
        for x in (lo[0], hi[0])
        for y in (lo[1], hi[1])
    )
    bottom = min(lo[2] for lo, hi in boxes.values()) + 0.43
    top = max(hi[2] for lo, hi in boxes.values()) + 0.43
    print(
        f"{cab.parent.name}: radius {radius:.2f} m, height range {bottom:.2f}–{top:.2f} m"
    )
    assert radius < 4.46 and 0.25 < bottom < top < 3.6
