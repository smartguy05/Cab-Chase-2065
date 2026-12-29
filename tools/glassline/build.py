"""Build two local stops in Billboard Gorge, one per Blender process."""

import sys
from math import cos, pi, sin, tau
from pathlib import Path

import bpy
from mathutils import Vector

here = Path(__file__).resolve().parent
sys.path.insert(0, str(here.parent / "middles"))
from frontage import (
    assets,
    box,
    clay,
    cotton,
    cream,
    export,
    ink,
    iron,
    mat,
    mesh,
    pipe,
    place,
    red,
    rng,
    rust,
    save,
    sc,
    steel,
    wire,
)

name = sys.argv[-1]
with bpy.data.libraries.load(
    str(here.parent / "middles/last_call/last_call.blend")
) as (_, dst):
    dst.materials = ["timber", "enamel", "alloy", "baize"]
wood, paint, bronze, felt = dst.materials
gold = mat("Champagne", (0.75, 0.492, 0.207), 0.3, 0, 0.76)
stone = mat("Rain darkened slate", (0.092, 0.133, 0.145), 0.29)
bone = mat("Travertine", (0.642, 0.523, 0.366), 0.52)
glass = mat("Blue smoked glass", (0.071, 0.124, 0.158), 0.19, 0, 0.46)
wine = mat("Velvet", (0.325, 0.025, 0.058), 0.78)
light = mat("Porcelain light", (1, 0.513, 0.196), 0.34, 3.8)
rose = mat("Sakura", (0.786, 0.113, 0.244))
pink = mat("Petals", (0.94, 0.438, 0.57))
fern = mat("Fern", (0.063, 0.198, 0.089))
moss = mat("Moss", (0.173, 0.302, 0.09))
clear = mat("Crystal", (0.52, 0.766, 0.821), 0.128, 0, 0.32)
clear.node_tree.nodes.get("Principled BSDF").inputs["Alpha"].default_value = 0.26


def part(n, x=0, y=0, z=0, a=0):
    save(n)
    d = assets[n]
    uv = d.uv_layers.active.data
    for f in d.polygons:
        if d.materials[f.material_index] in (wood, bronze, felt, paint):
            for k in f.loop_indices:
                uv[k].uv *= 2.1
    if n in (
        "Door and entry buzzer",
        "Service walkway",
        "Laundry and heating pipes",
        "Kitchen windows",
    ):
        import bmesh

        bm = bmesh.new()
        bm.from_mesh(d)
        edges = [
            e
            for e in bm.edges
            if e.is_manifold
            and e.calc_face_angle() > 1.4
            and all(l.calc_length() > 0.023 for v in e.verts for l in v.link_edges)
        ]
        bmesh.ops.bevel(bm, geom=edges, offset=0.006, segments=2, affect="EDGES")
        bm.to_mesh(d)
        bm.free()
        d.update()
    return place(n, x, y, z, a)


def cyl(x, y, z, r, h, m, tip=None, n=24):
    pipe((x, y, z), (x, y, z + h), r, m, n, tip)


def lathe(x, y, z, profile, m, n=36):
    pts = [
        (x + r * cos(i * tau / n), y + r * sin(i * tau / n), z + h)
        for r, h in profile
        for i in range(n)
    ]
    faces = [
        (j * n + i, j * n + (i + 1) % n, (j + 1) * n + (i + 1) % n, (j + 1) * n + i)
        for j in range(len(profile) - 1)
        for i in range(n)
    ]
    mesh(pts, faces, m)


def orb(x, y, z, r, h, m, n=12):
    lathe(
        x,
        y,
        z,
        [(0.00001 + r * sin(i * pi / 8), -h * cos(i * pi / 8)) for i in range(9)],
        m,
        n,
    )


