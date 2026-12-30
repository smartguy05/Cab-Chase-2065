"""Shortcut modules. Metres, Z up, front towards -Y."""

import sys
from math import cos, pi, sin, tau
from pathlib import Path
from random import Random

import bpy
from mathutils import Vector

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE.parent / "landmarks"), str(HERE.parent)]
from big_scale import brass, edge, paint
from build import finish, hoop, profile
from cross import basalt, lettering
from frontage import (
    box,
    brick,
    cool,
    cotton,
    cream,
    export,
    glass,
    gold,
    ink,
    iron,
    lamp,
    leaf,
    mat,
    mesh,
    pipe,
    place,
    save,
    sc,
    steel,
    warm,
    wire,
    wood,
)

ochre = mat("Safety ochre", (0.91, 0.38, 0.032), 0.47, 0, 0.2)
mint = mat("Clear", (0.092, 0.92, 0.69), 0.32, 3)
stop = mat("Hold", (1, 0.029, 0.009), 0.39, 4)
amber = mat("Lane amber", (1, 0.424, 0.024), 0.4, 4)


def plaque(x, y, z, w, h, label, size, m=cream):
    box(x, y, z, w, 0.216, h, brass)
    box(x, y - 0.099, z, w - 0.078, 0.084, h - 0.088, ink)
    if label:
        lettering(label, x, y - 0.158, z, size, m)
    for d in (-1, 1):
        for s in (-1, 1):
            pipe(
                (x + d * (w / 2 - 0.088), y - 0.132, z + s * (h / 2 - 0.092)),
                (x + d * (w / 2 - 0.088), y - 0.169, z + s * (h / 2 - 0.092)),
                0.029,
                edge,
                6,
            )


def hazard(x, y, z, w, h):
    box(x, y, z, w, 0.075, h, iron)
    n = max(int(w / h), 1)
    for i in range(n):
        box(
            x + (i - (n - 1) / 2) * w / n,
            y - 0.043,
            z,
            0.46 * w / n,
            0.025,
            0.94 * h,
            ochre,
            -0.47,
            "Y",
        )


rng = Random(2165)


def disc(x, y, z, r, depth, m, n=24):
    pipe((x, y, z), (x, y - depth, z), r, m, n)


def motor(x, y, z, r):
    for k, (ratio, m) in enumerate(
        [
            (1, iron),
            (0.91, brass),
            (0.81, paint),
            (0.64, ink),
            (0.55, steel),
            (0.35, iron),
        ]
    ):
        disc(x, y - k * 0.047, z, r * ratio, 0.055, m)
    for i in range(10):
        a = i * tau / 10
        disc(
            x + 0.725 * r * cos(a),
            y - 0.14,
            z + 0.725 * r * sin(a),
            0.052 * r,
            0.047,
            edge,
            6,
        )


def duct():
    # The same ribbed liner faces in on all four sides.
    box(0, 5, -2.88, 5.76, 10, 0.28, iron)
    for j in range(5):
        y = 1 + 2 * j
        for d in [-1, 1]:
            box(1.22 * d, y, -2.72, 2.37, 1.93, 0.18, paint if j % 3 else basalt)
            for k in range(3):
                box(d * (0.49 + k * 0.28), y, -2.62, 0.075, 1.62, 0.06, steel)
            box(d * 1.91, y, -2.61, 0.24, 1.81, 0.17, iron)
            box(d * 1.91, y, -2.52, 0.105, 1.34, 0.032, amber if j % 2 else cream)
            for s in [-1, 1]:
                pipe(
                    (d * 1.56, y + s * 0.79, -2.64),
                    (d * 1.56, y + s * 0.79, -2.595),
                    0.043,
                    brass,
                    6,
                )
        box(0, y - 0.91, -2.61, 5, 0.18, 0.21, iron)
        box(0, y - 0.91, -2.516, 3.42, 0.12, 0.031, brass)
    save("Chute liner")
    for i in range(4):
        place("Chute liner").rotation_euler.y = i * pi / 2


