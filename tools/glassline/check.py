"""Verify standalone exports, materials, floor references and render dimensions."""

import json
import struct
import sys
from pathlib import Path

from PIL import Image

here = Path(__file__).resolve().parent
sys.path.insert(0, str(here.parent / "vehicles"))
from check_vehicle import read_glb

places = json.loads((here.parents[1] / "content/map/places.json").read_text())["places"]
for name, floor, boards in (
    ("party_terrace", 790, 4),
    ("posys_door", 700, 2),
    ("guests", None, 0),
):
    path = here / (name + ".glb")
    tris, bounds = read_glb(path)
    with path.open("rb") as stream:
        stream.seek(12)
        size, kind = struct.unpack("<I4s", stream.read(8))
        assert kind == b"JSON"
        doc = json.loads(stream.read(size))
    assert tris and bounds
    assert doc["images"] and all("bufferView" in image for image in doc["images"])
    assert sum("emissiveTexture" in m for m in doc["materials"]) == boards
    guests = [n for n in doc["nodes"] if n.get("name", "").startswith("Guest ")]
    if floor:
        stop = next(p for p in places if p["id"] == name)
        assert stop["floor"] == floor and stop["district"] == "billboard_gorge"
        assert not guests
        with Image.open(here / (name + ".jpg")) as im:
            assert im.size == (3200, 2000)
            im.verify()
    else:
        assert len(guests) == 12
    print(name, tris, "triangles,", len(doc["images"]), "embedded images")
