"""Middles Mutual, Tramway Cross. Local origin at the landing edge under the door."""

import sys
from math import cos, pi, sin, tau
from pathlib import Path

import bmesh
import bpy
from mathutils import Vector

here = Path(__file__).resolve().parent
sys.path[:0] = [str(here.parent), str(here.parent / "last_call")]
from forms import tube, turn
from frontage import (
    assets,
    box,
    cotton,
    cream,
    export,
    ink,
    iron,
    leaf,
    mat,
    mesh,
    pipe,
    place,
    red,
    rng,
    rust,
    sage,
    save,
    sc,
    steel,
)

with bpy.data.libraries.load(str(here.parent / "last_call/last_call.blend")) as (
    _,
    dst,
):
    dst.materials = ["timber", "alloy", "enamel", "baize"]
wood, brass, patina, cloth = dst.materials
stone = mat("Honed limestone", (0.56, 0.5, 0.44), 0.84)
tree = stone.node_tree
shader = tree.nodes.get("Principled BSDF")
for key in ("stone", "relief"):
    t = tree.nodes.new("ShaderNodeTexImage")
    t.image = bpy.data.images.load(str(here / "maps" / f"{key}.jpg"))
    t.image.pack()
    if key == "stone":
        tree.links.new(t.outputs[0], shader.inputs["Base Color"])
    else:
        t.image.colorspace_settings.name = "Non-Color"
        bump = tree.nodes.new("ShaderNodeNormalMap")
        tree.links.new(t.outputs[0], bump.inputs[1])
        tree.links.new(bump.outputs[0], shader.inputs["Normal"])
slate = mat("Worn basalt", (0.096, 0.107, 0.099), 0.659)
grout = mat("Old pointing", (0.177, 0.146, 0.112))
green = mat("Bottle green", (0.026, 0.093, 0.079), 0.673)
ochre = mat("Ochre ceramic", (0.53, 0.277, 0.054), 0.726)
frost = mat("Ribbed window", (0.46, 0.311, 0.152), 0.57, 0.46)
glaze = mat("Door glazing", (0.144, 0.219, 0.212), 0.48, 0, 0.13)
glaze.node_tree.nodes.get("Principled BSDF").inputs["Alpha"].default_value = 0.32
opal = mat("Opal glass", (1, 0.697, 0.385), 0.58, 2.65)
signal = mat("Alarm beacon", (1, 0.026, 0.006), 0.45, 8)
ruby = mat("Unlit beacon", (0.326, 0.025, 0.018), 0.46)
bronze = mat("Dark bronze", (0.184, 0.097, 0.046), 0.61, 0, 0.52)
gold = mat("Raised gold leaf", (0.854, 0.553, 0.217), 0.51, 0, 0.43)


def part(name, xyz=(0, 0, 0), width=0.006):
    save(name)
    d = assets[name]
    uv = d.uv_layers.active.data
    for p in d.polygons:
        m = d.materials[p.material_index]
        scale = {wood: 2.4, brass: 5.1, stone: 1.13, patina: 1.87}.get(m)
        if scale:
            for k in p.loop_indices:
                uv[k].uv *= scale
    if width:
        bm = bmesh.new()
        bm.from_mesh(d)
        edges = [
            e
            for e in bm.edges
            if e.is_manifold
            and e.calc_face_angle() > 1.32
            and all(
                a.calc_length() > width * 2.5 for v in e.verts for a in v.link_edges
            )
        ]
        bmesh.ops.bevel(bm, geom=edges, offset=width, segments=3, affect="EDGES")
        bm.to_mesh(d)
        bm.free()
        d.update()
    d.shade_smooth()
    d.set_sharp_from_angle(angle=0.87)
    return place(name, *xyz)


serif = bpy.data.fonts.load("/usr/share/fonts/truetype/dejavu/DejaVuSerif-Bold.ttf")


def letters(s, x, y, z, w, m, depth=0.005, font=None):
    d = bpy.data.curves.new("Type", "FONT")
    d.body = s
    d.align_x = d.align_y = "CENTER"
    d.space_character = 1.1
    d.extrude = depth
    d.resolution_u = 6
    if font:
        d.font = font
    o = bpy.data.objects.new("Type", d)
    sc.collection.objects.link(o)
    bpy.context.view_layer.update()
    g = o.to_mesh()
    k = w / o.dimensions.x
    mesh(
        [(x + v.co.x * k, y - v.co.z, z + v.co.y * k) for v in g.vertices],
        [tuple(f.vertices) for f in g.polygons],
        m,
    )
    o.to_mesh_clear()
    bpy.data.objects.remove(o, do_unlink=True)
    bpy.data.curves.remove(d)


