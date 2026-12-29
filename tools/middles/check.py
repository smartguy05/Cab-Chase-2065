"""Check export completeness and fit in a sample Noodle Heights tower envelope."""

import json
import sys
from pathlib import Path

here = Path(__file__).resolve().parent
sys.path.insert(0, str(here.parent / "vehicles"))
from check_vehicle import read_glb

parts = [
    "awning",
    "balcony",
    "barrier",
    "blind",
    "bowl_sign",
    "compressor",
    "cookshop",
    "elbow",
    "flat_clay",
    "flat_jade",
    "flat_lime",
    "flue",
    "herbs",
    "landing",
    "lantern",
    "risers",
    "service",
    "shutter",
    "stair",
    "streetlamp",
    "turn_sign",
    "washing_0",
    "washing_1",
]
for name in parts:
    triangles, bounds = read_glb(here / (name + ".glb"))
    assert triangles > 0 and bounds, name

district = json.loads(
    (here.parent / "grey_district/out/noodle_heights/blocks.json").read_text()
)
block = next(
    b
    for b in district["blocks"]
    if b["kind"] == "tower"
    and abs(b["centre"][0] + 395.4545) < 0.001
    and abs(b["centre"][1] + 432.5) < 0.001
)
assert block["yaw"] == 0 and district["floor_m"] == 3.5
# Allow for the streetlights on the south side, plus the plinth below floor 410.
origin = [
    block["centre"][0] + 12,
    block["centre"][1] - 11,
    455 * district["floor_m"] + 0.15,
]
print(len(parts), "modules, sample placement in map metres:", origin)
counts = {}
for name in ("tower", "corner", "tower_simple"):
    triangles, bounds = read_glb(here / (name + ".glb"))
    counts[name] = triangles
    for low, high in bounds.values():
        for i in range(3):
            off = origin[i] - block["centre"][i]
            assert (
                -block["half"][i] <= low[i] + off <= high[i] + off <= block["half"][i]
            ), (name, i, low, high)
    print(name, triangles, "triangles")
assert counts["tower_simple"] < counts["tower"]
