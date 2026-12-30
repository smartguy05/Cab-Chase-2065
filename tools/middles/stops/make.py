"""Modular passenger stops, cab rank and West Platform. Front edge is Y=0."""

import sys
from math import cos, pi, sin, tau
from pathlib import Path

import bpy
from mathutils import Vector

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE.parent / "landmarks"), str(HERE.parent)]
from big_scale import brass, edge, paint
from build import finish, hoop, profile, truss
from cross import basalt, burgundy, enamel, lettering
from frontage import (
    box,
    con,
    cotton,
    cream,
    export,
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
    wood,
)

amber = mat("Butter yellow", (0.94, 0.455, 0.046), 0.41, 0.25)
green = mat("Available", (0.15, 0.95, 0.72), 0.31, 3)


def deck(w, depth):
    box(0, depth / 2, -0.295, w, depth, 0.49, iron)
    for j in range(int(w)):
        x = j - w / 2 + 0.5
        for k in range(int(depth)):
            box(
                x,
                k + 0.5,
                -0.026,
                0.991,
                0.992,
                0.052,
                basalt if (j + 3 * k) % 7 else iron,
            )
        box(x, 0.041, -0.308, 0.969, 0.142, 0.388, paint)
        box(x, -0.041, -0.311, 0.77, 0.042, 0.126, ink)
        box(x, -0.068, -0.311, 0.658, 0.025, 0.071, warm if j % 4 else cream)
        for dx in [-0.422, 0.422]:
            pipe((x + dx, -0.051, -0.319), (x + dx, 0.02, -0.319), 0.029, edge, 6)
        box(x, 0.19, 0.009, 0.964, 0.217, 0.018, amber)
        for k in range(6):
            box(x - 0.408 + 0.163 * k, 0.19, 0.021, 0.034, 0.151, 0.012, brass)
    for d in [-1, 1]:
        x = d * (w / 2 - 0.12)
        box(x, depth / 2, -0.34, 0.28, depth, 0.38, paint)
        pipe((x, 0.05, -0.46), (x, depth, -0.46), 0.086, brass)
    truss(-w / 2, w / 2, 0.44, -1.03, int(w), 0.49)
    for i in range(1, int(w), 2):
        x = i - w / 2
        box(x, depth / 2, -0.745, 0.16, depth, 0.405, iron)
        box(x, depth / 2, -0.96, 0.31, depth, 0.057, steel)


def rail(a, b):
    a, b = Vector((*a, 0)), Vector((*b, 0))
    n = max(1, round((a - b).length / 1.25))
    for j in range(n + 1):
        p = a.lerp(b, j / n)
        pipe(p, p + Vector((0, 0, 1.07)), 0.046, paint)
        for h in [0, 0.91]:
            pipe(p + Vector((0, 0, h)), p + Vector((0, 0, h + 0.113)), 0.067, brass)
    for h in [0.21, 0.62, 1.06]:
        v = Vector((0, 0, h))
        pipe(a + v, b + v, 0.049 if h > 1 else 0.021, edge if h > 1 else steel, 12)


def bench(x, y):
    for d in [-1, 1]:
        u = x + d * 0.98
        for j in [-1, 1]:
            box(u, y + j * 0.21, 0.235, 0.087, 0.101, 0.47, iron)
            box(u, y + j * 0.21, 0.041, 0.147, 0.16, 0.081, brass)
        box(u, y, 0.409, 0.13, 0.61, 0.094, paint)
        pipe((u, y + 0.21, 0.37), (u, y + 0.367, 1.03), 0.056, paint)
        wire(
            [(u, y - 0.22, 0.47), (u, y - 0.22, 0.69), (u, y + 0.27, 0.69)],
            0.035,
            brass,
        )
    for k in range(5):
        box(x, y - 0.203 + 0.103 * k, 0.482, 2.54, 0.092, 0.068, wood)
    for k in range(4):
        box(
            x, y + 0.238 + 0.022 * k, 0.624 + 0.108 * k, 2.54, 0.067, 0.097, wood, -0.21
        )
        for u in [-0.98, 0.98]:
            pipe(
                (x + u, y + 0.18 + 0.022 * k, 0.624 + 0.108 * k),
                (x + u, y + 0.24 + 0.022 * k, 0.624 + 0.108 * k),
                0.015,
                brass,
                6,
            )