def arc(x, y, z, r, b, m, a=0, end=tau, n=56):
    tube(
        [
            (x + r * cos(a + (end - a) * i / n), y, z + r * sin(a + (end - a) * i / n))
            for i in range(n + 1)
        ],
        b,
        m,
    )


def roundel(x, y, z, r, h, m):
    turn(
        (x, y, z),
        [(0, r * 0.95), (0.18 * h, r), (0.82 * h, r), (h, r * 0.937)],
        m,
        48,
        pi / 2,
    )


def lamp(x, y, z):
    pipe((x, y + 0.49, z - 0.286), (x, y, z - 0.286), 0.048, bronze)
    turn(
        (x, y, z),
        [
            (-0.47, 0.024),
            (-0.442, 0.083),
            (-0.374, 0.092),
            (-0.314, 0.198),
            (-0.27, 0.216),
            (-0.256, 0.18),
        ],
        brass,
    )
    turn(
        (x, y, z),
        [(-0.26, 0.166), (-0.2, 0.19), (0.235, 0.19), (0.28, 0.167)],
        opal,
        32,
    )
    for i in range(8):
        u = i * pi / 4
        pipe(
            (x + 0.194 * cos(u), y + 0.194 * sin(u), z - 0.27),
            (x + 0.194 * cos(u), y + 0.194 * sin(u), z + 0.292),
            0.009,
            bronze,
        )
    turn(
        (x, y, z),
        [(0.27, 0.197), (0.302, 0.232), (0.354, 0.174), (0.391, 0.078), (0.483, 0.042)],
        brass,
    )


# Floating tram platform, diagonal bracing and tiled pedestrian landing.
box(0, 4, -0.292, 15, 8, 0.476, slate)
for i in range(30):
    for j in range(9):
        x = -7.25 + i * 0.5
        m = rng.choice([slate, slate, grout]) if j != 1 else (ochre if i % 2 else ink)
        box(
            x,
            0.25 + j * 0.5,
            -0.031 + rng.uniform(-0.002, 0.001),
            0.494,
            0.495,
            0.059,
            m,
        )
for i in range(50):
    x = -7.35 + 0.3 * i
    box(x, 0.107, 0.002, 0.29, 0.08, 0.004, brass)
    box(x, -0.015, -0.28, 0.294, 0.088, 0.418, patina)
    for h in (-0.112, -0.447):
        roundel(x, -0.061, h, 0.021, 0.018, steel)
for x in (-6, -3, 0, 3, 6):
    box(x, 3.83, -1.692, 0.34, 0.411, 2.813, iron)
    for u in (-0.12, 0.12):
        pipe((x + u, 0.33, -0.467), (x + u, 3.762, -2.826), 0.091, steel, 12)
    box(x, -0.073, -0.263, 0.98, 0.084, 0.124, cream)
for i in range(3):
    box(
        0,
        3.336 + i * 0.326,
        0.062 + i * 0.124,
        4.97 - i * 0.24,
        1.61 - i * 0.326,
        0.122,
        stone,
    )
    box(0, 2.53 + i * 0.489, 0.097 + i * 0.124, 4.97 - i * 0.24, 0.028, 0.023, brass)
for s in (-1, 1):
    for u in (2.659, 3.677):
        pipe(
            (s * 2.135, u, 0.12),
            (s * 2.135, u, 0.974 + (u - 2.659) * 0.258),
            0.036,
            bronze,
        )
    tube(
        [
            (s * 2.135, y, z)
            for y, z in [
                (2.533, 0.91),
                (2.541, 0.971),
                (2.598, 0.985),
                (2.79, 1.012),
                (3.671, 1.243),
                (4.01, 1.243),
            ]
        ],
        0.039,
        brass,
    )
    for i in range(6):
        x = s * (3.24 + i * 0.793)
        pipe((x, 0.25, 0), (x, 0.25, 1.024), 0.04, iron)
        turn((x, 0.25, 0), [(0, 0.091), (0.074, 0.086), (0.143, 0.044)], brass)
    for z in (0.384, 0.944, 1.017):
        pipe((s * 3.212, 0.25, z), (s * 7.236, 0.25, z), 0.032, brass)
    pipe((s * 7.207, 0.25, 1.017), (s * 7.207, 4, 1.017), 0.041, brass)
