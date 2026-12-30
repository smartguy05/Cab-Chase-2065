"""Noodle Heights landmark assemblies. Z up, frontage towards -Y, metres."""

import itertools
import sys
from math import atan2, cos, pi, sin, sqrt, tau
from pathlib import Path

import bpy
from mathutils import Matrix, Vector

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
from frontage import (
    box,
    clay,
    con,
    cream,
    export,
    ink,
    iron,
    jade,
    lamp,
    mat,
    mesh,
    neon,
    pipe,
    place,
    red,
    rust,
    save,
    sc,
    steel,
    surface,
    wire,
)

sys.path.insert(0, str(HERE))
from mist import plumes

name = sys.argv[-1]
brass = mat("Smoked brass", (0.472, 0.218, 0.073), 0.53, 0, 0.54)
copper = mat("Beaten copper", (0.347, 0.087, 0.027), 0.51, 0, 0.52)
teal = mat("Verdigris", (0.063, 0.238, 0.19), 0.81, 0, 0.2)
soup = mat("Broth", (1, 0.222, 0.012), 0.38, 0.88)
pulse = mat("Unsteady transformer", (1, 0.044, 0.007), 0.44, 7)


def finish(part):
    save(part)
    return place(part)


def profile(rings, m, transform=Vector, n=48):
    # Surface of revolution. Specify the inside wall explicitly for open mouths.
    mesh(
        [
            transform((r * cos(i * tau / n), r * sin(i * tau / n), z))
            for z, r in rings
            for i in range(n)
        ],
        [
            (j * n + i, j * n + (i + 1) % n, (j + 1) * n + (i + 1) % n, (j + 1) * n + i)
            for j in range(len(rings) - 1)
            for i in range(n)
        ],
        m,
    )


def hoop(z, r, b, m, transform=Vector, n=48):
    profile(
        [(z + b * sin(i * tau / 8), r + b * cos(i * tau / 8)) for i in range(9)],
        m,
        transform,
        n,
    )


def truss(x0, x1, y, z, panels, height):
    step = (x1 - x0) / panels
    for level in (z, z + height):
        box((x0 + x1) / 2, y, level, x1 - x0, 0.183, 0.145, iron)
    for i in range(panels):
        x = x0 + i * step
        for dx in [0, step]:
            pipe((x + dx, y, z), (x + step / 2, y, z + height), 0.057, steel, 6)
        box(x, y - 0.085, z, 0.274, 0.088, 0.292, rust)
        pipe((x, y - 0.102, z), (x, y - 0.171, z), 0.049, steel, 6)


def cable(a, b, sag, r=0.034):
    wire(
        [
            Vector(a).lerp(Vector(b), i / 24) - Vector((0, 0, sag * sin(pi * i / 24)))
            for i in range(25)
        ],
        r,
        ink,
    )


def catwalk(x0, x1, y, z, count, side=-1):
    box((x0 + x1) / 2, y, z, x1 - x0, 1.147, 0.143, iron)
    for i in range(count + 1):
        x = x0 + i * (x1 - x0) / count
        pipe((x, y + side * 0.526, z), (x, y + side * 0.526, z + 1.107), 0.036, steel)
        pipe(
            (x, y + side * 0.406, z - 0.039),
            (x, y - side * 0.526, z - 0.715),
            0.044,
            iron,
        )
    for h in (0.578, 1.107):
        pipe((x0, y + side * 0.526, z + h), (x1, y + side * 0.526, z + h), 0.033, steel)
    for i in range(count * 4):
        x = x0 + (i + 0.5) * (x1 - x0) / (count * 4)
        box(x, y, z + 0.082, 0.11, 1.09, 0.026, rust)