def sign(x, y, z, w, h, label, size, color=cream):
    box(x, y, z, w, 0.195, h, brass)
    box(x, y - 0.107, z, w - 0.095, 0.055, h - 0.086, ink)
    if label:
        lettering(label, x, y - 0.147, z, size, color)
    for d in [-1, 1]:
        for s in [-1, 1]:
            pipe(
                (x + d * (w / 2 - 0.086), y - 0.16, z + s * (h / 2 - 0.091)),
                (x + d * (w / 2 - 0.086), y - 0.11, z + s * (h / 2 - 0.091)),
                0.023,
                edge,
                8,
            )


def call(x, y):
    pipe((x, y, 0), (x, y, 2.75), 0.075, paint, 16)
    for h, r in [(0, 0.17), (0.19, 0.121), (1.98, 0.105), (2.18, 0.105)]:
        pipe((x, y, h), (x, y, h + 0.11), r, brass, 16)
    box(x, y, 1.24, 0.43, 0.32, 0.69, paint)
    box(x, y - 0.172, 1.38, 0.316, 0.052, 0.19, ink)
    lettering("CALL", x, y - 0.207, 1.38, 0.139, enamel)
    pipe((x, y - 0.19, 1.105), (x, y - 0.153, 1.105), 0.108, brass, 24)
    pipe((x, y - 0.218, 1.105), (x, y - 0.186, 1.105), 0.074, green, 24)
    sign(x, y, 2.53, 1.43, 0.612, "CAB", 0.54)
    pipe((x, y, 2.83), (x, y, 3.04), 0.094, green, 20)


def planter(x, y):
    box(x, y, 0.212, 1.33, 0.47, 0.42, burgundy)
    box(x, y, 0.408, 1.37, 0.51, 0.072, brass)
    box(x, y, 0.45, 1.29, 0.447, 0.032, iron)
    for j in range(29):
        t = j * 2.4
        a = (x + 0.58 * sin(t), y + 0.13 * cos(t), 0.455)
        b = (a[0] + 0.126 * cos(t), a[1] + 0.128 * sin(t), 0.68 + 0.18 * sin(j * 1.64))
        pipe(a, b, 0.052, sage if j % 2 else leaf, 6, 0.006)
        if j % 3 == 1:
            for k in range(5):
                pipe(
                    b,
                    (
                        b[0] + 0.061 * cos(k * tau / 5),
                        b[1] + 0.061 * sin(k * tau / 5),
                        b[2] + 0.044,
                    ),
                    0.013,
                    red if j % 2 else cotton,
                    6,
                    0.03,
                )


