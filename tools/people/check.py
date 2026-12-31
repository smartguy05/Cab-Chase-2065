"""Run with blender --background -t 8 --python-exit-code 1 -P check.py."""

import json
import struct
from pathlib import Path

import bpy
from mathutils import Matrix, Vector, geometry

here = Path(__file__).resolve().parent
# Original local bounds include hats, the umbrella and the raised hand.
heights = {
    "Hail": 1.9861,
    "Office": 1.8925,
    "Shopper": 1.7541,
    "Student": 1.7382,
    "Courier": 1.8212,
    "Fitter": 1.8533,
    "Rain": 2.036,
    "Runner": 1.8102,
    "Vendor": 1.7822,
    "Tourist": 1.8123,
    "Club": 1.9649,
    "Stroll": 1.8061,
    "Reader": 1.5505,
    "Lunch": 1.467,
    "Listen": 1.434,
    "Rest": 1.43,
}


def require(test, message):
    if not test:
        raise ValueError(message)


def proportions(mesh, name, seated, check):
    def selection(label):
        attr = mesh.attributes.get(label)
        check(attr and attr.domain == "POINT", "missing " + label)
        points = [v.co.copy() for v, flag in zip(mesh.vertices, attr.data) if flag.value]
        check(len(points) >= 1, "empty " + label)
        return points

    def center(points):
        return sum(points, Vector()) / len(points)

    # Distances between the skull end planes exclude hair and jaw projection.
    crown = selection("Crown")
    normal = geometry.normal(crown)
    head = abs((center(crown) - center(selection("Chin"))).dot(normal))
    height = center(crown).z - min(v.co.z for v in mesh.vertices)
    if seated:
        height += 0.928 - 0.62
    heads = height / head
    sides = [selection("Shoulder" + s) for s in ("-1", "1")]
    seams = [center(selection("Seam" + s)) for s in ("-1", "1")]
    axis = (seams[1] - seams[0]).xy.normalized()
    neck = center(selection("Neckline"))
    for shoulder, seam in zip(sides, seams):
        check(neck.z > seam.z > center(shoulder).z, "shoulder slope")
    breadth = (
        sum(max(sign * axis.dot(p.xy) for p in side) for sign, side in zip((-1, 1), sides)) / height
    )
    broad = name in {"Office", "Courier", "Fitter", "Vendor", "Tourist", "Lunch", "Rest"}
    lo, hi = (0.24, 0.27) if broad else (0.21, 0.24)
    winter = name in {"Shopper", "Rain", "Stroll", "Rest"}
    max_upper, max_fore = (0.065 * 1.15, 0.05 * 1.15) if winter else (0.067, 0.053)

    def diameter(label):
        ring = selection(label)
        return max((a - b).length for a in ring for b in ring) / height

    # Forward is local -Y. The buried ends of the neck overlap the skull and torso.
    rise = center(selection("Neck")) - center(selection("NeckBase"))
    check(0.04 < diameter("Neck") < 0.062, "neck diameter")
    check(0 < rise.z / height < 0.06 and rise.y < 0, "neck length or lean")
    for sign in ("-1", "1"):
        elbow = center(selection("Elbow" + sign))
        upper_axis = elbow - center(selection("Biceps" + sign))
        fore_axis = center(selection("Wrist" + sign)) - elbow
        check(upper_axis.angle(fore_axis) > 0.04, "straight elbow")
    arms = [
        (diameter("Biceps" + s), diameter("Forearm" + s), diameter("Wrist" + s))
        for s in ("-1", "1")
    ]
    print(f"{name:9} {heads:.3f} {breadth:.4f}", *(f"{a:.4f}/{b:.4f}/{c:.4f}" for a, b, c in arms))
    check(7 <= heads <= 7.5, f"{heads:.3f} heads")
    check(lo <= breadth <= hi, f"shoulders {breadth:.4f}")
    for upper, fore, wrist in arms:
        check(0.061 <= upper <= max_upper, f"upper sleeve {upper:.4f}")
        check(0.047 <= fore <= max_fore, f"forearm {fore:.4f}")
        check(wrist < fore < upper, "sleeve taper")


