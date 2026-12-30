"""Tramway Cross assemblies, metres, Z up. Frontage faces -Y."""

import sys
from math import cos, pi, radians, sin, tau
from pathlib import Path
from random import Random

import bpy
from mathutils import Vector

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE.parent)]
from big_scale import brass, edge, paint
from build import cable, finish, hoop, profile, truss
from frontage import (
    box,
    cotton,
    cream,
    export,
    glass,
    ink,
    iron,
    lamp,
    leaf,
    mat,
    mesh,
    pipe,
    place,
    red,
    sage,
    save,
    sc,
    steel,
    warm,
    wire,
)

rng = Random(814)
enamel = mat("Porcelain", (0.96, 0.81, 0.56), 0.33, 0.67)
basalt = mat("Polished basalt", (0.035, 0.047, 0.058), 0.33, 0, 0.23)
burgundy = mat("Railway oxblood", (0.29, 0.024, 0.018), 0.32, 0, 0.22)
font = bpy.data.fonts.load("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf")


def lettering(body, x, y, z, size, m, serif=False):
    """Bake the raised lettering into the current assembly."""
    curve = bpy.data.curves.new("Type", "FONT")
    curve.body = body
    curve.font = serif_font if serif else font
    curve.size = size
    curve.align_x = "CENTER"
    curve.align_y = "CENTER"
    curve.extrude = 0.012
    curve.resolution_u = 5
    ob = bpy.data.objects.new("Type", curve)
    sc.collection.objects.link(ob)
    evaluated = ob.evaluated_get(bpy.context.evaluated_depsgraph_get())
    geo = evaluated.to_mesh()
    mesh(
        [(x + v.co.x, y - v.co.z, z + v.co.y) for v in geo.vertices],
        [tuple(p.vertices) for p in geo.polygons],
        m,
    )
    evaluated.to_mesh_clear()
    bpy.data.objects.remove(ob, do_unlink=True)
    bpy.data.curves.remove(curve)


serif_font = bpy.data.fonts.load(
    "/usr/share/fonts/truetype/dejavu/DejaVuSerif-Bold.ttf"
)