def stop(kind):
    deck(10, 4)
    for d in [-1, 1]:
        rail((4.82 * d, 0.23), (4.82 * d, 3.83))
        rail((4.82 * d, 0.23), (3.25 * d, 0.23))
        pipe((4.67 * d, 3.96, -2.88), (4.67 * d, 0.43, -0.8), 0.14, paint)
        pipe((4.67 * d, 3.96, -2.88), (4.67 * d, 3.96, -0.38), 0.142, iron)
    finish(kind + " landing")
    call(-3.65, 0.78)
    if kind == "steps":
        for i in range(7):
            box(0, 1.557 + i * 0.37, 0.09 * (i + 1), 5.97, 0.366, 0.18 * (i + 1), con)
            box(0, 1.384 + i * 0.37, 0.18 * (i + 1), 5.96, 0.058, 0.027, brass)
        for d in [-1, 1]:
            for i in (0, 3, 6):
                pipe(
                    (2.83 * d, 1.5 + i * 0.37, 0.18 * (i + 1)),
                    (2.83 * d, 1.5 + i * 0.37, 1.18 + i * 0.18),
                    0.049,
                    paint,
                )
            pipe((2.83 * d, 1.13, 1), (2.83 * d, 4.09, 2.44), 0.052, edge)
            planter(3.94 * d, 2.23)
    elif kind == "balcony":
        for d in [-1, 1]:
            planter(d * 3.8, 3.32)
            pipe((4.51 * d, 0.31, 0), (4.51 * d, 3.99, 3.57), 0.071, steel)
            pipe((4.51 * d, 0.31, 0), (4.51 * d, 0.93, 0.601), 0.101, brass)
        bench(0, 3.3)
    else:
        rail((-4.81, 3.86), (4.81, 3.86))
        bench(-2, 3)
        bench(2, 3)
        for x in [-4.48, 4.48]:
            pipe((x, 2, 0), (x, 2, 3.28), 0.084, paint)
            pipe((x, 2, 3.28), (x, 1, 3.28), 0.061, brass)
            box(x, 1.29, 3.18, 0.279, 0.79, 0.113, enamel)
    finish(kind + " furniture")


def kettle():
    # A battered copper kettle, capped spout and two hollow enamel mugs.
    def at(v):
        return Vector(v) + Vector((0, 0, 0.98))

    profile(
        [
            (0, 0.133),
            (0.021, 0.163),
            (0.058, 0.184),
            (0.135, 0.19),
            (0.211, 0.154),
            (0.245, 0.093),
            (0.263, 0.091),
            (0.267, 0.006),
        ],
        brass,
        at,
        48,
    )
    hoop(0.251, 0.1, 0.01, ink, at)
    pipe((0, 0, 1.245), (0, 0, 1.285), 0.039, iron, 20)
    for h, r, m in [
        (0.046, 0.181, iron),
        (0.068, 0.185, edge),
        (0.146, 0.185, edge),
        (0.223, 0.136, brass),
    ]:
        hoop(h, r, 0.004, m, at)
    for d in [-1, 1]:
        pipe((d * 0.161, 0, 1.155), (d * 0.21, 0, 1.155), 0.042, steel, 20)
        pipe((d * 0.202, 0, 1.155), (d * 0.221, 0, 1.155), 0.026, brass, 6)
    wire(
        [
            (0.2 * cos(j * pi / 36), 0, 1.155 + 0.307 * sin(j * pi / 36))
            for j in range(37)
        ],
        0.013,
        steel,
        12,
    )
    pipe((-0.128, 0, 1.439), (0.128, 0, 1.439), 0.034, ink, 32)
    for j in range(-6, 7):
        pipe(
            (0.019 * j - 0.002, 0, 1.439),
            (0.019 * j + 0.002, 0, 1.439),
            0.035,
            iron,
            24,
        )
    # Spout wall turns back into the mouth.
    profile(
        [
            (0, 0.06),
            (0.026, 0.065),
            (0.06, 0.047),
            (0.118, 0.031),
            (0.16, 0.027),
            (0.213, 0.029),
            (0.216, 0.026),
            (0.177, 0.022),
            (0.156, 0.019),
        ],
        brass,
        lambda v: (v[0] - 0.132 - 0.17 * sin(v[2] * 7), v[1] - 0.064, v[2] + 1.067),
        36,
    )
    pipe((-0.302, -0.064, 1.26), (-0.302, -0.064, 1.261), 0.022, ink, 28)
    tea = mat("Strong tea", (0.098, 0.028, 0.006), 0.147)
    pipe((0.334, -0.18, 1.072), (0.334, -0.18, 1.078), 0.052, tea, 32)
    wire(
        [(0.333, -0.181, 1.079), (0.334, -0.241, 1.117), (0.341, -0.246, 1.061)],
        0.0017,
        cotton,
        6,
    )
    box(0.341, -0.247, 1.046, 0.029, 0.004, 0.033, red)
    for x in [-0.439, 0.334]:
        profile(
            [
                (0, 0.054),
                (0.01, 0.059),
                (0.129, 0.059),
                (0.129, 0.052),
                (0.013, 0.052),
                (0.012, 0.001),
            ],
            cotton,
            lambda v, x=x: at((x + v[0], v[1] - 0.18, v[2])),
            24,
        )
        hoop(
            0.129,
            0.056,
            0.005,
            paint,
            lambda v, x=x: at((x + v[0], v[1] - 0.18, v[2])),
            24,
        )
        wire(
            [
                (
                    x + 0.055 + 0.045 * sin(j * pi / 16),
                    -0.18,
                    1.052 + 0.036 * cos(j * pi / 16),
                )
                for j in range(17)
            ],
            0.008,
            cotton,
        )
    save("Tea break")