part("Tram apron", width=0.009)
# A recessed entrance flanked by two deep banking hall windows.
for s in (-1, 1):
    box(4.517 * s, 4.78, 3.483, 6.236, 1.28, 6.97, grout)
    for row in range(14):
        for k in range(6):
            x = s * (1.931 + 1.037 * k)
            box(
                x,
                4.115 + rng.uniform(-0.012, 0.009),
                0.248 + row * 0.494,
                1.022,
                0.334,
                0.481,
                stone,
            )
    for z, h, m in [
        (0.17, 0.34, slate),
        (0.381, 0.074, brass),
        (0.515, 0.18, stone),
        (4.804, 0.091, bronze),
        (6.87, 0.134, stone),
    ]:
        box(4.571 * s, 3.906, z, 6.176, 0.331, h, m)
    for x in (s * 2.513, s * 7.02):
        box(x, 3.901, 2.647, 0.83, 0.748, 5.294, stone)
        for j in range(7):
            box(x + (j - 3) * 0.103, 3.517, 2.626, 0.062, 0.092, 3.787, stone)
        for z, w, h, m in [
            (0.343, 1.04, 0.686, slate),
            (0.746, 0.961, 0.12, brass),
            (4.531, 0.944, 0.161, bronze),
            (4.7, 1.06, 0.192, stone),
            (4.901, 1.186, 0.212, stone),
        ]:
            box(x, 3.762, z, w, 0.778, h, m)
    x = 4.769 * s
    box(x, 3.879, 2.661, 3.56, 0.221, 3.22, green)
    for i in range(12):
        u = x + (i - 5.5) * 0.277
        box(u, 3.734, 2.674, 0.265, 0.09, 2.916, frost)
        for j in range(3):
            box(
                u + (j - 1) * 0.067,
                3.681,
                2.697,
                0.024,
                0.044,
                2.881,
                cream if (i + j) % 13 == 0 else frost,
            )
        box(u - 0.138, 3.636, 2.697, 0.03, 0.075, 3.068, bronze)
    for z in (1.163, 1.392, 3.653, 4.17):
        box(x, 3.581, z, 3.408, 0.143, 0.079, brass)
    for z in (1.062, 4.291):
        box(x, 3.697, z, 3.705, 0.63, 0.164, stone)
    for j in range(8):
        u = x + (j - 3.5) * 0.417
        for h in (1.56, 3.478):
            tube(
                [
                    (u, 3.548, h - 0.183),
                    (u + 0.157, 3.548, h),
                    (u, 3.548, h + 0.183),
                    (u - 0.157, 3.548, h),
                    (u, 3.548, h - 0.183),
                ],
                0.015,
                bronze,
            )
        box(u, 3.548, 2.543, 0.025, 0.034, 1.625, iron)
    lamp(2.515 * s, 3.124, 2.973)
box(0, 4.269, 5.302, 3.04, 0.578, 3.384, stone)
for z, w, h, m in [
    (5.062, 15.467, 0.276, stone),
    (5.238, 15.647, 0.096, brass),
    (5.884, 15.342, 1.202, green),
    (6.509, 15.563, 0.092, brass),
    (6.622, 15.86, 0.159, patina),
    (6.827, 16.139, 0.254, slate),
    (7, 16.244, 0.094, stone),
]:
    box(0, 3.783, z, w, 1.028, h, m)
for j in range(62):
    box((j - 30.5) * 0.25, 3.206, 6.786, 0.108, 0.146, 0.177, stone)
part("Limestone and transoms", width=0.014)
letters("MIDDLES  MUTUAL", 0, 3.191, 5.964, 10.01, gold, 0.049, serif)
letters("B   A   N   K", 0, 3.184, 5.486, 1.586, cream, 0.016)
for s in (-1, 1):
    for j in range(3):
        box(
            s * 3.398,
            3.216,
            5.483 + 0.058 * (j - 1),
            4.106 - 0.294 * abs(j - 1),
            0.047,
            0.018,
            brass,
        )
    x = s * 6.325
    for r in (0.396, 0.489):
        arc(x, 3.177, 5.878, r, 0.018, brass)
    letters("M", x, 3.163, 5.878, 0.598, gold, 0.018, serif)