def clock():
    # Leave the ticket hall mouth open between the piers.
    for side in [-1, 1]:
        x = side * 6.45
        for j in range(3):
            xx = x + side * j * 1.04
            h = 16.1 - 1.8 * j
            box(xx, 0, h / 2, 1.03, 3.2 - j * 0.35, h, paint)
            for z, w in [
                (0.36, 0.72),
                (1.3, 0.29),
                (5.72, 0.33),
                (h - 0.63, 0.18),
                (h - 0.12, 0.24),
            ]:
                box(xx, 0, z, 1.11, 3.34 - j * 0.35, w, brass)
            for d in [-1, 1]:
                box(
                    xx + d * 0.37,
                    -1.62 + j * 0.175,
                    h / 2,
                    0.073,
                    0.115,
                    h - 0.86,
                    edge,
                )
            box(xx, -1.61 + j * 0.175, (6 + h) / 2, 0.28, 0.12, h - 7.6, warm)
            for z in range(2, 6):
                box(xx, -1.61 + j * 0.175, z, 0.66, 0.14, 0.65, iron)
                for k in range(4):
                    box(
                        xx,
                        -1.72 + j * 0.175,
                        z - 0.22 + k * 0.14,
                        0.61,
                        0.17,
                        0.062,
                        brass,
                        -0.32,
                    )
        for j in range(4):
            box(
                side * (5.78 - j * 0.32),
                0,
                4.65 + j * 0.37,
                1.02,
                2.92,
                0.38,
                brass if j == 2 else paint,
            )
    for z, w, h, m in [
        (6.24, 19, 0.41, brass),
        (6.99, 18.52, 1.19, ink),
        (7.68, 19.2, 0.21, edge),
    ]:
        box(0, 0, z, w, 3.71, h, m)
    lettering("T R A M W A Y    C R O S S", 0, -1.87, 7, 1.34, enamel)
    for side in [-1, 1]:
        for i in range(3):
            box(side * (7.17 + i * 0.24), -1.89, 7, 0.112, 0.12, 0.61 - 0.12 * i, edge)
        for j in range(4):
            x = side * (0.56 + j * 0.76)
            h = 20.55 - j * 0.56
            box(x, 0, (h + 7.7) / 2, 0.73, 1.38, h - 7.7, paint)
            box(x, 0, h, 0.76, 1.49, 0.27, brass)
            box(x, -0.705, h - 0.68, 0.13, 0.16, 1.32, cream)
    finish("Booking hall crown")

    # Radial coordinate u,v on the front, depth towards the viewer.
    def local(v):
        return v[0], -v[2], 13 + v[1]

    pipe((0, 1.33, 13), (0, -1.88, 13), 5.84, paint, 128)
    pipe((0, -1.87, 13), (0, -2.04, 13), 5.18, enamel, 128)
    for y, r, w, m in [
        (1.72, 5.84, 0.19, brass),
        (1.93, 5.68, 0.073, cream),
        (1.93, 5.45, 0.175, brass),
        (2.02, 5.24, 0.09, ink),
        (2.05, 5.12, 0.052, edge),
        (2.04, 4.53, 0.025, iron),
        (2.04, 3.32, 0.02, brass),
        (2.04, 3.2, 0.028, brass),
    ]:
        hoop(y, r, w, m, local, 128)
    for i in range(60):
        a = tau * i / 60
        major = i % 5 == 0
        box(
            4.83 * sin(a),
            -2.065,
            13 + 4.83 * cos(a),
            0.154 if major else 0.061,
            0.07,
            0.55 if major else 0.26,
            ink,
            a,
            "Y",
        )
        pipe(
            local((5.49 * sin(a), 5.49 * cos(a), 2.06)),
            local((5.49 * sin(a), 5.49 * cos(a), 2.18)),
            0.086,
            edge,
            6,
        )
        if major:
            lettering(
                str(i // 5 or 12), 3.94 * sin(a), -2.067, 13 + 3.94 * cos(a), 1.38, ink
            )
    lettering("M E R I D I A N", 0, -2.075, 14.83, 0.48, iron, True)
    lettering("T R A M W A Y S", 0, -2.075, 14.46, 0.25, iron)
    for d in (-1, 1):
        box(d * 1.42, -2.063, 14.52, 0.61, 0.035, 0.044, brass)
    finish("Opal chapter ring")
    for label, degrees, length, width, y in [
        ("Hour", 247, 3.42, 0.22, -2.23),
        ("Minute", 84, 4.72, 0.13, -2.52),
    ]:
        a = radians(degrees)

        def point(r, w=0, depth=0, a=a, y=y):
            return (r * sin(a) + w * cos(a), y + depth, 13 + r * cos(a) - w * sin(a))

        for d in [-1, 1]:
            wire(
                [
                    point(-0.75),
                    point(0.44, d * width * 0.61),
                    point(length * 0.7, d * width),
                    point(length),
                ],
                width * 0.47,
                ink,
                10,
            )
        pipe(point(-0.91), point(length), width * 0.54, ink, 12)
        pipe(
            point(-0.79, 0, -0.11),
            point(length * 0.79, 0, -0.11),
            width * 0.19,
            brass,
            10,
        )
        finish(label + " hand")
    for y, r, m in [(2, 0.42, iron), (2.56, 0.33, brass), (2.72, 0.21, burgundy)]:
        pipe((0, -y, 13), (0, -y - (0.61 if y == 2 else 0.19), 13), r, m, 48)
    finish("Pinion")
    # Exposed, silent gear train behind the clock.
    for x, z, r, n, y in [
        (0, 13, 2.16, 48, 1.55),
        (3.15, 13, 1, 22, 1.55),
        (-3.15, 13, 1, 22, 1.55),
        (0, 9.77, 1.08, 24, 1.55),
    ]:
        pipe((x, 1.29, z), (x, 1.98, z), 0.32, steel, 32)
        hoop(
            0,
            r - 0.18,
            0.142,
            brass,
            lambda v, x=x, z=z, y=y: (x + v[0], y - v[2], z + v[1]),
            72,
        )
        for i in range(n):
            a = tau * i / n
            box(x + r * sin(a), y, z + r * cos(a), 0.112, 0.24, 0.26, brass, a, "Y")
        for i in range(6):
            a = tau * i / 6
            pipe(
                (x, y, z),
                (x + (r - 0.18) * sin(a), y, z + (r - 0.18) * cos(a)),
                0.096,
                iron,
            )
    box(0, 4.66, 7.04, 12.73, 6.12, 0.3, iron)
    for i in range(25):
        box((i - 12) * 0.5, 4.66, 7.204, 0.48, 6, 0.066, steel)
    for x in [-5, -3, 3, 5]:
        pipe((x, 1.6, 6.16), (x, 7.57, 6.95), 0.117, brass)
    finish("Silent works and rear ledge")
    for part in sc.objects:
        if part.name != "Booking hall crown":
            part.location.z += 0.76


def memorial():
    for i in range(4):
        box(
            0,
            -0.38 - i * 0.36,
            0.14 * (4 - i),
            27.9 + i * 0.36,
            2.41 + i * 0.72,
            0.26,
            basalt,
        )
        box(
            0,
            -1.594 - i * 0.72,
            0.14 * (4 - i) + 0.046,
            27.92 + i * 0.36,
            0.035,
            0.036,
            brass,
        )
    for d in [-1, 1]:
        for index in range(2):
            x = d * (4.95 + index * 5.91)
            box(x, 0, 2.19, 5.89, 0.94, 3.18, basalt)
            box(x, -0.505, 2.21, 5.68, 0.091, 2.81, iron)
            for z in [1, 3.46]:
                box(x, -0.577, z, 5.57, 0.092, 0.061, brass)
            for side in [-1, 1]:
                box(x + side * 2.82, -0.546, 2.22, 0.051, 0.14, 2.84, brass)
            for j in range(18):
                box(x + (j - 8.5) * 0.305, -0.587, 2.23, 0.023, 0.073, 2.35, steel)
            for z in [1.14, 1.88, 2.62]:
                box(x, -0.68, z, 5.55, 0.285, 0.079, brass)
            box(x, 0, 3.79, 5.898, 1.16, 0.114, brass)
            box(x, 0, 3.92, 5.9, 1.21, 0.18, basalt)
            for k in range(3):
                box(
                    x,
                    -0.61,
                    3.925 + 0.048 * (k - 1),
                    0.67 - 0.155 * k,
                    0.044,
                    0.018,
                    edge,
                )
        for j in range(3):
            h = 5.44 - j * 0.46
            box(
                d * (1.66 + 0.163 * j),
                0,
                h / 2,
                0.161,
                1.64,
                h,
                brass if j == 1 else iron,
            )
    box(0, 0, 3.28, 3.18, 1.68, 5.2, basalt)
    box(0, -0.855, 3.2, 2.93, 0.065, 4.99, brass)
    box(0, -0.901, 3.2, 2.83, 0.083, 4.89, basalt)
    for z in [5.89, 5.99]:
        box(0, 0, z, 3.32, 1.85, 0.079, brass)
    hoop(0, 1.034, 0.057, edge, lambda v: (v[0], -0.985 - v[2], 3.93 + v[1]), 96)
    lettering("9", 0, -0.96, 3.94, 2.38, enamel, True)
    lettering("L I N E", 0, -0.96, 5.321, 0.47, enamel)
    lettering("2 1 2", 0, -0.96, 2.24, 0.69, enamel, True)
    lettering("I N   M E M O R Y", 0, -0.96, 1.65, 0.273, enamel)
    for d in [-1, 1]:
        box(0.814 * d, -0.97, 2.211, 0.37, 0.044, 0.03, edge)
    finish("Remembrance wall")
    # Four cases of 18 + 17 + 18. A single lamp is being changed.
    for kind, m in [("Amber", cream), ("Honey", warm), ("Service", glass)]:
        profile(
            [
                (0.055, 0.069),
                (0.086, 0.092),
                (0.137, 0.102),
                (0.361, 0.102),
                (0.416, 0.084),
                (0.45, 0.044),
                (0.455, 0.004),
            ],
            m,
            n=16,
        )
        for z, r in [(0.018, 0.118), (0.072, 0.108), (0.443, 0.085)]:
            pipe((0, 0, z - 0.018), (0, 0, z + 0.018), r, brass, 16)
        for d in [-1, 1]:
            pipe((d * 0.102, 0, 0.084), (d * 0.102, 0, 0.442), 0.009, iron, 5)
        pipe((0, 0, 0.46), (0, 0, 0.51), 0.048, steel, 10, 0.025)
        save(kind)
    number = 0
    for x in [-10.86, -4.95, 4.95, 10.86]:
        for j, count in enumerate([18, 17, 18]):
            for k in range(count):
                number += 1
                service = number == 114
                ob = place(
                    "Service" if service else rng.choice(["Amber", "Honey", "Amber"]),
                    x + (k - (count - 1) / 2) * 0.305,
                    -0.92 if service else -0.695,
                    1.18 + 0.74 * j,
                )
                ob.name = f"Votive {number:03}"
                if service:
                    ob.rotation_euler.x = 0.27
                    box(ob.location.x, -0.799, 1.126, 0.25, 0.51, 0.1, steel)
                    wire(
                        [
                            (ob.location.x, -0.57, 1.4),
                            (ob.location.x + 0.105, -0.76, 1.12),
                            (ob.location.x, -0.91, 1.2),
                        ],
                        0.012,
                        ink,
                    )
    finish("Open socket")
    # Hand-laid bunches with folded cards among the stems.
    for i, x in enumerate(
        [-9.8, -7.2, -3.8, -2.32, -1.68, -0.67, 0.62, 1.87, 3.48, 6, 9, 11.23]
    ):
        y = -1.15 if abs(x) > 2 else -1.32
        root = Vector((x, y, 0.699))
        for j in range(rng.randint(5, 10)):
            a = j * 2.4
            flower = root + Vector(
                (0.26 * cos(a), 0.18 * sin(a), rng.uniform(0.24, 0.59))
            )
            pipe(root, flower, 0.011, leaf, 6)
            mid = root.lerp(flower, 0.56)
            pipe(
                mid,
                mid + Vector((0.17 * cos(a), 0.14 * sin(a), 0.103)),
                0.042,
                sage,
                5,
                0.005,
            )
            for k in range(6):
                b = k * tau / 6
                pipe(
                    flower,
                    flower + Vector((0.074 * sin(b), -0.04, 0.069 * cos(b))),
                    0.021,
                    [cotton, red, enamel][i % 3],
                    7,
                    0.04,
                )
            pipe(flower, flower + Vector((0, -0.064, 0)), 0.029, brass, 8)
        profile(
            [
                (0, 0.134),
                (0.032, 0.162),
                (0.115, 0.145),
                (0.187, 0.089),
                (0.206, 0.106),
            ],
            brass if i % 3 == 0 else paint,
            lambda v, root=root: root + Vector(v),
            24,
        )
        if i % 3 == 1:
            box(x + 0.19, y - 0.14, 0.802, 0.212, 0.019, 0.194, cotton, -0.21)
            box(x + 0.19, y - 0.154, 0.826, 0.18, 0.007, 0.025, burgundy, -0.21)
    finish("Flowers and cards")


def star():
    # The Meridian runs along X. Its wheel tops are 3.907 m above the vehicle datum.
    # Three pairs of lines cross on separate levels.
    for d in [-1, 1]:
        box(0, d * 0.38, 0.062, 84, 0.36, 0.124, steel)
        box(0, d * 0.38, 0.27, 84, 0.12, 0.33, iron)
        box(0, d * 0.51, 0.425, 84, 0.381, 0.14, brass)
        truss(-42, 42, d * 0.45, 0.51, 42, 0.84)
        box(0, d * 0.49, 1.36, 84, 0.31, 0.16, paint)
        for i in range(-10, 11):
            box(4 * i, d * 0.731, 0.431, 3.22, 0.079, 0.084, warm)
    for x in range(-42, 43, 2):
        box(x, 0, 0.57, 0.18, 1.39, 0.24, iron)
        box(x, 0, 1.41, 0.16, 1.28, 0.13, brass)
    save("Suspended guideway")
    for j in range(3):
        a = j * pi / 3
        z = 8 * j
        for d in [-1, 1]:
            offset = 3.55 * d
            ob = place("Suspended guideway", -offset * sin(a), offset * cos(a), z, a)
            ob.name = f"Running line {2 * j + (d + 3) // 2}"
    # Annular braces sit in the clear band above each pair.
    for z in (1.52, 9.52, 17.52):
        profile(
            [(z, 15.34), (z, 16.67), (z + 0.71, 16.67), (z + 0.71, 15.34), (z, 15.34)],
            paint,
            n=120,
        )
        for h, r, m in [
            (0, 16.66, brass),
            (0.61, 16.68, edge),
            (0.29, 16.68, warm),
            (0.35, 15.32, brass),
        ]:
            hoop(z + h, r, 0.074, m, n=120)
        for i in range(48):
            a = i * tau / 48
            box(16 * cos(a), 16 * sin(a), z + 0.37, 1.55, 0.143, 0.91, iron, a, "Z")
    for j in range(6):
        a = j * pi / 3 + pi / 6

        def polar(r, h, a=a):
            return r * cos(a), r * sin(a), h

        for r in (15.63, 16.37):
            pipe(polar(r, -0.26), polar(r, 22.66), 0.301, iron, 16)
            for z in (1.5, 9.5, 17.5):
                pipe(polar(r, z - 0.71), polar(r, z + 1.13), 0.347, brass, 16)
        for i in range(10):
            pipe(polar(15.63, 2 * i), polar(16.37, 2 * i + 2), 0.121, steel)
        pipe(polar(16.71, 0.31), polar(16.71, 21.98), 0.066, cream, 8)
        pipe(polar(16, 22.47), polar(16, 22.93), 0.89, paint, 24)
        pipe(polar(16, 22.93), polar(16, 23.45), 0.36, lamp, 16)
        cable(polar(16, 22.79), polar(6.4, 24.36), 1.12, 0.091)
        cable(polar(16, 21.84), polar(7, 19.27), 0.54, 0.076)
    finish("Junction cage")
    # Matched portals clear both tram cars. Vertical drops connect to buildings above.
    for x in (-36, -23, 23, 36):
        box(x, 0, 1.68, 0.69, 10.46, 0.48, paint)
        for d in (-1, 1):
            y = 4.94 * d
            box(x, y, 1.68, 0.84, 0.49, 0.68, brass)
            pipe((x, y, 1.96), (x, y, 14), 0.106, iron)
            pipe((x, y, 1.98), (x, y, 3.17), 0.206, brass)
            pipe((x, y, 5.4), (x, 1.7 * d, 1.87), 0.084, steel)
            box(x, y, 1.72, 0.913, 0.527, 0.183, cream)
            for i in range(4):
                pipe((x, y, 3.4 + 0.19 * i), (x, y, 3.51 + 0.19 * i), 0.224, iron, 10)
    green = mat("Proceed", (0.013, 0.945, 0.568), 0.26, 6)
    for d in [-1, 1]:
        x = d * 36
        for side in [-1, 1]:
            y = side * 5.98
            box(x, side * 5.43, 1.65, 0.34, 1.56, 0.33, brass)
            box(x, y, 0.32, 0.81, 0.98, 3.63, paint)
            for h in [2.04, -1.42]:
                box(x, y, h, 0.92, 1.07, 0.16, brass)
            for j, m in enumerate(
                [green if d == side else glass, glass, lamp if d != side else burgundy]
            ):
                z = 1.39 - j * 1.056
                pipe((x, y, z), (x + d * 0.51, y, z), 0.437, iron, 24)
                pipe((x + d * 0.51, y, z), (x + d * 0.608, y, z), 0.318, m, 24)
                box(x + d * 0.6, y, z + 0.399, 0.71, 0.896, 0.062, brass)
    save("Portal hangers")
    for j in range(3):
        place("Portal hangers", 0, 0, j * 8, j * pi / 3)
    # Glazed signal cabin and a six-point compass in the roof.
    profile(
        [
            (17.46, 0.01),
            (17.46, 5.46),
            (18.15, 6.89),
            (18.39, 7.24),
            (18.94, 7.24),
            (19.31, 6.33),
            (19.31, 5.79),
            (20.1, 5.79),
            (20.1, 5.48),
            (22.59, 5.48),
            (22.59, 6.3),
            (22.88, 7.39),
            (23.35, 7.39),
            (24.48, 5.8),
            (24.7, 0.01),
        ],
        paint,
        n=96,
    )
    for h, r, m in [
        (18.21, 7.13, brass),
        (18.63, 7.24, cream),
        (19.37, 5.84, brass),
        (20.1, 5.66, brass),
        (22.59, 6.27, edge),
        (23.05, 7.38, lamp),
        (23.34, 7.39, brass),
        (24.53, 5.83, cream),
    ]:
        hoop(h, r, 0.107, m, n=96)
    for i in range(36):
        a = tau * i / 36
        box(
            5.5 * cos(a),
            5.5 * sin(a),
            21.34,
            0.146,
            0.894,
            2.29,
            glass if i % 7 in [0, 1] else warm,
            a,
            "Z",
        )
        for h in (20.64, 21.98):
            box(5.61 * cos(a), 5.61 * sin(a), h, 0.086, 0.973, 0.063, iron, a, "Z")
        pipe(
            (6.96 * cos(a), 6.96 * sin(a), 19.04),
            (6.96 * cos(a), 6.96 * sin(a), 20.16),
            0.044,
            steel,
            8,
        )
    for h in (19.63, 20.16):
        hoop(h, 6.96, 0.052, steel)
    for i in range(12):
        a = tau * i / 12
        r = 5.48 if i % 2 == 0 else 2.31
        b = a + tau / 12
        s = 7.79 - r
        p = (r * cos(a), r * sin(a), 24.89)
        q = (s * cos(b), s * sin(b), 24.89)
        mesh([(0, 0, 25.22), p, q], [(0, 1, 2)], edge if i % 2 == 0 else burgundy)
        pipe(p, q, 0.088, cream)
    pipe((0, 0, 25.15), (0, 0, 26), 0.81, brass, 32, 0.46)
    pipe((0, 0, 26), (0, 0, 26.88), 0.38, lamp, 24)
    finish("Signal cabin")


if __name__ == "__main__":
    name = sys.argv[-1]
    {"star": star, "stopped_clock": clock, "line_9_memorial": memorial}[name]()
    export(name, list(sc.objects), HERE)
    bpy.ops.wm.save_as_mainfile(filepath=str(HERE / (name + ".blend")), compress=True)
