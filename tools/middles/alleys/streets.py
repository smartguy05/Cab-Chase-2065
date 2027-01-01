"""Vertical alleys, drift barriers, closing gaps and side-street frontages."""

import json
import sys
from math import cos, pi, sin, tau
from pathlib import Path
from random import Random

import bpy
from mathutils import Vector

here = Path(__file__).resolve().parent
maps = here.parents[2] / "content/map"
sys.path[:0] = [str(here), str(maps), str(here.parent / "landmarks"), str(here.parent)]
import itertools

from big_scale import brass, edge, paint
from build import finish, hoop
from cross import basalt
from frontage import (
    box,
    brick,
    cool,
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
    sc,
    steel,
    warm,
    wire,
    wood,
)
from map_shapes import path_of

from make import amber, disc, hazard, mint, motor, plaque, stop

routes = json.loads((maps / "routes.json").read_text())
rng = Random(468)
blue = mat("Polar blue", (0.12, 0.52, 1), 0.28, 3)
green = mat("Acid", (0.35, 1, 0.094), 0.3, 3)
marble = mat("Marble", (0.68, 0.664, 0.59), 0.32)
wine = mat("Wine enamel", (0.26, 0.026, 0.033), 0.33, 0.0, 0.26)


def riser(x, y, z, h, r, m):
    pipe((x, y, z), (x, y, z + h), r, m, 16)
    for k in range(5):
        u = z + (k + 0.5) * h / 5
        pipe((x, y, u - 0.09), (x, y, u + 0.09), r * 1.22, iron, 16)
        pipe((x, y, u - 0.034), (x, y, u + 0.034), r * 1.24, edge, 16)


def shaft(kind):
    # Two service walls leave ten metres along the vehicle's long axis.
    for d in [-1, 1]:
        box(4.22 * d, 0, 8.75, 0.38, 10.9, 17.5, basalt)
        for j in range(5):
            z = j * 3.5
            for k in range(5):
                y = k * 2 - 4
                box(
                    3.997 * d,
                    y,
                    z + 1.75,
                    0.18,
                    1.95,
                    3.41,
                    paint if kind != "fins" else steel,
                )
                if kind == "fins":
                    for l in range(6):
                        box(
                            3.27 * d,
                            y + (l - 2.5) * 0.31,
                            z + 1.75,
                            1.45,
                            0.092,
                            3.27,
                            iron,
                        )
                        box(
                            2.55 * d,
                            y + (l - 2.5) * 0.31,
                            z + 1.75,
                            0.1,
                            0.116,
                            3.19,
                            brass,
                        )
                    box(3.24 * d, y, z + 0.064, 1.42, 1.94, 0.11, blue)
                elif k in (1, 3):
                    box(3.86 * d, y, z + 1.83, 0.18, 1.57, 2.35, iron)
                    for l in range(8):
                        box(
                            3.73 * d,
                            y,
                            z + 0.88 + 0.27 * l,
                            0.186,
                            1.43,
                            0.112,
                            steel,
                            0.36,
                            "Y",
                        )
                else:
                    for a in [-1, 1]:
                        box(
                            3.84 * d,
                            y + 0.38 * a,
                            z + 1.85,
                            0.2,
                            0.67,
                            1.7,
                            rng.choice([glass, warm, cool]),
                        )
            if kind != "fins":
                box(3.216 * d, 0, z + 0.154, 1.432, 9.99, 0.302, iron)
                for t in range(9):
                    box((2.62 + 0.15 * t) * d, 0, z + 0.308, 0.089, 9.98, 0.027, steel)
                for t in range(6):
                    y = -4.85 + 1.94 * t
                    pipe((2.62 * d, y, z + 0.2), (2.62 * d, y, z + 1.31), 0.052, brass)
                    pipe((3.93 * d, y, z + 2.43), (2.62 * d, y, z + 3.46), 0.087, iron)
                for t in [0, 1]:
                    pipe(
                        (2.62 * d, -5, z + 1.31 - 0.45 * t),
                        (2.62 * d, 5, z + 1.31 - 0.45 * t),
                        0.045,
                        steel,
                    )
                for s in [-1, 1]:
                    box(
                        2.51 * d,
                        2.43 * s,
                        z + 0.16,
                        0.019,
                        4.42,
                        0.122,
                        amber if kind == "stairs" else mint,
                    )
        if kind != "fins":
            for i, y in enumerate([-4.41, -3.69, 3.98]):
                riser(
                    3.29 * d,
                    y,
                    0,
                    17.5,
                    [0.32, 0.14, 0.24][i],
                    brass if i == 0 else paint,
                )
        finish("Gallery " + str(d))
    for d in [-1, 1]:
        box(0, 5.71, 8.75, 8.83, 0.36, 17.5, iron)
        for j in range(5):
            z = j * 3.5 + 1.75
            for x in [-3, -1, 1, 3]:
                box(x, 5.49, z, 1.93, 0.21, 3.39, paint)
            if kind == "signal":
                for i, m in enumerate([stop, amber, mint]):
                    disc(0, 5.37, z + 0.91 * (i - 1), 0.442, 0.18, iron)
                    disc(
                        0,
                        5.18,
                        z + 0.91 * (i - 1),
                        0.327,
                        0.033,
                        m if i == 2 else glass,
                    )
            else:
                if j != 2:
                    box(0, 5.34, z, 3.43, 0.151, 2.34, ink)
                    for k in range(8):
                        box(
                            0,
                            5.23,
                            z + (k - 3.5) * 0.251,
                            3.27,
                            0.19,
                            0.121,
                            steel,
                            -0.33,
                        )
                else:
                    plaque(
                        0,
                        5.34,
                        z,
                        3.23,
                        0.91,
                        "BACK  STAIRS" if kind == "stairs" else "CHILLER",
                        0.365,
                    )
            for s in [-1, 1]:
                x = 2.12 * s
                riser(x, 5.24, z - 1.75, 3.5, 0.144, brass)
                for t in range(2):
                    box(s * (1.13 + 0.37 * t), 5.29, z + 1.014, 0.16, 0.15, 0.66, cream)
        ob = finish("End " + str(d))
        if d < 0:
            ob.rotation_euler.z = pi