def rim():
    for d in [-1, 1]:
        x = d * 3.07
        box(x, 0.24, 0, 1.14, 1.44, 7.25, paint)
        box(0, 0.24, x, 5, 1.44, 1.14, iron)
        for s in [-1, 1]:
            box(d * 2.61, -0.54, s * 1.23, 0.2, 0.17, 2.41, edge)
            box(d * 1.23, -0.54, s * 2.61, 2.41, 0.17, 0.2, edge)
            motor(x, -0.52, s * 3.04, 0.467)
            for j in range(4):
                box(x, -0.52, s * (1.17 + j * 0.32), 0.7, 0.18, 0.14, iron, -0.28)
        hazard(0, -0.52, d * 3.39, 4.94, 0.35)
        for j in range(3):
            box(d * 3.09, -0.56, (j - 1) * 0.52, 0.62, 0.22, 0.355, ink)
            box(d * 3.09, -0.69, (j - 1) * 0.52, 0.48, 0.07, 0.198, mint)
    plaque(0, -0.55, 2.967, 4.76, 0.542, "REFUSE   /   ONE WAY", 0.34)
    plaque(0, -0.55, -2.963, 4.76, 0.54, "05   OPEN     •     03   SHUT", 0.314)
    finish("Intake")


def press():
    for d in [-1, 1]:
        box(d * 5.78, 1.02, 0, 6.54, 0.36, 6.61, iron)
        for j in range(12):
            box(
                d * (2.79 + j * 0.537),
                0.799,
                0,
                0.485,
                0.097,
                5.08,
                basalt if j % 3 else paint,
            )
        for x in [6.2, 8.7]:
            box(d * x, 0.68, 0, 0.43, 0.74, 6.55, iron)
            for s in [-1, 1]:
                motor(d * x, 0.27, s * 2.91, 0.26)
        for s in [-1, 1]:
            box(d * 7.65, 0.53, s * 2.91, 2.84, 0.52, 0.65, paint)
            hazard(d * 7.53, 0.23, s * 2.91, 1.92, 0.25)
    for d in [-1, 1]:
        for s in [-1, 1]:
            z = s * 2.91
            box(d * 3.12, 0.5, z, 6.24, 1.34, 0.82, paint)
            hazard(d * 2.79, -0.205, z, 5.49, 0.398)
            motor(d * 5.83, -0.28, s * 2.91, 0.37)
            pipe((d * 0.1, -0.186, s * 2.63), (d * 5.43, -0.186, s * 2.63), 0.041, stop)
            pipe(
                (d * 5.46, 0.51, s * 1.44), (d * 8.88, 0.51, s * 1.44), 0.43, paint, 20
            )
            for u in (5.55, 6.21, 8.68):
                pipe(
                    (d * u, 0.51, s * 1.44),
                    (d * (u + 0.18), 0.51, s * 1.44),
                    0.52,
                    brass,
                    20,
                )
            box(d * 5.83, 0.5, s * 2.2, 0.72, 1.42, 0.68, iron)
    finish("Ram guides")
    for d in [-1, 1]:
        box(d * 1.41, 0.51, 0, 2.16, 0.94, 4.93, iron)
        for j in range(10):
            z = (j - 4.5) * 0.49
            # Each tooth nests in the opposite plate's gap.
            x = d * (0.37 if (j % 2) == (d > 0) else 0.955)
            box(x, 0.5, z, 1.32, 0.82, 0.48, steel)
            box(x, 0.06, z, 1.22, 0.09, 0.414, brass)
            box(d * 1.71, -0.005, z, 1.51, 0.22, 0.448, paint)
            for u in (1.18, 2.22):
                disc(d * u, -0.125, z, 0.074, 0.046, edge, 6)
        box(d * 0.884, -0.114, 0, 0.142, 0.06, 4.83, stop)
        for s in [-1, 1]:
            pipe((d * 2.45, 0.51, s * 1.44), (d * 5.9, 0.51, s * 1.44), 0.256, edge, 20)
            motor(d * 1.67, -0.145, s * 1.44, 0.4)
        ob = finish("Jaw L" if d < 0 else "Jaw R")
        ob.location.x = d * 2.86
        ob["closed_x"] = 0.0
        ob["open_x"] = ob.location.x