part("Fascia lettering", width=0)
# Fanlight and two independent hinged, glazed leaves.
box(0, 3.983, 3.688, 3.079, 0.247, 0.194, bronze)
mesh(
    [(0, 3.83, 3.62)]
    + [
        (1.272 * cos(i * pi / 64), 3.83, 3.62 + 1.272 * sin(i * pi / 64))
        for i in range(65)
    ],
    [(0, i, i + 1) for i in range(1, 65)],
    green,
)
# Restrict the lower half to a lintel with an inset address.
box(0, 3.719, 3.68, 2.88, 0.202, 0.283, bronze)
for r in (0.42, 0.517, 1.186, 1.255):
    arc(0, 3.721, 3.654, r, 0.032, brass, 0, pi)
for i in range(17):
    t = i * pi / 16
    pipe(
        (0.529 * cos(t), 3.735, 3.654 + 0.529 * sin(t)),
        (1.187 * cos(t), 3.735, 3.654 + 1.187 * sin(t)),
        0.017,
        brass,
    )
letters("TRAMWAY CROSS    •    465", 0, 3.601, 3.679, 2.371, cream)
for s in (-1, 1):
    box(1.451 * s, 4.056, 1.956, 0.162, 0.574, 3.233, green)
    box(1.436 * s, 3.737, 1.966, 0.063, 0.107, 3.19, brass)
part("Portal")
doors = []
for s in (-1, 1):
    x = -0.68 * s
    for u in (-0.066 * s, -1.296 * s):
        box(u, 0, 1.565, 0.128, 0.139, 3.128, wood)
        box(u, -0.074, 1.563, 0.028, 0.028, 3.101, brass)
    for z in (0.079, 0.801, 1.407, 3.053):
        box(x, 0, z, 1.164, 0.132, 0.138, wood)
    box(x, 0, 0.433, 1.163, 0.089, 0.63, patina)
    box(x, -0.056, 0.44, 1.027, 0.053, 0.461, green)
    box(x, -0.092, 0.155, 1.159, 0.024, 0.111, brass)
    box(x, 0, 1.926, 1.107, 0.035, 2.136, glaze)
    for k in range(5):
        box(x + (k - 2) * 0.216, -0.041, 2.199, 0.018, 0.039, 1.546, bronze)
    u = -s * 1.14
    tube(
        [
            (u, y, z)
            for y, z in [
                (-0.05, 0.997),
                (-0.162, 1.018),
                (-0.193, 1.056),
                (-0.193, 1.562),
                (-0.171, 1.606),
                (-0.046, 1.633),
            ]
        ],
        0.026,
        brass,
    )
    for z in (0.353, 1.586, 2.975):
        turn((0, 0, z - 0.089), [(0, 0.049), (0.176, 0.049), (0.2, 0.035)], brass)
    doors.append(part("Hinge " + str(s), (1.367 * s, 4.066, 0.382), 0.009))
# Lit teller hall and queue lane.
box(0, 6.62, 0.152, 8.48, 5.19, 0.433, stone)
box(0, 9.216, 2.127, 8.48, 0.204, 4.76, green)
box(0, 6.6, 4.54, 8.44, 5.25, 0.173, ink)
for s in (-1, 1):
    box(s * 4.13, 6.599, 2.28, 0.156, 5.277, 4.48, wood)
    for j in range(3):
        x = 0.902 * s
        y = 4.947 + j * 0.887
        turn(
            (x, y, 0.372),
            [
                (0, 0.184),
                (0.041, 0.18),
                (0.081, 0.074),
                (0.112, 0.034),
                (0.817, 0.028),
                (0.839, 0.058),
                (0.938, 0.051),
                (0.976, 0.01),
            ],
            brass,
        )
        if j:
            tube(
                [
                    (x, y - 0.887 * k / 24, 1.253 - 0.192 * sin(pi * k / 24))
                    for k in range(25)
                ],
                0.034,
                red,
            )