def rank():
    deck(40, 12)
    rail((-19.6, 11.75), (19.6, 11.75))
    for d in [-1, 1]:
        rail((19.83 * d, 0.36), (19.83 * d, 11.7))
    for x in [-18, -10, -2, 6, 14, 18]:
        pipe((x, 0.49, -0.84), (x, 11.96, -3.14), 0.192, paint, 12)
        pipe((x, 11.96, -3.14), (x, 11.96, -0.44), 0.217, iron, 12)
        for k in range(1, 6):
            pipe((x, 2 * k, -0.69 - 0.2 * (2 * k)), (x, 2 * k, -0.44), 0.094, brass)
    finish("Rank apron")
    for i in range(10):
        x = 4 * i - 18
        for d in [-1, 1]:
            box(x + d * 1.75, 4.76, 0.014, 0.087, 8.58, 0.022, amber)
            for j in range(7):
                box(x + d * 1.75, 0.742 + j * 1.35, 0.028, 0.089, 0.32, 0.014, cream)
        box(x, 9.13, 0.028, 3.58, 0.113, 0.048, amber)
        for d in [-1, 1]:
            box(x + d * 0.96, 9.25, 0.14, 0.65, 0.26, 0.28, iron)
            box(x + d * 0.96, 9.11, 0.148, 0.56, 0.034, 0.068, warm)
        pipe((x, 9.78, 0), (x, 9.78, 1.94), 0.081, paint)
        sign(x, 9.78, 1.74, 1.02, 0.637, f"{i + 1:02}", 0.51)
        finish(f"Bay {i + 1:02}")
    for x in [-4, 4]:
        pipe((x, 10.49, 0), (x, 10.49, 4.81), 0.135, paint, 16)
        for z in [0, 0.45, 2.75, 4.57]:
            pipe((x, 10.49, z), (x, 10.49, z + 0.144), 0.179, brass, 16)
    sign(0, 10.49, 3.95, 9.23, 1.51, "C A B   R A N K", 1.22)
    for j in range(34):
        box(
            (j - 16.5) * 0.27,
            10.302,
            3.07,
            0.269,
            0.143,
            0.272,
            amber if j % 2 else ink,
        )
    for x in [-12, -7, 7, 12]:
        bench(x, 10.94)
    box(0, 10.93, 0.49, 3.43, 1.01, 0.92, paint)
    box(0, 10.93, 0.957, 3.57, 1.11, 0.046, wood)
    for x in [-1.07, 0, 1.07]:
        box(x, 10.406, 0.51, 1, 0.04, 0.816, brass)
        box(x, 10.38, 0.51, 0.95, 0.027, 0.77, iron)
        box(x, 10.343, 0.72, 0.32, 0.062, 0.057, edge)
    finish("Drivers counter")
    kettle()
    place("Tea break", -0.34, 10.81)