def slot_walls(w, cat):
    for d in [-1, 1]:
        x = d * w / 2
        box(x + d * 1.13, 4, 0, 1.12, 8, 10, basalt)
        for j in range(4):
            y = 1 + 2 * j
            for k in range(5):
                z = (k - 2) * 2
                box(x + d * 0.53, y, z, 0.28, 1.96, 1.95, paint if cat else iron)
                if k in [0, 4]:
                    box(x + d * 0.37, y, z, 0.15, 1.65, 1.41, ink)
                    for t in range(8):
                        box(
                            x + d * 0.262,
                            y,
                            z + (t - 3.5) * 0.16,
                            0.14,
                            1.55,
                            0.08,
                            steel,
                            0.37,
                            "Y",
                        )
                else:
                    for a in [-1, 1]:
                        for b in [-1, 1]:
                            pipe(
                                (x + d * 0.41, y + 0.81 * a, z + 0.77 * b),
                                (x + d * 0.34, y + 0.81 * a, z + 0.77 * b),
                                0.053,
                                brass,
                                6,
                            )
            for a in [-1, 1]:
                u = x + 0.207 * d
                pipe((u, y - 0.98, a * 2.7), (u, y + 0.98, a * 2.7), 0.166, brass, 16)
                for b in [-1, 1]:
                    pipe(
                        (u, y + b * 0.81, a * 2.7),
                        (u, y + b * 0.989, a * 2.7),
                        0.203,
                        iron,
                        16,
                    )
                box(x + d * 0.17, y, a * 1.94, 0.34, 1.99, 0.26, steel)
                box(
                    x + d * 0.21, y, a * 1.58, 0.32, 1.63, 0.133, amber if cat else mint
                )
                for t in range(5):
                    box(
                        x + d * 0.371,
                        y + rng.uniform(-0.31, 0.31),
                        a * rng.uniform(0.1, 1.31),
                        0.043,
                        rng.uniform(0.21, 1.23),
                        rng.uniform(0.008, 0.033),
                        edge,
                    )
            box(x + d * 0.156, y - 0.92, 0, 0.312, 0.135, 3.72, iron)
        finish("Left liner" if d < 0 else "Right liner")
        box(x + 0.832 * d, -0.099, 0, 1.66, 0.31, 10, paint if cat else basalt)
        for j in range(10):
            z = j - 4.5
            box(x + 0.123 * d, -0.326, z, 0.233, 0.19, 0.971, brass)
            box(x + 0.514 * d, -0.316, z, 0.439, 0.18, 0.924, ink)
            box(x + 0.518 * d, -0.415, z, 0.139, 0.06, 0.781, cream)
            if j in (0, 3, 6, 9):
                motor(x + 1.216 * d, -0.271, z, 0.35)
            else:
                for k in range(4):
                    box(
                        x + 1.21 * d,
                        -0.31,
                        z + (k - 1.5) * 0.204,
                        0.65,
                        0.19,
                        0.108,
                        steel,
                        0.29,
                    )
    box(0, -0.46, 3.48, w + 0.91, 0.28, 1.4, iron)
    plaque(0, -0.67, 3.65, w + 0.77, 0.94, "CAT DOOR" if cat else "SLOT", 0.37)
    hazard(0, -0.65, 3, w + 0.72, 0.258)
    for d in [-1, 1]:
        plaque(d * (w / 2 + 1.14), -0.508, 0, 1.01, 0.51, f"{w:g} m", 0.274)
    finish("Gauge")


def cat():
    slot_walls(1.8, True)


def slot():
    slot_walls(2.2, False)


