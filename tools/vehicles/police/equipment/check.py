"""Validate police equipment GLBs against map and sight data, without Blender."""

import json
import math
import struct
from pathlib import Path

HERE = Path(__file__).resolve().parent
CONTENT = HERE.parents[3] / "content"


def load(name):
    assert (HERE / f"{name}.blend").is_file()
    data = (HERE / f"{name}.glb").read_bytes()
    magic, version, total, length, kind = struct.unpack_from("<4sIII4s", data)
    assert (magic, version, total, kind) == (b"glTF", 2, len(data), b"JSON")
    g = json.loads(data[20 : 20 + length])
    assert g["images"] and all("bufferView" in i for i in g["images"])
    return g, data[28 + length :]


def samples(g, buf, index):
    a = g["accessors"][index]
    v = g["bufferViews"][a["bufferView"]]
    start = v.get("byteOffset", 0) + a.get("byteOffset", 0)
    code = {5126: "f", 5123: "H", 5121: "B"}[a["componentType"]]
    fmt = struct.Struct("<" + code * int(a["type"][-1]))
    for i in range(a["count"]):
        yield fmt.unpack_from(buf, start + i * v.get("byteStride", fmt.size))


def check():
    sight = json.loads((CONTENT / "tuning.json").read_text())["senses"]["searchlight"]
    for name in ("searchlight", "camera_idle", "camera_detected"):
        g, buf = load(name)
        rotating = set()
        for animation in g["animations"]:
            for channel in animation["channels"]:
                target = channel["target"]
                if target["path"] == "rotation":
                    sampler = animation["samplers"][channel["sampler"]]
                    assert len(set(samples(g, buf, sampler["output"]))) > 1
                    rotating.add(g["nodes"][target["node"]]["name"])
        assert rotating == {"Pan", "Tilt"}, name
        if name == "searchlight":
            light = g["extensions"]["KHR_lights_punctual"]["lights"][0]
            assert light["range"] == sight["m"]
            assert math.isclose(
                math.degrees(light["spot"]["outerConeAngle"]) * 2,
                sight["deg"],
                abs_tol=0.001,
            )
            beam = next(n for n in g["nodes"] if n["name"] == "Beam assembly")
            for p in g["meshes"][beam["mesh"]]["primitives"]:
                assert g["materials"][p["material"]]["alphaMode"] == "BLEND"
                alphas = {v[-1] for v in samples(g, buf, p["attributes"]["COLOR_0"])}
                assert min(alphas) == 0 and len(alphas) > 1
        print(name, "motion OK")
    lines = {
        r["id"]: r
        for r in json.loads((CONTENT / "map/routes.json").read_text())["lines"]
    }
    gates = [
        lines[p["line"]]
        for p in json.loads((CONTENT / "map/places.json").read_text())["places"]
        if p["kind"] == "scanner_gate"
    ]
    for w, h in {(r["width_m"], r["height_m"]) for r in gates}:
        for state in ("calm", "warning", "alarm"):
            name = f"gate_{w}_{state}"
            g, buf = load(name)
            for node in g["nodes"]:
                assert node["name"] in ("Curtain", "Mount")
                for p in g["meshes"][node["mesh"]]["primitives"]:
                    a = p["attributes"]["POSITION"]
                    if node["name"] == "Curtain":
                        assert g["materials"][p["material"]]["alphaMode"] == "BLEND"
                        bounds = g["accessors"][a]
                        assert bounds["max"][1:] == [h / 2, w / 2] and bounds["min"][
                            1:
                        ] == [-h / 2, -w / 2]
                    else:
                        # Blender Z is glTF Y. The scan curtain is the only pass-through mesh.
                        assert all(
                            abs(z) >= h / 2 or abs(y) >= w / 2
                            for _, z, y in samples(g, buf, a)
                        ), name
            print(name, "opening OK")
    print(len(gates), "mapped gates")


if __name__ == "__main__":
    check()