def track(broken=False):
    for d in [-1, 1]:
        y = d * 0.38
        box(0, y, 0.062, 20, 0.36, 0.124, steel)
        box(0, y, 0.27, 20, 0.12, 0.33, iron)
        box(0, d * 0.51, 0.425, 20, 0.381, 0.14, brass)
        truss(-10, 10, d * 0.45, 0.51, 10, 0.84)
        box(0, d * 0.49, 1.36, 20, 0.31, 0.16, paint)
        for j in range(5):
            box(
                -8 + j * 4,
                d * 0.731,
                0.431,
                3.22,
                0.079,
                0.084,
                warm if not broken else ink,
            )
    for x in range(-9, 11, 2):
        box(x, 0, 0.57, 0.18, 1.39, 0.24, iron)
        box(x, 0, 1.41, 0.16, 1.28, 0.13, brass)
    if broken:
        for d in [-1, 1]:
            y = d * 0.38
            # Twist the web and the two lips together, then tear the end unevenly.
            outline = [
                (-0.18, 0),
                (0.18, 0),
                (0.18, 0.124),
                (0.06, 0.124),
                (0.06, 0.36),
                (0.18, 0.36),
                (0.18, 0.47),
                (-0.18, 0.47),
                (-0.18, 0.36),
                (-0.06, 0.36),
                (-0.06, 0.124),
                (-0.18, 0.124),
            ]
            verts = []
            n = len(outline)
            for j in range(25):
                t = j / 24
                angle = d * t * t * 0.97
                for k, (u, h) in enumerate(outline):
                    rip = (0.16 * sin(8 * k + d) + 0.09 * cos(3 * k)) if j == 24 else 0
                    verts.append(
                        (
                            10 + t * (2.57 - 0.61 * d) + rip,
                            y + d * t * t * 0.64 + u * cos(angle) - h * sin(angle),
                            -0.91 * t * t * (1 - 0.34 * d)
                            + u * sin(angle)
                            + h * cos(angle),
                        )
                    )
            mesh(
                verts,
                [
                    (
                        i * n + k,
                        i * n + (k + 1) % n,
                        (i + 1) * n + (k + 1) % n,
                        (i + 1) * n + k,
                    )
                    for i in range(24)
                    for k in range(n)
                ],
                steel,
            )
            for i in range(2):
                pipe(
                    (10, y, 0.56),
                    (10.7 + 0.49 * i, y + 0.13 * d, 0.23 - 0.54 * i),
                    0.048,
                    iron,
                )
            for i in range(6):
                pipe(
                    (9.14 + i * 0.132, y, 0.112),
                    (9.14 + i * 0.132, y, 0.19),
                    0.048,
                    brass,
                    6,
                )
            wire(
                [
                    (9.87, y, 1.34),
                    (10.93, y, 1.52),
                    (11.71, d * 0.61, 1.44),
                    (12.17, d * 0.96, 1.89),
                ],
                0.138,
                paint,
            )
            for i in range(4):
                path = []
                for j in range(17):
                    t = j / 16
                    path.append(
                        (
                            9.85 + (1.38 + i * 0.34) * sin(t * 1.53),
                            y + d * (0.08 * i + 0.22 * sin(t * 6 + i)),
                            0.59 - (1.54 + i * 0.61 + 0.43 * d) * t * t,
                        )
                    )
                wire(path, 0.032, ink if i % 2 else brass)
                x0, y0, z0 = path[-1]
                for k in [-1, 0, 1]:
                    pipe(
                        path[-1],
                        (x0 + 0.053 * k, y0 + 0.028 * i, z0 - 0.19 + 0.042 * k),
                        0.011,
                        edge,
                        6,
                    )
            pipe((10.33, y, 0.59), (10.33, y, 1.39), 0.065, iron)
        sign(8.08, -0.79, 0.99, 2.26, 0.862, "LINE 9", 0.573, enamel)
        for x in [7.31, 8.85]:
            box(x, -0.579, 0.99, 0.086, 0.418, 0.841, iron)
        box(9, 0, 1.79, 0.19, 1.38, 0.96, burgundy)
        for j in range(7):
            box(9.11, (j - 3) * 0.167, 1.79, 0.044, 0.078, 0.78, amber, -0.49)
        pipe((9, 0, 2.23), (9, 0, 2.53), 0.139, lamp, 16)
    finish("Line 9 fracture" if broken else "Running rail")