for j in range(3):
    x = (j - 1) * 2.44
    box(x, 7.876, 0.921, 2.417, 0.789, 1.093, wood)
    box(x, 7.398, 1.462, 2.461, 0.979, 0.1, slate)
    for i in range(19):
        u = x + (i - 9) * 0.119
        b = 1.519 if abs(i - 9) > 2 else 1.812
        pipe((u, 7.55, b), (u, 7.55, 3.12), 0.016, brass)
    box(x, 7.511, 3.084, 2.44, 0.304, 0.443, green)
    letters("TELLER   0" + str(j + 1), x, 7.344, 3.091, 1.387, cotton)
    pipe((x, 6.311, 3.477), (x, 6.311, 4.508), 0.025, bronze)
    turn(
        (x, 6.311, 3.217),
        [(0, 0.066), (0.055, 0.211), (0.183, 0.244), (0.29, 0.116)],
        opal,
    )
    for i in range(6):
        box(
            x + 0.564 + rng.uniform(-0.04, 0.04),
            7.264,
            1.534 + i * 0.041,
            0.361,
            0.213,
            0.039,
            rng.choice([cotton, wood, cloth]),
            rng.uniform(-0.136, 0.147),
            "Z",
        )
part("Teller hall")
# Public clock shows the time of the M03 pickup.
x = -5.035
roundel(x, 3.481, 2.642, 0.862, 0.195, bronze)
roundel(x, 3.278, 2.642, 0.798, 0.036, cotton)
for r in (0.712, 0.803, 0.844):
    arc(x, 3.212, 2.642, r, 0.022, brass)
for j in range(60):
    a = j * tau / 60
    box(
        x + 0.655 * sin(a),
        3.223,
        2.642 + 0.655 * cos(a),
        0.031 if j % 5 == 0 else 0.013,
        0.018,
        0.102 if j % 5 == 0 else 0.045,
        ink,
        a,
        "Y",
    )
for j in (12, 3, 6, 9):
    a = j * pi / 6
    letters(
        str(j),
        x + 0.492 * sin(a),
        3.204,
        2.642 + 0.492 * cos(a),
        0.162 if j == 12 else 0.097,
        ink,
    )
for a, l in ((pi, 0.598), (5.5 * pi / 6, 0.403)):
    box(
        x + l * 0.448 * sin(a),
        3.191,
        2.642 + l * 0.448 * cos(a),
        0.05,
        0.028,
        l,
        ink,
        a,
        "Y",
    )
roundel(x, 3.158, 2.642, 0.074, 0.041, brass)
part("Branch clock")
# The tram-side parcel bench has missing paint, different slat widths and a repaired leg.
for x in (-6.139, -4.484, -3.52):
    for s in (-1, 1):
        pipe(
            (x + 0.05 * s, 2.84 + 0.255 * s, 0.012),
            (x, 2.84 + 0.202 * s, 0.514),
            0.047,
            iron,
        )
        box(x + 0.048 * s, 2.84 + 0.248 * s, 0.021, 0.191, 0.173, 0.042, rust)
    tube(
        [(x, 2.505, 0.494), (x, 3.114, 0.494), (x, 3.151, 0.598), (x, 3.266, 1.144)],
        0.049,
        bronze,
    )
for i in range(9):
    y, z = (
        (2.558 + i * 0.129, 0.535)
        if i < 5
        else (3.108 + 0.027 * (i - 5), 0.702 + 0.119 * (i - 5))
    )
    box(
        -4.837,
        y,
        z,
        3.129,
        0.114 if i < 5 else 0.081,
        0.057 if i < 5 else 0.103,
        wood if i != 7 else patina,
        rng.uniform(-0.004, 0.004),
        "Y",
    )
    for x in (-6.139, -4.484, -3.52):
        if i < 5:
            pipe((x, y, z + 0.026), (x, y, z + 0.036), 0.012, brass)
        else:
            roundel(x, y - 0.044, z, 0.012, 0.011, steel)
for i in range(5):
    box(
        -5.736,
        2.863,
        0.568 + 0.006 * i,
        0.469,
        0.316,
        0.006,
        cotton,
        rng.uniform(-0.4, 0.19),
        "Z",
    )
# Ticket kiosk, timetables and a crooked stack of paper notices.
box(4.971, 3.451, 2.497, 2.203, 0.197, 1.921, wood)
box(4.971, 3.331, 2.497, 2.097, 0.061, 1.827, green)
letters("TRAMWAY CROSS", 4.97, 3.285, 3.186, 1.699, cream)
for i, stop in enumerate(
    ["NOODLE HEIGHTS", "TANGLE MARKET", "LANTERN ROW", "OLD STREET"]
):
    z = 2.851 - 0.303 * i
    box(4.962, 3.282, z - 0.144, 1.933, 0.039, 0.013, brass)
    letters(stop, 4.798, 3.26, z, 1.389, cotton)
    letters(["04", "07", "12", "16"][i], 5.728, 3.26, z, 0.146, gold)
