"""Last Call Cabs. Service pad at origin, dispatch office behind the north wall."""

import sys
from math import cos, pi, sin, tau
from pathlib import Path
from random import Random

import bpy
from mathutils import Matrix, Vector

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
from frontage import (
    assets,
    box,
    clay,
    con,
    cotton,
    cream,
    export,
    gold,
    ink,
    iron,
    jade,
    lamp,
    mat,
    mesh,
    pipe,
    place,
    pts,
    red,
    rng,
    rust,
    save,
    sc,
    steel,
    wire,
    wood,
)

sys.path.insert(0, str(HERE))
from forms import key as cut_key
from forms import loft, tube, turn

tea = mat("Tea", (0.059, 0.022, 0.006), 0.18)
nickel = mat("Nickel silver", (0.488, 0.422, 0.311), 0.556, 0, 0.63)
brass = mat("Brushed brass", (0.542, 0.301, 0.073), 0.615, 0, 0.51)
lacquer = mat("Lacquer", (0.022, 0.016, 0.014), 0.57, 0, 0.055)
walnut = mat("Varnished walnut", (0.224, 0.083, 0.032), 0.75)
green = mat("Bankers green", (0.036, 0.194, 0.074), 0.539)
floor = mat("Oiled floor", (0.109, 0.12, 0.111), 0.637)
paper = mat("Paper", (0.863, 0.754, 0.543))
faded = mat("Tarnished label", (0.152, 0.103, 0.072))
cobalt = mat("Cobalt", (0.041, 0.099, 0.218))
ion = mat("Ceramic", (0.024, 0.91, 0.693), 0.49, 3)
wall = mat("Coal brick", (0.144, 0.092, 0.068))
desk_x, desk_y = -4.47, 9.122


def finish(name, rough, metal=0):
    material = bpy.data.materials.new(name)
    material.use_nodes = True
    nodes = material.node_tree.nodes
    link = material.node_tree.links.new
    shader = nodes.get("Principled BSDF").inputs
    shader["Roughness"].default_value = rough
    shader["Metallic"].default_value = metal

    def texture(suffix):
        node = nodes.new("ShaderNodeTexImage")
        node.image = bpy.data.images.load(str(HERE / "maps" / f"{name}{suffix}.jpg"))
        node.image.pack()
        return node

    link(texture("").outputs[0], shader["Base Color"])
    if name not in ("print", "keepsakes"):
        orm = texture("_orm")
        orm.image.colorspace_settings.name = "Non-Color"
        split = nodes.new("ShaderNodeSeparateColor")
        link(orm.outputs[0], split.inputs[0])
        link(split.outputs[1], shader["Roughness"])
        link(split.outputs[2], shader["Metallic"])
        tex = texture("_normal")
        tex.image.colorspace_settings.name = "Non-Color"
        bump = nodes.new("ShaderNodeNormalMap")
        bump.inputs[0].default_value = 1.35
        link(tex.outputs[0], bump.inputs[1])
        link(bump.outputs[0], shader["Normal"])
    return material


timber = finish("timber", 0.54)
alloy = finish("alloy", 0.48, 0.78)
baize = finish("baize", 0.91)
enamel = finish("enamel", 0.66, 0.12)
printed = finish("print", 0.87)
keepsakes = finish("keepsakes", 0.936)
labels = []


def label(x, y, z, w, h, rect, angle=None):
    # Printed quads face the visitor or lie on a horizontal surface.
    across = Vector((1, 0, 0))
    up = Vector((0, 0, 1))
    if angle is not None:
        across = Vector((cos(angle), sin(angle), 0))
        up = Vector((-sin(angle), cos(angle), 0))
    mesh(
        [
            Vector((x, y, z)) + i * w / 2 * across + j * h / 2 * up
            for i, j in [(-1, -1), (1, -1), (1, 1), (-1, 1)]
        ],
        [(0, 1, 2, 3)],
        printed,
    )
    labels.append(rect)


def dress(data):
    uv = data.uv_layers.active.data
    for p in data.polygons:
        m = data.materials[p.material_index]
        if m in (printed, keepsakes):
            u, v, w, h = labels.pop(0)
            pad = 0 if m == keepsakes else 2
            for k, (i, j) in zip(p.loop_indices, [(0, 1), (1, 1), (1, 0), (0, 0)]):
                uv[k].uv = (
                    (u + pad + i * (w - 2 * pad)) / 2048,
                    1 - (v + pad + j * (h - 2 * pad)) / 2048,
                )
        elif m in (timber, alloy, baize, enamel):
            scale = {timber: 2.7, alloy: 8, baize: 4, enamel: 1.7}[m]
            for k in p.loop_indices:
                uv[k].uv *= scale
    assert not labels


def lettering(body, p, rot, size, m):
    d = bpy.data.curves.new("Stamp", "FONT")
    d.body = body
    d.size = size
    d.align_x = d.align_y = "CENTER"
    d.extrude = 0.00012
    d.resolution_u = 5
    o = bpy.data.objects.new("Stamp", d)
    sc.collection.objects.link(o)
    bpy.context.view_layer.update()
    g = o.to_mesh()
    mesh(
        [Vector(p) + rot @ v.co for v in g.vertices],
        [tuple(f.vertices) for f in g.polygons],
        m,
    )
    o.to_mesh_clear()
    bpy.data.objects.remove(o, do_unlink=True)
    bpy.data.curves.remove(d)


def shift(start, pivot, spin=0, lean=0, delta=(0, 0, 0)):
    r = Matrix.Rotation(spin, 3, "Z") @ Matrix.Rotation(lean, 3, "Y")
    p = Vector(pivot)
    for k in range(start, len(pts)):
        pts[k] = p + r @ (Vector(pts[k]) - p) + Vector(delta)


def soften(ob, width):
    # Apply rounded edges before export. Keep type and small fittings intact.
    import bmesh

    bm = bmesh.new()
    bm.from_mesh(ob.data)
    edges = [
        e
        for e in bm.edges
        if e.is_manifold
        and e.calc_face_angle() > 1.3
        and all(a.calc_length() > width * 2.2 for v in e.verts for a in v.link_edges)
    ]
    bmesh.ops.bevel(
        bm,
        geom=edges,
        offset=width,
        segments=3 if width > 0.001 else 2,
        affect="EDGES",
        clamp_overlap=False,
    )
    bm.to_mesh(ob.data)
    bm.free()
    ob.data.update()
    # Interpolate normals along curved faces and split them at creases.
    ob.data.shade_smooth()
    ob.data.set_sharp_from_angle(angle=0.83)


def part(name, x=0, y=0, z=0, a=0):
    save(name)
    dress(assets[name])
    ob = place(name, x, y, z, a)
    widths = {
        "Nana desk": 0.008,
        "Open drawer with fare key": 0.0016,
        "Ledger and tea": 0.001,
        "Dispatch files": 0.003,
        "Dispatch key wall": 0.00085,
        "Office chair": 0.008,
        "Rotary telephone": 0.002,
        "Receiver": 0.003,
        "Banker lamp": 0.0015,
    }
    if name in widths:
        if name in ("Rotary telephone", "Receiver", "Banker lamp"):
            ob.data.shade_smooth()
            ob.data.set_sharp_from_angle(angle=0.83)
        else:
            soften(ob, widths[name])
    if name in (
        "Ledger and tea",
        "Nana desk",
        "Banker lamp",
        "Office chair",
        "Open drawer with fare key",
    ):
        # Small deviations from turned, milled and hand-bent shapes.
        for vertex in ob.data.vertices:
            v = vertex.co
            if (
                name == "Ledger and tea"
                and (v.x + 0.421) ** 2 + (v.y + 0.121) ** 2 < 0.126**2
                and v.z > 0.865
            ):
                v.x += 0.0024 * sin(v.y * 68 + v.z * 14)
                v.z += 0.0014 * sin(47 * v.x + v.y * 33)
            elif name == "Banker lamp" and v.z > 0.451:
                v.z += 0.031 * v.x + 0.0012 * sin(26 * v.x + 14 * v.y)
            elif name == "Office chair":
                v.z += 0.009 * sin(9 * v.x) * max(0, v.z - 0.53)
            elif name == "Nana desk" and v.y < -0.519:
                v.y += 0.0017 * sin(v.x * 17) + 0.0011 * sin(v.x * 41)
            elif name == "Open drawer with fare key" and v.z < 0.94:
                v.z += 0.00033 * sin(v.x * 43 + v.y * 18)
        ob.data.update()
    if name in ("Scalloped awning", "Counter service"):
        ob.data.shade_smooth()
        ob.data.set_sharp_from_angle(angle=0.8)
    return ob


def ring(x, y, z, r, b, m, axis="Z", n=24):
    rot = Matrix.Rotation(pi / 2 if axis != "Z" else 0, 3, "X" if axis == "Y" else "Y")
    pts = []
    steps = 6 if n < 40 else 10
    for i in range(n):
        for j in range(steps):
            d = r + b * cos(j * tau / steps)
            pts.append(
                Vector((x, y, z))
                + rot
                @ Vector(
                    (
                        d * cos(i * tau / n),
                        d * sin(i * tau / n),
                        b * sin(j * tau / steps),
                    )
                )
            )
    mesh(
        pts,
        [
            (
                steps * i + j,
                steps * ((i + 1) % n) + j,
                steps * ((i + 1) % n) + (j + 1) % steps,
                steps * i + (j + 1) % steps,
            )
            for i in range(n)
            for j in range(steps)
        ],
        m,
    )