def gate(kind):
    width = 5 if kind == "strainer" else 4
    half = width / 2
    skin = {"deposit": steel, "loading": paint, "velvet": wine, "strainer": iron}[kind]
    title = {
        "deposit": "NIGHT   DEPOSIT",
        "loading": "GOODS   /   04",
        "velvet": "VELVET",
        "strainer": "FILTER   RAKE",
    }[kind]
    for d in [-1, 1]:
        x = d * (half + 0.93)
        # Front and rear leaves leave a continuous pocket for the sliding hardware.
        for y in (-0.655, 0.655):
            box(d * (half + 1.06), y, 0, 2.12, 0.12, 12.6, skin)
            box(0, y, d * 5.65, width, 0.12, 1.3, iron)
        box(d * (half + 2.08), 0, 0, 0.08, 1.4, 12.6, skin)
        for j in range(5):
            z = (j - 2) * 2
            box(x, -0.72, z, 1.48, 0.16, 1.91, ink)
            for i in range(7):
                box(x, -0.861, z + (i - 3) * 0.244, 1.27, 0.195, 0.11, skin, -0.31)
        for s in [-1, 1]:
            motor(x, -0.74, 5.67 * s, 0.579)
            pipe(
                (d * (half + 0.095), -0.842, s * 0.046),
                (d * (half + 0.095), -0.842, s * 4.93),
                0.088,
                brass,
            )
        box(x, -1, 0, 1.03, 0.31, 2.71, iron)
        for j in [-1, 0, 1]:
            disc(x, -1.16, j * 0.806, 0.346, 0.11, brass)
            disc(x, -1.28, j * 0.806, 0.286, 0.05, mint)
    plaque(0, -0.759, 5.643, width - 0.09, 1.02, title, 0.406)
    hazard(0, -0.764, -5.67, width - 0.13, 0.58)
    finish("Housing")
    if kind in ("deposit", "strainer"):
        for j in range(20):
            z = (j - 9.5) * 0.5
            if kind == "deposit":
                box(0, 0, z, width, 0.36, 0.49, skin)
                box(0, -0.194, z + 0.17, width, 0.102, 0.079, brass)
                for s in [-1, 1]:
                    disc(1.83 * s, -0.19, z, 0.055, 0.036, iron, 6)
            elif j % 5 == 0:
                box(0, 0, z, width, 0.37, 0.265, brass)
        if kind == "strainer":
            for j in range(17):
                box((j - 8) * 0.298, 0, 0, 0.14, 0.24, 10, steel)
        hazard(0, -0.295, -4.63, width, 0.57)
        ob = finish("Vertical")
        ob.location.z = 10.14
    else:
        for d in [-1, 1]:
            x = d * half / 2
            box(x, 0, 0, half, 0.4, 10, skin)
            for j in range(5):
                z = (j - 2) * 2
                box(x, -0.21, z, 1.79, 0.09, 1.81, brass)
                box(x, -0.271, z, 1.63, 0.09, 1.65, skin)
                if kind == "loading":
                    box(x, -0.34, z, 0.12, 0.114, 2.12, steel, d * 0.744, "Y")
                else:
                    disc(x, -0.331, z, 0.59, 0.1, iron)
                    disc(x, -0.438, z, 0.5, 0.084, brass)
                    disc(x, -0.529, z, 0.413, 0.041, glass)
            box(0.072 * d, -0.372, 0, 0.096, 0.081, 9.94, stop)
            ob = finish("Slide " + str(d))
            ob.location.x = d * half


