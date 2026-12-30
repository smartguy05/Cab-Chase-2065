"""Flying Metro. Run from this directory with bash run.sh."""

import sys, json
from math import sin, cos, pi, tau
from pathlib import Path
from mathutils.bvhtree import BVHTree

import bpy
from mathutils import Vector

sys.dont_write_bytecode = True
root = Path(__file__).resolve().parent
args = sys.argv[2:]
sys.argv = ["build.py", "--", str(root)]
sys.path[:0] = [str(root.parent / folder) for folder in ("", "highline", "civic")]
from highline import Hull
from finish import surface
from workshop_finish import finish_work, yard

steel = (0.23, 0.27, 0.29)
ink = (0.017, 0.024, 0.029)
rubber = (0.033, 0.039, 0.045)
brass = (0.68, 0.36, 0.084)
cream = (0.88, 0.73, 0.45)
teal = (0.013, 0.185, 0.177)
gold = (0.69, 0.325, 0.024)
sides = (-1, 1)


def loft(name, c, rings, smooth=False):
    """Parallel perimeter loops, counterclockwise about the extrusion axis."""
    if "audit" in args:
        n = len(rings[0])
        pts = sum(rings, [])
        fs = [list(range(n)), list(range(len(pts) - n, len(pts)))]
        for i in range(0, len(pts) - n, n):
            for j in range(n):
                a, b = i + j, i + (j + 1) % n
                fs.append((a, b, b + n, a + n))
        solids.append((name, pts[0], BVHTree.FromPolygons(pts, fs, epsilon=0.00001)))
    verts, faces = parts.setdefault((name, c), ([], []))
    n = len(rings[0])
    start = len(verts)
    for ring in rings:
        verts.extend(ring)
    faces.append((list(reversed(range(start, start + n))), False))
    for i in range(start, len(verts) - n, n):
        for j in range(n):
            a, b = i + j, i + (j + 1) % n
            faces.append(
                ((a, b, b + n, a + n), smooth and j not in (n // 2 - 1, n - 1))
            )
    faces.append((list(range(len(verts) - n, len(verts))), False))


def rect(x, y, w, d, r=0, k=1):
    if not r:
        return [
            (x + a * w / 2, y + b * d / 2)
            for a, b in [(1, -1), (1, 1), (-1, 1), (-1, -1)]
        ]
    return [
        (x + a * (w / 2 - r) + r * cos(t), y + b * (d / 2 - r) + r * sin(t))
        for j, (a, b) in enumerate([(1, 1), (-1, 1), (-1, -1), (1, -1)])
        for t in [(j + i / k) * pi / 2 for i in range(k + 1)]
    ]


def box(name, c, x, y, z, l, w, h, r=0, lean=0):
    p = rect(x, y, l, w, 0 if far else r)
    loft(name, c, [[(a + s * lean / 2, b, z + s * h / 2) for a, b in p] for s in sides])


def panel(name, c, x, y, z, l, w, h, r=0.08):
    p = rect(
        x,
        z,
        l,
        h,
        0 if far else r,
        1
        if name
        in ("Seat", "Apron inset", "Door gasket", "Door leaf", "Coat", "Door light")
        else 2,
    )
    loft(name, c, [[(a, y - s * w / 2, b) for a, b in p] for s in sides])


def drum(name, c, y, z, profile, n=12):
    loft(
        name,
        c,
        [
            [(x, y + r * cos(i * tau / n), z + r * sin(i * tau / n)) for i in range(n)]
            for x, r in profile
        ],
        True,
    )


def deck(c):
    box("Keel", rubber, 0, 0, 0.49, 20.5, 2.55, 0.44, 0.21)
    for s in sides:
        box("Lift spine", ink, 0, s * 1.28, 0.33, 20.4, 0.57, 0.36, 0.21)
        box("Lift ribbon", H.lift, 0, s * 1.28, 0.15, 20.22, 0.51, 0.18, 0.21)
        box("Shoe", steel, 0, s * 1.28, 0.05, 20.08, 0.36, 0.10, 0.16)
        if far:
            continue
        for x in (-9, -6, -3, 0, 3, 6, 9):
            box("Clamp", steel, x, s * 1.29, 0.4, 0.32, 0.63, 0.38)
            box("Cell", c, x, s * 0.54, 0.32, 2.88, 1, 0.4)
            box("Heat sink", ink, x, s * 0.54, 0.11, 2.48, 0.64, 0.06, 0.03)
            for j in sides:
                box("Return", steel, x + j * 0.81, s * 0.54, 0.08, 0.13, 0.7, 0.06)
        box("Belly light", H.lift, 0, s * 0.064, 0.261, 19, 0.08, 0.122)


def joint(s, freight=False):
    if freight:
        box("Drawbar", steel, 11.05 * s, 0, 0.86, 0.49, 0.52, 0.42)
        box("Knuckle", rubber, 11.208 * s, 0, 0.86, 0.183998, 0.89, 0.54, 0.08)
        if not far:
            for j in sides:
                drum(
                    "Buffer",
                    steel,
                    j * 1.19,
                    0.85,
                    sorted(
                        [
                            (s * x, r)
                            for x, r in [
                                (10.94, 0.18),
                                (11.2, 0.15),
                                (11.21, 0.225),
                                (11.26, 0.225),
                            ]
                        ]
                    ),
                )
    else:
        box("Gangway", ink, 11.10 * s, 0, 2.08, 0.399998 if far else 0.35, 2.47, 2.71)
        if not far:
            p = rect(0, 2.08, 2.99, 3.14, 0.32, 2)
            box("Meeting flange", rubber, s * 11.265, 0, 2.08, 0.047, 2.67, 2.896)
            for j in sides:
                box(
                    "Face seal",
                    ink,
                    s * 11.279,
                    j * 1.166,
                    2.08,
                    0.041998,
                    0.282,
                    2.882,
                )
                box(
                    "Lintel",
                    ink,
                    s * 11.279,
                    0,
                    2.08 + j * 1.354,
                    0.041998,
                    2.052,
                    0.178,
                )
                box(
                    "Passage door",
                    steel,
                    s * 11.281,
                    j * 0.507,
                    2.08,
                    0.025,
                    0.985,
                    2.515,
                )
                box(
                    "Passage window",
                    H.glass,
                    s * 11.29,
                    j * 0.507,
                    2.476,
                    0.015,
                    0.751,
                    1.07,
                )
                box("Kick plate", ink, s * 11.291, j * 0.507, 1.02, 0.017, 0.945, 0.254)
            loft(
                "Concertina",
                (0.077, 0.084, 0.097),
                [
                    [
                        (s * (10.982 + 0.031 * i), y * f, 2.08 + (z - 2.08) * f)
                        for y, z in p
                    ]
                    for i in (range(11) if s > 0 else reversed(range(11)))
                    for f in [0.91 if i % 2 == 0 else 1]
                ],
            )
    for j in sides:
        box(
            "Shunt lamp",
            H.head if s * direction > 0 else H.tail,
            s * 10.91,
            j * 1.55,
            1.04,
            0.18,
            0.16,
            0.16,
        )


def shell(name, c, levels):
    # Rows describe the brow, belt and chine at successive waterlines.
    rings = []
    for z, w, x in levels:
        n = 2 if far else 6
        r = min(w * 0.85, 0.36 if middle else 1.38)
        p = [
            (x - r + r * cos(i * pi / 2 / n), w - r + r * sin(i * pi / 2 / n))
            for i in range(n + 1)
        ]
        p += [(-10.77 * min(w / 1.76, 1), w), (-11 * min(w / 1.76, 1), w - 0.23)]
        rings.append([(a, b, z) for a, b in p + [(a, -b) for a, b in p[::-1]]])
    loft(name, c, rings, True)


def passengers():
    deck(teal)
    joint(-1)
    if middle:
        joint(1)
    shell(
        "Skirt", teal, [(0.45, 1.48, 10.31), (0.73, 1.76, 10.84), (1.61, 1.76, 10.97)]
    )
    shell("Waist", cream, [(1.61, 1.76, 10.97), (1.84, 1.76, 10.93)])
    shell(
        "Panorama",
        H.glass,
        [(1.84, 1.76, 10.92), (3.18, 1.76, 10.32 if not middle else 10.97)],
    )
    shell(
        "Crown",
        cream,
        [
            (3.18, 1.76, 10.36 if not middle else 10.97),
            (3.48, 1.76, 10.22 if not middle else 10.97),
            (3.74, 1.51, 9.95 if not middle else 10.73),
            (3.81, 1.17, 9.7 if not middle else 10.55),
        ],
    )
    if not far:
        shell("Pinstripe", brass, [(1.52, 1.765, 10.97), (1.61, 1.765, 10.98)])
        shell("Chin", steel, [(0.74, 1.766, 10.87), (0.88, 1.766, 10.91)])
    if not middle:
        lamp = H.tail if direction < 0 else H.head
        box("Pilot housing", ink, 10.82, 0, 1.29, 0.28, 1.76, 0.41, 0.13)
        box("Pilot bar", lamp, 10.961, 0, 1.3, 0.078, 1.47, 0.205, 0.035)
        box("Route socket", teal, 10.21, 0, 3.35, 0.32, 1.62, 0.35, 0.12)
        box("Route blank", H.head, 10.371, 0, 3.35, 0.04, 1.36, 0.21)
        if not far:
            for j in sides:
                for k in range(4):
                    box(
                        "Roof flute",
                        steel,
                        (-5 if j < 0 else 4),
                        k * 0.265 - 0.395,
                        3.987,
                        3.98,
                        0.11,
                        0.026,
                        0.04,
                    )
                box("Pilot vent", ink, 10.875, j * 0.486, 0.997, 0.092, 0.835, 0.145)
                for k in range(5):
                    box(
                        "Tooth",
                        brass,
                        10.916,
                        j * (0.17 + 0.15 * k),
                        0.996,
                        0.045,
                        0.047,
                        0.159,
                    )
            box("Screen divider", brass, 10.62, 0, 2.5, 0.09, 0.074, 1.36, lean=-0.6)
            for s in sides:
                y = s * 0.89
                drum("Escutcheon", brass, y, 1.29, [(10.65, 0.285), (10.94, 0.26)])
                drum("Projector", lamp, y, 1.29, [(10.93, 0.203), (10.994, 0.18)])
                for j in range(3):
                    box(
                        "Speed line",
                        brass,
                        9.175,
                        s * 1.768,
                        1.32 - j * 0.12,
                        0.932,
                        0.044,
                        0.048,
                    )
    for s in sides:
        if far:
            box("Rail", brass, 0, s * 1.78, 1.57, 20, 0.04, 0.1)
        else:
            box(
                "Rail",
                brass,
                0 if middle else -0.59,
                s * 1.762,
                1.57,
                21.36 if middle else 20.23,
                0.035,
                0.09,
            )
            box("Cantrail", teal, -0.88, s * 1.77, 3.21, 19.6, 0.04, 0.085)
            for i in range(9):
                x = -9.32 + i * 2.14
                panel(
                    "Apron inset",
                    (0.012, 0.128, 0.126),
                    x,
                    s * 1.76,
                    1.131,
                    2.07,
                    0.018,
                    0.62,
                )
                if i % 3 == 0:
                    for j in range(6):
                        box(
                            "Louvre",
                            rubber,
                            x + j * 0.15 - 0.4,
                            s * 1.772,
                            1.14,
                            0.075,
                            0.018,
                            0.34,
                            lean=0.11,
                        )
        doors = [-9.55, -0.85, 7.85] if not middle else [-9.55, 0, 9.55]
        for x in doors:
            panel("Door gasket", ink, x, s * 1.772, 1.99, 1.72, 0.023, 2.65, 0.11)
            if far:
                box("Door leaf", teal, x, s * 1.787, 1.98, 1.61, 0.016, 2.54)
                for j in sides:
                    box(
                        "Door light",
                        H.head,
                        x + j * 0.397,
                        s * 1.795,
                        2.46,
                        0.555,
                        0.01,
                        1.18,
                    )
            else:
                for j in sides:
                    a = x + j * 0.409
                    panel(
                        "Door leaf", teal, a, s * 1.783, 1.985, 0.78, 0.02, 2.54, 0.066
                    )
                    panel(
                        "Door light",
                        H.head,
                        a,
                        s * 1.794,
                        2.46,
                        0.55,
                        0.012,
                        1.18,
                        0.135,
                    )
                    box("Pull", brass, x + j * 0.12, s * 1.795, 1.55, 0.056, 0.01, 0.38)
                box("Threshold", brass, x, s * 1.786, 0.729, 1.64, 0.028, 0.092)
        for a, b in zip(doors, doors[1:]):
            step = (b - a - 1.84) / 4
            for i in range(4):
                x = a + 0.92 + (i + 0.5) * step
                panel(
                    "Saloon",
                    H.head,
                    x,
                    s * 1.755,
                    2.48,
                    step - 0.105,
                    0.042,
                    1.18,
                    0.16,
                )
                if far:
                    continue
                for j in sides:
                    panel(
                        "Seat",
                        (0.098, 0.043, 0.029),
                        x + j * 0.48,
                        s * 1.776,
                        2.07,
                        0.4,
                        0.032,
                        0.405,
                        0.09,
                    )
                pattern = (i + int(a) + s + int(middle)) % 5
                if pattern in (0, 3):
                    panel(
                        "Seated",
                        ink,
                        x + (0.48 if pattern else -0.47),
                        s * 1.782,
                        2.328,
                        0.23,
                        0.032,
                        0.265,
                        0.103,
                    )
                if pattern in (1, 2, 3):
                    q = x + (0.18 if pattern == 2 else -0.104) * s
                    h = 2.57 + 0.091 * pattern
                    panel(
                        "Coat",
                        ink,
                        q,
                        s * 1.779,
                        (1.85 + h) / 2,
                        0.29 + pattern * 0.049,
                        0.031,
                        h - 1.85,
                        0.118,
                    )
                    if pattern == 1:
                        box(
                            "Raised arm",
                            ink,
                            q + 0.219,
                            s * 1.78,
                            2.737,
                            0.091,
                            0.023,
                            0.69,
                            lean=0.176,
                        )
                    panel(
                        "Commuter",
                        ink,
                        q - 0.034 * s,
                        s * 1.783,
                        h + 0.112,
                        0.25,
                        0.031,
                        0.314,
                        0.12,
                    )
                box("Stanchion", brass, x - 0.57, s * 1.772, 2.48, 0.029, 0.029, 1.21)
        if not far:
            for x in [-10.55, 10.55] if middle else [-10.55, 8.93]:
                box("Pillar", cream, x, s * 1.76, 2.49, 0.36, 0.066, 1.41)
    for x in [-7, 0, 7] if middle else [-5, 4]:
        box(
            "Cooler",
            teal,
            x,
            0,
            3.851,
            3 if middle else 4.8,
            1.78,
            0.298 if far else 0.28,
            0.4,
        )
        if far:
            continue
        for s in sides:
            if x < 0:
                box("Roof conduit", brass, 0, s * 1.11, 3.83, 18, 0.09, 0.105, 0.04)
            if middle:
                box("Vent", ink, x + s * 0.68, 0, 3.99, 1.25, 1.41, 0.01, 0.27)
                for i in range(7):
                    box(
                        "Vane",
                        steel,
                        x + s * 0.68 + (i - 3) * 0.15,
                        0,
                        3.996,
                        0.065,
                        1.24,
                        0.008,
                    )
            else:
                box("Vent", ink, x, s * 0.89, 3.879, 4, 0.025, 0.15)
                for i in range(14):
                    box(
                        "Vane",
                        steel,
                        x + (i - 6.5) * 0.28,
                        s * 0.905,
                        3.88,
                        0.12,
                        0.035,
                        0.164,
                    )


def freight():
    deck(gold)
    joint(-1, True)
    if not engine:
        joint(1, True)
    box("Bed", rubber, 0, 0, 0.795, 21.91 if engine else 22, 3.32, 0.55, 0.12)
    for s in sides:
        box("Channel", steel, 0, s * 1.652, 0.795, 21.946, 0.25, 0.41, 0.05)
        box("Flange", gold, 0, s * 1.69, 1.011, 21.96 if engine else 22, 0.22, 0.12)
        if not far:
            for i in range(22):
                box("Web", ink, i - 10.5, s * 1.776, 0.789, 0.855, 0.022, 0.23, 0.01)
    if engine:
        locomotive()
        return
    for s, c in [(-1, (0.53, 0.088, 0.035)), (1, (0.78, 0.371, 0.048))]:
        x = 5.31 * s
        box("Container", c, x, 0, 2.49, 10.16, 3.06, 2.9, 0.09)
        for j in sides:
            y = j * 1.558
            for z in (1.19, 3.87):
                box("Hem", c, x, y, z, 10.2, 0.166, 0.14)
            for a in sides:
                q = x + 5.095 * a
                box("Corner post", rubber, q, j * 1.62, 2.525, 0.21, 0.27, 2.95, 0.042)
                if far:
                    continue
                for z in (1.25, 3.82):
                    box("Twist lock", gold, q, j * 1.678, z, 0.3, 0.24, 0.28, 0.03)
                    box("Casting", ink, q, j * 1.796, z, 0.159, 0.008, 0.12)
                box(
                    "Brace",
                    steel,
                    q - a * 0.45,
                    j * 1.69,
                    1.53,
                    0.14,
                    0.137,
                    1.14,
                    lean=0.84 * a,
                )
            if far:
                continue
            for i in range(25):
                q = x + (i - 12) * 0.39
                box(
                    "Swage",
                    tuple(v * 0.85 for v in c),
                    q,
                    y,
                    2.53,
                    0.21,
                    0.121,
                    2.52,
                    0.049,
                )
            box("Cargo seal", rubber, x + s * 5.08, j * 0.74, 2.525, 0.061, 1.46, 2.65)
            box("End door", c, x + s * 5.12, j * 0.74, 2.525, 0.05, 1.39, 2.56)
            for a in sides:
                box(
                    "Locking rod",
                    steel,
                    x + s * 5.164,
                    j * 0.74 + a * 0.45,
                    2.525,
                    0.066,
                    0.066,
                    2.64,
                )
                box(
                    "Latch",
                    ink,
                    x + s * 5.187,
                    j * 0.74 + a * 0.35,
                    1.99,
                    0.077,
                    0.31,
                    0.079,
                )
        if not far:
            for i in range(16):
                box("Roof fold", c, x + (i - 7.5) * 0.588, 0, 3.952, 0.22, 2.82, 0.052)
        for j in sides:
            box("Stanchion", steel, s * 10.72, j * 1.56, 1.57, 0.33, 0.32, 1.14, 0.07)
            box(
                "Amber beacon",
                amber,
                s * 10.72,
                j * 1.56,
                2.195,
                0.25,
                0.26,
                0.19,
                0.06,
            )
            box("Floodlight", H.head, s * 10.72, j * 1.727, 1.85, 0.21, 0.04, 0.14)


def locomotive():
    box("Power house", gold, -2.62, 0, 2.346, 16.55, 2.69, 2.72, 0.35)
    box("Bonnet", rubber, -2.62, 0, 3.73, 16.6, 2.84, 0.23, 0.34)
    box("Cab", gold, 8.18, 0, 1.782, 5.56, 3.51, 1.51, 0.26)
    box("Control room", H.glass, 7.96, 0, 3.106, 5.11, 3.305, 1.183, 0.285, lean=-0.47)
    box("Brow", gold, 7.82, 0, 3.795, 5.23, 3.57, 0.295, 0.27)
    box("Plough", gold, 10.88, 0, 0.955, 0.218, 3.48, 0.822)
    box("Lamp rack", ink, 10.954, 0, 1.931, 0.065, 3.247, 0.695)
    for s in sides:
        box("High beam", H.head, 10.986, s * 0.962, 1.96, 0.028, 1.08, 0.315)
        if not far:
            box("Brow rim", ink, 10.376, s * 0.79, 3.704, 0.083, 1.59, 0.085)
            box(
                "Wiper",
                steel,
                10.552,
                s * 0.74,
                3.042,
                0.049,
                0.049,
                0.862,
                lean=-0.336,
            )
        box("A post", gold, 10.267, s * 1.53, 3.094, 0.19, 0.28, 1.17, lean=-0.47)
        box("B post", gold, 7.24, s * 1.626, 3.094, 0.24, 0.172, 1.17)
        box("Side sill", rubber, 8.21, s * 1.762, 1.515, 5.04, 0.076, 0.591)
        y = s * 1.237
        for x in (-7.34, 1.84):
            profile = [(-3.05, 0.427), (-2.44, 0.56), (2.42, 0.56), (3, 0.46)]
            drum(
                "Turbine",
                rubber,
                y,
                1.976,
                [(x + a, r) for a, r in profile],
                6 if far else 16,
            )
            for a in sides:
                q = x + a * 2.183
                drum(
                    "Field coil",
                    H.lift,
                    y,
                    1.976,
                    [(q - 0.123, 0.563), (q + 0.123, 0.563)],
                    6 if far else 16,
                )
            if far:
                continue
            drum(
                "Cowl",
                gold,
                y,
                1.976,
                [
                    (x - 1.805, 0.55),
                    (x - 1.675, 0.563),
                    (x + 1.68, 0.563),
                    (x + 1.785, 0.55),
                ],
                16,
            )
            for a in sides:
                q = x + a * 2.58
                drum(
                    "Collar",
                    steel,
                    y,
                    1.976,
                    [(q - 0.086, 0.559), (q + 0.086, 0.559)],
                    16,
                )
                q = x + a * 2.99
                drum("Inductor", H.lift, y, 1.976, [(q - 0.11, 0.37), (q + 0.11, 0.37)])
                drum("Core", ink, y, 1.976, [(q - 0.15, 0.262), (q + 0.15, 0.262)])
            for i in range(6):
                box(
                    "Scoop",
                    ink,
                    x - 1.32 + i * 0.259,
                    s * 1.778,
                    1.977,
                    0.12,
                    0.044,
                    0.365,
                    lean=0.1,
                )
        for x in (-8, -3, 2):
            if s == 1:
                box(
                    "Compressor",
                    steel,
                    x,
                    0,
                    3.846,
                    3.44,
                    2.144,
                    0.308 if far else 0.266,
                    0.25,
                )
            if far:
                continue
            box("Exhaust", ink, x, s * 1.346, 3.102, 4.347, 0.112, 0.862)
            for i in range(13):
                box(
                    "Blade",
                    steel,
                    x + (i - 6) * 0.315,
                    s * 1.427,
                    3.112,
                    0.117,
                    0.11,
                    0.805,
                    lean=0.195,
                )
            for i in range(8):
                box(
                    "Grille",
                    rubber,
                    x + (i - 3.5) * 0.382,
                    s * 0.52,
                    3.982,
                    0.211,
                    0.907,
                    0.036,
                )
        if far:
            continue
        box("Cab door", (0.49, 0.19, 0.015), 6.36, s * 1.753, 1.955, 1.254, 0.027, 1.14)
        box("Grip", steel, 6.781, s * 1.776, 2.17, 0.086, 0.048, 0.37)
        box("Beacon", H.tail, 9.623, s * 1.649, 3.941, 0.38, 0.235, 0.118, 0.083)
        for i in range(10):
            box(
                "Caution",
                gold,
                6.024 + i * 0.482,
                s * 1.795,
                1.515,
                0.238,
                0.01,
                0.58,
                lean=0.36,
            )
        for i in range(4):
            z = 0.955
            v = s * (0.22 + i * 0.422)
            loft(
                "Chevron",
                ink,
                [
                    [
                        (x, v + a * 0.109 + b * s * 0.15, z + b * 0.406)
                        for a, b in [(1, -1), (1, 1), (-1, 1), (-1, -1)]
                    ]
                    for x in [10.978, 11]
                ],
            )
    if not far:
        box("Mullion", gold, 10.51, 0, 3.1, 0.093, 0.123, 1.167, lean=-0.47)
        for i in range(4):
            box("Bull bar", steel, 10.986, 0, 1.741 + i * 0.13, 0.028, 0.686, 0.051)


def assemble():
    for (name, c), (verts, faces) in parts.items():
        mesh = bpy.data.meshes.new(name)
        mesh.from_pydata(
            [(direction * x, direction * y, z) for x, y, z in verts],
            [],
            [p for p, _ in faces],
        )
        obj = bpy.data.objects.new(name, mesh)
        bpy.context.scene.collection.objects.link(obj)
        if isinstance(c, tuple):
            mat = H.paint if c in (teal, gold, cream) else H.trim
            attr = mesh.color_attributes.new(
                name="Finish", type="FLOAT_COLOR", domain="POINT"
            )
            for v, p in zip(mesh.vertices, attr.data):
                f = min(1, 0.63 + 0.14 * v.co.z) if not far else 1
                p.color = (*(a * f for a in c), 1)
        else:
            mat = c
        mesh.materials.append(mat)
        for poly, (_, smooth) in zip(mesh.polygons, faces):
            poly.use_smooth = smooth
    finish_work(H, engine or cargo)
    for mat, strength in [(H.head, 2.45), (H.tail, 2.35), (H.lift, 3.4)]:
        surface(mat)["Emission Strength"].default_value = strength


def make(unit):
    global engine, cargo, middle, direction, far, H, parts, amber, solids
    engine = unit == "engine"
    cargo = unit == "cargo"
    middle = unit == "middle"
    direction = -1 if unit == "back" else 1
    model = "metro_" + unit
    out = root / "vehicles" / model
    out.mkdir(parents=True, exist_ok=True)
    for far in (True, False):
        bpy.ops.wm.read_factory_settings(use_empty=True)
        bpy.context.preferences.filepaths.save_version = 0
        H = Hull((1, 1, 1), (1, 1, 1), (0.012, 0.83, 0.834))
        H.far = far
        for mat in (H.paint, H.trim):
            tree = mat.node_tree
            col = tree.nodes.new("ShaderNodeVertexColor")
            col.layer_name = "Finish"
            tree.links.new(col.outputs[0], surface(mat)["Base Color"])
            surface(mat)["Metallic"].default_value = 0.16 if mat == H.paint else 0.41
            surface(mat)["Roughness"].default_value = 0.41
        if cargo:
            amber = H.glass
            for key in ("Base Color", "Emission Color"):
                surface(amber)[key].default_value = (1, 0.216, 0.008, 1)
            surface(amber)["Emission Strength"].default_value = 4
        elif not engine:
            for key in ("Base Color", "Emission Color"):
                surface(H.head)[key].default_value = (1, 0.52, 0.171, 1)
        parts = {}
        solids = []
        if engine or cargo:
            freight()
        else:
            passengers()
        if solids:
            queue = [solids.pop(0)]
            for _, _, tree in queue:
                for i in range(len(solids) - 1, -1, -1):
                    if tree.overlap(solids[i][2]):
                        queue.append(solids.pop(i))
            assert not solids, [(name, pt) for name, pt, _ in solids]
        assemble()
        bpy.ops.object.select_all(action="SELECT")
        name = model + ("_simple" if far else "")
        tris = sum(
            len(p.vertices) - 2
            for o in bpy.context.scene.objects
            for p in o.data.polygons
        )
        print("COUNT", name, tris, flush=True)
        if not far:
            bpy.ops.wm.save_as_mainfile(filepath=str(out / (model + ".blend")))
        bpy.ops.export_scene.gltf(
            filepath=str(out / (name + ".glb")), use_selection=True
        )
    meta = dict(
        id=model,
        name="Metro " + unit.title(),
        kind="traffic",
        size_m=[3.6, 4.0, 22.0],
        model=model + ".glb",
        simple_model=model + "_simple.glb",
        layers=["middles"],
        made_with="Blender script written by Codex",
        licence="Original work",
        sources=[],
    )
    (out / "vehicle.json").write_text(json.dumps(meta, indent=2) + "\n")


units = ["front", "middle", "back", "cargo", "engine"]
for unit in units:
    if not args or unit in args or "all" in args:
        make(unit)


def inspect_train(train, label, angle, width):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    for i, unit in enumerate(train):
        name = "metro_" + unit
        with bpy.data.libraries.load(
            str(root / "vehicles" / name / (name + ".blend"))
        ) as (src, dst):
            dst.objects = src.objects
        for o in dst.objects:
            scene.collection.objects.link(o)
            o.location.x = -22.6 * i
    scene.world = bpy.data.worlds.new("Sky")
    yard(scene)
    bpy.data.objects.remove(bpy.context.object, do_unlink=True)
    cam = bpy.data.objects.new("Camera", bpy.data.cameras.new("Camera"))
    scene.collection.objects.link(cam)
    scene.camera = cam
    cam.data.clip_end = 300
    cam.data.sensor_fit = "HORIZONTAL"
    if angle == "side":
        cam.data.type = "ORTHO"
        cam.data.ortho_scale = len(train) * 22.6 + 1
        cam.location = (-(len(train) - 1) * 11.3, -70, 2.01)
        look = Vector((0, 1, 0))
    else:
        sign = -1 if angle == "back" else 1
        cam.location = (sign * 22, -16 * sign, 8.4)
        if len(train) == 1:
            cam.location *= 1.32

        def ray(x):
            return (Vector((x, 0, 2)) - cam.location).normalized()

        look = ray(11 * sign) + ray(-11 * sign - 22.6 * (len(train) - 1))
    cam.rotation_euler = look.to_track_quat("-Z", "Y").to_euler()
    bpy.context.view_layer.update()
    local = cam.matrix_world.inverted()
    pts = [
        local @ (o.matrix_world @ v.co)
        for o in scene.objects
        if o.type == "MESH"
        for v in o.data.vertices
    ]
    if angle != "side":
        x = [-p.x / p.z for p in pts]
        y = [-p.y / p.z for p in pts]
        span = (max(x) - min(x)) * 1.04
        cam.data.lens = 36 / span
        cam.data.shift_x = (max(x) + min(x)) / (2 * span)
        cam.data.shift_y = (max(y) + min(y)) / (2 * span)
        ratio = (max(y) - min(y)) / span + 0.024
    else:
        ratio = 4.45 / cam.data.ortho_scale
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 4 if "draft" in args else (7 if len(train) == 1 else 11)
    scene.cycles.use_denoising = True
    scene.cycles.max_bounces = 3
    scene.render.film_transparent = True
    scene.render.resolution_x = width
    scene.render.resolution_y = int(width * ratio)
    scene.render.resolution_percentage = 100
    scene.render.filepath = str(root / ".work" / (label + "_" + angle + ".png"))
    bpy.ops.render.render(write_still=True)


if "render" in args:
    for label, train in [
        ("metro", ["front", "middle", "middle", "back"]),
        ("goods", ["engine", "cargo", "cargo"]),
    ]:
        for angle in ("front", "side"):
            inspect_train(train, label, angle, 1280 if "draft" in args else 2700)
if "views" in args:
    for unit in units:
        if any(a.startswith("view=") for a in args) and "view=" + unit not in args:
            continue
        for angle in ("front", "back", "side"):
            inspect_train([unit], unit, angle, 1080)