def portal(w, signal, title, skin):

    for d in [-1, 1]:
        x = d * (w / 2 + 0.6)
        box(x, 2, 0, 1.2, 4, 11.98, skin)
        box(0, 2, d * 5.5, w, 4, 1, skin)
        for j in range(5):
            z = j * 2 - 4
            box(x, -0.045, z, 0.96, 0.24, 1.93, iron)
            for i in range(6):
                box(x, -0.193, z + (i - 2.5) * 0.28, 0.742, 0.182, 0.153, steel, -0.35)
            for t in range(4):
                box(d * (w / 2 + 0.035), 0.5 + t, z, 0.064, 0.93, 1.91, paint)
        for s in [-1, 1]:
            motor(x, -0.11, s * 5.47, 0.455)
            box(0, -0.052, s * 5.503, w - 0.08, 0.2, 0.855, iron)
            pipe(
                (d * (w / 2 + 0.101), -0.18, s * 0.05),
                (d * (w / 2 + 0.101), -0.18, s * 4.91),
                0.091,
                brass,
                12,
            )
            for j in range(4):
                box(d * (w / 2 - 0.133), j + 0.5, s * 4.94, 0.25, 0.83, 0.1, cream)
    plaque(0, -0.187, 5.555, w - 0.25, 0.745, title, 0.51)
    hazard(0, -0.19, -5.53, w - 0.11, 0.44)
    finish("Portal")
    # Two suspension rods and a hooded Fresnel signal.
    for d in [-1, 1]:
        pipe((d * 0.426, -0.709, 4.47), (d * 0.426, -0.709, 5.08), 0.055, steel)
        pipe((d * 0.426, -0.709, 5.08), (d * 0.426, 0.13, 5.08), 0.063, brass)
    z = 4.04
    disc(0, -0.38, z, 0.827, 0.478, iron, 48)
    disc(0, -0.853, z, 0.731, 0.16, brass, 48)
    disc(0, -1, z, 0.644, 0.082, ink, 48)
    for j in range(7):
        disc(0, -1.075 - j * 0.025, z, 0.585 - j * 0.082, 0.037, signal, 48)
    for j in range(12):
        disc(
            0.687 * cos(tau * j / 12),
            -1.018,
            z + 0.687 * sin(tau * j / 12),
            0.037,
            0.036,
            edge,
            6,
        )
    finish("Signal")


def fish():
    portal(7, mat("Ice blue", (0.001, 0.078, 1), 0.29, 2.8), "FISH   /   MARKET", paint)


def boiler():
    portal(7, mat("Go", (0.024, 0.91, 0.17), 0.25, 4), "BOILER   /   WORKS", basalt)


def shutter():
    box(0, 0.35, 0, 7, 0.46, 10, iron)
    for j in range(25):
        box(0, 0.09, (j - 12) * 0.397, 6.88, 0.24, 0.368, paint)
        box(0, -0.045, (j - 12) * 0.397, 6.88, 0.092, 0.059, steel)
    for d in [-1, 1]:
        box(d * 2.39, -0.13, 0, 0.19, 0.234, 9.98, iron)
    hazard(0, -0.219, 1, 6.8, 0.38)
    hazard(0, -0.219, -1, 6.8, 0.38)
    plaque(0, -0.32, 0, 4.52, 1.29, "END", 0.93, stop)
    finish("Blind end")


indigo = mat("Indigo", (0.041, 0.112, 0.21))
linen = mat("Washed white", (0.862, 0.817, 0.681))
coral = mat("Rose", (0.709, 0.104, 0.073))
sea = mat("Summer", (0.083, 0.465, 0.496))


def grid(n, h, point, colour):
    v = [point(i / n, j / h) for i in range(n + 1) for j in range(h + 1)]
    for i in range(n):
        for j in range(h):
            p = i * (h + 1) + j
            mesh(
                [v[k] for k in (p, p + h + 1, p + h + 2, p + 1)],
                [(0, 1, 2, 3)],
                colour(i, j),
            )


