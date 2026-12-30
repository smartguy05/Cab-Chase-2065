"""Tangle Market hanging landmarks. Metres, Z up, front towards -Y."""

import itertools
import sys
from math import cos, sin, tau
from pathlib import Path
from random import Random

import bpy
from mathutils import Vector

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE.parent)]

from build import brass, copper, finish, profile
from frontage import (
    cool,
    cotton,
    cream,
    export,
    gold,
    ink,
    iron,
    lamp,
    mat,
    mesh,
    neon,
    pipe,
    place,
    red,
    save,
    sc,
    steel,
    warm,
    wire,
)

rng = Random(515)


def scale():
    from big_scale import build_scale

    build_scale()


def net(simple=False):
    vermilion = mat("Red silk", (1, 0.018, 0.006), 0.54, 3.8)
    for k in range(5):

        def sag(x, k=k):
            return -(4 + 0.46 * k) * (1 - (x / 60) ** 2)

        step = 10 if simple else 2
        wire(
            [(x, 0, sag(x)) for x in range(-60, 61, step)],
            0.041,
            iron,
            4 if simple else 6,
        )
        for i in range(80):
            x = (i - 39.5) * 1.5
            z = sag(x) - rng.uniform(0.48, 1.29)

            shift = lambda v, x=x, z=z: Vector(v) + Vector((x, 0, z))
            m = rng.choice(
                [warm, lamp, vermilion, vermilion, cream]
                if (i + 3 * k) % 20 > 2
                else [cool, cream]
            )
            if simple:
                pipe((x, 0, z - 0.81), (x, 0, z), 0.45, m, 5)
                continue
            pipe((x, 0, z), (x, 0, sag(x)), 0.022, iron, 5)
            profile(
                [
                    (-0.81, 0.19),
                    (-0.72, 0.36),
                    (-0.52, 0.45),
                    (-0.29, 0.45),
                    (-0.1, 0.36),
                    (0, 0.19),
                ],
                m,
                shift,
                12,
            )
            for h in (0, -0.81):
                pipe((x, 0, z + h - 0.054), (x, 0, z + h + 0.054), 0.235, iron, 10)
            for h in (-0.53, -0.31):
                profile([(h, 0.455), (h + 0.026, 0.455)], copper, shift, 12)
            pipe((x, 0, z - 0.83), (x, 0, z - 1.14), 0.026, red, 5, 0.072)
        save(f"80 shades {k}")
    for j in range(50):
        place(
            f"80 shades {j % 5}",
            0,
            (j - 24.5) * 1.85,
            -1.5 * (1 - ((j - 24.5) / 24.5) ** 2),
        )
    for x in [-60, 60]:
        wire(
            [
                (x, (j - 24.5) * 1.85, -1.5 * (1 - ((j - 24.5) / 24.5) ** 2))
                for j in range(50)
            ],
            0.17,
            iron,
        )
        for j in range(50):
            y = (j - 24.5) * 1.85
            z = -1.5 * (1 - ((j - 24.5) / 24.5) ** 2)
            pipe((x, y - 0.14, z), (x, y + 0.14, z), 0.265, brass)
            if j % 7 == 0:
                pipe((x, y, z), (x, y, 4), 0.11, steel)
    finish("Perimeter ropes and drops")