def drift(name):
    title = {"rope": "Rope Walk", "vault": "Vault Alley", "drum": "Drum Alley"}[name]
    line = next(l for l in routes["lines"] if l.get("name") == title)
    path = [Vector(p) for p in path_of(routes)(line)]
    path = [p - path[0] for p in path]
    normals = [
        Vector((q.y - p.y, p.x - q.x, 0)).normalized()
        for p, q in itertools.pairwise(path)
    ]
    # Offset the two adjacent segments to their common miter at each bend.
    miters = (
        [normals[0]]
        + [(a + b) / (1 + a.dot(b)) for a, b in itertools.pairwise(normals)]
        + [normals[-1]]
    )
    glow = {"rope": amber, "vault": blue, "drum": green}[name]
    skin = {"rope": paint, "vault": steel, "drum": wine}[name]
    for i, (a, b) in enumerate(itertools.pairwise(path)):
        for d in [-1, 1]:
            A = a + miters[i] * d * 6
            B = b + miters[i + 1] * d * 6
            span = (B - A).length

            def point(t, r, h, A=A, B=B, u=miters[i], v=miters[i + 1], d=d):
                return A.lerp(B, t) + u.lerp(v, t) * d * r + Vector((0, 0, h))

            def strip(t0, t1, r0, r1, z0, z1, m, point=point, d=d):
                verts = [
                    point(t, r, h)
                    for h in (z0, z1)
                    for r, t in [(r0, t0), (r1, t0), (r1, t1), (r0, t1)]
                ]
                faces = [
                    (3, 2, 1, 0),
                    (4, 5, 6, 7),
                    (0, 1, 5, 4),
                    (1, 2, 6, 5),
                    (2, 3, 7, 6),
                    (3, 0, 4, 7),
                ]
                mesh(verts, faces if d > 0 else [f[::-1] for f in faces], m)

            strip(0, 1, 0.65, 0.95, -5, 5, iron)
            for h in [-4.7, 4.7, -1.18, 1.18]:
                strip(0, 1, 0.04, 0.58, h - 0.16, h + 0.16, brass)
                strip(0, 1, 0, 0.07, h - 0.06, h + 0.06, steel)
            count = max(4, round(span / 4))
            for j in range(count):
                l = (j + 0.016) / count
                r = (j + 0.984) / count
                strip(l, r, 0.32, 0.69, -4.91, 4.91, skin)
                strip(
                    l, r, 0.142, 0.4, -1.01, 1.01, iron if name != "vault" else basalt
                )
                for s in [-1, 1]:
                    h = 3 * s
                    strip(
                        l, r, 0.185, 0.382, h - 1.47, h + 1.47, skin if j % 4 else iron
                    )
                    strip(l, r, 0.091, 0.21, h - 0.153, h + 0.153, ink)
                    strip(
                        l + 0.062 / count,
                        r - 0.062 / count,
                        0.077,
                        0.125,
                        h - 0.081,
                        h + 0.081,
                        glow,
                    )
                    strip(l, l + 0.071 / count, 0.08, 0.37, h - 1.42, h + 1.42, brass)
                # Raised chevrons and long worn streaks at bumper height.
                if j % 2 == 0:
                    for k in [0, 0.29]:
                        for s in [-1, 1]:
                            wire(
                                [
                                    point((j + 0.21 + k) / count, 0.083, 0.69 * s),
                                    point((j + 0.48 + k) / count, 0.083, 0),
                                ],
                                0.074,
                                glow,
                                6,
                            )
                if j < 4 or j > count - 6:
                    for k in range(10):
                        t = rng.uniform(l, r - 0.33 / count)
                        z = rng.uniform(-0.75, 0.72)
                        wire(
                            [
                                point(t, 0.134, z),
                                point(t + 0.22 / count, 0.134, z + 0.048),
                                point(t + 0.322 / count, 0.134, z + 0.062),
                            ],
                            rng.uniform(0.008, 0.021),
                            steel if k % 2 else edge,
                            5,
                        )
            if name == "rope":
                for h in [-3.91, 3.91]:
                    for j in range(0, count, 2):
                        wire(
                            [
                                point(
                                    (j + min(2, count - j) * t / 8) / count,
                                    0.18,
                                    h - 0.48 * sin(t * pi / 8),
                                )
                                for t in range(9)
                            ],
                            0.081,
                            wood,
                        )
            finish(f"Leg {i + 1} side {d}")