def text(s, x, y, z, size, m):
    d = bpy.data.curves.new(s, "FONT")
    d.body = s
    d.align_x = d.align_y = "CENTER"
    d.size = size
    d.extrude = 0.002
    d.bevel_depth = 0.0005
    d.materials.append(m)
    ob = bpy.data.objects.new(s, d)
    sc.collection.objects.link(ob)
    ob.location = (x, y, z)
    ob.rotation_euler.x = pi / 2
    bpy.context.view_layer.update()
    geo = bpy.data.meshes.new_from_object(
        ob.evaluated_get(bpy.context.evaluated_depsgraph_get())
    )
    new = bpy.data.objects.new(s, geo)
    new.matrix_world = ob.matrix_world
    sc.collection.objects.link(new)
    bpy.data.objects.remove(ob, do_unlink=True)


def board(key, x, y, z, w):
    h = 1.5 * w
    m = bpy.data.materials.new(key)
    m.use_nodes = True
    t = m.node_tree
    s = t.nodes.get("Principled BSDF").inputs
    tex = t.nodes.new("ShaderNodeTexImage")
    tex.image = bpy.data.images.load(
        str(here.parents[1] / "art/billboards" / f"billboard_{key}.png")
    )
    tex.image.pack()
    t.links.new(tex.outputs[0], s["Base Color"])
    t.links.new(tex.outputs[0], s["Emission Color"])
    s["Emission Strength"].default_value = 1.55
    mesh(
        [
            (-w / 2, 0, -h / 2),
            (w / 2, 0, -h / 2),
            (w / 2, 0, h / 2),
            (-w / 2, 0, h / 2),
        ],
        [(0, 1, 2, 3)],
        m,
    )
    o = part(key, x, y, z)
    for uv, pt in zip(o.data.uv_layers.active.data, [(0, 0), (1, 0), (1, 1), (0, 1)]):
        uv.uv = pt
    box(x, y + 0.151, z, w + 0.232, 0.283, h + 0.29, ink)
    for side in (-1, 1):
        box(x + side * w / 2, y - 0.046, z, 0.073, 0.246, h + 0.201, steel)
        box(x, y - 0.046, z + side * h / 2, w, 0.224, 0.073, steel)
    part("Display housing")


def plant(x, y, r, h, m):
    cyl(x, y, 0, r * 0.73, h, m, r, 32)
    cyl(x, y, h - 0.058, r * 1.041, 0.062, bronze)
    cyl(x, y, h + 0.004, r * 0.93, 0.009, ink)
    for i in range(42):
        a = i * 2.4
        side = Vector((-sin(a), cos(a), 0))
        out = Vector((cos(a), sin(a), 0))
        base = Vector((x, y, h)) + out * r * rng.random() * 0.6
        peak = base + out * r * 0.61 + Vector((0, 0, r * rng.uniform(0.4, 1.8)))
        tip = peak + out * r * 0.68 + Vector((0, 0, r * rng.uniform(-0.81, 0.56)))
        mesh(
            [
                base,
                peak - side * r * 0.149,
                peak + Vector((0, 0, r * 0.13)),
                peak + side * r * 0.149,
                tip,
            ],
            [(0, 1, 2), (0, 2, 3), (1, 4, 2), (2, 4, 3)],
            rng.choice([fern, moss, felt]),
        )


def tree(x, y):
    plant(x, y, 0.88, 0.65, stone)
    for j in range(7):
        a = j * 2.4
        u = x + cos(a) * 1.24
        v = y + sin(a) * 1.24
        h = 3.2 + rng.random() * 1.25
        if not j:
            pipe((x, y, 0.64), (x + 0.18, y, 1.86), 0.159, wood, 12, 0.114)
        pipe((x + 0.18, y, 1.86), (u, v, h), 0.089, wood, 9, 0.024)
        for k in range(7):
            c = Vector(
                (
                    u + rng.uniform(-0.81, 0.81),
                    v + rng.uniform(-0.74, 0.74),
                    h + rng.uniform(-0.53, 0.57),
                )
            )
            pipe((u, v, h), c, 0.024, wood, 6, 0.006)
            for i in range(65):
                p = c + Vector(
                    (rng.gauss(0, 0.254), rng.gauss(0, 0.251), rng.gauss(0, 0.184))
                )
                r = rng.uniform(0.045, 0.148)
                mesh(
                    [
                        p
                        + Vector(
                            (r * cos(q * 2.094), r * sin(q * 2.094), rng.uniform(-r, r))
                        )
                        for q in range(3)
                    ]
                    + [p + Vector((0, 0, r * 0.62))],
                    [(0, 1, 3), (1, 2, 3), (2, 0, 3)],
                    rng.choice([rose, pink, pink, wine]),
                )