def inspect(source):
    objects = bpy.context.scene.objects
    require(sorted(o.name for o in objects) == sorted(heights), "Unexpected scene objects")
    stats = {}
    for i, (name, height) in enumerate(heights.items()):
        o = objects[name]

        def check(test, msg, name=name):
            require(test, f"{name} {msg}")

        check(o.type == "MESH" and not o.parent and not o.children and not o.modifiers, "hierarchy")
        expected = Matrix.Translation(((i % 6) * 1.48, (i // 6) * 2.15, 0))
        check(max(abs(x) for row in o.matrix_world - expected for x in row) < 1e-5, "transform")
        mesh = o.data
        check(all(v.normal.length > 0.95 for v in mesh.vertices), "invalid normals")
        if source:
            proportions(mesh, name, i >= 12, check)
        n = len(mesh.loop_triangles)
        check(6000 <= n <= 10000, f"{n} triangles")
        vs = [v.co.copy() for v in mesh.vertices]
        low = min(p.z for p in vs)
        high = max(p.z for p in vs)
        check(abs(high - low - height) <= 0.05, f"height {high - low}")
        check(abs(low) < 0.002 and sum(p.z < 0.003 for p in vs) >= 4, f"ground {low}")
        for sign in [-1, 1]:
            check(any(sign * p.x > 0.05 and p.z < 0.019 for p in vs), "foot missing")
            if i >= 12:
                seat = [p for p in vs if 0.035 < sign * p.x < 0.183 and -0.21 < p.y < 0.12]
                check(abs(min(p.z for p in seat) - 0.5275) < 0.01, "seat contact")
                check(
                    any(0.59 < p.z < 0.66 and abs(p.y) < 0.12 for p in seat), "hip depth or height"
                )
                check(
                    any(p.z < 0.005 and p.y < -0.4 and p.x * sign > 0.05 for p in vs),
                    "seated foot position",
                )
        check(1 <= len(mesh.materials) <= 3, "materials")
        attr = mesh.color_attributes.active_color
        check(attr and (not source or attr.name == "Pigment"), "missing Pigment")
        palette = {tuple(round(x * 255) for x in c.color_srgb) for c in attr.data}
        check(
            len(palette) >= 6 and all(c[3] == 255 for c in palette),
            "missing or transparent palette",
        )
        positions = {tuple(round(x, 5) for x in p) for p in vs}
        stats[name] = (n, palette, positions)
        if not source:
            old_n, expected_palette, expected_positions = original[name]
            check(positions == expected_positions, "vertex positions changed in export")
            check(n == old_n, "triangle count changed in export")
            # glTF can quantize linear RGB. Allow a one-step sRGB rounding difference.
            for rgb in palette ^ expected_palette:
                other = palette if rgb in expected_palette else expected_palette
                check(
                    any(max(abs(a - b) for a, b in zip(rgb, c)) <= 1 for c in other),
                    "palette changed in export",
                )
        for m in mesh.materials:
            nodes = m.node_tree.nodes
            shader = next(node for node in nodes if node.type == "BSDF_PRINCIPLED")
            link = shader.inputs["Base Color"].links
            check(
                link and link[0].from_node.type in ("VERTEX_COLOR", "ATTRIBUTE"), "Base Color input"
            )
            check(
                getattr(
                    link[0].from_node,
                    "layer_name",
                    getattr(link[0].from_node, "attribute_name", ""),
                )
                in ("", attr.name),
                "colour binding",
            )
        if not source:
            print(f"{name:9s} {n:5d} tris  {high - low:.3f} m")
    return stats


bpy.ops.wm.open_mainfile(filepath=str(here / "crowd.blend"))
print(
    "Person    Heads Shoulder  Left upper/fore/wrist  Right upper/fore/wrist (fractions of height)"
)
original = inspect(True)
raw = (here / "crowd.glb").read_bytes()
doc = json.loads(raw[20 : 20 + struct.unpack_from("<I", raw, 12)[0]])
require(
    not any(doc.get(k) for k in ("textures", "images", "skins", "animations")),
    "unexpected GLB resources",
)
require(len(doc["nodes"]) == len(doc["meshes"]) == 16, "GLB node or mesh count")
require(not any(node.get("children") for node in doc["nodes"]), "GLB children")
require(sorted(node["mesh"] for node in doc["nodes"]) == list(range(16)), "GLB mesh ownership")
for m in doc["meshes"]:
    for p in m["primitives"]:
        attributes = p["attributes"]
        require({"NORMAL", "POSITION", "COLOR_0"} <= attributes.keys(), "GLB attributes")
        require(
            len({doc["accessors"][i]["count"] for i in attributes.values()}) == 1,
            "GLB attribute lengths",
        )
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=str(here / "crowd.glb"))
total = sum(n for n, _, _ in inspect(False).values())
print(
    f"PASS | 16 people | {total:,} triangles | heads, shoulders, sleeves, transforms, heights, feet, seats, materials and vertex colours"
)
