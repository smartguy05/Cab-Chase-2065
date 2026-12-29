"""Test landmark exports against the generated Noodle Heights flight corridors."""

import json
import struct
import sys
from itertools import pairwise
from pathlib import Path

here = Path(__file__).resolve().parent
tools = here.parents[1]
sys.path[:0] = [str(tools / "vehicles"), str(tools / "grey_district")]
from check_vehicle import read_glb
from geometry import Box, Grid, legs

district = json.loads(
    (tools / "grey_district/out/noodle_heights/blocks.json").read_text()
)
grid = Grid(Box(**b) for b in district["blocks"] if b["kind"] != "landmark")
for leg in legs(district["routes"]):
    leg.reserve(grid)
for p in district["places"]:
    grid.add(Box((p["x"], p["y"], p["z"]), (3, 3, 1.7), kind="hover"))

for i, name in enumerate(["ladle", "last_call", "stacks"], 1):
    source = f"landmark_middles_{i:02}"
    marker = next(
        b
        for b in district["blocks"]
        if b["source"] == source and b["kind"] == "landmark"
    )
    file = here / f"{name}.glb"
    tris, bounds = read_glb(file)
    data = file.read_bytes()
    g = json.loads(data[20 : 20 + struct.unpack_from("<I", data, 12)[0]])
    assert g["images"] and all("bufferView" in im for im in g["images"])
    assert file.with_suffix(".blend").is_file()
    lo = [min(b[0][k] for b in bounds.values()) for k in range(3)]
    hi = [max(b[1][k] for b in bounds.values()) for k in range(3)]
    half = [(h - l) / 2 for l, h in zip(lo, hi)]
    x, y, z = marker["centre"]
    centre = (x, y, z - marker["half"][2] + half[2])
    origin = [round(c - (l + h) / 2, 3) for l, h, c in zip(lo, hi, centre)]
    box = Box(centre, [v + 0.01 for v in half], source=source)
    assert not any(grid.hits(box)), (name, list(grid.hits(box))[:2])
    grid.add(box)
    print(name, tris, "triangles. Proposed origin", origin)
    nodes = [o["name"] for o in g["nodes"]]
    if name == "last_call":
        assert [n for n in nodes if n.startswith("Channel")] == [
            f"Channel {j} {ch}" for j, ch in enumerate("LAST ALL", 1) if ch != " "
        ]
    if name == "ladle":
        assert "Handle lights" in nodes
        assert any(
            m["name"] == "Unsteady transformer" and "emissiveFactor" in m
            for m in g["materials"]
        )
    if name == "stacks":
        assert sum(n.startswith("Steam outlet") for n in nodes) == 12
        runs = []
        for o in g["nodes"]:
            if not o["name"].startswith("Chimney"):
                continue
            x = o["translation"][0]
            faces = g["meshes"][o["mesh"]]["primitives"]
            ranges = [g["accessors"][p["attributes"]["POSITION"]] for p in faces]
            runs.append(
                (
                    x + min(v["min"][0] for v in ranges),
                    x + max(v["max"][0] for v in ranges),
                )
            )
        assert len(runs) == 12
        gap = min(b[0] - a[1] for a, b in pairwise(sorted(runs)))
        assert gap > district["flight"]["hackney"][1]
        print("Minimum gap including plinths", round(gap, 3), "m")