def posts():
    # One-sided cantilever, datum directly beneath the running surface.
    for x in [-8, 8]:
        pipe((x, -2.39, -4.6), (x, -2.39, 2.21), 0.153, paint, 16)
        for h in [-4.24, -3.57, -0.24, 1.5, 2]:
            pipe((x, -2.39, h), (x, -2.39, h + 0.151), 0.211, brass, 16)
        box(x, -1.11, 1.699, 0.47, 3.26, 0.449, paint)
        pipe((x, -2.39, -0.41), (x, -0.79, 1.68), 0.094, steel)
        box(x, 0, 1.53, 0.69, 1.47, 0.129, edge)
        pipe((x, -2.39, 2.21), (x, -2.39, 2.46), 0.106, lamp, 16)
    finish("Cantilever pair")


def shelter():
    for x in [-6, -3, 0, 3, 6]:
        for d in [-1, 1]:
            y = d * 1.24
            pipe((x, y, 0), (x, y, 3.32), 0.071, paint, 16)
            for z in [0, 0.253, 2.3, 3.14]:
                pipe((x, y, z), (x, y, z + 0.119), 0.104, brass, 16)
            pipe((x, y, 2.39), (x, d * 0.54, 3.42), 0.063, paint)
            pipe((x, y, 2.79), (x, d * 1.83, 3.04), 0.054, iron)
        wire(
            [(x, j * 0.18, 3.64 - 0.16 * (j * 0.18) ** 2) for j in range(-10, 11)],
            0.079,
            brass,
        )
    for d in [-1, 1]:
        box(0, d * 1.86, 3.06, 12.75, 0.154, 0.22, paint)
        pipe((-6.37, d * 1.86, 2.96), (6.37, d * 1.86, 2.96), 0.047, edge)
        for x in [-4.5, -1.5, 1.5, 4.5]:
            box(x, d * 1.14, 3.204, 2.1, 0.15, 0.067, cream)
    for i in range(28):
        y = (i - 13.5) * 0.133
        box(
            0,
            y,
            3.733 - 0.16 * y * y,
            12.69,
            0.149 * (1 + 0.048 * y * y),
            0.069,
            paint if i % 4 else brass,
            -0.31 * y,
        )
    for x in [-4.5, 4.5]:
        bench(x, 0.053)
    finish("Barrel roof and seats")


def platform():
    deck(20, 7)
    for d in [-1, 1]:
        rail((9.72 * d, 0.23), (9.72 * d, 6.79))
        rail((9.72 * d, 0.23), (4.53 * d, 0.23))
        for y in (0.7, 6.25):
            pipe((9.39 * d, y, -1), (9.39 * d, y, 7), 0.064, iron)
            pipe((9.39 * d, y, 0.1), (9.39 * d, y, 1.09), 0.128, brass)
    box(0, 6.63, 0.009, 19.82, 0.19, 0.018, amber)
    for i in range(40):
        box(i * 0.49 - 9.55, 6.38, 0.017, 0.33, 0.067, 0.032, cotton)
    finish("Transfer deck")