def cord(z):
    def height(x):
        return z + 0.053 * x * x

    wire([(x / 10, 0, height(x / 10)) for x in range(-34, 35)], 0.019, wood)
    for d in [-1, 1]:
        pipe((d * 3.13, 0, height(3.4)), (d * 3.99, 0, height(3.4)), 0.072, brass)
        box(d * 3.58, 0, height(3.4), 0.11, 0.33, 0.37, iron)
    return height


def washing():
    height = cord(0)
    finish("Laundry cord")
    for i, (x, w, h, m) in enumerate(
        [
            (-2.54, 0.73, 0.91, coral),
            (-1.34, 1.51, 2.02, linen),
            (0.12, 1.03, 1.16, sea),
            (1.64, 1.78, 2.32, cotton),
            (2.83, 0.46, 0.72, indigo),
        ]
    ):
        shirt = i in (0, 2)
        phase = rng.random() * tau

        def fabric(u, t, shirt=shirt, x=x, w=w, h=h, phase=phase):
            spread = 1 if not shirt or t < 0.32 else 0.62
            X = x + (u - 0.5) * w * spread
            crease = sin(21 * u + phase + 1.4 * t) + 0.37 * sin(37 * u - 3 * t)
            Y = (
                (0.018 + 0.043 * sin(t * 2.4)) * crease
                + t * t * (0.19 + 0.118 * sin(u * 5 + phase))
                + 0.077 * sin(t * 5)
            )
            Z = (
                height(X)
                - t * h
                - 0.045 * t * sin(u * 9 + phase)
                - 0.044 * sin(pi * u) * (1 - t)
            )
            if shirt:
                Z -= 0.088 * max(0, 1 - abs(u - 0.5) * 6) * (1 - t)
            return X, Y, Z

        def colour(a, b, shirt=shirt, m=m, i=i):
            if shirt:
                return linen if b in (9, 10) else m
            return (indigo if i == 1 else coral) if b in (25, 27) else m

        grid(36, 30, fabric, colour)
        for u in [0.06, 0.94]:
            X, Y, Z = fabric(u, 0)
            box(X, Y, Z + 0.023, 0.042, 0.057, 0.162, wood, 0.16, "Y")
            box(X, Y, Z + 0.029, 0.052, 0.064, 0.024, brass)
        wire([fabric(j / 36, 1) for j in range(37)], 0.009, m, 5)
        finish("Laundry " + str(i + 1))


def balcony():
    # A length of the canyon behind the soft obstacles.
    for d in [-1, 1]:
        box(4.19 * d, 3, 0, 0.39, 6, 10, basalt)
        for k in [-1, 0, 1]:
            z = k * 3.3
            box(d * 3.83, 3, z - 1.47, 0.99, 6, 0.25, paint)
            for j in [0, 1, 2]:
                y = 1 + j * 2
                box(d * 3.977, y, z, 0.11, 1.86, 2.83, brick if j == 1 else paint)
                box(d * 3.898, y, z + 0.21, 0.12, 1.62, 1.91, iron)
                for a in [-1, 1]:
                    for b in [-1, 1]:
                        box(
                            d * 3.822,
                            y + a * 0.374,
                            z + 0.21 + b * 0.446,
                            0.042,
                            0.68,
                            0.824,
                            rng.choice([warm, cool, glass, glass]),
                        )
                box(d * 3.62, y, z - 0.764, 0.69, 1.82, 0.103, wood)
                for a in [-1, 1]:
                    pipe(
                        (d * 3.352, y + a * 0.91, z - 1.48),
                        (d * 3.352, y + a * 0.91, z - 0.43),
                        0.042,
                        steel,
                    )
            for t in range(3):
                pipe(
                    (d * 3.352, 0, z - 0.43 - t * 0.284),
                    (d * 3.352, 6, z - 0.43 - t * 0.284),
                    0.044 if not t else 0.018,
                    brass,
                )
        for j in [0, 1]:
            y = 0.238 + j * 0.338
            pipe(
                (d * 3.172, y, -5),
                (d * 3.172, y, 5),
                0.094 if j else 0.151,
                brass if j else iron,
                16,
            )
            for t in range(6):
                z = t * 1.8 - 4.67
                pipe((d * 3.172, y, z), (d * 3.172, y, z + 0.115), 0.165, steel, 16)
                box(d * 3.52, y, z, 0.714, 0.125, 0.099, iron)
        finish("Flats L" if d < 0 else "Flats R")


