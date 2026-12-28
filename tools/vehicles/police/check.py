"""Validate police geometry against gameplay sizes and traffic rendering budgets."""

import json
import struct
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
from check_vehicle import model_problems, read_glb

UNITS = (
    "wrench",
    "snake",
    "drip",
    "wrench_varga",
    "snake_tolliver",
    "wrench_damaged",
    "snake_damaged",
    "drip_damaged",
)


def check():
    tuning = json.loads((HERE.parents[2] / "content/tuning.json").read_text())
    errors = []
    for unit in UNITS:
        folder = HERE / "vehicles" / unit
        size = tuning["police"]["units"][unit.split("_")[0]]["size_m"]
        for suffix in ("", "_simple"):
            path = folder / (unit + suffix + ".glb")
            errors.extend(model_problems("traffic", size, path, bool(suffix)))
            count, slots = read_glb(path)
            print(path.name, count, "triangles,", len(slots), "materials")
            if len(slots) > 6:
                errors.append(f"{path.name} exceeds six materials")
            data = path.read_bytes()
            length = struct.unpack_from("<I", data, 12)[0]
            gltf = json.loads(data[20 : 20 + length])
            for mesh in gltf["meshes"]:
                for prim in mesh["primitives"]:
                    if (
                        gltf["materials"][prim["material"]]["name"]
                        in {"paint_main", "paint_second"}
                        and "COLOR_0" not in prim["attributes"]
                    ):
                        errors.append(f"{path.name} missing vertex paint")
        for file in (
            unit + ".blend",
            "view_front.png",
            "view_back.png",
            "view_side.png",
        ):
            if not (folder / file).is_file():
                errors.append(f"Missing {unit}/{file}")
    if errors:
        raise SystemExit("\n".join(errors))


if __name__ == "__main__":
    check()
