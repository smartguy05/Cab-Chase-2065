"""Check hiding-place envelopes against the exported fleet and map."""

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
places = json.loads((maps / "places.json").read_text())["places"]
fleet = list((here.parents[1] / "vehicles/cabs").glob("*/*_body_v01.glb"))
assert len(fleet) == 7
length, width, height = np.max(
    [np.abs(list(read_glb(p)[1].values())).max((0, 1)) for p in fleet], axis=0
)
print("Fleet half length, half width, height", length, width, height)


def clear(parts, lo, hi):
    for key, tri in parts.items():
        hits = (tri.min(1) < hi) & (tri.max(1) > lo)
        assert not hits.all(1).any(), (key, lo, hi)


for name in ["gantry", "cradle", "letter_o", "canopy", "signal_deck", "laundry_shelf"]:
    parts = inspect(name, here)
    clear(parts, (-length, -5, 0.16), (length, 2.83 + width, height + 0.16))
    deck = parts["Deck"].reshape(-1, 3)
    assert deck[abs(deck[:, 0]) < length, 2].max() < 0.16

for name in ["burst", "grille"]:
    parts = inspect(name, here)
    assert sum(k.startswith("Steam outlet") for k in parts) == 1
    clear(parts, (-length, -width, 1.36), (length, width, 1.36 + height))

skins = {"soup": "middles", "shareholder": "glassline", "carriage": "halo"}
assert set(skins.values()) == {
    p["layer"] for p in places if p.get("hiding") == "parking_tower"
}
for name in skins:
    parts = inspect(name, here)
    assert len([k for k in parts if k.startswith("Stalls")]) == 8
    # Approach, rise in the court, shift sideways then back into each bay.
    clear(parts, (-width, -12, 0.16), (width, 5.6 + length, height + 0.16))
    clear(parts, (-width, 5.6 - length, 0.16), (width, 5.6 + length, 35.16 + height))
    for level in range(8):
        z = 5 * level + 0.16
        clear(
            parts,
            (-10 - width, 5.6 - length, z),
            (10 + width, 5.6 + length, z + height),
        )
        for x in range(-10, 11, 4):
            clear(
                parts,
                (x - width, 5.6 - length, z),
                (x + width, 15.44 + length, z + height),
            )

names = {
    "SHA_PW_A01": "big_pipe",
    "SUM_OF_A06": "dead_letter",
    "SHA_XX_L040": "overflow_link",
    "SUM_OF_L002": "pool_link",
}
for line in routes["lines"]:
    if line["kind"] != "tunnel":
        continue
    parts = inspect(names[line["id"]], here)
    path = np.asarray(path_of(routes)(line), float)
    path -= path[0]
    assert len(parts) == len(path) + 1
    for i, delta in enumerate(np.diff(path, axis=0)):
        # Project each tube perpendicular to the direction of its centreline.
        forward = delta / np.linalg.norm(delta)
        right = np.array([forward[1], -forward[0], 0])
        right /= np.linalg.norm(right)
        up = np.cross(right, forward)
        tri = parts[f"Tube {i + 1}"] - path[i]
        across = tri @ right
        vertical = tri @ up
        assert not (
            (across.min(1) < width)
            & (across.max(1) > -width)
            & (vertical.min(1) < height / 2)
            & (vertical.max(1) > -height / 2)
        ).any()
        # Test lateral room through the centre of the pipe, including fasteners.
        if line.get("min_width_m"):
            centre = (vertical.min(1) < 0.1) & (vertical.max(1) > -0.1)
            assert np.abs(across[centre]).min() >= line["min_width_m"] / 2
print("Hiding places and tunnel checks passed")
