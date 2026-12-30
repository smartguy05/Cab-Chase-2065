"""Measure the GLBs using the same coordinate transform as the traffic checker."""

import sys
from pathlib import Path
import json, struct

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from check_vehicle import read_glb

for path in sorted(Path("vehicles").glob("*/*.glb")):
    tris, boxes = read_glb(path)
    lo = [round(min(b[0][i] for b in boxes.values()), 5) for i in range(3)]
    hi = [round(max(b[1][i] for b in boxes.values()), 5) for i in range(3)]
    data = path.read_bytes()
    gltf = json.loads(data[20 : 20 + struct.unpack_from("<I", data, 12)[0]])
    print(path.stem, tris, lo, hi, len(boxes), len(gltf.get("images", [])))
    simple = path.stem.endswith("_simple")
    assert tris <= (1200 if simple else 9000)
    assert lo == [-11.0 if path.parent.name == "metro_back" else -11.3, -1.8, 0.0]
    assert hi == [
        11.0 if path.parent.name in ("metro_front", "metro_engine") else 11.3,
        1.8,
        4.0,
    ]
    assert len(boxes) == 6
    for image in gltf.get("images", []):
        assert "bufferView" in image
    if not simple:
        assert gltf["images"]
    for mesh in gltf["meshes"]:
        for prim in mesh["primitives"]:
            if gltf["materials"][prim["material"]]["name"].startswith("paint_"):
                assert "COLOR_0" in prim["attributes"]
                if not simple:
                    assert "TEXCOORD_0" in prim["attributes"]
assert len(list(Path("vehicles").glob("*/*.glb"))) == 10