def tuna():
    cobalt = mat("Prussian blue enamel", (0.016, 0.09, 0.18), 0.34, 0, 0.38)
    silver = mat("Tinned belly", (0.66, 0.75, 0.68), 0.38, 0, 0.45)
    azure = mat("Kingfisher", (0.022, 0.347, 0.445), 0.36, 0, 0.32)
    lens = mat("Optical glass", (0.009, 0.014, 0.023), 0.12, 0, 0.45)
    # Cross sections from lip to caudal peduncle, with a painted lateral line.
    stations = [
        (-10, 0.09, -0.47),
        (-9.6, 0.72, -0.28),
        (-8.6, 1.39, -0.09),
        (-7, 2, 0),
        (-5, 2.5, 0.12),
        (-3, 2.73, 0.19),
        (-1, 2.71, 0.2),
        (1, 2.48, 0.16),
        (3, 2.02, 0.11),
        (5, 1.38, 0.08),
        (6.7, 0.81, 0.06),
        (8, 0.45, 0.1),
        (8.65, 0.35, 0.12),
    ]

    def point(s, a):
        x, r, z = s
        return Vector((x, 0.66 * r * cos(a), z + r * sin(a)))

    for j, (left, right) in enumerate(itertools.pairwise(stations)):
        for i in range(64):
            a, b = i * tau / 64, (i + 1) * tau / 64
            h = sin((a + b) / 2)
            m = (
                cobalt
                if h > 0.48
                else azure
                if h > 0.1
                else gold
                if h > 0
                else silver
                if h < -0.37
                else cotton
            )
            mesh(
                [point(left, a), point(left, b), point(right, b), point(right, a)],
                [(0, 1, 2, 3)],
                m,
            )
        if j in [3, 4, 6, 8, 10]:
            wire([point(right, i * tau / 64) for i in range(65)], 0.034, brass, 6)
            for i in range(24):
                pt = point(right, i * tau / 24)
                pipe(
                    pt,
                    pt + Vector((0, cos(i * tau / 24), sin(i * tau / 24))) * 0.064,
                    0.052,
                    steel,
                    7,
                )
    pipe((-10.01, 0, -0.47), (-9.96, 0, -0.47), 0.1, brass)
    for d in [-1, 1]:
        wire(
            [
                (-10, 0, -0.47),
                (-9.6, d * 0.44, -0.49),
                (-8.6, d * 0.85, -0.56),
                (-7, d * 1.26, -0.54),
            ],
            0.087,
            ink,
        )
        for x in [-5.74, -5.34, -4.94]:
            wire(
                [
                    (
                        x + 0.36 * cos(a),
                        d * (1.61 + 0.12 * (x + 5.34) - 0.39 * sin(a) ** 2),
                        0.1 + 1.57 * sin(a),
                    )
                    for a in [-1.2, -0.86, -0.48, 0, 0.48, 0.86, 1.2]
                ],
                0.073,
                copper,
            )
        for x in [-5, 5]:
            pipe((x, d * 0.51, 0), (x, d * 0.51, 6), 0.052, iron)
            pipe((x, d * 0.51, 5.4), (x, d * 0.51, 6), 0.129, brass)
    finish("Riveted Blue Fin")

    def fin(base, edge):
        # Fan of embossed rays between two metal cheeks.
        for d in [-1, 1]:
            p = Vector(base) + Vector((0, d * 0.17, 0))
            rim = [Vector(v) + Vector((0, d * 0.061, 0)) for v in edge]
            for i, (a, b) in enumerate(itertools.pairwise(rim)):
                mesh(
                    [p, a, b],
                    [(0, 1, 2), (2, 1, 0)][:1] if d > 0 else [(2, 1, 0)],
                    azure if i % 2 else cobalt,
                )
                pipe(p, a, 0.075, brass, 8, 0.026)
            wire(rim, 0.087, gold)
        for a, b in itertools.pairwise(edge):
            delta = Vector((0, 0.061, 0))
            outward = (Vector(b) - Vector(a)).cross(delta).dot(
                Vector(a) - Vector(base)
            ) > 0
            mesh(
                [
                    Vector(a) - delta,
                    Vector(b) - delta,
                    Vector(b) + delta,
                    Vector(a) + delta,
                ],
                [(0, 1, 2, 3)] if outward else [(3, 2, 1, 0)],
                brass,
            )

    fin(
        (8, 0, 0.1),
        [
            (7.5, 0, 0.2),
            (8.3, 0, 1.6),
            (9.7, 0, 3.2),
            (11.4, 0, 4.24),
            (10.4, 0, 2.5),
            (9.68, 0, 0.96),
            (9.51, 0, 0.1),
            (9.74, 0, -0.91),
            (10.6, 0, -2.76),
            (11.28, 0, -3.93),
            (9.4, 0, -2.71),
            (8.32, 0, -1.52),
            (7.5, 0, -0.2),
        ],
    )
    fin(
        (-2, 0, 2.4),
        [
            (-3.83, 0, 2.45),
            (-3.04, 0, 3.6),
            (-1.5, 0, 4.85),
            (-1.42, 0, 4.01),
            (-0.94, 0, 3.49),
            (0.26, 0, 2.96),
            (1.53, 0, 2.37),
        ],
    )
    for d in [-1, 1]:
        fin(
            (-3.5, d * 1.78, 0.07),
            [
                (-3.79, d * 1.65, 0.31),
                (-2, d * 2.19, 0.03),
                (0.1, d * 2.45, -0.71),
                (1.55, d * 2.72, -1.31),
                (-0.19, d * 2.34, -1.32),
                (-2.44, d * 1.94, -0.96),
                (-3.79, d * 1.65, -0.21),
            ],
        )
        for x, r, z in stations[8:12]:
            fin(
                (x, 0, z + d * (r - 0.22)),
                [
                    (x - 0.53, 0, z + d * r),
                    (x + 0.44, 0, z + d * (r + 0.53)),
                    (x + 0.55, 0, z + d * (r - 0.29)),
                ],
            )
        for y, r, m in [
            (0.88, 0.94, iron),
            (1.32, 0.84, brass),
            (1.47, 0.72, cream),
            (1.53, 0.63, ink),
        ]:
            pipe(
                (-7, d * y, 0.44),
                (-7, d * (y + (0.46 if y == 0.88 else 0.17)), 0.44),
                r,
                m,
                48,
            )
    finish("Fins and eye sockets")
    for d in [-1, 1]:
        for y, r, m in [
            (0, 0.55, steel),
            (0.14, 0.5, lens),
            (0.24, 0.367, neon if d < 0 else brass),
            (0.29, 0.29, lens),
            (0.34, 0.115, neon if d < 0 else ink),
        ]:
            pipe((0, d * y, 0), (0, d * (y + 0.16), 0), r, m, 48)
        part = "Camera eye" if d < 0 else "Painted eye"
        save(part)
        place(part, -7, d * 1.63, 0.44)


name = sys.argv[-1]
{
    "tuna": tuna,
    "big_scale": scale,
    "lantern_net": net,
    "lantern_net_simple": lambda: net(True),
}[name]()
export(name, list(sc.objects), HERE)
bpy.ops.wm.save_as_mainfile(filepath=str(HERE / (name + ".blend")), compress=True)