def disc(x, y, z, r, h, m, n=24, tip=None):
    pipe((x, y, z), (x, y, z + h), r, m, n, tip)


def arc(x, y, z, r, a, b, m, d=0.012):
    wire(
        [
            (x + r * cos(a + (b - a) * i / 16), y, z + r * sin(a + (b - a) * i / 16))
            for i in range(17)
        ],
        d,
        m,
    )


def cage(x, y, z):
    disc(x, y, z - 0.238, 0.113, 0.234, lamp)
    disc(x, y, z - 0.312, 0.064, 0.079, lamp, 16, 0.114)
    disc(x, y, z, 0.146, 0.103, iron, 20, 0.089)
    for h in (-0.03, -0.184, -0.268):
        ring(x, y, z + h, 0.134, 0.011, brass)
    for j in range(6):
        a = j * pi / 3
        wire(
            [
                (x + 0.136 * cos(a), y + 0.136 * sin(a), z),
                (x + 0.136 * cos(a), y + 0.136 * sin(a), z - 0.27),
                (x, y, z - 0.339),
            ],
            0.008,
            iron,
            6,
        )


# Warehouse slab, worn yellow paint, flush recessed lift and floor drains.
box(0, 0, -0.258, 14.4, 13.54, 0.48, con)
for i in range(10):
    for j in range(9):
        box(-6.48 + i * 1.44, -6 + j * 1.5, -0.015, 1.433, 1.494, 0.03, floor)
disc(0, 0, 0.002, 4.46, 0.053, iron, 96)
disc(0, 0, 0.054, 4.304, 0.012, floor, 96)
for r, m in [(4.357, steel), (4.034, gold), (3.91, ink)]:
    ring(0, 0, 0.063, r, 0.018, m, n=96)
for i in range(60):
    a = i * tau / 60
    box(
        4.218 * cos(a),
        4.218 * sin(a),
        0.069,
        0.165,
        0.151,
        0.007,
        gold if i % 4 else clay,
        a + 0.386,
        "Z",
    )
    disc(4.408 * cos(a), 4.408 * sin(a), 0.055, 0.034, 0.008, steel, 6)
for s in (-1, 1):
    box(0, s * 1.458, 0.069, 6.49, 0.188, 0.011, iron)
    for j in range(37):
        box(-3.151 + j * 0.175, s * 1.458, 0.078, 0.064, 0.155, 0.01, steel)
    box(0, s * 4.897, 0.012, 12.9, 0.283, 0.021, ink)
    for j in range(129):
        box(-6.4 + j * 0.1, s * 4.897, 0.028, 0.047, 0.29, 0.021, iron)
part("Turntable")


# A reusable brick run. Short courses stagger around the vertical steel beams.
def masonry(length, height):
    box(0, 0.094, height / 2, length, 0.188, height, con)
    n = round(length / 0.386)
    for j in range(round(height / 0.174)):
        w = length / n
        for i in range(n + j % 2):
            a = max(0, (i - 0.5 * (j % 2)) * w)
            b = min(length, (i + 1 - 0.5 * (j % 2)) * w)
            box(
                (a + b - length) / 2,
                -0.009,
                0.087 + 0.174 * j,
                b - a - 0.011,
                0.026,
                0.164,
                rng.choice([wall, wall, wall, wall, clay, rust]),
            )


masonry(9.4, 5.4)
part("Workshop rear", 2.3, 6.574)
masonry(13.2, 5.4)
part("East wall", 7.007, 0, 0, -pi / 2)


def mullions(width, height):
    for i in range(9):
        box(-width / 2 + i * width / 8, 0, height / 2, 0.05, 0.114, height, iron)
    for i in range(5):
        box(0, 0, i * height / 4, width, 0.103, 0.044, iron)
    box(0, 0, -0.046, width + 0.14, 0.279, 0.099, steel)


for j in (-4.4, 0, 4.4):
    box(0, 0.031, -0.482, 4.4, 0.239, 0.966, jade)
    box(0, 0.031, 3.949, 4.4, 0.239, 1.065, wall)
    mullions(4.355, 3.419)
    part("West glazing " + str(j), -7.013, j, 0.965, pi / 2)
box(0, 0, 5.511, 14.4, 13.65, 0.232, iron)
for y in (-6.47, -3.288, 0, 3.288, 6.47):
    for z in (4.862, 5.321):
        box(0, y, z, 14.188, 0.316, 0.068, steel)
    box(0, y, 5.101, 14.19, 0.089, 0.478, iron)
    for s in (-1, 1):
        box(s * 6.837, y, 2.568, 0.242, 0.299, 5.135, iron)
        pipe((s * 6.835, y, 3.839), (s * 5.736, y, 4.914), 0.076, iron)
for i in range(5):
    x = 2.347 + i * 0.455
    pipe(
        (x, -6.564, 4.466),
        (x, 6.578, 4.466),
        0.171 if i == 0 else 0.09,
        rust if i % 2 else steel,
        20,
    )
    for y in (-6.18, -3.28, 0, 3.28, 6.18):
        pipe(
            (x, y - 0.086, 4.466), (x, y + 0.086, 4.466), 0.204 if not i else 0.12, iron
        )
        box(x, y, 4.768, 0.046, 0.051, 0.499, iron)
for x in (-4.43, 0, 4.426):
    for y in (-3.28, 3.28):
        pipe((x, y, 4.922), (x, y, 4.234), 0.023, iron)
        disc(x, y, 4.112, 0.544, 0.227, iron, 24, 0.131)
        disc(x, y, 4.085, 0.484, 0.047, cream)
for x in (-2.312, 1.544, 5.812):
    wire([(x, 6.494, 4.92), (x, 6.359, 3.774), (x, 5.967, 3.774)], 0.043, iron)
    cage(x, 5.967, 3.77)
for i in range(22):
    ring(
        -3.459 + 0.108 * i,
        -0.019,
        4.898 - 1.021 * sin(i * pi / 21),
        0.085,
        0.019,
        brass if i % 5 == 0 else iron,
        "Y" if i % 2 else "X",
        12,
    )
part("Trusses and lighting")
# Tool chests against the back wall.
for x in (-0.861, 2.091, 4.941):
    box(x, 5.98, 0.49, 2.54, 0.914, 0.895, iron)
    box(x, 5.958, 0.983, 2.696, 0.981, 0.127, wood)
    for col in (-0.621, 0.621):
        for j in range(5):
            box(
                x + col,
                5.508,
                0.173 + j * 0.165,
                1.192,
                0.07,
                0.152,
                red if x < 3 else jade,
            )
            box(x + col, 5.447, 0.199 + j * 0.165, 0.787, 0.084, 0.042, steel)
    box(x, 6.462, 1.941, 2.369, 0.103, 1.424, iron)
    for i in range(10):
        u = x - 1.021 + i * 0.227
        h = 0.394 + 0.044 * i
        box(u, 6.371, 2.309 - h / 2, 0.051, 0.04, h, steel)
        ring(u, 6.369, 2.301, 0.063, 0.019, steel, "Y", 10)
        arc(u, 6.368, 2.309 - h, 0.066, 0, pi, steel, 0.024)
        pipe((u, 6.431, 2.331), (u, 6.311, 2.331), 0.016, brass)
    for i in range(7):
        u = x - 1.072 + i * 0.302
        r = rng.uniform(0.061, 0.135)
        h = rng.uniform(0.119, 0.347)
        disc(u, 5.881, 1.04, r, h, rng.choice([steel, red, jade]))
        disc(u, 5.881, 1.04 + h, r + 0.006, 0.015, brass)
    box(x, 6.33, 2.809, 2.556, 0.407, 0.092, steel)
    box(x, 6.143, 2.744, 1.98, 0.08, 0.067, cream)
part("Ozzie workshop")
# Gerald is a loose replacement lift assembly, with insulated hoses and locking pins.
for z, r, h, m in [
    (0, 0.446, 0.09, iron),
    (0.09, 0.391, 0.182, steel),
    (0.272, 0.373, 0.067, ion),
    (0.339, 0.422, 0.076, iron),
    (0.415, 0.352, 0.113, rust),
    (0.528, 0.321, 0.067, steel),
    (0.595, 0.241, 0.049, ink),
]:
    disc(0, 0, z, r, h, m, 36)
for j in range(10):
    a = tau * j / 10
    disc(0.389 * cos(a), 0.389 * sin(a), 0.086, 0.026, 0.336, brass, 6)
ring(0, 0, 0.626, 0.196, 0.026, ion)
part("Gerald", 5.417, 2.57, 0.004)
for s in (-1, 1):
    ring(0, 0, 0.383, 0.346, 0.043, ink, "Y")
    pipe((s * 0.341, 0, 0.32), (s * 0.341, 0, 0.059), 0.038, iron)
box(0, 0, 0.429, 0.866, 0.144, 0.302, red)
part("Hose reel", 5.815, 4.573, 0.006)
# Dispatch office. Leave the service window open above the counter.
box(-4.85, 9.018, -0.119, 5.3, 4.992, 0.237, timber)
box(-4.85, 9.018, 3.386, 5.3, 4.992, 0.174, iron)
box(-4.85, 6.601, 4.334, 5.3, 0.24, 2.162, enamel)
box(-4.85, 11.515, 1.678, 5.3, 0.21, 3.373, wall)
box(-2.308, 9.061, 1.682, 0.188, 4.988, 3.376, enamel)
for z in (0.438, 2.995):
    box(-7.408, 9.028, z, 0.19, 5.032, 0.864, timber)
for x in (-7.357, -3.923, -2.408):
    box(x, 6.644, 1.65, 0.169, 0.286, 3.312, iron)