def lettering():
    # Bent channel letters keep the old C's place empty.
    paths = {
        "L": [[(0.04, 1), (0.04, 0.016), (0.956, 0.016)]],
        "A": [[(0, 0), (0.43, 1), (0.57, 1), (1, 0)], [(0.183, 0.386), (0.817, 0.386)]],
        "S": [
            [
                (0.938, 0.924),
                (0.814, 1),
                (0.224, 1),
                (0.026, 0.871),
                (0.026, 0.679),
                (0.19, 0.55),
                (0.788, 0.456),
                (0.975, 0.353),
                (0.975, 0.143),
                (0.782, 0.012),
                (0.196, 0.012),
                (0.025, 0.099),
            ]
        ],
        "T": [[(0, 1), (1, 1)], [(0.5, 1), (0.5, 0)]],
    }
    for j in range(9):
        x = -6.29 + j * 1.5725
        box(x, 0, 0.142, 0.448, 2.814, 0.284, con)
        for y in (-0.974, 0.974):
            box(x, y, 0.318, 0.379, 0.433, 0.107, rust)
            pipe((x, y, 0.131), (x, y, 0.593), 0.061, steel, 6)
        pipe((x, -0.318, 0.272), (x, -0.318, 3.867), 0.073, iron)
        pipe((x, 1.28, 0.197), (x, -0.318, 3.681), 0.075, iron)
        if j < 8:
            cable(
                (x, -0.311, 1.23), (x + 1.5725, -0.311, 1.23), 0.193 + 0.064 * (j % 3)
            )
    for z in (0.316, 3.447):
        truss(-6.48, 6.48, -0.377, z, 16, 0.517)
    for z in (1.293, 3.046):
        box(0, -0.506, z, 12.87, 0.202, 0.14, steel)
    catwalk(-6.513, 6.513, 1.124, 0.663, 10)
    for x in [-5.45, -0.644, 4.66]:
        box(x, -0.375, 0.718, 0.558, 0.414, 0.601, jade)
        for j in range(4):
            box(x, -0.596, 0.6 + 0.078 * j, 0.416, 0.032, 0.031, iron)
    for z in (1.29, 3.051):
        for x in (0.49, 1.11):
            box(x, -0.654, z, 0.187, 0.101, 0.32, rust)
            pipe((x, -0.646, z), (x, -0.846, z), 0.039, steel, 6)
    wire(
        [
            (0.493, -0.72, 3.044),
            (0.48, -0.795, 2.63),
            (0.858, -0.773, 2.116),
            (0.789, -0.818, 1.832),
        ],
        0.025,
        ink,
    )
    cable((0.478, -0.697, 1.311), (1.166, -0.773, 1.348), 0.537)
    finish("Roof scaffold and broken C sockets")
    for j, ch in enumerate("LAST ALL"):
        if ch == " ":
            continue
        cx = (j - 3.5) * 1.5725
        for path in paths[ch]:
            points = [
                Vector((cx + (x - 0.5) * 1.067, -0.787, 1.108 + z * 2.113))
                for x, z in path
            ]
            for a, b in itertools.pairwise(points):
                mid = (a + b) / 2
                v = b - a

                angle = -atan2(v.z, v.x)
                for y, d, w, m in [
                    (-0.754, 0.348, 0.312, red),
                    (-0.93, 0.043, 0.257, brass),
                    (-0.961, 0.025, 0.199, clay),
                ]:
                    box(mid.x, y, mid.z, v.length + 0.115, d, w, m, angle, "Y")
                for delta in (-0.068, 0.068):
                    off = Vector((-v.z, 0, v.x)).normalized() * delta
                    off.y = -0.211
                    pipe(a + off, b + off, 0.032, neon, 10)
                n = max(1, round(v.length / 0.229))
                for i in range(n):
                    at = a.lerp(b, (i + 0.5) / n)
                    pipe((at.x, -0.975, at.z), (at.x, -1.032, at.z), 0.034, cream, 8)
        finish(f"Channel {j + 1} {ch}")