box(4.384, 2.967, 0.642, 0.689, 0.633, 1.272, patina)
box(4.384, 2.611, 1.035, 0.566, 0.121, 0.312, iron)
box(4.384, 2.533, 1.059, 0.361, 0.066, 0.049, ink)
box(4.384, 2.959, 1.311, 0.773, 0.684, 0.078, brass)
letters("DEPOSITS", 4.384, 2.625, 0.699, 0.489, cotton)
for i in range(3):
    box(
        4.371,
        2.884,
        1.36 + 0.013 * i,
        0.26,
        0.137,
        0.012,
        cotton,
        rng.uniform(-0.29, 0.29),
        "Z",
    )
part("Tram stop fittings")
# Narrow planters and wind-blown leaves.
for x in (-6.899, 6.722):
    turn(
        (x, 2.675, 0),
        [
            (0, 0.374),
            (0.062, 0.422),
            (0.101, 0.377),
            (0.714, 0.491),
            (0.754, 0.526),
            (0.821, 0.51),
            (0.839, 0.448),
        ],
        patina,
        40,
    )
    turn((x, 2.675, 0.819), [(0, 0.454), (0.017, 0.45)], grout)
    for i in range(94):
        a = i * 2.399
        axis = Vector((cos(a), sin(a), 0))
        side = Vector((-sin(a), cos(a), 0))
        root = Vector((x, 2.675, 0.812)) + axis * rng.uniform(0.04, 0.387)
        h = rng.uniform(0.369, 1.343)
        l = rng.uniform(0.172, 0.597)
        strip = []
        for k in range(11):
            f = k * 0.1
            mid = root + f * f * l * axis + Vector((0, 0, h * (1.72 * f - f * f)))
            for s in (-1, 0, 1):
                strip.append(
                    mid
                    + side * (s * 0.079 * sin(f * pi + 0.024))
                    + Vector((0, 0, -0.021 * abs(s) * sin(pi * f)))
                )
        mesh(
            strip,
            [(i, i + 1, i + 4, i + 3) for i in range(30) if i % 3 != 2],
            rng.choice([leaf, sage, cloth, green]),
        )
part("Planters", width=0)
# A removable mechanical bell with a scarred backplate, conduit and twin beacons.
x = 1.881
box(x, 3.766, 2.437, 0.765, 0.297, 0.947, patina)
for s in (-1, 1):
    for t in (-1, 1):
        roundel(x + 0.294 * s, 3.607, 2.441 + 0.366 * t, 0.035, 0.034, steel)
tube(
    [
        (x, 3.619, 2.874),
        (x, 3.619, 3.622),
        (1.811, 3.619, 3.717),
        (1.811, 3.619, 4.876),
    ],
    0.031,
    iron,
)
roundel(x, 3.605, 2.489, 0.266, 0.039, rust)
for s in (-1, 1):
    box(s * 1.896, 3.761, 3.292, 0.482, 0.311, 0.128, iron)
    for t in (-1, 1):
        box(s * 1.896 + t * 0.117, 3.674, 3.459, 0.016, 0.014, 0.215, steel)
# Slotted bolts, inspection tag and the socket exposed when the bell goes missing.
for a in (-1, 1):
    for b in (-1, 1):
        box(
            x + 0.294 * a,
            3.572,
            2.441 + 0.366 * b,
            0.048,
            0.003,
            0.007,
            ink,
            rng.uniform(-1, 1),
            "Y",
        )
box(x - 0.069, 3.609, 2.064, 0.337, 0.021, 0.112, bronze)
letters("MM  •  465", x - 0.069, 3.596, 2.068, 0.245, cream, 0.002)
for a in (-1, 1):
    roundel(x - 0.069 + 0.15 * a, 3.597, 2.064, 0.008, 0.004, steel)
roundel(x, 3.567, 2.489, 0.089, 0.026, iron)
roundel(x, 3.541, 2.489, 0.058, 0.004, ink)
for a in (-1, 1):
    tube(
        [
            (x, 3.537, 2.489),
            (x + 0.061 * a, 3.456, 2.464),
            (x + 0.085 * a, 3.45, 2.38),
            (x + 0.071 * a, 3.47, 2.29 + 0.036 * a),
        ],
        0.009,
        red if a == 1 else iron,
    )