def street(kind, name=None):
    """name: what stands on the sign, for one front at the origin that looks towards -Y. Without it, the pair for Codex's own preview."""
    surface, glow, title = {
        "halo": (marble, cream, "PROMENADE"),
        "glassline": (glass, blue, "MARBLE   STREET"),
        "kettle": (brick, amber, "KETTLE   CUT"),
        "broom": (paint, cream, "BROOM   STREET"),
        "shade": (basalt, green, "VALVE   STREET"),
        "sump": (iron, cool, "SHOE   LANE"),
    }[kind]
    alone = name is not None
    title = name if alone else title
    upper = kind in ("halo", "glassline")
    low = kind in ("shade", "sump")

    def window(x, z, j):
        box(x, 2.66, z, 4.61, 0.29, 3.23, brass if upper else iron)
        for a in [-1, 1]:
            for b in [-1, 1]:
                m = (
                    glass
                    if upper
                    else rng.choice([glass, glass, warm, cool])
                    if kind != "sump"
                    else ink
                )
                box(x + a * 1.071, 2.488, z + 0.712 * b, 2.069, 0.079, 1.356, m)
            if upper:
                box(x + a * 1.6, 2.43, z, 0.041, 0.105, 2.89, steel)
        box(x, 2.24, z - 1.65, 4.71, 0.97, 0.14, marble if upper else steel)
        if kind == "glassline":
            box(x, 2.282, z + 1.61, 4.52, 0.16, 0.071, blue)
        elif kind == "sump":
            for t in range(5):
                box(
                    x,
                    2.339,
                    z + 0.464 * (t - 2),
                    4.39,
                    0.18,
                    0.244,
                    wood if (j + t) % 3 else paint,
                    rng.uniform(-0.068, 0.068),
                    "Y",
                )
        elif kind == "halo":
            box(x, 1.72, z - 1.299, 3.8, 0.644, 0.51, marble)
            for k in range(21):
                u = x - 1.67 + k * 0.167
                h = rng.uniform(0.28, 0.705)
                pipe(
                    (u, 1.69, z - 1.108),
                    (u, 1.69, z - 1.108 + h),
                    0.236,
                    leaf,
                    9,
                    0.141,
                )
        elif not low:
            for t in [-1, 1]:
                for k in range(3):
                    box(
                        x + t * (1.09 + 0.37 * k),
                        2.355,
                        z + 0.94,
                        0.35,
                        0.16,
                        1.05,
                        wood,
                        0.09,
                    )

    for side in [1] if alone else [-1, 1]:
        box(0, 3.16, 0, 20, 0.59, 20, basalt)
        for j in range(5):
            z = (j - 2) * 4
            for k in range(4):
                x = -7.5 + k * 5
                box(x, 2.879, z, 4.95, 0.29, 3.96, surface)
                window(x, z, j)
            if not upper:
                box(0, 1.719, z - 1.822, 20, 2.52, 0.29, iron)
                for x in range(-9, 10, 2):
                    pipe((x, 0.57, z - 1.78), (x, 0.57, z - 0.647), 0.052, steel)
                    pipe((x, 0.64, z - 1.93), (x, 2.65, z - 2.94), 0.078, iron)
                for h in [-0.66, -1.19]:
                    pipe((-10, 0.57, z + h), (10, 0.57, z + h), 0.056, brass)
            else:
                box(0, 1.84, z - 1.87, 20, 1.81, 0.24, surface)
                box(0, 0.91, z - 1.87, 20, 0.091, 0.065, glow)
        outer = 9.16 if low else 9.61
        for x in [-outer, -5, 0, 5, outer]:
            if upper:
                box(x, 1.63, 0, 0.62, 2.4, 20, marble if kind == "halo" else steel)
                for s in [-1, 1]:
                    box(x + s * 0.158, 0.412, 0, 0.069, 0.152, 20, brass)
            elif low:
                riser(x, 1.616, -10, 20, 0.593, paint if kind == "shade" else steel)
                for j in [-1, 0, 1]:
                    z = j * 6 + 1.11
                    disc(x, 1.44, z, 0.417, 0.839, brass)
                    motor(x, 0.627, z, 0.514)
                    if kind == "shade":
                        hoop(
                            0,
                            0.46,
                            0.046,
                            wine,
                            lambda v, x=x, z=z: Vector((v[0] + x, 0.24, v[1] + z)),
                            24,
                        )
                        for k in range(6):
                            a = k * tau / 6
                            pipe(
                                (x, 0.24, z),
                                (x + 0.47 * cos(a), 0.24, z + 0.47 * sin(a)),
                                0.029,
                                wine,
                            )
            else:
                riser(x, 1.202, -10, 20, 0.29, brass)
                for j in range(4):
                    z = j * 4 - 5.17
                    disc(x, 1.23, z, 0.25, 0.676, steel)
                    disc(x, 0.564, z, 0.316, 0.127, iron)
                    disc(x, 0.425, z, 0.226, 0.058, ink)
        if kind == "kettle":
            for j in range(4):
                x = -7.5 + 5 * j
                box(x, 1.43, 2.03, 4.34, 1.72, 0.196, paint, -0.31)
                plaque(
                    x,
                    0.502,
                    1.455,
                    4.29,
                    0.747,
                    ["NOODLES", "SOUP", "TEA", "RICE"][j],
                    0.484,
                )
                for d in [-1, 1]:
                    u = x + 1.69 * d
                    pipe((u, 0.621, 1.34), (u, 0.621, 0.61), 0.03, iron)
                    for k in range(6):
                        r = 0.196 + 0.099 * sin((k + 0.5) * pi / 6)
                        pipe(
                            (u, 0.621, 0.58 - k * 0.135),
                            (u, 0.621, 0.704 - k * 0.135),
                            r,
                            lamp if k % 2 else warm,
                            16,
                        )
        if kind == "broom":
            for j in range(3):
                z = j * 4 - 4
                wire(
                    [
                        (x * 0.998, 0.647, z + 1.32 - 0.813 * cos(pi * x / 20))
                        for x in range(-10, 11)
                    ],
                    0.057,
                    ink,
                )
                for x in range(-9, 10, 2):
                    h = z + 1.32 - 0.813 * cos(pi * x / 20)
                    box(x, 0.647, h - 0.18, 0.56, 0.29, 0.36, brass)
                    box(x, 0.647, h - 0.422, 0.417, 0.246, 0.175, cream)
        if kind == "sump":
            for j in range(4):
                x = -7.5 + 5 * j
                hazard(x, 0.469, -5.79, 4.85, 0.28)
                plaque(
                    x,
                    0.62,
                    -4.01,
                    3.42,
                    1.03,
                    ["REPAIRS", "BOOTS", "SOLES", "CLOSED"][j],
                    0.535,
                    cotton,
                )
        if kind == "shade":
            for x in [-7.5, 7.5]:
                for k in range(5):
                    box(x, 0.47, 4 * k - 8, 3.31, 0.266, 0.175, green)
        if kind == "sump" and alone:
            # Most of the tubes are dead. The rest keep the street from being lost in the smog
            for k, (x, z) in enumerate([(-7.5, -8), (-2.5, -4), (2.5, -8), (7.5, 0), (-7.5, 4), (2.5, 8), (7.5, 8), (-2.5, 8)]):
                box(x, 0.47, z - 0.25, 3.31, 0.266, 0.175, cool if k in (1, 4) or (title and k == 3) else ink)
        if title:
            plaque(
                0, 0.29, 3.26, 9.33, 1.31, title, 0.751, cotton if kind == "sump" and not alone else glow
            )
            for x in [-4.24, 4.24]:
                box(x, 1.44, 3.26, 0.19, 2.29, 0.76, iron)
        ob = finish("Front" if alone else "Block " + str(side))
        if alone:
            continue
        ob.rotation_euler.z = -side * pi / 2
        ob.location.x = 10 * side


name = sys.argv[-1]
if "=" in name:
    # street_cable=kettle=CABLE STREET: one front for the game, with this name on its sign or none
    name, kind, title = name.split("=")
    street(kind, title)
elif name in ("stairs", "signal", "fins"):
    shaft(name)
elif name in ("loading", "deposit", "velvet", "strainer"):
    gate(name)
elif name in ("rope", "vault", "drum"):
    drift(name)
else:
    street(name)
export(name, list(sc.objects), here)
if not name.startswith("street_"):
    bpy.ops.wm.save_as_mainfile(filepath=str(here / (name + ".blend")), compress=True)
