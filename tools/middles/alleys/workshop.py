"""Respray booth, district signboards and movable street props. Metres, Z up."""

import json
import sys
from math import cos, pi, sin, tau
from pathlib import Path
from random import Random

import bpy
from mathutils import Matrix, Vector

here = Path(__file__).resolve().parent
maps = here.parents[2] / "content/map"
sys.path[:0] = [str(here), str(maps), str(here.parent / "landmarks"), str(here.parent)]

from big_scale import brass, edge, paint
from build import finish, hoop, profile
from cross import basalt, burgundy, enamel, lettering
from frontage import (
    box,
    brick,
    cotton,
    cream,
    export,
    ink,
    iron,
    leaf,
    mat,
    mesh,
    pipe,
    sage,
    sc,
    steel,
    wire,
    wood,
)

from make import amber, disc, hazard, mint, motor, ochre, stop

rng = Random(468)
blue = mat("Polar blue", (0.12, 0.52, 1), 0.28, 3)
green = mat("Acid", (0.35, 1, 0.094), 0.3, 3)


violet = mat("Orchid", (0.83, 0.054, 0.53), 0.28, 3)
ivory = mat("Bone enamel", (0.89, 0.757, 0.54), 0.29)
sun = mat("Tangerine", (0.88, 0.188, 0.015), 0.32, 0.0, 0.2)
teal = mat("Bottle green", (0.016, 0.139, 0.133), 0.38)
white = mat("Daylight", (0.726, 0.89, 1), 0.23, 3.2)
places = [
    p
    for p in json.loads((maps / "places.json").read_text())["places"]
    if p["kind"] == "respray_booth"
]


def panel(x, y, z, w, h, r, depth, m):
    # Rounded extruded fascia. Front at y.
    pts = []
    for j, (a, b) in enumerate([(1, 1), (-1, 1), (-1, -1), (1, -1)]):
        for i in range(9):
            v = (j + i / 8) * pi / 2
            pts.append(
                (x + a * (w / 2 - r) + r * cos(v), z + b * (h / 2 - r) + r * sin(v))
            )
    n = len(pts)
    mesh(
        [(u, y + dy, v) for dy in [0, depth] for u, v in pts],
        [tuple(range(n)), tuple(reversed(range(n, n * 2)))]
        + [(i, i + n, (i + 1) % n + n, (i + 1) % n) for i in range(n)],
        m,
    )


def ring(x, y, z, r, b, m):
    hoop(0, r, b, m, lambda v: Vector((x + v[0], y - v[2], z + v[1])), 40)


def logo(key, x, z, glow):
    # Raised enamel medallions with a different pictogram in each district.
    disc(x, -0.29, z, 0.919, 0.132, brass, 48)
    disc(x, -0.41, z, 0.827, 0.073, ink, 48)
    ring(x, -0.485, z, 0.766, 0.029, glow)
    y = -0.54

    def stroke(points, m=glow, r=0.052):
        wire([(x + a, y, z + b) for a, b in points], r, m, 10)

    if key == "noodle_heights":
        for j in range(3):
            stroke(
                [
                    (-0.54, 0.36 - j * 0.2),
                    (-0.26, 0.36 - j * 0.2),
                    (0.01, -0.33 - j * 0.077),
                    (0.43, 0.37 - j * 0.18),
                    (0.567, 0.37 - j * 0.18),
                ],
                [cream, amber, stop][j],
                0.047,
            )
    elif key == "tangle_market":
        for d in [-1, 1]:
            disc(x + d * 0.153, y, z - 0.099, 0.313, 0.071, sun, 32)
        stroke([(0, 0.08), (0.095, 0.434)], wood)
        box(x - 0.128, y - 0.036, z + 0.375, 0.407, 0.081, 0.158, mint, 0.47, "Y")
        disc(x - 0.254, y - 0.087, z + 0.022, 0.058, 0.028, cream)
    elif key == "tramway_cross":
        panel(x, y, z + 0.084, 0.91, 0.68, 0.123, 0.09, glow)
        for d in [-1, 1]:
            box(x + 0.192 * d, y - 0.018, z + 0.166, 0.298, 0.044, 0.245, ink)
            disc(x + d * 0.252, y - 0.044, z - 0.119, 0.065, 0.033, ink)
            stroke([(d * 0.289, -0.232), (d * 0.488, -0.49)])
    elif key == "ledger_row":
        for j in range(3):
            stroke(
                [
                    (-0.54 + j * 0.18, -0.393),
                    (-0.037 + j * 0.18, 0.405),
                    (0.542, 0.405),
                ],
                glow,
                0.033,
            )
    elif key == "billboard_gorge":
        for j in range(5):
            v = tau * j / 5
            stroke(
                [
                    (0.185 * sin(v - 0.63), 0.185 * cos(v - 0.63)),
                    (0.583 * sin(v), 0.583 * cos(v)),
                    (0.185 * sin(v + 0.63), 0.185 * cos(v + 0.63)),
                ]
            )
    elif key == "ascendant_plaza":
        stroke([(-0.48, -0.014), (-0.163, -0.31), (0.46, 0.364)], mint, 0.103)
    elif key == "pipeworks":
        stroke(
            [(-0.54, -0.326), (-0.16, -0.326), (-0.16, 0.316), (0.54, 0.316)],
            glow,
            0.102,
        )
        for a, b in [(-0.42, -0.326), (0.4, 0.316)]:
            box(x + a, y - 0.041, z + b, 0.077, 0.172, 0.362, brass)
    elif key == "lantern_row":
        for d in [-1, 1]:
            stroke([(d * 0.31, 0.388), (d * 0.31, -0.388)], glow, 0.127)
    elif key == "slant":
        panel(x, y, z, 1.222, 0.397, 0.13, 0.1, glow)
        panel(x, y - 0.026, z, 0.647, 0.222, 0.101, 0.05, ink)
        disc(x, y - 0.066, z, 0.085, 0.047, mint)
    elif key in ("old_street", "outfall"):
        for i in range(2 if key == "old_street" else 3):
            stroke(
                [
                    ((j - 6) * 0.086, 0.084 * sin(j * 0.93) + 0.199 * i - 0.245)
                    for j in range(13)
                ],
                glow,
                0.034,
            )
        if key == "old_street":
            disc(x, y, z + 0.316, 0.146, 0.089, glow, 32)
    elif key == "aviary":
        for i in range(6):
            a = i * tau / 6
            ring(x + 0.286 * cos(a), y, z + 0.286 * sin(a), 0.204, 0.033, glow)
    else:
        stroke(
            [
                (-0.47, 0.25),
                (-0.39, -0.249),
                (0.39, -0.249),
                (0.47, 0.25),
                (0.215, 0.014),
                (0, 0.426),
                (-0.215, 0.014),
                (-0.47, 0.25),
            ]
        )