def ladle():
    # A 12 m bowl and 28 m handle measured from lip to tip.
    origin = Vector((-6, 0, 12.9))
    tilt = Matrix.Rotation(-0.371, 3, "Y")

    def bowl(p):
        return origin + tilt @ Vector(p)

    lip = bowl((6, 0, 0))
    tip = lip + Vector((16, 0, sqrt(28**2 - 16**2)))

    def shaft(t):
        return lip.lerp(tip, t) + Vector((1.246 * sin(t * pi), 0, 1.563 * sin(t * pi)))

    profile(
        [
            (-4.677, 0.02),
            (-4.621, 1.211),
            (-4.136, 2.915),
            (-3.477, 3.978),
            (-2.381, 4.992),
            (-0.619, 5.876),
            (0, 6),
            (0.091, 5.776),
            (-0.54, 5.533),
            (-2, 4.831),
            (-3.886, 0.01),
        ],
        copper,
        bowl,
        72,
    )
    for z, r, b, m in [
        (0, 6, 0.282, iron),
        (0.151, 6.118, 0.118, neon),
        (-0.371, 6.04, 0.099, lamp),
        (-1.513, 5.571, 0.128, brass),
        (-3.531, 4.013, 0.111, lamp),
        (-4.29, 2.493, 0.13, brass),
    ]:
        hoop(z, r, b, m, bowl, 72)
    for i in range(24):
        a = i * tau / 24
        wire(
            [
                bowl((r * cos(a), r * sin(a), z))
                for r, z in [
                    (1.176, -4.661),
                    (2.956, -4.172),
                    (4.039, -3.49),
                    (5.034, -2.391),
                    (5.932, -0.611),
                ]
            ],
            0.066,
            brass,
        )
        pipe(
            bowl((5.95 * cos(a), 5.95 * sin(a), -0.68)),
            bowl((6.042 * cos(a), 6.042 * sin(a), -0.68)),
            0.093,
            steel,
            6,
        )
    profile([(-0.285, 5.708), (-0.245, 0.01)], soup, bowl, 64)
    for i in range(3):
        wire(
            [
                bowl((r * cos(t), r * sin(t), -0.118))
                for t, r in [(k * 0.212 + i * 2, 0.123 + 0.034 * k) for k in range(151)]
            ],
            0.084,
            cream,
        )
    for i in range(5):
        wire(
            [
                bowl(
                    (
                        -5.785 - 1.521 * (1 - (1 - t) ** 4) + 0.119 * sin(t * 9 + i),
                        0.38 * (i - 2) + 0.236 * sin(t * 6),
                        -0.049 - 9.641 * t * t,
                    )
                )
                for t in [j / 25 for j in range(26)]
            ],
            0.182,
            lamp if i % 2 else cream,
        )
    for i in range(3):
        wire(
            [
                bowl(
                    (
                        -2.38 + i * 1.85 + 0.446 * sin(t * 7 + i),
                        0.416 * sin(3 * t),
                        5.17 * t,
                    )
                )
                for t in [j / 30 for j in range(31)]
            ],
            0.077,
            lamp,
        )
    finish("Copper bowl and pouring broth")
    # A trussed spine follows the curving handle, with a service ladder on the back.
    for y in (-0.482, 0.482):
        wire([shaft(i / 28) + Vector((0, y, 0)) for i in range(29)], 0.384, iron, 16)
    normal = Vector((-0.821, 0, 0.571))
    for j in range(28):
        p, q = shaft(j / 28), shaft((j + 1) / 28)
        pipe(p + normal * 0.705, q - normal * 0.705, 0.109, steel)
        pipe(p - normal * 0.695, p + normal * 0.695, 0.165, brass)
        pipe(p + Vector((0, 0.421, 0)), q + Vector((0, -0.421, 0)), 0.102, copper)
    for s in (-1, 1):
        wire([shaft(j / 28) + normal * s * 0.728 for j in range(29)], 0.196, copper)
    for i in range(2):
        hoop(
            0,
            1.096,
            0.211,
            brass,
            lambda v, i=i: tip + Vector((v[0], -0.348 + i * 0.696, v[1])),
        )
    finish("Ladle spine")
    for d in (-0.701, 0, 0.701):
        wire(
            [shaft(j / 42) + normal * d + Vector((0, -0.829, 0)) for j in range(43)],
            0.132 if d else 0.091,
            pulse,
            12,
        )
    hoop(0, 1.096, 0.128, pulse, lambda v: tip + Vector((v[0], -0.594, v[1])))
    finish("Handle lights")
    for frame, value in [
        (1, 7),
        (15, 7),
        (16, 0.48),
        (18, 6),
        (21, 1),
        (23, 7),
        (66, 7),
        (67, 0.65),
        (70, 7),
        (96, 7),
    ]:
        e = surface(pulse)["Emission Strength"]
        e.default_value = value
        e.keyframe_insert("default_value", frame=frame)
    sc.frame_end = 96
    sc.frame_set(1)
    for x in (-10, -3, 4):
        box(x, 3.42, 0.354, 2.536, 3.344, 0.754, con)
        for y in (2.36, 4.46):
            box(x, y, 5.37, 0.341, 0.341, 9.799, iron)
        for i in range(5):
            pipe(
                (x, 2.36, 0.721 + i * 1.881), (x, 4.46, 2.611 + i * 1.881), 0.116, steel
            )
    truss(-11, 5, 2.36, 7.83, 10, 1.11)
    catwalk(-11, 5, 2.227, 8.883, 10)
    for y in (2.36, 4.46):
        pipe((4, y, 9), shaft(0.323), 0.219, iron)
        pipe((-3, y, 9), lip, 0.16, iron)
    for i in (1, 2):
        cable((4, 4.46, 7.91), shaft(0.46 + 0.237 * i), 0.29, 0.066)
    for x in (-10, -3, 4):
        for z in (0.88, 3.46, 6.07):
            box(x, 3.422, z, 0.234, 2.252, 0.136, steel)
    box(4, 2.34, 1.664, 1.135, 0.737, 1.831, teal)
    for i in range(8):
        box(4, 1.945, 1.254 + i * 0.108, 0.776, 0.083, 0.043, iron)
    cable((-3, 2.298, 7.845), (4, 2.334, 2.41), 2.167, 0.061)
    finish("Gantry")

    def basin(p):
        return Vector((-9.39, 0, 0)) + Vector(p)

    profile(
        [
            (0, 1.56),
            (0.242, 1.576),
            (1.2, 2.963),
            (1.376, 3.047),
            (1.453, 2.921),
            (1.201, 2.763),
        ],
        teal,
        basin,
    )
    hoop(1.392, 3.011, 0.093, lamp, basin)
    profile([(1.272, 2.833), (1.288, 0.01)], soup, basin)
    for r in (0.519, 1.193, 2.186):
        hoop(1.327, r, 0.052, cream, basin)
    finish("Catch bowl")


