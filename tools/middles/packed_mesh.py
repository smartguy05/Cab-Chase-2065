"""Load exported Blender triangles in metres, Z up, checking normals and maps."""

import json
import struct
import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "vehicles"))
from check_vehicle import node_matrix, read_glb


def inspect(name, here, check_light=None):
    path = here / f"{name}.glb"
    data = path.read_bytes()
    size = struct.unpack_from("<I", data, 12)[0]
    doc = json.loads(data[20 : 20 + size])
    assert path.with_suffix(".blend").is_file()
    assert doc["images"] and all("bufferView" in im for im in doc["images"])

    def array(index, n):
        a = doc["accessors"][index]
        view = doc["bufferViews"][a["bufferView"]]
        off = 28 + size + view.get("byteOffset", 0) + a.get("byteOffset", 0)
        assert "byteStride" not in view
        return np.frombuffer(
            data,
            {5126: "<f4", 5125: "<u4", 5123: "<u2"}[a["componentType"]],
            n * a["count"],
            off,
        ).reshape(-1, n)

    result = {}
    for node in doc["nodes"]:
        assert not node.get("children")
        matrix = np.array(node_matrix(node))
        triangles = []
        lit = False
        for prim in doc["meshes"][node["mesh"]]["primitives"]:
            lit |= any(doc["materials"][prim["material"]].get("emissiveFactor", []))
            ids = array(prim["indices"], 1).reshape(-1, 3)
            pts = array(prim["attributes"]["POSITION"], 3)
            normals = array(prim["attributes"]["NORMAL"], 3)
            a, b, c = pts[ids].transpose(1, 0, 2)
            assert np.isfinite(pts).all()
            assert (
                np.sum(np.cross(b - a, c - a) * normals[ids[:, 0]], axis=1) > 0
            ).all(), node["name"]
            world = pts @ matrix[:3, :3].T + matrix[:3, 3]
            triangles.append((world[:, [0, 2, 1]] * [1, -1, 1])[ids])
        if check_light:
            check_light(node["name"], lit)
        result[node["name"]] = np.concatenate(triangles)
    print(name, read_glb(path)[0], "triangles")
    return result