def signs():
    # Top line, lower line, finish, lamp, corner radius, type size.
    designs = {
        "noodle_heights": ("VIC'S", "PANELS AND PAINT", burgundy, cream, 0.37, 1.49),
        "tangle_market": ("The Fruit Painter", "", teal, amber, 0.96, 0.69),
        "tramway_cross": ("DEPOT", "PAINT SHOP", paint, mint, 0.083, 1.25),
        "ledger_row": ("Discreet Finishes", "", basalt, white, 0.122, 0.642),
        "billboard_gorge": ("TOUCH-UP TONY", "", ink, violet, 0.813, 0.794),
        "ascendant_plaza": (
            "VEHICLE COMPLIANCE",
            "ANNEX, UNOFFICIAL",
            steel,
            white,
            0.09,
            0.55,
        ),
        "pipeworks": ("PIPE DREAMS", "BODYWORK", paint, green, 0.765, 0.94),
        "lantern_row": ("Second Coat", "", burgundy, violet, 0.615, 0.955),
        "slant": ("LEVEL BEST", "REPAIRS", ink, amber, 0.141, 1.033),
        "old_street": ("WET PAINT", "", teal, enamel, 0.255, 1.079),
        "outfall": ("THE DIP TANK", "", basalt, enamel, 0.123, 0.924),
        "crown_terrace": ("Touching Up", "", teal, cream, 0.643, 0.957),
        "aviary": ("Gilding the Lily", "", ink, enamel, 0.937, 0.783),
    }
    for i, p in enumerate(places):
        key = p["district"]
        top, bottom, skin, glow, r, size = designs[key]
        assert (top + " " + bottom).strip().upper() == p["name"].upper()
        panel(0, -0.13, 0, 10.44, 2.21, r, 0.426, brass)
        panel(0, -0.211, 0, 10.297, 2.064, max(0.035, r - 0.064), 0.112, glow)
        panel(0, -0.26, 0, 10.208, 1.979, max(0.023, r - 0.107), 0.061, skin)
        logo(key, -4.024, 0, glow)
        serif = key in (
            "ledger_row",
            "crown_terrace",
            "aviary",
            "lantern_row",
            "tangle_market",
        )
        lettering(
            top,
            0.858,
            -0.319,
            0.247 if bottom else 0.022,
            size * (1.18 if bottom else 1.23),
            glow,
            serif,
        )
        if bottom:
            lettering(
                bottom,
                0.858,
                -0.325,
                -0.523,
                0.476 if len(bottom) > 12 else 0.519,
                enamel,
            )
            for d in [-1, 1]:
                box(0.858 + d * 3.124, -0.314, -0.501, 1.048, 0.058, 0.045, glow)
        for d in [-1, 1]:
            for s in [-1, 1]:
                disc(d * 4.635, -0.271, 0.688 * s, 0.046, 0.049, edge, 6)
        ob = finish(p["id"])
        ob.location = (0, 0, -2.69 * i)


def fan(x, y, z, r):
    disc(x, y, z, r * 1.08, 0.154, iron, 48)
    disc(x, y - 0.14, z, r, 0.058, ink, 48)
    for i in range(9):
        a = i * tau / 9

        def blade(t, u, a=a):
            dist = (0.17 + 0.76 * t) * r
            b = a + 0.52 * t + u * (0.62 - 0.29 * t)
            return (x + dist * cos(b), y - 0.237 - 0.098 * u, z + dist * sin(b))

        for j in range(6):
            mesh(
                [
                    blade(j / 6, 0),
                    blade((j + 1) / 6, 0),
                    blade((j + 1) / 6, 1),
                    blade(j / 6, 1),
                ],
                [(0, 1, 2, 3)],
                steel,
            )
    for j in range(8):
        a = j * tau / 8
        pipe(
            (x, y - 0.401, z),
            (x + r * cos(a), y - 0.401, z + r * sin(a)),
            r * 0.019,
            iron,
        )
    for j in range(5):
        ring(
            x,
            y - 0.389,
            z,
            (0.31 + 0.172 * j) * r,
            r * 0.019,
            brass if j == 4 else iron,
        )
    disc(x, y - 0.341, z, r * 0.243, 0.111, brass)
    disc(x, y - 0.445, z, r * 0.179, 0.055, paint)


