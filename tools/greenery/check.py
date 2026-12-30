"""Check the exported GLB with the Python standard library."""

import json
import struct
from pathlib import Path

# Triangle budget, X width, Y depth, Z height in Blender metres
spec = {
    "Oak": (1400, 8, None, 9),
    "Cherry": (1200, None, None, 6),
    "Poplar": (900, None, None, 12),
    "Cloud pine": (1100, None, None, 5),
    "Palm": (900, None, None, 8),
    "Hedge": (300, 4, 1.1, 1.3),
    "Shrub": (350, 1.6, None, 1.6),
    "Flower bed": (700, 4, 1.6, None),
    "Meadow tuft": (300, 2, 2, 0.5),
    "Ivy": (900, 3.6, None, 6),
    "Balcony planter": (500, 3.2, None, None),
    "Park bench": (300, 2, None, None),
    "Park lamp": (250, None, None, 4),
    "Fountain": (900, 6, 6, None),
    "Bandstand": (1500, 7, 7, 5.5),
}
raw = Path(__file__).with_name("plants.glb").read_bytes()
magic, ver, length, size, kind = struct.unpack_from("<4sIII4s", raw)
assert (magic, ver, length, kind) == (b"glTF", 2, len(raw), b"JSON")
g = json.loads(raw[20 : 20 + size])
data = memoryview(raw)[28 + size :]
assert not g.get("images") and "uri" not in g["buffers"][0]


def read(index):
    a = g["accessors"][index]
    v = g["bufferViews"][a["bufferView"]]
    start = v.get("byteOffset", 0) + a.get("byteOffset", 0)
    fmt = struct.Struct(
        "<" + {5121: "B", 5123: "H", 5125: "I", 5126: "3f"}[a["componentType"]]
    )
    return [
        fmt.unpack_from(data, start + i * v.get("byteStride", fmt.size))
        for i in range(a["count"])
    ]


def sub(a, b):
    return tuple(i - j for i, j in zip(a, b))


def winding(a, b, c, n):
    x, y, z = sub(b, a)
    i, j, k = sub(c, a)
    return (y * k - z * j) * n[0] + (z * i - x * k) * n[1] + (x * j - y * i) * n[2]


assert len(g["nodes"]) == len(g["meshes"]) == len(spec)
assert sorted(g["scenes"][g["scene"]]["nodes"]) == list(range(len(spec)))
previous = -1
total = 0
for node, name in zip(sorted(g["nodes"], key=lambda o: o["translation"][0]), spec):
    mesh = g["meshes"][node["mesh"]]
    assert node["name"] == mesh["name"] == name
    assert not {"children", "matrix", "rotation", "scale"} & node.keys()
    tx, ty, tz = node["translation"]
    assert ty == tz == 0
    points = []
    tris = 0
    slots = set()
    for p in mesh["primitives"]:
        assert p.get("mode", 4) == 4
        slots.add(p["material"])
        coords = read(p["attributes"]["POSITION"])
        normals = read(p["attributes"]["NORMAL"])
        indices = [i for (i,) in read(p["indices"])]
        assert len(indices) % 3 == 0
        tris += len(indices) // 3
        for t in range(0, len(indices), 3):
            i, j, k = indices[t : t + 3]
            assert winding(coords[i], coords[j], coords[k], normals[i]) > 0, (name, t)
        points.extend((x, -z, y) for x, y, z in coords)
    assert len(slots) <= 5
    materials = [g["materials"][m] for m in slots]
    assert all(m.get("alphaMode", "OPAQUE") == "OPAQUE" for m in materials)
    if name == "Park lamp":
        assert any(any(m.get("emissiveFactor", [])) for m in materials)
    (x, X), (y, Y), (z, Z) = [(min(axis), max(axis)) for axis in zip(*points)]
    assert abs(x + X) < 0.001 and tx + x > previous, name
    previous = tx + X
    assert abs(Y if name in ("Ivy", "Balcony planter") else y + Y) < 0.001, name
    assert abs(Z if name == "Ivy" else z) < 0.001, name
    if name == "Ivy":
        assert y >= -0.50001
    budget, *dims = spec[name]
    assert 0 < tris <= budget, (name, tris)
    actual = (X - x, Y - y, Z - z)
    assert all(
        a > 0 and (b is None or abs(a - b) < 0.01) for a, b in zip(actual, dims)
    ), name
    print(f"{name:18} {tris:4}/{budget:4}  {X - x:.2f} x {Y - y:.2f} x {Z - z:.2f} m")
    total += tris
print(f"Passed {len(spec)} meshes, {total:,} triangles")