def market():
    for d in [-1, 1]:
        m = coral if d < 0 else sea

        def cover(u, t, d=d):
            return (
                d * (3.62 - 2.56 * t),
                u * 5.4,
                1.91
                - 0.811 * t
                - 0.243 * sin(pi * t)
                - 0.13 * sin(pi * u)
                + 0.034 * sin(u * tau * 9),
            )

        grid(72, 16, cover, lambda i, j, m=m: m if (i // 4) % 2 == 0 else linen)

        def pelmet(u, t, cover=cover):
            x, y, z = cover(u, 1)
            return (
                x + 0.062 * t * sin(36 * pi * u),
                y,
                z - t * (0.216 + 0.12 * abs(sin(18 * pi * u))),
            )

        grid(144, 5, pelmet, lambda i, j, m=m: m if (i // 8) % 2 == 0 else linen)
        wire([pelmet(j / 144, 1) for j in range(145)], 0.013, gold, 5)
        for y in [0, 5.4]:
            pipe((d * 3.94, y, 1.91), (d * 1.06, y, 1.1), 0.029, wood)
            pipe((d * 3.92, y, 2.44), (d * 1.06, y, 1.1), 0.018, wood)
        wire([cover(j / 36, 1) for j in range(37)], 0.038, brass)
        finish("Canvas L" if d < 0 else "Canvas R")


def festoon():
    height = cord(0)
    for j in range(-4, 5):
        x = j * 0.675
        z = height(x)
        pipe((x, 0, z), (x, 0, z - 0.23), 0.021, iron)
        pipe((x, 0, z - 0.165), (x, 0, z - 0.254), 0.084, brass)
        profile(
            [(-0.46, 0.055), (-0.428, 0.119), (-0.322, 0.147), (-0.247, 0.073)],
            lamp if j % 3 else cream,
            lambda v, x=x, z=z: Vector(v) + Vector((x, 0, z)),
            16,
        )
        for k in [0, 1, 2]:
            hoop(
                z - 0.289 - 0.054 * k,
                [0.122, 0.15, 0.134][k],
                0.009,
                wood,
                lambda v, x=x: Vector(v) + Vector((x, 0, 0)),
                16,
            )
    finish("Festival")


def smiles():
    # One thirty-storey display. The dead branch adds a physical wall behind the light.
    white = mat("Porcelain", (0.63, 0.88, 1), 0.31, 1.7)
    lip = mat("Lipstick", (0.94, 0.039, 0.066), 0.37, 0.87)

    def outline(u):
        return 0.991 * (2 * u - 1) ** 2

    box(0, 2, 0, 140, 3, 105, basalt)
    for j in range(21):
        box(0, 0.47, (j - 10) * 5, 139, 0.4, 4.91, glass)
    finish("Backing")
    for d in [-1, 1]:
        pipe((69 * d, 0, -52), (69 * d, 0, 52), 0.67, brass, 12)
        for j in range(10):
            box(d * 66.8, 0, (j - 4.5) * 10, 1, 1, 8, sea)
    for x in range(-60, 61, 10):
        pipe((x, 0, -51), (x, 0, 51), 0.147, steel)
    finish("Display rails")
    lettering("P E A R L", 0, -0.47, 37, 14, white)
    lettering("EVERY   MORNING", 0, -0.47, -41, 6, cream)

    def mouth(u, t):
        q = outline(u)
        return ((u - 0.5) * 118, -0.5, 15 * q + (t * 2 - 1) * (1 - q) * 21.5)

    grid(80, 4, mouth, lambda i, j: ink)
    for d in [-1, 1]:

        def curve(u, t, d=d):
            q = outline(u)
            return (
                (u - 0.5) * 122,
                -1.32 - 1.61 * sin(pi * t),
                15 * q + d * (1 - q) * (16 + 12 * t) - 2 * t * sin(pi * u),
            )

        grid(80, 12, curve, lambda i, j: lip)
        wire([curve(i / 80, 0.66) for i in range(81)], 0.29, coral, 8)
    finish("Smile")
    for j in range(12):
        if j == 7:
            finish("Left enamel")

        def tooth(u, t, j=j):
            a = (j + 0.036 + 0.928 * u) / 12
            q = outline(a)
            return (
                (a - 0.5) * 116,
                -1.17 - 0.64 * sin(pi * u) * sin(pi * t),
                15 * q + (1 - q) * (18 * t - 3 + 0.86 * (2 * u - 1) ** 6),
            )

        grid(10, 8, tooth, lambda i, k: white)
        if j == 7:
            finish("Replaceable tooth")
    finish("Enamel")
    # A separate overlay leaves the other two adverts identical.
    for p in sc.objects:
        if p.name == "Replaceable tooth":
            cap = p.copy()
            cap.name = "Gold cap"
            cap.data = p.data.copy()
            cap.data.materials[0] = mat(
                "Gold crown", (1, 0.426, 0.012), 0.22, 0.58, 0.63
            )
            cap.location.y = -0.16
            sc.collection.objects.link(cap)


def maze():
    # Lathed planter with a clipped cone and individual sprigs around its outline.
    profile(
        [
            (0, 0.04),
            (0, 0.644),
            (0.11, 0.684),
            (0.18, 0.58),
            (0.86, 0.78),
            (0.965, 0.886),
            (1.09, 0.89),
            (1.09, 0.72),
            (0.94, 0.71),
            (0.94, 0.02),
        ],
        paint,
        n=40,
    )
    for z, r in [(0.14, 0.65), (0.88, 0.81), (1.07, 0.88)]:
        hoop(z, r, 0.042, brass, n=40)
    pipe((0, 0, 0.94), (0, 0, 2), 0.131, wood, 12)
    plaque(0, -0.776, 0.612, 0.62, 0.329, "CT", 0.245, edge)
    finish("Urn")
    dark = mat("Yew", (0.021, 0.103, 0.043))
    mid = mat("New growth", (0.068, 0.214, 0.055))
    pipe((0, 0, 1.44), (0, 0, 4.76), 1.018, dark, 36, 0.063)
    for j in range(3200):
        a = rng.uniform(0, tau)
        t = 1 - rng.random() ** 0.5
        s = Vector((cos(a), sin(a), 0))
        c = s * (1.01 - 0.956 * t) + Vector((0, 0, 1.47 + t * 3.3))
        v = Vector((-sin(a), cos(a), rng.uniform(-0.58, 0.58))) * rng.uniform(
            0.042, 0.096
        )
        tip = (
            c
            + s * rng.uniform(0.027, 0.092)
            + Vector((0, 0, rng.uniform(0.069, 0.202)))
        )
        mesh(
            [c - v, c + v, tip, c + s * 0.064],
            [(0, 1, 3), (1, 2, 3), (2, 0, 3)],
            rng.choice([dark, mid, mid, leaf]),
        )
    finish("Clipped yew")


if __name__ == "__main__":
    name = sys.argv[-1]
    builders = {
        fn.__name__: fn
        for fn in (
            rim,
            duct,
            press,
            cat,
            slot,
            fish,
            boiler,
            shutter,
            smiles,
            maze,
            washing,
            market,
            balcony,
            festoon,
        )
    }
    builders[name]()
    export(name, list(sc.objects), HERE)
    bpy.ops.wm.save_as_mainfile(filepath=str(HERE / (name + ".blend")), compress=True)