def booth():
    # Covered apron, removable turntable and two grated drains.
    box(0, 5.46, -0.423, 15.4, 15.4, 0.76, basalt)
    for j in range(23):
        box(
            (j - 11) * 0.66, 5.46, -0.047, 0.647, 15.31, 0.085, iron if j % 3 else steel
        )
    box(0, -2.24, -0.41, 15.44, 0.16, 0.69, paint)
    hazard(0, -2.36, -0.411, 8.27, 0.374)
    for d in [-1, 1]:
        x = d * 5.61
        box(x, 5.42, 0.007, 0.854, 15.16, 0.02, ink)
        for j in range(81):
            box(x, -2 + j * 0.185, 0.039, 0.843, 0.092, 0.049, steel)
        for q in [-1, 1]:
            box(x + q * 0.44, 5.42, 0.035, 0.051, 15.16, 0.088, brass)
        for j in range(10):
            box(d * 2.014, -1.93 + j * 0.361, 0.013, 0.119, 0.227, 0.026, ochre)
        for j in range(3):
            box(d * (4.77 + j * 0.831), -2.352, -0.415, 0.635, 0.086, 0.152, cream)
    finish("Apron")
    pipe((0, 5.54, 0), (0, 5.54, 0.085), 4.56, iron, 96)
    pipe((0, 5.54, 0.081), (0, 5.54, 0.102), 4.31, paint, 96)
    for r, m in [(4.45, brass), (4.278, steel), (3.94, mint)]:
        hoop(0.104, r, 0.038, m, lambda v: Vector(v) + Vector((0, 5.54, 0)), 96)
    for j in range(48):
        a = j * tau / 48
        box(
            4.116 * cos(a),
            5.54 + 4.116 * sin(a),
            0.113,
            0.15,
            0.081,
            0.026,
            ochre if j % 4 else cream,
            a,
            "Z",
        )
    for d in [-1, 1]:
        box(d * 1.18, 5.54, 0.117, 0.493, 6.84, 0.034, iron)
        for j in range(27):
            box(d * 1.18, 2.328 + j * 0.246, 0.146, 0.376, 0.071, 0.031, steel)
    table = finish("Turntable")
    table.location.y = 5.54
    table.data.transform(Matrix.Translation((0, -5.54, 0)))
    box(0, 12.814, 3.28, 13.78, 0.51, 6.94, iron)
    box(0, 6.34, 6.83, 14.43, 13.19, 0.39, paint)
    for d in [-1, 1]:
        box(6.84 * d, 6.34, 3.42, 0.44, 13.08, 6.84, basalt)
        for j in range(6):
            y = 1.24 + j * 2.039
            box(d * 6.53, y, 3.23, 0.318, 1.971, 6.37, paint)
            box(d * 6.317, y, 2.719, 0.138, 1.73, 4.57, steel)
            for k in range(8):
                box(
                    d * 6.182,
                    y,
                    1.068 + k * 0.419,
                    0.192,
                    1.594,
                    0.164,
                    iron,
                    0.371,
                    "Y",
                )
            box(d * 6.14, y, 5.416, 0.24, 1.65, 0.23, white)
            box(d * 2.02, y, 6.59, 3.81, 1.92, 0.185, iron)
            for s in [-1, 1]:
                box(2.02 * d, y + s * 0.365, 6.44, 3.35, 0.215, 0.165, white)
            box(d * 7.154, y, 3.43, 0.33, 1.941, 6.73, paint)
            box(d * 7.368, y, 3.26, 0.134, 1.677, 4.86, iron)
            for k in range(11):
                box(
                    d * 7.49, y, 1.25 + 0.399 * k, 0.197, 1.53, 0.209, steel, -0.37, "Y"
                )
        for j in range(3):
            x = d * (1.03 + j * 2.148)
            box(x, 12.439, 3.19, 2.077, 0.31, 6.23, paint)
            fan(x, 12.24, 4.918, 0.854)
            for k in range(12):
                box(x, 12.141, 0.588 + 0.249 * k, 1.777, 0.251, 0.118, iron, -0.492)
            box(x, 12.11, 3.723, 1.571, 0.143, 0.123, mint)
        for s in [-1, 1]:
            x = d * (5.461 + s * 0.32)
            pipe((x, 0.25, 5.69), (x, 12.26, 5.69), 0.183, brass, 16)
            for j in range(5):
                pipe(
                    (x, 1 + 2.57 * j, 5.69), (x, 1.13 + 2.57 * j, 5.69), 0.241, iron, 16
                )
        for j in range(4):
            y = 1.79 + j * 3.128
            pipe((d * 5.863, y, 0), (d * 5.863, y, 4.57), 0.142, brass)
            pipe((d * 5.863, y, 4.57), (d * 4.114, y, 6.427), 0.142, brass)
            box(d * 5.506, y, 1.853, 0.119, 0.219, 3.337, mint)
    finish("Extraction")
    for d in [-1, 1]:
        x = d * 5.74
        box(x, -0.009, 3.582, 3.31, 1.149, 7.19, paint)
        panel(x, -0.764, 3.341, 2.816, 6.255, 0.35, 0.267, brass)
        panel(x, -0.832, 3.341, 2.642, 6.105, 0.29, 0.109, basalt)
        fan(x, -0.899, 5.136, 1.085)
        for j, m in enumerate([burgundy, sun, ochre, teal, blue, violet]):
            panel(x, -0.944, 1.11 + 0.446 * j, 1.951, 0.371, 0.117, 0.141, m)
            disc(x + d * 0.728, -0.956, 1.11 + 0.446 * j, 0.074, 0.047, cream)
        hazard(x, -0.919, 0.529, 2.27, 0.31)
        box(d * 4.074, -0.369, 3.126, 0.249, 0.69, 6.32, iron)
        for k in range(7):
            box(d * 4.078, -0.763, 0.56 + k * 0.834, 0.108, 0.069, 0.661, mint)
        for j in range(2):
            pipe(
                (d * (7.328 + j * 0.304), -0.21, 0.16),
                (d * (7.328 + j * 0.304), -0.21, 6.85),
                0.135,
                brass,
                16,
            )
            for z in [0.473, 3.66, 6.58]:
                pipe(
                    (d * (7.328 + j * 0.304), -0.21, z),
                    (d * (7.328 + j * 0.304), -0.21, z + 0.137),
                    0.19,
                    iron,
                    16,
                )
        motor(d * 6.36, -0.737, 7.24, 0.721)
        box(d * 6.36, -0.15, 7.03, 1.98, 1.21, 1.824, iron)
        for j in range(3):
            x = d * (1.18 + j * 1.47)
            box(x, -0.13, 7.656, 0.249, 1.125, 2.32, brass)
        for z in [6.47, 8.662]:
            pipe((0.02 * d, 0, z), (d * 5.622, 0, z), 0.125, iron, 16)
    box(0, -0.072, 6.15, 8.25, 1.124, 0.573, iron)
    for j in range(7):
        box((j - 3) * 1.064, -0.696, 6.146, 0.881, 0.146, 0.132, white)
    finish("Intake")
    # Traverse carriages with spray nozzles and slack return hoses.
    for d in [-1, 1]:
        x = d * 3.81
        pipe((x, 0.57, 5.653), (x, 12.38, 5.653), 0.181, steel, 16)
        for y in [0.672, 12.186]:
            box(x, y, 6.04, 0.533, 0.334, 0.96, iron)
        finish("Track " + str(d))
        box(x, 0, 3.16, 0.361, 0.47, 4.74, iron)
        for z in [1.6, 5.48]:
            box(x + 0.173 * d, -0.533, z, 0.61, 0.591, 0.184, brass)
            for j in range(3):
                disc(x + 0.176 * j * d, -0.711, z, 0.094, 0.129, steel, 8)
        box(x, 0, 5.566, 0.782, 1.72, 0.662, ochre)
        for z in [4.81, 3.649, 2.483, 1.317]:
            box(x, 0, z, 0.493, 0.699, 1.127, paint)
            for q in [-1, 1]:
                box(x, q * 0.371, z, 0.197, 0.056, 0.811, brass)
            pipe((x, 0, z), (d * 3.139, 0, z), 0.217, brass, 16)
            pipe((d * 3.139, 0, z), (d * 2.721, 0, z), 0.136, steel, 16, 0.237)
            pipe((d * 2.72, 0, z), (d * 2.661, 0, z), 0.171, ink, 16)
            disc(x, -0.367, z, 0.141, 0.09, white)
        for j in range(3):
            wire(
                [
                    (
                        x + d * (0.719 * sin(t * pi / 20) + 0.176 * j),
                        -0.48 - 0.149 * j,
                        5.48 - t * 0.194,
                    )
                    for t in range(21)
                ],
                0.066,
                [ink, brass, burgundy][j],
            )
        for j in range(2):
            pipe(
                (x, 0, 1.377 + j * 3.917),
                (x + 0.371 * d, -0.827, 1.377 + j * 3.917),
                0.099,
                steel,
            )
        ob = finish("Spray " + str(d))
        ob.location.y = 4.07