def stacks():
    for j in range(12):
        x = (j - 5.5) * 9
        top = 19.25 + (0.124, -0.334, 1.04, 0.462)[j % 4]
        if j < 4:
            box(0, 0, 0.567, 5.401, 5.314, 1.134, con)
            box(0, 0, 1.926, 4.711, 4.762, 1.791, teal if j % 2 else clay)
            for d in (-1, 1):
                for i in range(7):
                    box(0, d * 2.396, 1.347 + i * 0.196, 3.782, 0.14, 0.113, iron)
                box(d * 2.322, 0, 1.869, 0.17, 4.837, 1.943, rust)
            profile([(2.673, 2.312), (4.425, 1.322), (5.24, 1.28)], steel)
            for i in range(5):
                z = 4.553 + i * 2.777
                profile(
                    [(z, 1.326), (z + 2.822, 1.315)],
                    (iron, copper, steel, iron)[(j + i // 3) % 4],
                )
                hoop(z, 1.327, 0.081, rust)
                for k in range(12):
                    a = tau * k / 12
                    pipe(
                        (1.291 * cos(a), 1.291 * sin(a), z + 0.17),
                        (1.367 * cos(a), 1.367 * sin(a), z + 0.17),
                        0.045,
                        brass,
                        6,
                    )
                for a in (1.07, 3.41, 4.546):
                    pipe(
                        (1.325 * cos(a), 1.325 * sin(a), z),
                        (1.325 * cos(a), 1.325 * sin(a), z + 2.384),
                        0.051,
                        rust,
                        6,
                        0.009,
                    )
            profile(
                [
                    (17.854, 1.314),
                    (top - 0.455, 1.503),
                    (top, 1.524),
                    (top, 1.314),
                    (top - 2, 1.169),
                ],
                iron,
            )
            for delta, r, m in [
                (0.65, 1.527, brass),
                (0.341, 1.532, lamp),
                (0.092, 1.582, steel),
            ]:
                hoop(top - delta, r, 0.081, m)
            for z in (3.132, 4.622, 14.443, 15.227):
                hoop(z, 2.144 if z < 4 else 1.331, 0.104, brass)
            for d in (-1, 1):
                pipe(
                    (d * 0.265, -1.491, 2.813),
                    (d * 0.265, -1.491, top - 0.778),
                    0.055,
                    steel,
                )
                for i in range(7):
                    z = 3.913 + i * 2.289
                    pipe((d * 0.265, -1.19, z), (d * 0.265, -1.513, z), 0.053, iron)
            for i in range(44):
                z = 2.912 + 0.346 * i
                pipe((-0.267, -1.491, z), (0.267, -1.491, z), 0.039, steel, 8)
            for k in range(8):
                a = k * pi / 4
                pipe(
                    (1.87 * cos(a), 1.87 * sin(a), 0.75),
                    (1.324 * cos(a), 1.324 * sin(a), 5.741),
                    0.101,
                    iron,
                )
            save("Chimney " + str(j + 1))
        place("Chimney " + str(j % 4 + 1), x)
        vent = bpy.data.objects.new(f"Steam outlet {j + 1:02}", None)
        sc.collection.objects.link(vent)
        vent.location = (x, 0, top)
    for d in (-1, 1):
        truss(-54, 54, d * 2.971, -2.008, 54, 1.941)
        catwalk(-54, 54, d * 3.316, 0, 72, d)
        for i in range(24):
            x = (i - 11.5) * 4.5
            box(x, 3.105 * d, -1.17, 3.92, 0.184, 1.493, teal if i % 4 else clay)
            box(x, 3.241 * d, -1.072, 2.861, 0.14, 0.194, lamp)
    box(0, 0, -0.277, 108, 5.891, 0.544, iron)
    for y in (-1.5, 0, 1.5):
        pipe((-54, y, -1.553), (54, y, -1.553), 0.645, steel, 24)
    for x in range(-54, 55, 9):
        box(x, 0, -1.034, 0.327, 5.975, 1.995, iron)
        for y in (-1.5, 0, 1.5):
            pipe((x - 0.171, y, -1.553), (x + 0.171, y, -1.553), 0.719, rust, 24)
    finish("Exhaust manifold")


if __name__ == "__main__":
    {"ladle": ladle, "last_call": lettering, "stacks": stacks}[name]()
    export(name, list(sc.objects), HERE)
    if name == "stacks":
        plumes(sc)
    bpy.ops.wm.save_as_mainfile(filepath=str(HERE / (name + ".blend")), compress=True)