def west():
    call(-5.19, 0.72)
    for x in [-2.63, 2.63]:
        pipe((x, 1.72, 2.92), (x, 1.72, 3.25), 0.045, brass)
    sign(0, 1.72, 2.612, 6.24, 0.695, "W E S T   P L A T F O R M", 0.467)
    sign(0, -0.184, -0.556, 7.26, 0.66, "T R A M W A Y   C R O S S", 0.507, enamel)
    for x in [-7.72, 7.72]:
        box(x, 2.87, 1.21, 1.55, 0.83, 2.422, burgundy)
        box(x, 2.431, 1.22, 1.386, 0.089, 2.27, brass)
        box(x, 2.368, 1.21, 1.29, 0.054, 2.18, paint)
        sign(x, 2.26, 2.1, 1.36, 0.356, "TICKETS", 0.209)
        box(x, 2.313, 1.526, 1, 0.09, 0.559, ink)
        lettering("SINGLE   RETURN", x, 2.247, 1.53, 0.102, cream)
        for k in range(4):
            pipe(
                (x - 0.369 + k * 0.248, 2.23, 1.056),
                (x - 0.369 + k * 0.248, 2.35, 1.056),
                0.063,
                amber if k == 3 else steel,
                16,
            )
        box(x, 2.294, 0.711, 1, 0.118, 0.188, iron)
        box(x, 2.234, 0.71, 0.721, 0.021, 0.068, ink)
        planter(x, 1.36)
    # Posted destinations are scenic lettering. Leave live departures to the game.
    sign(0, 4.47, 1.44, 4.26, 1.57, "", 0.1)
    for i, (route, destination) in enumerate(
        [("02", "NOODLE HEIGHTS"), ("05", "TANGLE MARKET"), ("06", "TRAMWAY CROSS")]
    ):
        z = 1.871 - i * 0.434
        lettering(route, -1.66, 4.302, z, 0.302, cream)
        lettering(destination, 0.21, 4.302, z, 0.263, warm)
        box(0, 4.309, z - 0.215, 3.97, 0.031, 0.016, brass)
    for x in [-1.78, 1.78]:
        pipe((x, 4.51, 0), (x, 4.51, 3.46), 0.053, iron)
    pipe((8.82, 0.56, 0), (8.82, 0.56, 5.13), 0.082, paint, 16)
    pipe((8.82, 0.56, 4.92), (8.82, -0.19, 4.92), 0.069, brass)
    box(8.82, -0.16, 4.76, 0.38, 0.59, 0.289, iron)
    pipe((8.82, -0.451, 4.76), (8.82, -0.543, 4.76), 0.117, steel, 24)
    pipe((8.82, -0.542, 4.76), (8.82, -0.553, 4.76), 0.074, lamp, 24)
    finish("West platform fittings")
    for x, y, w, h, m in [
        (-3.94, 2.66, 0.69, 0.49, burgundy),
        (-4.57, 2.75, 0.4, 0.73, wood),
        (5.19, 2.82, 0.54, 0.62, paint),
    ]:
        box(x, y, h / 2, w, 0.317, h, m)
        for d in [-1, 1]:
            box(x + d * w * 0.32, y, h / 2, 0.038, 0.336, h + 0.01, brass)
            box(x, y, h / 2 + d * (h / 2 - 0.048), w + 0.013, 0.329, 0.036, iron)
            pipe((x + d * 0.091, y, h), (x + d * 0.091, y, h + 0.073), 0.016, brass)
        pipe((x - 0.108, y, h + 0.073), (x + 0.108, y, h + 0.073), 0.022, ink)
        box(x - 0.046, y - 0.173, h * 0.63, 0.089, 0.018, 0.127, cotton, 0.0)
    finish("Left luggage")


def build(name):
    if name in ["steps", "platform", "balcony"]:
        stop(name)
    elif name == "cab_rank":
        rank()
    else:
        pieces = {
            "tram_platform": platform,
            "shelter": shelter,
            "overhead": track,
            "posts": posts,
            "broken_end": lambda: track(True),
        }
        if name == "west":
            for part, x, y, z in [
                ("tram_platform", 0, 0, 0),
                ("shelter", 0, 3.52, 0),
                ("overhead", 0, 8.79, 3.54),
                ("posts", 0, 8.79, 3.54),
            ]:
                before = set(sc.objects)
                pieces[part]()
                for obj in set(sc.objects) - before:
                    obj.location += Vector((x, y, z))
            west()
        else:
            pieces[name]()
    export(name, list(sc.objects), HERE)
    bpy.ops.wm.save_as_mainfile(filepath=str(HERE / (name + ".blend")), compress=True)


build(sys.argv[-1])
