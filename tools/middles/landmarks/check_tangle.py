"""Inspect Blender's packed Tangle GLBs in glTF coordinates (Y up)."""

import json
import struct
import sys
from pathlib import Path

import numpy as np

here = Path(__file__).resolve().parent
sys.path.insert(0, str(here.parents[1] / "vehicles"))
from check_vehicle import read_glb

detailed = None
for name in ("big_scale", "lantern_net", "lantern_net_simple", "tuna"):
    path = here / (name + ".glb")
    data = path.read_bytes()
    size = struct.unpack_from("<I", data, 12)[0]
    g = json.loads(data[20 : 20 + size])
    assert path.with_suffix(".blend").is_file()
    assert g["images"] and all("bufferView" in im for im in g["images"])

    def array(index, width, g=g, size=size, data=data):
        a = g["accessors"][index]
        view = g["bufferViews"][a["bufferView"]]
        dtype = {5126: "<f4", 5125: "<u4", 5123: "<u2", 5121: "u1"}[a["componentType"]]
        offset = 28 + size + view.get("byteOffset", 0) + a.get("byteOffset", 0)
        assert "byteStride" not in view
        return np.frombuffer(data, dtype, a["count"] * width, offset).reshape(-1, width)

    if name == "big_scale":
        materials = {m["name"]: m for m in g["materials"]}
        for key in ("foundry", "bronze"):
            assert "normalTexture" in materials[key]
            assert "metallicRoughnessTexture" in materials[key]["pbrMetallicRoughness"]
        assert "baseColorTexture" in materials["dial"]["pbrMetallicRoughness"]
        assert sum(m["name"].startswith("Porcelain register") for m in g["meshes"]) == 2
    shades = {}
    for i, m in enumerate(g["meshes"]):
        for p in m["primitives"]:
            attr = p["attributes"]
            pos = array(attr["POSITION"], 3)
            normals = array(attr["NORMAL"], 3)
            ids = array(p["indices"], 1).reshape(-1, 3)
            a, b, c = pos[ids].transpose(1, 0, 2)
            normal = np.cross(b - a, c - a)
            assert np.isfinite(pos).all() and np.isfinite(normals).all()
            assert (np.sum(normal * normals[ids[:, 0]], axis=1) > 0).all(), m["name"]
            if name == "big_scale":
                if m["name"].startswith("Porcelain register"):
                    # Print reads left-to-right on both faces. glTF V increases downwards.
                    uv = array(attr["TEXCOORD_0"], 2)
                    assert g["materials"][p["material"]]["name"] == "dial"
                    assert np.allclose(
                        uv[:, 0], 0.5 + np.sign(pos[:, 2]) * pos[:, 0] / 5.44, atol=1e-5
                    )
                    assert np.allclose(
                        uv[:, 1], 0.5 - (pos[:, 1] - 17) / 5.44, atol=1e-5
                    )
                # Project along the flight path and test triangle vs rectangle on all separating axes.
                tri = pos[ids][:, :, :2] - [-14, 7.85]
                half = np.array([1.6, 1.25])
                hits = ((tri.min(axis=1) < half) & (tri.max(axis=1) > -half)).all(
                    axis=1
                )
                for edge in (tri - np.roll(tri, 1, axis=1)).transpose(1, 0, 2):
                    axis = edge[:, ::-1] * [1, -1]
                    projected = (tri * axis[:, None, :]).sum(axis=2)
                    extent = np.abs(axis) @ half
                    hits &= (projected.min(axis=1) <= extent) & (
                        projected.max(axis=1) >= -extent
                    )
                assert not hits.any(), m["name"]
            if name.startswith("lantern_net") and m["name"].startswith("80 shades"):
                material = g["materials"][p["material"]]
                if any(material.get("emissiveFactor", [])):
                    # The x pitch is 1.5 m. Check every shade independently of triangle order.
                    slots = np.rint(pos[:, 0] / 1.5 + 39.5).astype(int)
                    for slot in np.unique(slots):
                        verts = pos[slots == slot]
                        assert len(ids[np.all(slots[ids] == slot, axis=1)]) == (
                            16 if name.endswith("simple") else 120
                        )
                        shades.setdefault(i, []).append(
                            (
                                int(slot),
                                round(float(verts[:, 1].max()), 4),
                                material["name"],
                            )
                        )
    if name.startswith("lantern_net"):
        layout = sorted(
            (tuple(n["translation"]), sorted(shades[n["mesh"]]))
            for n in g["nodes"]
            if n["mesh"] in shades
        )
        assert len(shades) == 5 and len(layout) == 50
        assert all([s[0] for s in row] == list(range(80)) for _, row in layout)
        if name.endswith("simple"):
            assert layout == detailed
        else:
            detailed = layout
    if name == "tuna":
        (eye,) = [n for n in g["nodes"] if n["name"] == "Camera eye"]
        assert np.allclose(eye["translation"], [-7, 0.44, 1.63])
    print(name, read_glb(path)[0], "triangles")