def ball(x, y, z, w, h, m):
    profile(
        [
            (h * sin(t), w * cos(t))
            for t in [-1.561 + j * 3.122 / 16 for j in range(17)]
        ],
        m,
        lambda v: Vector((x, y, z)) + Vector(v),
        24,
    )


def cycle(cargo):
    m = teal if cargo else sun
    for d in [-1, 1]:
        x = 0.556 * d
        ring(x, 0, 0.344, 0.317, 0.027, ink)
        ring(x, 0, 0.344, 0.291, 0.012, steel)
        ring(x, -0.021, 0.344, 0.316, 0.004, cotton)
        for j in range(24):
            a = tau * j / 24
            pipe(
                (x, 0.041 * (-1) ** j, 0.344),
                (x + 0.29 * cos(a), 0, 0.344 + 0.29 * sin(a)),
                0.0019,
                steel,
                5,
            )
        disc(x, 0.087, 0.344, 0.038, 0.174, iron, 12)
        for s in [-1, 1]:
            pipe(
                (x, 0.065 * s, 0.344), (-0.194 if d == -1 else 0.44, 0, 0.788), 0.016, m
            )
            if d == -1:
                pipe((x, 0.065 * s, 0.344), (0, 0, 0.298), 0.013, m)
        wire(
            [
                (
                    x + 0.374 * cos(0.46 + k * 0.15),
                    0,
                    0.344 + 0.374 * sin(0.46 + k * 0.15),
                )
                for k in range(16)
            ],
            0.026,
            brass,
        )
        pipe((x, 0, 0.344), (x - 0.32, 0, 0.542), 0.007, brass)
    wire(
        [(0, 0, 0.298), (-0.194, 0, 0.788), (0.44, 0, 0.73), (0, 0, 0.298)],
        0.023,
        m,
        12,
    )
    pipe((-0.194, 0, 0.788), (-0.249, 0, 0.928), 0.019, steel)
    panel(-0.251, -0.087, 0.93, 0.257, 0.067, 0.032, 0.174, wood)
    pipe((0.44, 0, 0.731), (0.368, 0, 0.996), 0.023, steel)
    wire(
        [
            (0.277, -0.301, 0.985),
            (0.411, -0.199, 1.034),
            (0.368, 0, 0.996),
            (0.411, 0.199, 1.034),
            (0.277, 0.301, 0.985),
        ],
        0.014,
        steel,
    )
    for d in [-1, 1]:
        pipe((0.35, 0.259 * d, 1.016), (0.226, 0.362 * d, 0.974), 0.023, wood)
        pipe((0, 0.081 * d, 0.298), (0.146 * d, 0.081 * d, 0.298), 0.013, brass)
        box(0.146 * d, 0.128 * d, 0.298, 0.061, 0.113, 0.027, iron)
    ring(0, -0.081, 0.298, 0.089, 0.009, steel)
    ring(-0.556, -0.081, 0.344, 0.045, 0.008, steel)
    for d in [-1, 1]:
        pipe(
            (-0.556, -0.081, 0.344 + 0.045 * d),
            (0, -0.081, 0.298 + 0.089 * d),
            0.006,
            ink,
        )
    disc(0, 0.098, 0.298, 0.033, 0.204, iron)
    pipe((-0.084, 0, 0.326), (-0.193, 0.209, 0.008), 0.009, iron)
    pipe((0.448, 0, 0.829), (0.547, 0, 0.829), 0.041, iron)
    pipe((0.545, 0, 0.829), (0.571, 0, 0.829), 0.032, cream)
    wire(
        [
            (0.31, -0.288, 0.995),
            (0.47, -0.179, 0.82),
            (0.622, -0.135, 0.74),
            (0.485, -0.045, 0.66),
        ],
        0.006,
        ink,
    )
    if cargo:
        for d in [-1, 1]:
            pipe((-0.556, 0.067 * d, 0.344), (-0.716, 0.121 * d, 0.744), 0.011, brass)
            pipe((-0.194, 0, 0.768), (-0.756, 0.12 * d, 0.748), 0.012, brass)
        box(-0.593, 0, 0.769, 0.447, 0.392, 0.041, wood)
        for j in range(3):
            for d in [-1, 1]:
                box(-0.593, 0.19 * d, 0.82 + j * 0.071, 0.443, 0.027, 0.054, wood)
                box(-0.593 + 0.204 * d, 0, 0.82 + j * 0.071, 0.028, 0.36, 0.054, wood)
        for i in range(4):
            ball(
                -0.68 + 0.155 * (i % 2),
                0.145 * (i // 2) - 0.078,
                0.921,
                0.081,
                0.104,
                ochre if i % 2 else sage,
            )


def crate(kind):
    box(0, 0, 0.038, 0.91, 0.664, 0.076, wood)
    for d in [-1, 1]:
        for s in [-1, 1]:
            box(0.418 * d, 0.284 * s, 0.259, 0.074, 0.07, 0.496, brass)
        for i in range(4):
            z = 0.119 + i * 0.108
            box(0, 0.334 * d, z, 0.96, 0.035, 0.089, wood)
            box(0.467 * d, 0, z, 0.036, 0.631, 0.089, wood)
            for s in [-1, 1]:
                disc(0.421 * s, 0.334 * d - 0.018, z, 0.012, 0.008, steel, 6)
    if kind == "Melon crate":
        for i in range(6):
            x = 0.275 * (i % 3 - 1)
            y = 0.263 * (i // 3 - 0.5)
            ball(x, y, 0.303, 0.134, 0.23, sage if i % 2 else leaf)
            for j in range(6):
                a = j * tau / 6
                wire(
                    [
                        (
                            x + 0.134 * cos(t) * cos(a),
                            y + 0.134 * cos(t) * sin(a),
                            0.303 + 0.23 * sin(t),
                        )
                        for t in [-1.37, -0.91, -0.47, 0, 0.47, 0.91, 1.37]
                    ],
                    0.007,
                    leaf if i % 2 else sage,
                    5,
                )
            pipe((x, y, 0.519), (x + 0.033, y, 0.581), 0.012, wood)
    if kind == "Bottle crate":
        for i in range(12):
            x = 0.202 * (i % 4 - 1.5)
            y = 0.189 * (i // 4 - 1)
            profile(
                [
                    (0.076, 0.077),
                    (0.41, 0.077),
                    (0.477, 0.034),
                    (0.572, 0.029),
                    (0.587, 0.036),
                    (0.605, 0.036),
                    (0.605, 0.021),
                    (0.57, 0.021),
                ],
                teal if i % 3 else burgundy,
                lambda v, x=x, y=y: Vector(v) + Vector((x, y, 0)),
                16,
            )
            pipe((x, y, 0.562), (x, y, 0.601), 0.037, brass, 12)
    if kind == "Slat crate":
        for i in range(6):
            box((i - 2.5) * 0.156, 0, 0.522, 0.149, 0.696, 0.03, wood)
    panel(0, -0.369, 0.259, 0.496, 0.141, 0.024, 0.024, brass)
    panel(0, -0.378, 0.259, 0.47, 0.116, 0.017, 0.011, ink)
    lettering(
        {"Bottle crate": "RETURN", "Melon crate": "TANGLE", "Slat crate": "07"}[kind],
        0,
        -0.387,
        0.259,
        0.091,
        cotton,
    )
    for d in [-1, 1]:
        disc(d * 0.214, -0.384, 0.259, 0.011, 0.008, steel, 6)


def pot(flowers):
    profile(
        [
            (0, 0.14),
            (0.023, 0.165),
            (0.307, 0.221),
            (0.315, 0.243),
            (0.367, 0.243),
            (0.367, 0.199),
            (0.32, 0.199),
            (0.041, 0.137),
        ],
        brick if flowers else teal,
    )
    pipe((0, 0, 0.283), (0, 0, 0.322), 0.194, basalt, 32)
    hoop(0.322, 0.241, 0.009, brass)
    for j in range(28):
        a = j * 2.407
        u = Vector((cos(a), sin(a), 0))
        v = Vector((-sin(a), cos(a), 0))
        h = rng.uniform(0.231, 0.525) if flowers else rng.uniform(0.397, 1.167)
        r = rng.uniform(0.107, 0.46)
        pts = []
        for t in range(9):
            q = t / 8
            c = u * (0.047 + r * q * q) + Vector(
                (0, 0, 0.315 + h * (1.52 * q - 0.59 * q * q))
            )
            w = 0.004 + 0.064 * sin(q * pi)
            pts.extend([c - v * w, c + Vector((0, 0, w * 0.33)), c + v * w])
        mesh(
            pts,
            [(i, i + 3, i + 4, i + 1) for i in range(24) if i % 3 != 2],
            leaf if j % 3 else sage,
        )
        if flowers and j % 3 == 0:
            for k in range(6):
                a = k * tau / 6
                ball(
                    c.x + 0.037 * cos(a),
                    c.y + 0.037 * sin(a),
                    c.z,
                    0.032,
                    0.023,
                    sun if j % 2 else ivory,
                )
            ball(*c, 0.029, 0.042, ochre)


def clutter():
    def put(title):
        ob = finish(title)
        i = len(sc.objects) - 1
        ob.location = ((i % 5 - 2) * 2.26, (i // 5) * 2.08, 0)

    for cargo in [False, True]:
        cycle(cargo)
        put("Delivery bicycle" if cargo else "Road bicycle")
    for k in ["Slat crate", "Melon crate", "Bottle crate"]:
        crate(k)
        put(k)
    for flowers in [False, True]:
        pot(flowers)
        put("Marigolds" if flowers else "Fern")
    for high in [False, True]:
        for d in [-1, 1]:
            for s in [-1, 1]:
                pipe(
                    (d * 0.213, s * 0.217, 0.022),
                    (d * 0.167, s * 0.166, 0.463),
                    0.026,
                    steel,
                )
                pipe(
                    (d * 0.213, s * 0.217, 0), (d * 0.211, s * 0.214, 0.046), 0.034, ink
                )
            if high:
                pipe((d * 0.18, 0.179, 0.354), (d * 0.18, 0.294, 0.908), 0.025, steel)
                box(0, 0.27, 0.75 + d * 0.067, 0.473, 0.045, 0.119, wood, -0.21)
        hoop(0.19, 0.277, 0.019, steel)
        if high:
            for j in range(5):
                box(0, (j - 2) * 0.098, 0.473, 0.488, 0.091, 0.044, wood)
        else:
            pipe((0, 0, 0.441), (0, 0, 0.499), 0.278, wood, 32)
            hoop(0.458, 0.277, 0.012, brass)
        put("Cafe chair" if high else "Shop stool")
    profile(
        [
            (0, 0.274),
            (0.046, 0.298),
            (0.831, 0.338),
            (0.852, 0.351),
            (0.891, 0.351),
            (0.891, 0.31),
            (0.831, 0.31),
            (0.046, 0.251),
        ],
        steel,
    )
    for z in [0.071, 0.35, 0.79, 0.87]:
        hoop(z, 0.294 + 0.051 * z, 0.017, iron)
    for j in range(24):
        a = j * tau / 24
        pipe(
            (0.3 * cos(a), 0.3 * sin(a), 0.061),
            (0.336 * cos(a), 0.336 * sin(a), 0.8),
            0.009,
            steel,
        )
    profile([(0.876, 0.368), (0.915, 0.369), (0.973, 0.201), (0.979, 0.004)], paint)
    wire(
        [(-0.094, 0, 0.97), (-0.094, 0, 1.061), (0.094, 0, 1.061), (0.094, 0, 0.97)],
        0.017,
        brass,
    )
    put("Dustbin")
    box(0, 0, 0.526, 1.369, 0.776, 0.797, teal)
    for s in [-1, 1]:
        for d in [-1, 1]:
            ring(s * 0.535, d * 0.337, 0.101, 0.077, 0.024, ink)
            disc(s * 0.535, d * 0.337 + 0.019, 0.101, 0.068, 0.04, steel)
        box(0, 0.387 * s, 0.937, 1.465, 0.05, 0.113, brass)
        box(0, 0.211 * s, 1.039, 1.469, 0.447, 0.069, iron, -0.16 * s)
        box(0.552 * s, -0.432, 0.538, 0.081, 0.024, 0.216, ochre, -0.428, "Y")
    for j in range(7):
        box(0.18 * (j - 3), -0.403, 0.509, 0.051, 0.066, 0.627, paint)
    put("Wheeled skip")
    box(0, 0, 0.511, 1.427, 0.559, 1.022, paint)
    for d in [-1, 1]:
        fan(0.356 * d, -0.277, 0.511, 0.312)
    for j in range(8):
        box(0, (j - 3.5) * 0.067, 1.032, 1.39, 0.037, 0.034, steel)
    for d in [-1, 1]:
        pipe((0.695 * d, 0, 0.22), (0.851 * d, 0, 0.22), 0.041, brass)
        pipe((0.845 * d, 0, 0.195), (0.845 * d, 0, 0.886), 0.051, brass)
    put("Twin extractor")
    box(0, 0, 0.489, 1.166, 0.281, 0.978, iron)
    for j in range(9):
        box(0, -0.193, 0.102 + j * 0.101, 1.046, 0.179, 0.041, steel, -0.33)
    for d in [-1, 1]:
        box(d * 0.562, -0.178, 0.496, 0.067, 0.146, 0.961, brass)
    put("Wall louvre")
    for dish in [False, True]:
        pipe((0, 0, 0), (0, 0, 0.113), 0.224, iron, 16)
        pipe((0, 0, 0.104), (0, 0, 0.756 if dish else 2.048), 0.033, steel)
        if dish:

            def receiver(v):
                return Vector(
                    (
                        v[0],
                        v[1] * 0.613 - v[2] * 0.79,
                        0.898 + v[1] * 0.79 + v[2] * 0.613,
                    )
                )

            profile(
                [
                    (0.006, 0.001),
                    (0.012, 0.219),
                    (0.071, 0.436),
                    (0.188, 0.642),
                    (0.211, 0.635),
                    (0.097, 0.431),
                    (0.038, 0.214),
                    (0.031, 0.001),
                ],
                ivory,
                receiver,
            )
            hoop(0.196, 0.641, 0.015, brass, receiver)
            for i in range(3):
                a = tau * i / 3
                pipe(
                    receiver((0.537 * cos(a), 0.537 * sin(a), 0.139)),
                    receiver((0, 0, 0.547)),
                    0.012,
                    steel,
                )
            pipe(receiver((0, 0, 0.501)), receiver((0, 0, 0.628)), 0.066, teal)
            wire([(0, 0, 0.282), (0.23, 0.06, 0.589), (0.03, 0.038, 0.887)], 0.018, ink)
        else:
            pipe((0, -0.651, 1.886), (0, 0.651, 1.886), 0.028, iron)
            for j in range(9):
                w = 0.693 - 0.041 * j
                pipe(
                    (-w, 0.151 * (j - 4), 1.914),
                    (w, 0.151 * (j - 4), 1.914),
                    0.014,
                    steel,
                )
                box(0, 0.151 * (j - 4), 1.915, 0.077, 0.053, 0.076, brass)
            wire(
                [
                    (0, 0.47, 1.9),
                    (-0.12, 0.315, 1.213),
                    (0, 0, 0.976),
                    (0.053, 0, 0.085),
                ],
                0.011,
                ink,
            )
            ball(0, 0, 2.081, 0.053, 0.089, stop)
        put("Receiver dish" if dish else "Television aerial")
    profile(
        [
            (0, 0.161),
            (0.037, 0.167),
            (0.384, 0.167),
            (0.391, 0.183),
            (0.409, 0.183),
            (0.409, 0.146),
            (0.383, 0.146),
            (0.042, 0.14),
        ],
        steel,
    )
    pipe((0, 0, 0.066), (0, 0, 0.307), 0.17, teal, 40)
    pipe((0, 0, 0.369), (0, 0, 0.38), 0.146, sun, 40)
    for j in range(11):
        a = tau * j / 11
        x, y = 0.169 * cos(a), 0.169 * sin(a)
        pipe((x, y, 0.406), (x, y, rng.uniform(0.128, 0.332)), 0.011, sun)
    wire(
        [
            (
                0.179 * cos(pi * j / 22),
                -0.041 * sin(pi * j / 22),
                0.281 + 0.289 * sin(pi * j / 22),
            )
            for j in range(23)
        ],
        0.006,
        steel,
    )
    lettering("07", 0, -0.176, 0.182, 0.113, enamel)
    put("Paint pail")
    for d in [-1, 1]:
        ring(-0.286, 0.228 * d, 0.118, 0.091, 0.027, ink)
        disc(-0.286, 0.228 * d + 0.031, 0.118, 0.072, 0.062, brass)
        pipe((0.326, d * 0.138, 0), (0.326, d * 0.138, 0.23), 0.031, iron)
    pipe((-0.286, -0.244, 0.118), (-0.286, 0.244, 0.118), 0.024, steel)
    pipe((-0.287, 0, 0.298), (0.298, 0, 0.298), 0.173, burgundy, 32)
    for d in [-1, 1]:
        ball(0.29 * d, 0, 0.298, 0.158, 0.166, burgundy)
    box(0, 0, 0.496, 0.593, 0.351, 0.063, steel)
    for j in range(8):
        box(-0.124, 0, 0.537 + j * 0.027, 0.22, 0.231, 0.018, iron)
    pipe((0.037, 0, 0.598), (0.286, 0, 0.598), 0.113, paint, 16)
    disc(0.184, -0.131, 0.731, 0.093, 0.065, brass)
    disc(0.184, -0.197, 0.731, 0.077, 0.013, cotton)
    pipe((0.184, -0.218, 0.731), (0.139, -0.218, 0.772), 0.006, ink)
    wire(
        [
            (-0.127, 0, 0.713),
            (-0.127, -0.161, 0.824),
            (0.164, -0.161, 0.819),
            (0.164, -0.161, 0.759),
        ],
        0.014,
        brass,
    )
    pipe((-0.212, -0.119, 0.564), (-0.212, -0.261, 0.564), 0.021, brass)
    for j in range(4):
        ring(-0.146, -0.142 - j * 0.023, 0.362, 0.217, 0.012, ink)
    put("Air compressor")
    for d in [-1, 1]:
        for s in [-1, 1]:
            ring(0.377 * d, 0.209 * s, 0.078, 0.061, 0.017, ink)
            disc(0.377 * d, 0.209 * s + 0.019, 0.078, 0.043, 0.038, steel)
        pipe((0.377 * d, -0.232, 0.087), (0.377 * d, 0.232, 0.087), 0.026, steel)
        pipe((0.417 * d, 0, 0.085), (0.417 * d, 0, 0.204), 0.032, steel)
    box(0, 0, 0.211, 0.967, 0.609, 0.091, iron)
    box(0, 0, 0.554, 0.91, 0.566, 0.612, paint)
    for j in range(5):
        z = 0.313 + j * 0.119
        box(0, -0.311, z, 0.837, 0.067, 0.104, burgundy)
        box(0, -0.352, z + 0.023, 0.754, 0.028, 0.021, brass)
    box(0, 0, 0.896, 0.976, 0.637, 0.072, wood)
    wire(
        [
            (0.446, -0.242, 0.69),
            (0.597, -0.242, 0.759),
            (0.597, 0.242, 0.759),
            (0.446, 0.242, 0.69),
        ],
        0.027,
        steel,
    )
    put("Tool chest")
    box(0, 0, 0.035, 0.47, 0.47, 0.07, ink)
    profile(
        [
            (0.07, 0.186),
            (0.078, 0.184),
            (0.66, 0.047),
            (0.675, 0.047),
            (0.676, 0.033),
            (0.092, 0.159),
        ],
        sun,
        n=32,
    )
    for z in [0.262, 0.443]:
        pipe(
            (0, 0, z),
            (0, 0, z + 0.077),
            0.206 - 0.235 * z,
            cotton,
            32,
            0.188 - 0.235 * z,
        )
    put("Safety cone")
    for j in range(3):
        a = j * tau / 3
        pipe((0.361 * cos(a), 0.361 * sin(a), 0.012), (0, 0, 0.413), 0.021, ochre)
    pipe((0, 0, 0.251), (0, 0, 1.341), 0.027, steel)
    panel(0, -0.031, 1.444, 0.531, 0.319, 0.043, 0.136, ochre)
    panel(0, -0.061, 1.444, 0.474, 0.269, 0.039, 0.05, ink)
    for j in range(3):
        box(0, -0.072, 1.444 + 0.067 * (j - 1), 0.398, 0.024, 0.038, cream)
    wire(
        [
            (0.154, 0.063, 1.31),
            (0.224, 0.015, 0.934),
            (0.009, 0.051, 0.467),
            (0.128, 0.181, 0.016),
        ],
        0.011,
        ink,
    )
    put("Tripod lamp")


if __name__ == "__main__":
    name = sys.argv[-1]
    if name == "shop_signs":
        signs()
    elif name == "booth":
        booth()
    elif name == "clutter":
        clutter()
    else:
        raise ValueError(name)
    export(name, list(sc.objects), here)
    bpy.ops.wm.save_as_mainfile(filepath=str(here / (name + ".blend")), compress=True)