box(-5.627, 6.654, 0.527, 3.368, 0.207, 1.066, enamel)
box(-5.627, 6.65, 1.119, 3.501, 0.503, 0.107, timber)
box(-4.889, 6.639, 2.898, 5.046, 0.211, 0.804, timber)
box(-5.618, 6.634, 2.353, 3.426, 0.115, 0.065, iron)
for i in range(6):
    box(-7.283 + i * 0.674, 6.653, 1.78, 0.043, 0.071, 1.341, iron)
part("Dispatch enclosure")
mullions(4.78, 1.752)
part("Office window", -7.365, 9, 0.84, pi / 2)
# Hooks are separate from the keys. One dusty patch has no legible tag.
box(0, 0, 0, 2.452, 0.117, 1.657, timber)
for s in (-1, 1):
    box(1.224 * s, -0.067, 0, 0.059, 0.114, 1.746, alloy)
    box(0, -0.066, 0.849 * s, 2.489, 0.12, 0.052, alloy)


# The empty hook retains only a pale impression and the two mounting screws.
for j in range(7):
    box(0, -0.071, 0.694 - j * 0.223, 2.401, 0.043, 0.212, timber)
    box(0, -0.094, 0.796 - j * 0.223, 2.405, 0.009, 0.005, alloy)
    for i in range(14):
        x = (i - 6.5) * 0.169
        z = 0.744 - 0.223 * j
        number = i + 14 * j
        if number != 39:
            box(x, -0.097, z + 0.031, 0.116, 0.011, 0.034, alloy)
            label(
                x,
                -0.10265,
                z + 0.031,
                0.112,
                0.031,
                (number % 10 * 200, number // 10 * 60, 200, 60),
            )
        else:
            box(x, -0.0927, z + 0.031, 0.115, 0.0006, 0.033, faded)
        for s in (-1, 1):
            u = x + 0.048 * s
            pipe((u, -0.092, z + 0.031), (u, -0.106, z + 0.031), 0.004, alloy, 16)
            box(u, -0.1062, z + 0.031, 0.006, 0.0005, 0.001, ink, s * 0.49 + j, "Y")
        pipe((x, -0.09, z), (x, -0.102, z), 0.012, alloy, 20)
        ring(x, -0.102, z, 0.008, 0.0016, steel, "Y", 18)
        path = [(x, -0.098, z), (x, -0.132, z)]
        path.extend(
            (x, -0.132 - 0.018 * sin(t * pi / 16), z + 0.018 * (1 - cos(t * pi / 16)))
            for t in range(1, 9)
        )
        # Continuous curved steel rather than intersecting segments.
        hook_points = []
        sides = 12
        for t, (_, cy, cz) in enumerate(path):
            a = max(0, t - 1) * pi / 16
            for k in range(sides):
                b = k * tau / sides
                hook_points.append(
                    (
                        x + 0.0045 * cos(b),
                        cy + 0.0045 * sin(b) * sin(a),
                        cz + 0.0045 * sin(b) * cos(a),
                    )
                )
        quads = []
        for t in range(len(path) - 1):
            for k in range(sides):
                u = t * sides + k
                v = t * sides + (k + 1) % sides
                quads.append((u, v, v + sides, u + sides))
        mesh(
            hook_points,
            quads + [tuple(range(len(hook_points) - sides, len(hook_points)))],
            steel,
        )
        if number == 39:
            continue
        ring(x, -0.13, z - 0.026, 0.031, 0.0025, alloy, "Y", 32)
        ring(x, -0.135, z - 0.026, 0.031, 0.0023, steel, "Y", 32)
        ring(x, -0.138, z - 0.061, 0.012, 0.0015, nickel, "X", 20)
        cut_key(
            (x, -0.145, z - 0.072),
            0.531 + 0.061 * sin(number),
            nickel if number % 3 else alloy,
            brass,
            number,
            0.102 + 0.273 * sin(number * 2.1),
            True,
        )
        if sin(number * 2.38) > -0.36:
            start = len(pts)
            box(
                x - 0.035,
                -0.14,
                z - 0.085,
                0.031,
                0.006,
                0.076,
                [red, baize, cotton, cobalt][number % 4],
                0.29,
                "Y",
            )
            ring(x - 0.026, -0.14, z - 0.049, 0.009, 0.0014, steel, "X", 20)
            ring(x - 0.026, -0.144, z - 0.057, 0.004, 0.0016, alloy, "Y", 12)
            box(x - 0.036, -0.1435, z - 0.09, 0.021, 0.001, 0.036, paper, 0.29, "Y")
            for k in range(3):
                box(
                    x - 0.036 - k * 0.0016,
                    -0.1442,
                    z - 0.087 - k * 0.005,
                    0.014,
                    0.0005,
                    0.001,
                    ink,
                    0.29,
                    "Y",
                )

            shift(start, (x - 0.026, -0.14, z - 0.052), lean=0.247 * sin(4.61 * number))
part("Dispatch key wall", -3.903, 11.297, 1.798)
# Preserve the grouping of each cover, label and paper block as the books lean.
used = Random(2165)
kraft = mat("Kraft", (0.428, 0.235, 0.104), 0.96)
linen = mat("Worn linen", (0.364, 0.296, 0.205), 0.927)
burgundy = mat("Book cloth", (0.188, 0.033, 0.027), 0.94)
sage = mat("Faded olive", (0.124, 0.147, 0.068), 0.92)
foliage = [
    mat("Pothos " + str(k), c, 0.812)
    for k, c in enumerate(
        [
            (0.046, 0.115, 0.021),
            (0.113, 0.192, 0.039),
            (0.218, 0.298, 0.06),
            (0.058, 0.192, 0.09),
        ]
    )
]


def clipping(x, y, z, w, h, rect, angle):
    start = len(pts)
    # Paper fixed at its top edge. Curl the unsupported lower corners.
    for i in range(6):

        def point(t, v):
            return (
                x + w * (t - 0.5),
                y - 0.002 - 0.028 * (1 - v) ** 2 * (0.4 + t) - 0.008 * sin(pi * t),
                z + h * (v - 0.5) + 0.006 * t * t * (1 - v),
            )

        a, b = i / 6, (i + 1) / 6
        for j in range(5):
            c, d = j / 5, (j + 1) / 5
            mesh(
                [point(a, c), point(b, c), point(b, d), point(a, d)],
                [(0, 1, 2, 3)],
                keepsakes,
            )
            u, v, r, s = rect
            labels.append((u + a * r, v + (1 - d) * s, r / 6, s / 5))
    box(x, y - 0.011, z + h * 0.474, w * 0.31, 0.006, 0.037, linen, 0.039, "Y")
    shift(start, (x, y, z), lean=angle)


def plant(x, y, z, r):
    turn(
        (x, y, z),
        [
            (0, 0.65 * r),
            (0.013, 0.93 * r),
            (0.024, r),
            (0.038, 0.86 * r),
            (r * 1.27, r),
            (1.32 * r, r * 1.087),
            (1.47 * r, 1.078 * r),
            (1.5 * r, r),
            (1.45 * r, 0.907 * r),
        ],
        clay,
        40,
    )
    disc(x, y, z + 1.391 * r, r * 0.939, 0.012, walnut, 32)
    for i in range(10):
        a = i * 2.399
        start = Vector((x, y, z + r * 1.412))
        stem = []
        for j in range(15):
            f = j / 14
            p = start + Vector(
                (
                    cos(a) * r * (1.98 * f + 0.19 * sin(6 * f + i)),
                    sin(a) * r * f * 2.18,
                    r * (sin(f * pi) * 1.23 + f * (1.27 if i % 2 else -3.52)),
                )
            )
            stem.append(p)
            if j % 2 or j < 3:
                continue
            t = a + 0.75 * (-1) ** (j // 2)
            axis = (
                Vector((cos(t), sin(t), used.uniform(-1.02, 0.33)))
                * r
                * used.uniform(0.47, 0.89)
            )
            side = Vector((-axis.y, axis.x, 0.032 * r)) * 0.422
            leaf = []
            for b in range(13):
                f = b / 12
                mid = p + axis * f + Vector((0, 0, 0.021 * sin(pi * f) - 0.032 * f * f))
                for k in range(-3, 4):
                    w = k / 3
                    leaf.append(
                        mid
                        + side * w * (0.015 + sin(pi * f) ** 0.64) * (1.42 - 0.77 * f)
                        + Vector((0, 0, -0.014 * abs(w) * sin(pi * f)))
                    )
            mesh(
                leaf,
                [(q, q + 7, q + 8, q + 1) for q in range(84) if q % 7 != 6],
                used.choice(foliage),
            )
            tube(
                [leaf[q + 3] + Vector((0, 0, 0.0006)) for q in range(0, 70, 7)],
                0.0007,
                sage,
                5,
            )
        tube(stem, 0.0027, sage, 6)


def stack(x, y, z, n, w, d):
    for i in range(n):
        start = len(pts)
        h = used.uniform(0.014, 0.049)
        box(x, y, z + 0.002, w, d, 0.004, used.choice([linen, kraft, burgundy, sage]))
        for j in range(4):
            box(
                x + used.uniform(-0.008, 0.008),
                y + used.uniform(-0.01, 0.01),
                z + 0.004 + h * (j + 0.5) / 4,
                w * 0.972,
                d * 0.956,
                h * 0.249,
                paper if j % 3 else cotton,
            )
        box(x, y, z + h + 0.005, w, d, 0.003, kraft)
        shift(
            start,
            (x, y, z),
            used.uniform(-0.14, 0.14),
            delta=(used.uniform(-0.022, 0.022), used.uniform(-0.024, 0.024), 0),
        )
        z += h + 0.0065


def book(x, y, z, w, h, lean, idx):
    start = len(pts)
    cover = used.choice([burgundy, sage, ink, linen, baize, cobalt, walnut])
    d = used.uniform(0.245, 0.337)
    for side in (-1, 1):
        box(x + side * (w - 0.005) / 2, y + d / 2, z + h / 2, 0.005, d, h, cover)
    for k in range(5):
        ph = h - used.uniform(0.008, 0.027)
        box(
            x + (k - 2) * (w - 0.011) / 5,
            y + d * 0.515,
            z + ph / 2 + 0.004,
            (w - 0.012) / 5,
            d * used.uniform(0.887, 0.945),
            ph,
            used.choice([paper, cotton]),
        )
    # Slight bow to a loaded binder and creases where the cloth turns.
    for j in range(8):

        def edge(k, t):
            return (
                x + (k / 8 - 0.5) * w,
                y - 0.007 * sin(k * pi / 8) - 0.002 * sin(t * pi),
                z + h * t,
            )

        for t in (0, 0.5):
            mesh(
                [edge(j, t), edge(j + 1, t), edge(j + 1, t + 0.5), edge(j, t + 0.5)],
                [(0, 1, 2, 3)],
                cover,
            )
    if idx % 4:
        v = z + h * used.uniform(0.34, 0.73)
        b = len(pts)
        box(x, y - 0.01, v, w * 0.76, 0.004, 0.077, cotton)
        label(
            x,
            y - 0.0121,
            v + 0.009,
            w * 0.69,
            0.031,
            (idx % 10 * 200, idx // 10 * 60, 200, 60),
        )
        box(x, y - 0.0124, v - 0.021, w * 0.45, 0.001, 0.002, ink)
        shift(b, (x, y, v), lean=used.uniform(-0.09, 0.09))
        if w > 0.069:
            ring(x, y - 0.009, z + 0.055, 0.012, 0.002, steel, "Y", 14)
            pipe((x, y - 0.008, z + 0.055), (x, y - 0.011, z + 0.055), 0.011, ink, 16)
    else:
        for off in (0.026, 0.039, h - 0.031):
            box(x, y - 0.009, z + off, w, 0.004, 0.005, brass)
    if idx % 3 == 1:
        box(x, y + 0.06, z + h, 0.003, 0.08, 0.05, gold if idx % 2 else red, 0.067)
    shift(
        start,
        (x, y, z),
        used.uniform(-0.056, 0.056),
        lean,
        (0, 0, w / 2 * abs(sin(lean))),
    )


def shelf_height(x, i):
    return (
        0.514 + i * 0.879 - (0.009 + 0.005 * i) * max(0, 1 - ((x + 6.324) / 0.695) ** 2)
    )


for i in range(3):
    rows = []
    for k in range(25):
        x = -7.025 + k * 1.402 / 24
        z = shelf_height(x, i)
        y = 10.899 + 0.003 * sin(1.05 * k + i)
        rows.append(
            [
                (x, y, z - 0.068),
                (x, y + 0.493, z - 0.068),
                (x, y + 0.493, z),
                (x, y, z),
                (x, y - 0.007, z - 0.012),
                (x, y - 0.007, z - 0.059),
            ]
        )
    loft(rows, timber)
    for x in (-6.927, -5.707):
        pipe((x, 11.305, z - 0.32), (x, 10.94, z - 0.076), 0.019, iron)
    # Rows are filled in groups, with space for papers and different lean directions.
    previous = 0
    x = -6.911
    for j in range([6, 8, 5][i]):
        w = used.uniform(0.046, 0.102)
        h = used.uniform(0.263, 0.448)
        lean = used.uniform(-0.022, 0.022)
        if j == [5, 7, 4][i]:
            lean = [-0.21, -0.226, -0.245][i]
        if i == 1 and j > 4:
            lean = [0.012, -0.084, -0.228][j - 5]
        if lean < -0.03:
            x += abs(sin(lean)) * min(h, previous) - 0.012
        previous = h
        book(
            x + w / 2,
            used.uniform(10.886, 10.998),
            shelf_height(x, i),
            w,
            h,
            lean,
            10 * i + j,
        )
        x += w + 0.014
stack(-5.945, 11.099, shelf_height(-5.945, 0) + 0.002, 9, 0.477, 0.389)
stack(-5.826, 11.107, shelf_height(-5.826, 1) + 0.004, 6, 0.311, 0.347)
plant(-5.881, 11.049, shelf_height(-5.881, 2) + 0.005, 0.123)
for x in (-7.021, -5.61):
    box(x, 11.173, 1.361, 0.064, 0.471, 2.73, iron)
    for z in (0.47, 1.353, 2.23):
        pipe((x, 10.953, z), (x, 10.928, z), 0.014, alloy, 12)
clipping(-6.268, 10.881, 2.089, 0.475, 0.237, (0, 0, 2048, 1024), -0.103)
clipping(-5.87, 10.867, 1.295, 0.174, 0.17, (0, 1024, 1024, 1024), 0.14)
# Notices and brass picture light.
box(-5.362, 11.375, 1.95, 0.424, 0.054, 1.074, timber)
for j in range(3):
    start = len(pts)
    z = 1.67 + 0.287 * j
    box(-5.362, 11.338, z, 0.391, 0.02, 0.247, paper)
    label(
        -5.362,
        11.327,
        z,
        0.383,
        0.229,
        [(512, 856, 512, 288), (1536, 856, 512, 288), (1256, 1576, 780, 452)][j],
    )
    pipe((-5.36, 11.326, z + 0.105), (-5.36, 11.31, z + 0.105), 0.01, red)
    shift(start, (-5.362, 11.31, z), lean=[0.055, -0.068, 0.027][j])
box(-3.91, 11.287, 2.974, 2.08, 0.091, 0.411, alloy)
label(-3.91, 11.24, 2.974, 2.041, 0.339, (0, 608, 1024, 240))
for x in (-4.8, -3):
    pipe((x, 11.39, 2.68), (x, 11.007, 2.68), 0.021, alloy)
pipe((-5.08, 11.003, 2.69), (-2.712, 11.003, 2.69), 0.049, alloy, 32)
pipe((-5.036, 11.003, 2.643), (-2.756, 11.003, 2.643), 0.017, cream, 20)
part("Dispatch files")
# Cabinet and worktop. Right drawer slides out towards Nana.
box(0, 0, 0.796, 2.517, 1.079, 0.094, timber)
box(0, 0, 0.737, 2.454, 1.038, 0.067, timber)
box(0, -0.453, 0.511, 2.326, 0.099, 0.438, timber)
for x in (-0.908, 0.908):
    box(x, -0.058, 0.365, 0.554, 0.786, 0.686, timber)
    for z in (0.159, 0.377, 0.591):
        box(x, 0.359, z, 0.534, 0.062, 0.199, timber)
        arc(x, 0.406, z, 0.069, pi, 2 * pi, alloy)
    for dx in (-0.195, 0.195):
        box(x + dx, -0.451, 0.383, 0.054, 0.051, 0.691, alloy)
box(0.956, -0.025, 1.027, 0.571, 0.504, 0.367, timber)
for s in (-1, 1):
    box(0.956 + 0.268 * s, 0.37, 1.027, 0.035, 0.284, 0.367, timber)
box(0.956, 0.127, 1.219, 0.61, 0.817, 0.045, timber)
# Stepped ogee edge and beaded casework.
for z, r in [(0.753, 0.007), (0.765, 0.011), (0.819, 0.006), (0.834, 0.004)]:
    tube([(-1.249, -0.534, z), (1.249, -0.534, z)], r, walnut)
for s in (-1, 1):
    u = 0.956 + s * 0.273
    for i in range(4):
        disc(u + i * 0.007 * s, -0.285, 0.857, 0.006, 0.342, walnut, 16)
    for h in (0.856, 1.191):
        turn(
            (u, -0.281, h),
            [(0, 0.022), (0.006, 0.024), (0.015, 0.018), (0.021, 0.017)],
            alloy,
            28,
        )
for h in (0.849, 0.971, 1.089, 1.205):
    tube([(0.672, -0.292, h), (1.236, -0.292, h)], 0.005, walnut)
part("Nana desk", desk_x, desk_y)
box(0.946, 0.616, 0.903, 0.492, 0.621, 0.052, timber)
for s in (-1, 1):
    box(0.946 + 0.233 * s, 0.619, 1.03, 0.026, 0.629, 0.248, timber)
box(0.946, 0.93, 1.018, 0.549, 0.054, 0.322, timber)
arc(0.946, 0.972, 1.035, 0.079, 0, pi, alloy)
box(0.946, 0.69, 0.931, 0.437, 0.425, 0.004, baize)
for s in (-1, 1):
    for j in range(25):
        box(0.946 + s * 0.209, 0.505 + 0.016 * j, 0.9334, 0.0015, 0.01, 0.0009, cotton)
    pipe(
        (0.946 + 0.079 * s, 0.952, 1.035),
        (0.946 + 0.079 * s, 0.985, 1.035),
        0.022,
        alloy,
        32,
    )
    ring(0.946 + 0.079 * s, 0.984, 1.035, 0.017, 0.003, alloy, "Y", 32)
    for j in range(4):
        box(0.946 + 0.233 * s, 0.877, 0.955 + j * 0.052, 0.027, 0.036, 0.024, walnut)
    for t in (0.557, 0.847):
        disc(0.946 + 0.233 * s, t, 1.154, 0.006, 0.0015, alloy, 20)
        box(0.946 + 0.233 * s, t, 1.1556, 0.009, 0.001, 0.0002, ink, s * t, "Z")
# Receipts, paper clips and worn meter tokens in the tray.
for j in range(3):
    a = pi + [0.03, -0.161, 0.22][j]
    box(0.812, 0.749, 0.934 + j * 0.001, 0.133, 0.084, 0.0009, paper, a, "Z")
label(0.812, 0.749, 0.9366, 0.131, 0.081, (1256, 1576, 780, 452), a)
for j in range(3):
    start = len(pts)
    x = 0.771 + j * 0.032
    wire(
        [
            (
                x + (0.011 - 0.00012 * k) * cos(k * 0.18),
                0.606 + 0.024 * sin(k * 0.18) - k * 0.00018,
                0.935,
            )
            for k in range(56)
        ],
        0.0014,
        steel,
    )
    shift(
        start,
        (x, 0.606, 0.935),
        spin=[0.45, -0.65, -0.15][j],
        delta=(0, [0.012, -0.022, 0.003][j], 0.0002 * j),
    )
for i in range(4):
    u = 1.086 + 0.023 * sin(i * 3)
    v = 0.596 + 0.019 * cos(i * 1.9)
    h = 0.933 + 0.004 * i
    disc(u, v, h, 0.026, 0.004, alloy, 40)
    ring(u, v, h + 0.004, 0.022, 0.001, alloy, n=40)
    lettering(
        "5", (u, v, h + 0.0043), Matrix.Rotation(pi + 0.34 * i, 3, "Z"), 0.028, brass
    )
    for k in range(28):
        a = k * tau / 28
        disc(
            u + 0.019 * cos(a), v + 0.019 * sin(a), h + 0.004, 0.0008, 0.0005, brass, 6
        )
# A milled blade and numbered fibre tag share a split ring.
ring(0.937, 0.755, 0.937, 0.04, 0.0036, alloy, n=64)
ring(0.937, 0.755, 0.943, 0.04, 0.003, alloy, n=64)
ring(0.938, 0.705, 0.947, 0.012, 0.002, steel, "X", 36)
cut_key((0.938, 0.685, 0.941), 1.085, nickel, brass, 8, -0.104)
box(1.047, 0.752, 0.94, 0.141, 0.083, 0.011, walnut, 0.23, "Z")
label(1.047, 0.752, 0.9457, 0.135, 0.078, (0, 856, 512, 288), pi + 0.23)
ring(0.988, 0.746, 0.946, 0.005, 0.002, alloy)
ring(0.981, 0.746, 0.947, 0.0115, 0.0017, steel, "Y", 28)

part("Open drawer with fare key", desk_x, desk_y)
box(0, 0, 0.853, 0.411, 0.578, 0.016, timber)
for i in range(6):
    box(0, 0, 0.862 + i * 0.002, 0.358, 0.513, 0.002, paper, 0.017 * sin(i), "Z")
for j in range(12):
    box(-0.032, -0.14 + j * 0.023, 0.8745, 0.246, 0.0019, 0.001, iron)
box(0, -0.249, 0.877, 0.189, 0.055, 0.014, alloy)
pipe((0.139, -0.118, 0.883), (0.179, 0.129, 0.883), 0.009, ink)
pipe((0.133, -0.141, 0.883), (0.139, -0.118, 0.883), 0.003, alloy, 10, 0.009)
# Hand-thrown cup with a hollow bowl, rolled lip and one continuous pulled handle.
turn(
    (-0.421, -0.121, 0.846),
    [
        (0, 0.081),
        (0.002, 0.108),
        (0.008, 0.113),
        (0.013, 0.11),
        (0.016, 0.09),
        (0.013, 0.083),
    ],
    timber,
)
turn(
    (-0.421, -0.121, 0.859),
    [
        (0, 0.05),
        (0.004, 0.057),
        (0.012, 0.057),
        (0.018, 0.064),
        (0.033, 0.073),
        (0.055, 0.079),
        (0.129, 0.082),
        (0.154, 0.084),
        (0.16, 0.083),
        (0.162, 0.08),
        (0.161, 0.077),
        (0.156, 0.076),
        (0.111, 0.075),
        (0.03, 0.061),
        (0.018, 0.042),
    ],
    cotton,
    80,
)
turn((-0.421, -0.121, 1.0), [(0, 0.074), (0.004, 0.076), (0.002, 0.071)], tea)
ring(-0.421, -0.121, 1.019, 0.081, 0.0025, cobalt, n=72)
ring(-0.421, -0.121, 1.009, 0.083, 0.001, cobalt, n=72)
tube(
    [
        (
            -0.486 - 0.069 * sin(pi * t / 36) ** 0.73,
            -0.121,
            0.944 + 0.052 * cos(pi * t / 36),
        )
        for t in range(37)
    ],
    [0.011 + 0.006 * cos(pi * t / 36) ** 6 for t in range(37)],
    cotton,
    18,
)
turn(
    (-0.789, -0.347, 0.845),
    [
        (0, 0.064),
        (0.004, 0.073),
        (0.011, 0.073),
        (0.014, 0.067),
        (0.115, 0.067),
        (0.119, 0.071),
        (0.125, 0.071),
        (0.127, 0.065),
        (0.123, 0.062),
        (0.01, 0.062),
    ],
    alloy,
)
for i in range(7):
    theta = [0.17, 0.33, 1.13, 2.79, 3.37, 3.53, 5.1][i]
    root = Vector((-0.789, -0.347, 0.87))
    tip = Vector(
        (
            -0.789 + 0.068 * cos(theta),
            -0.347 + 0.068 * sin(theta),
            used.uniform(0.995, 1.123),
        )
    )
    v = (tip - root).normalized()
    pipe(root, tip, 0.007, gold if i % 2 else red, 6)
    pipe(tip, tip + v * 0.024, 0.007, timber, 12, 0.0017)
    pipe(tip + v * 0.024, tip + v * 0.03, 0.0017, ink, 12, 0.0002)

# Inlaid desktop, stitched blotter and stacked logbooks.
box(-0.127, -0.032, 0.844, 0.987, 0.836, 0.002, baize)
for j in range(56):
    box(-0.602 + j * 0.017, -0.436, 0.8454, 0.011, 0.0014, 0.0006, cotton)
for s in (-1, 1):
    box(0, 0.513 * s, 0.8433, 2.463, 0.003, 0.0007, alloy)
    box(1.232 * s, 0, 0.8433, 0.003, 1.029, 0.0007, alloy)
box(0, -0.541, 0.793, 2.472, 0.005, 0.006, alloy)
# Three pull-out document trays facing the customer.
for j in range(3):
    start = len(pts)
    z = 0.911 + j * 0.117
    box(0.956, -0.284, z, 0.53, 0.025, 0.099, walnut)
    box(0.956, -0.299, z, 0.254, 0.008, 0.065, alloy)
    label(0.956, -0.3034, z, 0.234, 0.052, (648, 1152 + j * 144, 600, 138))
    for s in (-1, 1):
        pipe(
            (0.956 + s * 0.19, -0.297, z),
            (0.956 + s * 0.19, -0.336, z),
            0.014,
            alloy,
            24,
        )
        pipe(
            (0.956 + s * 0.19, -0.332, z),
            (0.956 + s * 0.19, -0.346, z),
            0.026,
            alloy,
            24,
        )
    if j == 2:
        box(0.956, -0.234, z - 0.041, 0.484, 0.083, 0.008, walnut)
        for k in range(6):
            box(
                0.948,
                -0.234,
                z - 0.034 + k * 0.008,
                0.403,
                0.083,
                0.007,
                cotton if k % 2 else paper,
            )
        shift(start, (0.956, -0.284, z), delta=(0, -0.071, 0))
        clipping(
            1.139, -0.412, z - 0.061, 0.136, 0.136, (1024, 1024, 1024, 1024), -0.138
        )
for j in range(3):
    start = len(pts)
    z = 0.882 + j * 0.075
    for side in (-1, 1):
        box(
            0.534,
            -0.36,
            z + side * 0.032,
            0.413,
            0.259,
            0.006,
            [burgundy, walnut, baize][j],
        )
    box(0.534, -0.481, z, 0.411, 0.021, 0.061, [burgundy, walnut, baize][j])
    box(0.534, -0.35, z, 0.39, 0.231, 0.057, cotton)
    box(0.534, -0.491, z, 0.364, 0.012, 0.039, cotton)
    label(0.534, -0.4974, z, 0.26, 0.037, (648, 1152 + (j + 3) * 144, 600, 138))
    for s in (-1, 1):
        for k in range(2):
            box(0.534 + s * (0.17 + 0.013 * k), -0.499, z, 0.005, 0.005, 0.07, alloy)
    for k in range(10):
        box(0.33, -0.36, z - 0.024 + k * 0.005, 0.002, 0.227, 0.001, paper)
    shift(
        start,
        (0.534, -0.36, z),
        spin=[0.045, -0.08, 0.109][j],
        delta=([-0.012, -0.02, 0.009][j], [0, 0.023, 0.008][j], 0),
    )
label(0, 0, 0.8752, 0.352, 0.50, (0, 1152, 640, 880), 0)
for s in (-1, 1):
    disc(0.077 * s, -0.25, 0.884, 0.007, 0.002, steel, 16)

for j in range(3):
    box(-0.872, 0.041, 0.844 + j * 0.002, 0.26, 0.15, 0.002, paper, -0.11 * j, "Z")
label(-0.872, 0.041, 0.8493, 0.257, 0.148, (1256, 1576, 780, 452), -0.22)

# Folded wire readers on the open fare book. One folded arm has a tape repair.
start = len(pts)
for side in (-1, 1):
    u = side * 0.063
    tube(
        [
            (
                u + 0.052 * cos(t * tau / 48),
                0.037 * sin(t * tau / 48),
                0.894 + 0.002 * cos(t * tau / 48),
            )
            for t in range(49)
        ],
        0.0031,
        walnut,
    )
    tube(
        [
            (
                u + 0.051 * cos(t * tau / 48),
                0.036 * sin(t * tau / 48),
                0.895 + 0.002 * cos(t * tau / 48),
            )
            for t in range(4, 22)
        ],
        0.0016,
        alloy,
    )
    tube(
        [
            (side * 0.114, 0, 0.894),
            (side * 0.118, 0, 0.883),
            (-side * 0.043, 0.017 * side, 0.88),
            (-side * 0.079, 0.019 * side, 0.88),
            (-side * 0.091, 0, 0.88),
        ],
        0.0025,
        alloy,
    )
    box(side * 0.115, 0, 0.894, 0.012, 0.01, 0.006, walnut)
tube(
    [
        (-0.012, 0, 0.894),
        (-0.006, 0.009, 0.897),
        (0.006, 0.009, 0.897),
        (0.012, 0, 0.894),
    ],
    0.0027,
    alloy,
)
pipe((0.091, 0.003, 0.883), (0.067, 0.005, 0.882), 0.004, cotton, 14)
shift(start, (0, 0, 0.876), -0.524, delta=(-0.013, 0.036, 0))
# Tea string and a small paper tab draped over the near side.
tube(
    [
        (-0.416, -0.177, 1.003),
        (-0.412, -0.202, 1.023),
        (-0.413, -0.212, 1.016),
        (-0.409, -0.211, 0.964),
    ],
    0.0011,
    paper,
    8,
)
box(-0.408, -0.212, 0.948, 0.029, 0.003, 0.041, burgundy, -0.098, "Y")
box(-0.408, -0.214, 0.948, 0.018, 0.001, 0.018, gold, 0.69, "Y")
# Faded, broken cup marks beside the blotter.
stain = mat("Tea marks", (0.113, 0.038, 0.015), 0.91)
for a, b in [(0.21, 1.73), (1.91, 2.2), (2.47, 3.15), (4.33, 5.81)]:
    track = []
    for k in range(36):
        t = a + (b - a) * k / 35
        r = 0.066 + 0.0013 * sin(t * 18)
        for edge in (r, r + 0.0024 + 0.0014 * sin(12 * t)):
            track.append((-0.975 + edge * cos(t), -0.261 + edge * sin(t), 0.84313))
    mesh(track, [(k, k + 1, k + 3, k + 2) for k in range(0, 70, 2)], stain)

part("Ledger and tea", desk_x, desk_y)

# Rolled shade with domed end caps and continuous swept yoke.
turn(
    (0, 0, 0),
    [
        (0, 0.139),
        (0.005, 0.154),
        (0.014, 0.156),
        (0.022, 0.149),
        (0.026, 0.128),
        (0.03, 0.126),
        (0.038, 0.133),
        (0.047, 0.124),
        (0.055, 0.094),
        (0.062, 0.068),
        (0.075, 0.047),
        (0.09, 0.04),
        (0.094, 0.03),
        (0.12, 0.024),
        (0.32, 0.023),
        (0.34, 0.033),
        (0.358, 0.035),
        (0.369, 0.029),
        (0.38, 0.021),
    ],
    alloy,
)
for s in (-1, 1):
    tube(
        [
            (s * 0.203 * sin(t * pi / 64), 0, 0.368 + 0.182 * (1 - cos(t * pi / 64)))
            for t in range(33)
        ],
        0.012,
        alloy,
    )
    pipe((s * 0.153, 0, 0.55), (s * 0.217, 0, 0.55), 0.021, alloy, 32)
    pipe((s * 0.21, 0, 0.55), (s * 0.222, 0, 0.55), 0.027, alloy, 32, 0.014)
for inner, m in [(0, green), (0.006, cotton)]:
    rows = []
    for i in range(33):
        t = pi * (i / 32 - 0.5)
        x = 0.144 * sin(t) + 0.046 * sin(t) ** 9
        r = (0.124 - inner) * max(0.008, cos(t)) ** 0.42
        rows.append(
            [
                (x, r * cos(j * pi / 40), 0.495 + r * 1.19 * sin(j * pi / 40))
                for j in range(41)
            ]
        )
    faces = [(k, k + 1, k + 42, k + 41) for k in range(41 * 32) if k % 41 != 40]
    mesh(
        [p for row in rows for p in row],
        faces if not inner else [f[::-1] for f in faces],
        m,
    )
    if not inner:
        for idx in (0, -1):
            tube([row[idx] for row in rows], 0.005, alloy)
pipe((-0.132, 0, 0.529), (0.132, 0, 0.529), 0.026, cream, 40)
tube([(0.124, -0.052, 0.317), (0.124, -0.052, 0.572)], 0.0018, alloy)
for j in range(20):
    turn(
        (0.124, -0.052, 0.316 + j * 0.009),
        [(-0.004, 0.001), (0, 0.004), (0.004, 0.001)],
        alloy,
        10,
    )

for h, r in [
    (0.02, 0.15),
    (0.038, 0.12),
    (0.082, 0.05),
    (0.097, 0.035),
    (0.337, 0.034),
    (0.365, 0.039),
]:
    ring(0, 0, h, r, 0.006, alloy, n=48)
for j in range(12):
    a = tau * j / 12
    disc(0.023 * cos(a), 0.023 * sin(a), 0.105, 0.003, 0.224, alloy, 12)
disc(0.124, -0.052, 0.29, 0.012, 0.022, alloy, 16)
part("Banker lamp", desk_x - 0.778, desk_y + 0.145, 0.843, -0.258)

# Cast Bakelite shell, inclined dial, porcelain finger wells and metal finger stop.
turn(
    (0, 0, 0),
    [
        (0, 0.164),
        (0.007, 0.203),
        (0.023, 0.208),
        (0.031, 0.204),
        (0.036, 0.194),
        (0.041, 0.19),
        (0.046, 0.192),
        (0.059, 0.186),
        (0.084, 0.158),
        (0.106, 0.142),
        (0.124, 0.128),
        (0.128, 0.108),
    ],
    lacquer,
    80,
    aspect=0.91,
)
dial = Vector((0, -0.052, 0.129))
tilt = 0.59
rot = Matrix.Rotation(tilt, 3, "X")
turn(
    dial,
    [
        (-0.056, 0.094),
        (-0.046, 0.117),
        (-0.009, 0.121),
        (0.001, 0.116),
        (0.005, 0.11),
        (0.013, 0.104),
    ],
    lacquer,
    72,
    tilt,
)
turn(
    dial,
    [(0.011, 0.105), (0.016, 0.11), (0.021, 0.109), (0.026, 0.104)],
    alloy,
    80,
    tilt,
)
turn(
    dial, [(0.024, 0.062), (0.031, 0.061), (0.035, 0.056), (0.034, 0.05)], ink, 64, tilt
)
turn(dial, [(0.034, 0.046), (0.036, 0.045)], paper, 64, tilt)
for y, words, sz in [
    (0.014, "LAST CALL", 0.011),
    (-0.002, "455", 0.02),
    (-0.019, "DISPATCH", 0.009),
]:
    lettering(words, dial + rot @ Vector((0, y, 0.0364)), rot, sz, ink)
for j in range(10):
    a = 0.072 + j * tau / 12
    c = dial + rot @ Vector((0.083 * cos(a), 0.083 * sin(a), 0.026))
    turn(
        c,
        [(-0.001, 0.018), (0.003, 0.018), (0.004, 0.016), (0.001, 0.013)],
        lacquer,
        24,
        tilt,
    )
    turn(c, [(0.001, 0.011), (0.0014, 0.01)], cotton, 32, tilt)
    lettering(str((j + 1) % 10), c + rot @ Vector((0, 0, 0.0018)), rot, 0.016, ink)
tube(
    [
        dial + rot @ Vector((x, y, z))
        for x, y, z in [
            (0.082, -0.083, 0),
            (0.082, -0.083, 0.034),
            (0.068, -0.068, 0.042),
            (0.056, -0.056, 0.042),
        ]
    ],
    0.005,
    steel,
)
for s in (-1, 1):
    turn(
        (s * 0.103, 0.086, 0.049),
        [(0, 0.044), (0.062, 0.035), (0.117, 0.02), (0.142, 0.026), (0.158, 0.023)],
        alloy,
        36,
    )
    tube(
        [
            (
                s * 0.104,
                0.086 + 0.047 * sin(t * pi / 18),
                0.256 - 0.056 * cos(t * pi / 18),
            )
            for t in range(-9, 10)
        ],
        0.009,
        alloy,
    )
cord = [
    (-0.204, 0.082, 0.211),
    (-0.243, 0.058, 0.181),
    (-0.261, 0.032, 0.096),
    (-0.266, -0.018, 0.039),
]
for i in range(350):
    a = i * tau / 21
    t = i / 349
    cord.append(
        (
            -0.267 + 0.243 * t + 0.011 * cos(a),
            -0.04 - 0.192 * t + 0.014 * cos(a),
            0.025 + 0.015 * sin(a),
        )
    )
cord.extend([(0.05, -0.233, 0.018), (0.116, -0.191, 0.018), (0.122, -0.128, 0.022)])
tube(cord, 0.0036, ink, 9)
part("Rotary telephone", desk_x - 0.317, desk_y + 0.268, 0.844)
for s in (-1, 1):
    turn(
        (s * 0.165, 0.086, 0.16),
        [
            (0, 0.049),
            (0.004, 0.068),
            (0.013, 0.072),
            (0.02, 0.069),
            (0.022, 0.062),
            (0.028, 0.064),
            (0.037, 0.064),
            (0.052, 0.058),
            (0.082, 0.047),
            (0.093, 0.04),
            (0.103, 0.028),
            (0.108, 0.006),
        ],
        lacquer,
        56,
    )
    ring(s * 0.165, 0.086, 0.184, 0.063, 0.0023, alloy, n=56)
tube(
    [
        (0.169 * sin(t * pi / 64), 0.086, 0.271 - 0.045 * sin(t * pi / 64) ** 4)
        for t in range(-32, 33)
    ],
    [0.024 + 0.011 * sin(t * pi / 64) ** 4 for t in range(-32, 33)],
    lacquer,
    24,
)

part("Receiver", desk_x - 0.317, desk_y + 0.268, 0.844)
box(0, 0, 0.473, 0.561, 0.481, 0.093, green)


# Bent upholstered back with diamond seams, recessed buttons and separate piping.
def pad(x, z):
    dx = x / 0.119
    dz = (z - 0.807) / 0.119
    a = cos(pi * (dx + dz))
    b = cos(pi * (dx - dz))
    puff = ((1 - a) * (1 - b)) ** 0.4 * min(
        1,
        max(0, (0.288 - abs(x)) * 22),
        max(0, (1.104 - 0.069 * (x / 0.288) ** 2 - z) * 22),
    )
    return (x, 0.15 - 0.065 * (x / 0.316) ** 2 + 0.17 * (z - 0.8) - 0.024 * puff, z)


rows = []
for j in range(75):
    q = j / 74
    rows.append(
        [
            pad(i * 0.009, 0.528 + q * (0.576 - 0.069 * (i / 32) ** 2))
            for i in range(-32, 33)
        ]
    )
mesh(
    [p for row in rows for p in row],
    [(k, k + 1, k + 66, k + 65) for k in range(65 * 74) if k % 65 != 64],
    baize,
)
for i in range(-2, 3):
    for j in range(-2, 3):
        if (i + j) % 2 == 0:
            turn(
                pad(i * 0.119, 0.807 + j * 0.119),
                [(-0.006, 0.012), (0.003, 0.014), (0.01, 0.009)],
                alloy,
                20,
                pi / 2,
            )
for row in [rows[-1], rows[0], [r[0] for r in rows], [r[-1] for r in rows]]:
    tube(row, 0.016, walnut, 14)
    tube([(x, y - 0.015, z) for x, y, z in row], 0.004, alloy)
box(0, 0.235, 0.762, 0.509, 0.037, 0.452, timber)

for s in (-1, 1):
    for d in (-1, 1):
        box(0.211 * s, 0.176 * d, 0.21, 0.044, 0.044, 0.437, timber)
    box(0.236 * s, 0.221, 0.747, 0.043, 0.06, 0.574, timber)

part("Office chair", desk_x + 0.088, desk_y + 1.103, 0, -0.224)

# The garage entrance shares the street face with a working noodle counter.
box(-5, -6.428, 4.325, 4, 0.571, 1.744, jade)
box(-5, -6.428, 3.39, 4, 0.53, 0.276, wood)
box(2, -6.551, 4.82, 10, 0.322, 1.049, jade)
for i in range(6):
    box(2, -6.741, 4.141 + i * 0.134, 9.781, 0.107, 0.106, steel)
for x in (-3, 6.861):
    box(x, -6.617, 2.131, 0.321, 0.356, 4.262, iron)
    for j in range(9):
        box(x, -6.801, 0.176 + j * 0.232, 0.302, 0.033, 0.106, gold, -0.352, "Y")
    cage(x, -6.933, 3.674)
    pipe((x, -6.571, 3.764), (x, -6.951, 3.764), 0.041, iron)
for i in range(32):
    box(-2.749 + i * 0.301, -6.749, 5.02, 0.301, 0.093, 0.151, cotton if i % 2 else ink)
    box(
        -2.749 + i * 0.301, -6.749, 4.869, 0.301, 0.093, 0.151, ink if i % 2 else cotton
    )
box(2, -7.694, -0.153, 10, 1.961, 0.264, iron)
for x in (-2.176, 6.176):
    for j in range(4):
        box(x, -6.997 - j * 0.43, -0.009, 0.164, 0.301, 0.024, cream)
part("Garage portal")


shop_parts = ["cookshop", "landing", "lantern", "bowl_sign"]
with bpy.data.libraries.load(str(HERE.parent / "middles.blend")) as (src, dst):
    dst.meshes = shop_parts.copy()
assets.update(zip(shop_parts, dst.meshes))
for n in ["cookshop", "landing"]:
    place(n, -5, -6.677, 0)
place("lantern", -6.308, -7.871, 2.709)

place("bowl_sign", -5.021, -6.919, 4.817)
for x in (-6.199, -4.129):
    pipe((x, -6.352, 4.859), (x, -6.977, 4.859), 0.072, iron)
part("Shop bracket")

# Street-side kitchen and adjoining service bay.
for n in ("cookshop",):
    data = assets[n]
    for idx, m in enumerate(data.materials):
        if m.name.startswith(("Celadon", "Flaking jade")):
            data.materials[idx] = enamel
        if m.name.startswith("Stained oak"):
            data.materials[idx] = timber
    dress(data)
    soften(sc.objects[n], 0.006)
# Riveted, tiled apron and sill.
for j in range(26):
    x = -6.89 + j * 0.15
    box(x, -7.219, 0.965, 0.143, 0.024, 0.104, enamel)
    pipe((x, -7.235, 0.966), (x, -7.25, 0.966), 0.009, alloy, 10)
for z in (0.856, 1.036):
    box(-5, -7.236, z, 4, 0.063, 0.028, alloy)
for x in (-6.973, -3.061):
    box(x, -6.988, 2.528, 0.171, 0.339, 5.466, iron)
    for j in range(16):
        z = 0.183 + j * 0.321
        box(x, -7.169, z, 0.164, 0.032, 0.071, steel)
        pipe((x, -7.19, z), (x, -7.217, z), 0.027, iron, 6)
for j in range(12):
    box(-6.809 + j * 0.33, -6.758, 4.43, 0.319, 0.091, 1.91, enamel)
box(-5, -6.864, 3.327, 4.141, 0.288, 0.567, iron)
label(-5, -7.012, 3.347, 3.78, 0.498, (1024, 608, 1024, 240))
# Sewn canvas panels. Shared curved seams, bowing between ribs, scalloped drop.
for j in range(8):
    rows = []
    for k in range(21):
        t = k / 20
        rows.append(
            [
                (
                    -7 + 0.5 * j + i / 40,
                    -6.704 - 1.458 * t,
                    3.112
                    - 0.43 * t
                    - 0.089 * sin(pi * t) * (0.37 + 0.63 * sin(i * pi / 20)),
                )
                for i in range(21)
            ]
        )
    for k in range(1, 10):
        t = k * pi / 18
        rows.append(
            [
                (-7 + 0.5 * j + i / 40, -8.162 - 0.073 * sin(t), 2.609 + 0.073 * cos(t))
                for i in range(21)
            ]
        )
    for k in range(1, 10):
        t = k / 9
        rows.append(
            [
                (
                    -7 + 0.5 * j + i / 40,
                    -8.235 - 0.018 * t * sin(i * pi * 0.3),
                    2.609 - t * (0.162 + 0.114 * sin(i * pi / 20)),
                )
                for i in range(21)
            ]
        )
    mesh(
        [p for row in rows for p in row],
        [
            (k, k + 21, k + 22, k + 1)
            for k in range(21 * (len(rows) - 1))
            if k % 21 != 20
        ],
        red if j % 2 == 0 else cotton,
    )
    tube(rows[-1], 0.009, cotton)
    tube([row[0] for row in rows], 0.006, timber)
    for x in (-6.94 + j * 0.5, -6.56 + j * 0.5):
        ring(x, -8.249, 2.519, 0.019, 0.005, alloy, "Y")
for x in (-6.95, -3.05):
    tube([(x, -6.968, 1.974), (x, -8.055, 2.55), (x, -8.195, 2.608)], 0.026, iron)
    pipe((x - 0.041, -8.157, 2.585), (x + 0.041, -8.157, 2.585), 0.051, steel, 24)
pipe((-7, -8.112, 2.566), (-3, -8.112, 2.566), 0.036, iron)
canopy = part("Scalloped awning")
for vertex in canopy.data.vertices:
    v = vertex.co
    droop = max(0, min(1, (-v.y - 6.88) / 1.29))
    v.z += droop * (
        0.044 * sin(v.x * 3.7) + 0.023 * cos(v.x * 8.61) + 0.028 * (v.x + 5)
    )
    v.y += droop * 0.035 * sin(v.x * 5.4)
canopy.data.update()

for j in range(9):
    x = -6.886 + j * 0.464
    pipe((x, -7.441, 2.787), (x, -7.441, 2.573), 0.018, iron)
    disc(x, -7.441, 2.535, 0.041, 0.071, cream, 16, 0.022)
# Two menu ropes, a framed menu and condiments.
for x in (-4.28, -3.59):
    pipe((x, -7.298, 2.134), (x, -7.298, 2.787), 0.009, iron)
box(-3.934, -7.29, 1.96, 0.973, 0.059, 0.567, timber)
label(-3.934, -7.322, 1.96, 0.915, 0.515, (1024, 856, 512, 288))
for i in range(3):
    start = len(pts)
    x = -6.435 + i * 0.163
    disc(x, -7, 1.04, 0.071, 0.243, [red, enamel, iron][i], 24)
    disc(x, -7, 1.28, 0.072, 0.053, alloy, 24, 0.026)
    disc(x, -7, 1.331, 0.022, 0.037, red)
    disc(x, -7, 1.1, 0.072, 0.092, paper)
    shift(start, (x, -7, 1.04), delta=(0, [-0.055, 0.102, -0.01][i], 0))
# Steamers with woven lids and bent cane handles.
for x, count in [(-5.75, 3), (-5.305, 2)]:
    for i in range(count):
        h = 1.039 + i * 0.121
        turn(
            (x, -6.991, h),
            [
                (0, 0.198),
                (0.006, 0.207),
                (0.018, 0.207),
                (0.023, 0.201),
                (0.097, 0.201),
                (0.102, 0.21),
                (0.116, 0.21),
                (0.121, 0.199),
            ],
            timber,
            48,
        )
        for j in range(9):
            a = j * tau / 9 + 0.12 * i
            pipe(
                (x + 0.203 * cos(a), -6.991 + 0.203 * sin(a), h + 0.031),
                (x + 0.203 * cos(a), -6.991 + 0.203 * sin(a), h + 0.094),
                0.006,
                brass,
                8,
            )
    for k in range(-9, 10):
        u = 0.02 * k
        v = (0.19**2 - u**2) ** 0.5
        box(x + u, -6.991, h + 0.122, 0.018, 2 * v, 0.004, walnut)
    tube(
        [
            (x + 0.076 * cos(t * pi / 24), -6.991, h + 0.12 + 0.057 * sin(t * pi / 24))
            for t in range(25)
        ],
        0.012,
        timber,
    )
# Ceramic bowls, nested to different heights, pairs of chopsticks resting on the rims.
for j in range(4):
    start = len(pts)
    x = -4.893 + 0.294 * j
    for level in range([1, 3, 2, 1][j]):
        z = 1.039 + 0.032 * level
        turn(
            (x, -7.02, z),
            [
                (0, 0.052),
                (0.01, 0.054),
                (0.021, 0.052),
                (0.029, 0.069),
                (0.044, 0.093),
                (0.072, 0.115),
                (0.102, 0.129),
                (0.12, 0.132),
                (0.128, 0.133),
                (0.131, 0.128),
                (0.126, 0.123),
                (0.105, 0.122),
                (0.077, 0.109),
                (0.05, 0.081),
                (0.037, 0.059),
                (0.035, 0.023),
            ],
            cotton,
            48,
        )
        ring(x, -7.02, z + 0.123, 0.131, 0.0035, cobalt, n=44)
        ring(x, -7.02, z + 0.108, 0.13, 0.002, cobalt, n=44)
    for s in (-1, 1):
        pipe(
            (x - 0.126, -7.146 + s * 0.02, z + 0.138),
            (x + 0.124, -6.892 + s * 0.009, z + 0.138),
            0.007,
            timber,
            10,
            0.004,
        )
    shift(
        start,
        (x, -7.02, 1.039),
        spin=[0.33, -0.44, 0.51, -0.88][j],
        delta=(0, [0.102, -0.039, 0.121, 0.034][j], 0),
    )
# A striped counter cloth catches over the lip and hangs lower on the right.
for i in range(48):

    def drape(u, t):
        ripple = (
            0.024 * sin(17 * u + 2 * t)
            + 0.012 * sin(31 * u + 7 * t)
            + 0.004 * sin(49 * u)
        )
        x = -3.823 + 0.447 * u - 0.046 * t
        if t < 0.4:
            return x, -6.972 - 0.805 * t, 1.075 + 0.63 * ripple
        q = (t - 0.4) / 0.6
        return (
            x,
            -7.294 - 0.075 * sin(q * pi) - ripple,
            1.075 + 0.63 * ripple - q * (0.384 + 0.109 * u),
        )

    row = [drape(u / 48, k / 30) for k in range(31) for u in (i, i + 1)]
    mesh(
        row,
        [(k, k + 2, k + 3, k + 1) for k in range(0, 60, 2)],
        burgundy if i in (3, 5, 6, 40, 41, 43) else cotton,
    )
# Chipped planter of fresh greens at the end of the counter.
plant(-6.714, -7.027, 1.039, 0.124)
# A chipped stool pulled away at an angle.
for u, v, a in [(-5.092, -7.853, 0.15), (-3.925, -8.209, -0.28)]:
    for j in range(4):
        theta = a + j * pi / 2
        pipe(
            (u + 0.261 * cos(theta), v + 0.261 * sin(theta), 0.007),
            (u + 0.164 * cos(theta), v + 0.164 * sin(theta), 0.644),
            0.029,
            iron,
            14,
        )
    ring(u, v, 0.24, 0.229, 0.016, steel, n=40)
    turn(
        (u, v, 0.612),
        [(0, 0.175), (0.021, 0.253), (0.046, 0.272), (0.058, 0.269), (0.071, 0.24)],
        timber,
    )
    turn(
        (u, v, 0.68),
        [
            (0, 0.238),
            (0.018, 0.242),
            (0.036, 0.237),
            (0.048, 0.212),
            (0.051, 0.179),
            (0.04, 0.09),
        ],
        burgundy if u < -5 else baize,
    )
part("Counter service")
for x in (-6.39, -5.626, -4.729, -3.716):
    for z in (1.115, 1.379, 1.438):
        ring(x, -6.427, z, 0.298, 0.012, iron, n=40)
# Ventilation and utility risers.
for x in (-6.468, -3.519):
    box(x, -6.874, 4.458, 0.798, 0.293, 1.142, steel)
    for i in range(13):
        box(x, -7.052, 4.011 + i * 0.074, 0.694, 0.116, 0.038, iron, 0.39)
    for s in (-1, 1):
        box(x + s * 0.37, -7.028, 4.465, 0.042, 0.084, 1.082, alloy)
for x, r in ((-7.256, 0.127), (-7.508, 0.066), (-7.701, 0.055)):
    pipe((x, -6.998, -1.041), (x, -6.998, 5.723), r, steel, 24)
    for j in range(7):
        z = -0.612 + j * 0.959
        disc(x, -6.998, z, r + 0.03, 0.112, rust, 24)
        box(x, -6.711, z, 0.146, 0.53, 0.08, iron)
for j in range(4):
    wire(
        [
            (
                -7.34 + 14.36 * k / 48,
                -7.093 - j * 0.052,
                5.738 - 0.284 * abs(sin(k * pi / 16)) - 0.051 * j,
            )
            for k in range(49)
        ],
        0.022,
        ink,
    )
for x in (-7.331, -2.72, 2.029, 6.944):
    box(x, -6.973, 5.461, 0.126, 0.532, 0.713, steel)
box(-0.148, -6.647, 5.421, 14.988, 0.727, 0.146, iron)
box(-0.148, -6.947, 5.353, 14.988, 0.29, 0.062, steel)
for x in (-2.118, 6.165):
    box(x, -6.824, 4.716, 1.313, 0.134, 0.746, iron)
    label(x, -6.895, 4.716, 1.259, 0.681, (1256, 1152, 780, 416))
# Cantilevered apron, gussets and deck seams.
box(-0.05, -6.251, -0.737, 14.424, 1.033, 0.526, enamel)
for x in (-6.87, -5.107, -3.333, -2.364, 0.648, 3.498, 6.638):
    box(x, -6.29, -1.265, 0.266, 0.722, 2.136, iron)
    pipe((x, -6.579, -2.106), (x, -8.441, -0.276), 0.119, steel)
    for h in (-1.68, -1.87, -2.12):
        pipe((x, -6.673, h), (x, -6.746, h), 0.061, steel, 6)
for j in range(20):
    x = -2.76 + j * 0.5
    box(x, -8.705, -0.158, 0.483, 0.081, 0.232, enamel)
    pipe((x, -8.755, -0.159), (x, -8.783, -0.159), 0.03, steel, 6)
    box(x, -7.697, -0.018, 0.486, 1.917, 0.004, steel)
part("Kitchen and exterior fittings")

# Reusable subsets in common coordinates. The preview cab is excluded.
dispatch = {
    "Dispatch enclosure",
    "Office window",
    "Dispatch key wall",
    "Dispatch files",
    "Nana desk",
    "Open drawer with fare key",
    "Ledger and tea",
    "Banker lamp",
    "Rotary telephone",
    "Receiver",
    "Office chair",
}
# Reject fixtures intruding into the swept cylinder, including overhead hardware.
sc.view_layers[0].update()
objects = list(sc.objects)
for ob in objects:
    verts = [ob.matrix_world @ v.co for v in ob.data.vertices]
    for f in ob.data.polygons:
        x, y, z = zip(*(verts[i] for i in f.vertices))
        if max(z) < 0.25 or min(z) > 3.6:
            continue
        assert sum(max(0, min(a), -max(a)) ** 2 for a in (x, y)) >= 4.46**2, ob.name

export("office", [o for o in objects if o.name in dispatch], HERE)
export("garage", [o for o in objects if o.name not in dispatch], HERE)
export("last_call", objects, HERE)
bpy.ops.wm.save_as_mainfile(filepath=str(HERE / "last_call.blend"), compress=True)