def terrace():
    # Landing on the southern edge. Keep a break in the glass for the cab.
    box(0, 6, -0.426, 24, 12, 0.76, stone)
    for i in range(24):
        for j in range(12):
            box(
                i - 11.5,
                j + 0.5,
                -0.025,
                0.993,
                0.993,
                0.05,
                stone if (i + j) % 4 else glass,
            )
    for j in range(6):
        box(0, -0.025, -0.136 - j * 0.117, 24, 0.083, 0.042, light if j == 1 else gold)
    for s in (-1, 1):
        for j in range(9):
            x = s * (2 + j * 1.22)
            box(x, 0.142, 0.56, 1.202, 0.025, 1.012, clear)
            cyl(x - 0.605 * s, 0.14, 0, 0.024, 1.086, gold)
        box(6.769 * s, 0.14, 1.068, 10.636, 0.067, 0.058, gold)
        box(6.769 * s, 0.14, 0.062, 10.636, 0.124, 0.064, light)
        box(1.411 * s, 3.24, 0.004, 0.039, 6.4, 0.007, gold)
    box(0, 4, 0.006, 2.76, 7.98, 0.012, wine)
    for j in range(4):
        box(0, 7.3 + j * 0.45, 0.082 + j * 0.16, 8.4, 0.46, 0.16, bone)
        box(0, 7.068 + j * 0.45, 0.119 + j * 0.16, 8.39, 0.015, 0.024, light)
    part("Arrival carpet and balustrade")
    for s in (-1, 1):
        tree(s * 8.56, 3.41)
        for j in range(3):
            plant(s * (5.7 + j * 2.44), 9, 0.72, 0.826, bone)
    part("Blossom garden")
    for i in range(13):
        x = (i - 6) * 1.9
        box(x, 11.6, 3.55, 1.87, 0.23, 7.1, glass)
        for j in range(7):
            box(x - 0.874 + j * 0.286, 11.426, 3.546, 0.025, 0.123, 7.08, bronze)
        box(x, 11.34, 3.573, 0.066, 0.238, 7.1, light)
    for s in (-1, 1):
        for j in range(5):
            a = 0.14 + j * 0.57
            x = s * 5.78 * cos(a)
            y = 6.92 - 4.5 * sin(a)
            if abs(x) < 2.9:
                continue
            cyl(x, y, 0, 0.194, 6.198, gold, n=36)
            for k in range(16):
                cyl(
                    x + 0.194 * cos(k * pi / 8),
                    y + 0.194 * sin(k * pi / 8),
                    0.25,
                    0.026,
                    5.77,
                    bronze,
                    n=8,
                )
            for h in (0.02, 0.189, 5.88, 6):
                cyl(x, y, h, 0.289, 0.148, bone)
    for r, z, h, m in [
        (6.98, 6.14, 0.195, bronze),
        (6.86, 6.34, 0.077, light),
        (6.77, 6.42, 0.193, stone),
        (6.61, 6.62, 0.052, gold),
        (6.44, 6.678, 0.061, light),
        (6.23, 6.75, 0.142, bronze),
    ]:
        cyl(0, 6.93, z, r, h, m, n=128)
    for j in range(7):
        r = 1.56 + j * 0.748
        lathe(
            0,
            6.93,
            6.143,
            [(r, -0.032), (r + 0.045, -0.032), (r + 0.045, 0)],
            light if j % 2 else gold,
            112,
        )
    for i in range(100):
        a = i * 2.4
        r = 0.251 + 1.998 * (i / 100) ** 0.5
        x, y = r * cos(a), 6.93 + r * sin(a)
        z = 3.14 + r * 0.747 + 0.166 * sin(i * 1.6)
        cyl(x, y, z, 0.008, 6.15 - z, gold, n=6)
        lathe(
            x,
            y,
            z,
            [(0.002, -0.324), (0.065, -0.112), (0.066, 0.18), (0.018, 0.242)],
            light if i % 3 else gold,
            8,
        )
    for j in range(14):
        x = (j - 6.5) * 1.9
        for h in (0.224, 0.33, 3.715, 6.873):
            box(x, 11.271, h, 1.889, 0.096, 0.059, gold)
    box(0, 11.211, 2.41, 3.159, 0.106, 1.063, ink)
    for h in (1.903, 2.91):
        box(0, 11.128, h, 3.161, 0.071, 0.024, gold)
    for j in range(45):
        a = j * pi / 22.5
        x, y = 6.86 * cos(a), 6.93 + 6.86 * sin(a)
        cyl(x, y, 6.132, 0.055, 0.206, gold)
    part("Fluted pavilion and pendant chandelier")
    text("7   9   0", 0, 11.09, 2.41, 0.678, gold)
    for x, y in [(-3, 2.42), (3.1, 3.45), (-6.17, 5.92), (7.63, 6.46)]:
        lathe(
            x,
            y,
            0,
            [
                (0.39, 0),
                (0.39, 0.032),
                (0.149, 0.084),
                (0.049, 0.194),
                (0.049, 0.91),
                (0.369, 1.016),
            ],
            gold,
        )
        cyl(x, y, 1.014, 0.591, 0.052, bone, n=64)
        cyl(x, y, 1.066, 0.459, 0.017, bronze, n=64)
        lathe(
            x, y, 1.08, [(0.448, 0), (0.452, 0.027), (0.46, 0.027), (0.46, 0)], gold, 64
        )
        for i in range(7):
            u = x + (0.27 * cos(i * pi / 3) if i < 6 else 0)
            v = y + (0.27 * sin(i * pi / 3) if i < 6 else 0)
            lathe(
                u,
                v,
                1.084,
                [
                    (0.056, 0),
                    (0.055, 0.004),
                    (0.005, 0.012),
                    (0.004, 0.106),
                    (0.034, 0.13),
                    (0.044, 0.24),
                    (0.039, 0.247),
                    (0.036, 0.246),
                    (0.031, 0.134),
                ],
                clear,
                24,
            )
            cyl(u, v, 1.215, 0.029, 0.076, gold, 0.037)
            cyl(u, v, 1.327, 0.042, 0.002, gold)
    part("Reception trays")
    for j in range(4):
        board(
            ["krill_v02", "gleam_1_v02", "gleam_2_v03", "gleam_3_v03"][j],
            -9 + j * 6,
            0.32,
            -5.49,
            5.922,
        )
    # Distant guests in conversation, grouped independently of the architecture.
    skin = [
        mat("Ochre", (0.36, 0.158, 0.073)),
        mat("Chestnut", (0.153, 0.056, 0.032)),
        mat("Ivory", (0.624, 0.344, 0.202)),
    ]
    for j, (x, y) in enumerate(
        [
            (-4, 2.67),
            (-3.77, 1.74),
            (-2.8, 3.31),
            (2.18, 3.83),
            (3.5, 2.59),
            (4.03, 3.46),
            (6.95, 5.95),
            (8.39, 6.27),
            (-5.46, 6.53),
            (-6.81, 6.6),
            (-5.62, 5.33),
            (8.04, 7.47),
        ]
    ):
        m = [ink, wine, glass, ink, felt, bone, ink, stone, red, glass, ink, wine][j]
        tone = skin[j % 3]
        for s in (-1, 1):
            cyl(0.09 * s, 0, 0.082, 0.064, 0.82, m, 0.091)
            orb(0.09 * s, -0.055, 0.058, 0.078, 0.065, ink)
            orb(0.09 * s, -0.129, 0.044, 0.07, 0.046, ink)
            p = (s * 0.205, 0, 1.426)
            q = (s * 0.269, -0.059, 1.133)
            end = (s * 0.161, -0.308, 1.291) if s == -1 else (s * 0.247, -0.118, 0.878)
            pipe(p, q, 0.073, m, 14, 0.059)
            pipe(q, end, 0.059, m, 14, 0.041)
            orb(*end, 0.048, 0.073, tone)
            orb(*p, 0.074, 0.074, m)
        if j % 3 != 0:
            lathe(
                0,
                0,
                0,
                [(0.299, 0.126), (0.247, 0.508), (0.192, 0.94), (0.146, 1.147)],
                m,
            )
        lathe(
            0,
            0,
            0,
            [
                (0.197, 0.873),
                (0.15, 1.144),
                (0.183, 1.418),
                (0.163, 1.479),
                (0.071, 1.523),
            ],
            m,
        )
        cyl(0, 0, 1.478, 0.06, 0.148, tone)
        orb(0, -0.013, 1.673, 0.106, 0.147, tone, 20)
        orb(0, 0.012, 1.735, 0.114, 0.105, ink if j % 4 else wood, 20)
        if j % 2:
            orb(0, 0.102, 1.684, 0.079, 0.096, ink)
        else:
            mesh(
                [(-0.081, -0.139, 1.481), (0.081, -0.139, 1.481), (0, -0.19, 1.264)],
                [(0, 1, 2)],
                cotton,
            )
        cyl(0, 0, 1.124, 0.158, 0.028, bronze)
        ob = part(
            "Guest " + str(j),
            x,
            y,
            0,
            [1.4, 2.26, -0.39, 4.6, 0.07, -1.37, 2.45, -0.9, 0.22, 1.92, -2.7, 0.33][j],
        )
        ob.scale.z = rng.uniform(0.92, 1.084)