part("Alarm base")
turn(
    (0, 0, 0),
    [
        (0, 0.082),
        (0.051, 0.112),
        (0.063, 0.301),
        (0.094, 0.329),
        (0.147, 0.338),
        (0.187, 0.327),
        (0.23, 0.285),
        (0.271, 0.209),
        (0.284, 0.11),
        (0.288, 0.037),
    ],
    red,
    72,
    pi / 2,
)
for r, y in ((0.329, -0.171), (0.282, -0.235), (0.119, -0.286)):
    arc(0, y, 0, r, 0.008, brass)
roundel(0, -0.289, 0, 0.043, 0.038, steel)
roundel(0, -0.327, 0, 0.027, 0.008, bronze)
box(0, -0.335, 0, 0.04, 0.002, 0.006, ink, 0.63, "Y")
# The axle, bushing and spring come away with the gong.
roundel(0.238, 0.072, -0.466, 0.055, 0.219, iron)
roundel(0.238, -0.133, -0.466, 0.042, 0.038, bronze)
tube(
    [
        (
            0.238 + 0.044 * cos(t * 0.38),
            -0.046 - 0.0008 * t,
            -0.466 + 0.044 * sin(t * 0.38),
        )
        for t in range(92)
    ],
    0.006,
    brass,
)
bell = part("Portable bell", (x, 3.549, 2.489), 0)
pipe((0, 0, 0), (0, 0, 0.241), 0.016, bronze)
roundel(0, 0.015, 0.227, 0.059, 0.057, brass)
roundel(0, 0.017, 0, 0.05, 0.049, steel)
roundel(0, -0.032, 0, 0.026, 0.016, brass)
roundel(0, -0.042, 0.227, 0.023, 0.009, bronze)
hammer = part("Striker", (x + 0.238, 3.427, 2.023), 0)


def beacon(m):
    for s in (-1, 1):
        turn(
            (s * 1.896, 3.672, 3.356),
            [(0, 0.149), (0.163, 0.147), (0.226, 0.126), (0.261, 0.071), (0.27, 0.012)],
            m,
        )
    return part(m.name + " pair", width=0)


off = beacon(ruby)
on = beacon(signal)
# Loose deposit slips, curled up along a crease.
for cx, cy, z, a in [
    (-0.36, 3.257, 0.247, -0.48),
    (0.227, 2.728, 0.123, 0.81),
    (0.36, 2.767, 0.127, -0.24),
    (-1.104, 2.886, 0.123, 0.21),
]:

    def slip(u, v, cx=cx, cy=cy, z=z, a=a):
        return (
            cx + u * cos(a) - v * sin(a),
            cy + v * cos(a) + u * sin(a),
            z + 0.002 + 0.021 * (u / 0.14) ** 4 + 0.007 * sin(24 * v + 11 * u) ** 2,
        )

    for i in range(28):
        for j in range(15):
            mesh(
                [
                    slip(0.01 * (i + du - 14), 0.01 * (j + dv - 7))
                    for du, dv in [(0, 0), (1, 0), (1, 1), (0, 1)]
                ],
                [(0, 1, 2, 3)],
                green if i in (3, 4) or (7 < i < 24 and j in (4, 7, 10)) else cotton,
            )
slips = part("Dropped deposit slips", width=0)
hammer.rotation_euler.y = 0.91
fixed = [o for o in sc.objects if o not in [slips, bell, hammer, off, on, *doors]]
export("bell", [bell, hammer], here)
for state in ("shut", "ringing", "open"):
    for o in sc.objects:
        o.hide_set(False)
    for s, door in zip((-1, 1), doors):
        door.rotation_euler.z = (
            s * (1.45 if s == 1 else 1.167) if state == "open" else 0
        )
    hammer.animation_data_clear()
    hammer.rotation_euler.y = 0.91
    if state == "ringing":
        sc.frame_end = 13
        for frame, angle in [(1, 0.22), (4, 0.91), (7, 0.22), (10, 0.91), (13, 0.22)]:
            hammer.rotation_euler.y = angle
            hammer.keyframe_insert(data_path="rotation_euler", frame=frame)
        sc.frame_set(1)
    visible = (
        fixed
        + doors
        + ([off] if state == "shut" else [on])
        + ([slips] if state == "open" else [bell, hammer])
    )
    export(state, visible, here)
    for o in sc.objects:
        o.hide_render = o not in visible
        o.hide_set(o not in visible)
    bpy.ops.wm.save_as_mainfile(filepath=str(here / (state + ".blend")), compress=True)