def posy():
    box(0, 0.207, 1.57, 8.9, 0.361, 4.7, stone)
    box(0, -1.31, -0.144, 8.9, 2.71, 0.274, iron)
    for i in range(15):
        box(i * 0.59 - 4.13, -1.31, -0.014, 0.582, 2.69, 0.028, steel)
        for j in range(9):
            box(i * 0.59 - 4.13, -0.166 - 0.287 * j, 0.002, 0.527, 0.014, 0.004, iron)
    for j in range(17):
        for i in range(20):
            x = -4.28 + 0.44 * i + (j % 2) * 0.215
            z = 0.102 + j * 0.211
            box(
                x,
                0,
                z,
                0.432,
                rng.uniform(0.112, 0.14),
                0.199,
                rng.choice([clay, rust, rust, rust]),
            )
    for x in (-4.27, -2.63, 2.94, 4.25):
        box(x, -0.141, 1.796, 0.159, 0.189, 3.62, iron)
        for j in range(12):
            pipe(
                (x, -0.225, 0.168 + j * 0.3),
                (x, -0.26, 0.168 + j * 0.3),
                0.03,
                steel,
                6,
            )
    box(0, -1.17, 3.75, 8.9, 3, 0.215, iron)
    for i in range(6):
        pipe(
            (-4.41, -0.38 - i * 0.32, 3.525),
            (4.41, -0.38 - i * 0.32, 3.525),
            0.053,
            steel,
        )
    part("Service walkway")
    box(-0.587, -0.153, 1.196, 1.36, 0.16, 2.392, wood)
    for x in (-1.312, 0.138):
        box(x, -0.166, 1.204, 0.161, 0.189, 2.431, paint)
    box(-0.587, -0.166, 2.456, 1.61, 0.189, 0.143, paint)
    for x in (-0.869, -0.305):
        for h, z in ((0.782, 0.648), (0.69, 1.779)):
            box(x, -0.245, z, 0.495, 0.061, h, bronze)
            box(x, -0.279, z, 0.448, 0.026, h - 0.049, paint)
            box(x, -0.297, z, 0.393, 0.022, h - 0.114, wood)
    box(-0.587, -0.265, 0.113, 1.254, 0.072, 0.17, bronze)
    box(-0.587, -0.272, 1.212, 0.47, 0.092, 0.138, bronze)
    box(-0.587, -0.321, 1.225, 0.392, 0.019, 0.045, ink)
    box(-0.587, -0.286, 1.984, 0.342, 0.056, 0.154, ink)
    text("700", -0.587, -0.321, 1.988, 0.144, cream)
    for j in range(3):
        box(-1.17, -0.28, 0.351 + j * 0.816, 0.163, 0.062, 0.081, bronze)
    pipe((-0.048, -0.23, 1.044), (-0.048, -0.348, 1.044), 0.06, bronze)
    orb(-0.048, -0.368, 1.044, 0.063, 0.063, gold)
    box(0.335, -0.178, 1.235, 0.222, 0.221, 0.397, steel)
    for j in range(6):
        box(0.335, -0.299, 1.273 + j * 0.021, 0.161, 0.025, 0.011, ink)
    pipe((0.335, -0.281, 1.148), (0.335, -0.319, 1.148), 0.031, light)
    wire(
        [
            (0.332, -0.174, 1.412),
            (0.332, -0.178, 2.81),
            (-0.587, -0.178, 2.81),
            (-0.587, -0.48, 2.81),
        ],
        0.024,
        iron,
    )
    cyl(-0.587, -0.48, 2.666, 0.117, 0.159, light)
    cyl(-0.587, -0.48, 2.819, 0.234, 0.108, paint, 0.069)
    for k in range(8):
        cyl(
            -0.587 + 0.119 * sin(k * pi / 4),
            -0.48 + 0.119 * cos(k * pi / 4),
            2.648,
            0.008,
            0.175,
            iron,
        )
    box(-0.589, -0.603, 0.017, 1.285, 0.61, 0.032, felt)
    for j in range(12):
        box(-1.18 + 0.106 * j, -0.603, 0.034, 0.005, 0.566, 0.003, cotton)
    # Recessed lock, strike plate, brass eye and a small enamel name slip.
    for x, h in ((-0.587, 1.622), (-0.048, 0.922)):
        for r, y, m in [
            (0.042, -0.317, bronze),
            (0.026, -0.333, gold),
            (0.014, -0.343, ink),
        ]:
            pipe((x, -0.232, h), (x, y, h), r, m, 28)
    box(-0.048, -0.344, 0.904, 0.011, 0.004, 0.032, ink)
    box(0.335, -0.293, 1.218, 0.189, 0.014, 0.052, bone)
    text("POSY", 0.335, -0.304, 1.218, 0.039, ink)
    for j in range(9):
        x = -1.161 + j * 0.143
        for h in (0.064, 0.16):
            pipe((x, -0.301, h), (x, -0.314, h), 0.011, gold, 12)
    for x in (-1.218, -1.117):
        for j in range(3):
            for d in (-0.021, 0.021):
                h = 0.351 + j * 0.816 + d
                pipe((x, -0.307, h), (x, -0.322, h), 0.009, steel, 16)
                box(x, -0.3225, h, 0.014, 0.002, 0.002, ink, 0.51, "Y")
    for u in (-1.312, 0.138):
        for s in (-1, 1):
            cyl(u + s * 0.057, -0.263, 0.023, 0.014, 2.35, bronze)
        box(u, -0.277, 0.139, 0.174, 0.089, 0.262, iron)
    for j in range(8):
        box(-1.239 + j * 0.185, -0.263, 2.462, 0.132, 0.045, 0.071, bronze)
    for z in (0.38, 1.57, 2.05, 3.06):
        box(-1.73, -0.138, z, 0.727, 0.16, 0.071, iron)
        for x in (-1.93, -1.719, -1.508):
            cyl(x, -0.251, z - 0.029, 0.079, 0.059, bronze)
    # Glowing service lamp, retaining bands and a conduit junction.
    for z in (2.643, 2.796):
        cyl(-0.587, -0.48, z, 0.133, 0.024, iron)
    box(0.335, -0.173, 2.81, 0.144, 0.144, 0.149, paint)
    for j in range(4):
        box(0.336, -0.192, 1.689 + j * 0.256, 0.087, 0.045, 0.033, steel)
    for x in (-0.818, -0.36):
        for h in (1.168, 1.252):
            pipe((x, -0.31, h), (x, -0.326, h), 0.008, steel, 12)
    part("Door and entry buzzer")
    for x in (1.731, -3.462):
        w = 1.879 if x > 0 else 1.117
        box(x, -0.143, 1.714, w, 0.165, 1.638, cream)
        for i in range(31):
            box(
                x - w * 0.48 + i * w * 0.032,
                -0.241 + 0.028 * cos(i),
                1.714,
                w * 0.028,
                0.013,
                1.622,
                cotton if i % 3 else clay,
            )
        for j in range(4):
            box(x + w * (j / 3 - 0.5), -0.296, 1.714, 0.056, 0.112, 1.731, wood)
            box(x, -0.296, 0.889 + 0.553 * j, w, 0.103, 0.064, wood)
        box(x, -0.39, 0.862, w + 0.218, 0.599, 0.102, paint)
    part("Kitchen windows")
    for i in range(4):
        plant(0.97 + i * 0.463, -0.469, 0.195, 0.254, clay if i % 2 else paint)
    part("Herb pots", 0, 0, 0.913)
    for x in (-1.93, 3.498):
        for j in range(3):
            u = x + 0.211 * j
            cyl(u, -0.251, 0, 0.071, 3.67, steel if j else bronze)
            for z in (0.292, 1.121, 2.668, 3.316):
                cyl(u, -0.251, z, 0.091, 0.121, rust)
    plant(-1.768, -0.782, 0.312, 0.451, paint)
    plant(-2.365, -0.583, 0.241, 0.376, clay)
    box(2.033, -0.691, 0.323, 1.382, 0.687, 0.075, wood)
    for s in (-1, 1):
        box(2.033 + 0.59 * s, -0.691, 0.158, 0.102, 0.636, 0.321, iron)
    for i in range(4):
        box(
            1.826,
            -0.707,
            0.403 + 0.082 * i,
            0.701,
            0.482,
            0.081,
            cotton if i % 2 else felt,
            0.048 * i,
            "Z",
        )
    part("Laundry and heating pipes")
    wire(
        [
            (-4.35 + 0.361 * i, -1.41, 3.203 - 0.25 * sin(pi * i / 24))
            for i in range(25)
        ],
        0.012,
        ink,
    )
    for i, x in enumerate([-3.96, -3.299, -2.49, 1.608, 2.489, 3.283]):
        h = 3.2 - 0.25 * cos(pi * x / 8.68)
        length = 0.5 + 0.386 * rng.random()
        pts = [
            (
                x + (j - 6) * 0.05,
                -1.411 + 0.033 * sin(j * 1.5 + k * 0.04) + 0.106 * (k / 10) ** 3,
                h - length * k / 10 - 0.031 * sin(j * 0.381),
            )
            for k in range(11)
            for j in range(13)
        ]
        mesh(
            pts,
            [(a, a + 1, a + 14, a + 13) for a in range(130) if a % 13 != 12],
            (cotton, felt, red)[i % 3],
        )
        for s in (-1, 1):
            box(x + s * 0.261, -1.41, h, 0.032, 0.046, 0.128, wood)
    for s in (-1, 1):
        for i in range(4):
            cyl(s * (1.53 + i * 0.942), -2.49, 0, 0.045, 1.069, iron)
        for z in (0.321, 0.682, 1.055):
            pipe((s * 1.539, -2.49, z), (s * 4.43, -2.49, z), 0.036, steel)
    part("Wash line and railing")
    board("tolly_v02", -5.136, -2.971, 1.361, 7.1)
    board("krill_v02", 5.136, -2.971, 1.361, 7.1)


if name == "party_terrace":
    terrace()
elif name == "posys_door":
    posy()
else:
    raise ValueError(name)
objects = list(sc.objects)
export(name, [ob for ob in objects if not ob.name.startswith("Guest ")], here)
if name == "party_terrace":
    export("guests", [ob for ob in objects if ob.name.startswith("Guest ")], here)
bpy.ops.wm.save_as_mainfile(filepath=str(here / (name + ".blend")), compress=True)
