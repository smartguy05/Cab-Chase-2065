"""Pipeworks landmarks in metres. Origins at the three map markers."""

import sys
from math import cos, pi, sin, tau
from pathlib import Path
from random import Random

import bpy
from mathutils import Vector

here = Path(__file__).resolve().parent
mid = here.parent / "middles"
sys.path[:0] = [str(mid / "alleys"), str(mid / "landmarks"), str(mid)]
from big_scale import brass, edge, paint
from build import cable, finish, hoop, profile
from cross import lettering
from frontage import box, cream, export, ink, iron, mat, mesh, pipe, sc, steel
from make import amber, disc, hazard, ochre, plaque, stop
from workshop import panel

acid = mat("Fluorescent tube", (0.3, 1, 0.08), 0.25, 5)
enamel = mat("Oxide red enamel", (0.44, 0.035, 0.016), 0.32, 0, 0.38)
tin = mat("Dull pewter", (0.31, 0.37, 0.39), 0.31, 0, 0.69)
rng = Random(300)


def cylinder(x, y, a, b, r, m, n=32):
    pipe((x, y, a), (x, y, b), r, m, n)


def flange(x, y, z, r, bolts=12):
    for dz, w, h, m in [
        (0, 1.22, 0.25, iron),
        (-0.17, 1.21, 0.08, brass),
        (0.17, 1.21, 0.08, brass),
        (0.29, 1.05, 0.15, steel),
    ]:
        cylinder(x, y, z + dz - h / 2, z + dz + h / 2, r * w, m)
    for i in range(bolts):
        a = i * tau / bolts
        cylinder(
            x + 1.115 * r * cos(a),
            y + 1.115 * r * sin(a),
            z - 0.27,
            z + 0.27,
            0.063 * r,
            tin,
            6,
        )


def walk(x, y, z, w):
    box(x, y, z - 0.18, w, 2.6, 0.36, iron)
    for i in range(8):
        box(x, y + (i - 3.5) * 0.32, z, w, 0.23, 0.045, steel)
    for s in [-1, 1]:
        for j in range(9):
            cylinder(
                x + (j - 4) * (w - 0.2) / 8, y + s * 1.22, z, z + 1.1, 0.054, ochre, 8
            )
        for h in [0.52, 1.09]:
            pipe(
                (x - w / 2, y + s * 1.22, z + h),
                (x + w / 2, y + s * 1.22, z + h),
                0.053,
                ochre,
            )
    for j in [-0.45, -0.15, 0.15, 0.45]:
        pipe(
            (x + j * w, y - 1.2, z - 0.18), (x + j * w, y + 1.55, z - 2.5), 0.14, steel
        )


def heart():
    # Paired reservoirs, with long return mains looping over the shoulders.
    for s in [-1, 1]:
        x = 16 * s
        cylinder(x, 3, -43, 33, 6, paint, 64)
        pipe((x, 3, 33), (x, 3, 36), 6, brass, 64, 3)
        for z in range(-40, 33, 8):
            flange(x, 3, z, 5.77, 24)
            if z == 32:
                continue
            for j in range(-2, 3):
                t = j * 0.39
                box(x + 6 * sin(t), 3 - 6 * cos(t), z + 4, 0.3, 0.29, 7.7, iron, t, "Z")
            box(x, -3.2, z + 4, 0.15, 0.13, 5.6, acid)
        for dx, r in [(9, 2.3), (12.6, 0.88), (14.25, 0.45)]:
            u = x + s * dx
            cylinder(u, 3, -45, 32, r, brass if r < 1 else paint)
            for z in range(-41, 26, 11):
                flange(u, 3, z, r)

            # Bent pipe with a continuous circular section.
            def elbow(p, u=u, dx=(dx - 1.5) * 0.5, s=s):
                a, b, c = p
                t = c * s
                return (u + s * ((dx + a) * cos(t) - dx), 3 + b, 32 + (dx + a) * sin(t))

            profile(
                [(j * pi / 32, r) for j in (range(33) if s > 0 else range(-32, 1))],
                brass,
                elbow,
                32,
            )
        for z in [-31, -19, 14]:
            walk(x, -4.4, z, 13)
        for dx in [-4, 4]:
            cylinder(x + dx, -1.62, -42, 32, 0.48, brass)
        for z in [-26, 24]:
            disc(x, -2.4, z, 3.1, 1.48, iron, 48)
            disc(x, -3.85, z, 2.8, 0.36, brass, 48)
            disc(x, -4.2, z, 2.45, 0.12, cream, 48)
            for j in range(-10, 11):
                t = j * 0.222
                box(
                    x + 1.97 * sin(t),
                    -4.35,
                    z + 1.97 * cos(t),
                    0.11,
                    0.1,
                    0.6 if j % 5 == 0 else 0.32,
                    ink,
                    t,
                    "Y",
                )
            pipe(
                (x, -4.48, z), (x + s * 1.13, -4.48, z + 1.35), 0.15, enamel, 10, 0.038
            )
            disc(x, -4.42, z, 0.35, 0.22, ink)
    box(0, 6, -4, 30, 8, 72, iron)
    for z in range(-38, 32, 5):
        box(0, 1.82, z, 25, 0.6, 1, brass)
    disc(0, 3, 0, 4, 9.7, tin, 48)
    for z in [-34, 29]:
        box(0, -1, z, 24, 7, 5, paint)
        panel(0, -16.12, 27 if z > 0 else -27, 8.4, 2.4, 0.42, 1.15, iron)
        plaque(
            0,
            -16.18,
            27 if z > 0 else -27,
            8,
            2.08,
            "PUMP  01" if z < 0 else "PIPEWORKS",
            1.15,
            acid,
        )
    finish("Pressure vessels")

    # Flywheel axis is local Y. Pin offset of 4 m gives an 8 m stroke.
    def face(p):
        x, y, z = p
        return x, -z, y

    profile(
        [(5, 10), (5, 12), (5.3, 12.3), (8.7, 12.3), (9, 12), (9, 10), (5, 10)],
        enamel,
        face,
        96,
    )
    for r, m in [(10.1, brass), (10.65, stop), (11.9, edge)]:
        hoop(9, r, 0.145, m, face, 96)
    for i in range(48):
        t = i * tau / 48
        disc(11.4 * sin(t), -8.93, 11.4 * cos(t), 0.21, 0.32, tin, 6)
        if i % 4 == 0:
            box(6 * sin(t), -7, 6 * cos(t), 1.12, 2.5, 8.5, enamel, t, "Y")
            box(6 * sin(t), -8.27, 6 * cos(t), 0.52, 0.15, 8.15, brass, t, "Y")
    disc(0, -5, 0, 3.7, 3.8, enamel, 64)
    disc(0, -8.76, 0, 3.15, 0.55, brass, 64)
    disc(0, -9.25, 0, 2.25, 0.32, iron, 48)
    disc(0, -9.55, 0, 1.78, 0.4, stop, 48)
    disc(4, -7.8, 0, 0.93, 5.6, tin, 32)
    disc(4, -13.3, 0, 1.34, 0.53, brass, 32)
    disc(4, -13.8, 0, 0.82, 0.21, iron, 8)
    finish("Flywheel")
    for s in [-1, 1]:
        box(0, -11.8, s * 1.6, 12, 2, 1.21, brass)
        box(0, -12.83, s * 1.6, 11.9, 0.13, 0.51, paint)
        box(5.56 * s, -11.8, 0, 0.88, 2, 2.15, brass)
        cylinder(0, -11.8, 2.18 * s, 22 * s, 1.24, tin, 48)
        cylinder(0, -11.8, 2.16 * s, 2.77 * s, 1.87, iron)
    finish("Crosshead")
    for s in [-1, 1]:
        cylinder(0, -11.8, 15 * s, 31 * s, 4, paint, 48)
        for z in (15, 17, 24, 30):
            flange(0, -11.8, z * s, 4, 20)
        for x in [-2, 0, 2]:
            cylinder(x, -11.8 - (16 - x * x) ** 0.5, 15 * s, 30 * s, 0.135, edge)
        for z in (18, 28):
            disc(0, -2, z * s, 3, 9, brass, 32)
        walk(0, -16.9, s * 21, 12)
        for x in [-5, 5]:
            cylinder(x, -11.8, s * 16, s * 31, 0.5, brass)
            for z in (16, 30):
                box(x * 0.8, -11.8, s * z, 2.92, 1.26, 0.6, steel)
    finish("Ram housings")


def animate():
    sc.render.fps = 24
    sc.frame_start = 1
    sc.frame_end = 97
    for i in range(97):
        angle = i * tau / 96
        wheel = sc.objects["Flywheel"]
        wheel.rotation_euler.y = angle
        wheel.keyframe_insert("rotation_euler", frame=i + 1)
        slide = sc.objects["Crosshead"]
        slide.location.z = -4 * sin(angle)
        slide.keyframe_insert("location", frame=i + 1)
    sc.frame_set(1)


def organ():
    # Sixty independent pipes. Each lip has a split and a tilted fracture plane.
    for s in [-1, 1]:
        for row in range(3):
            for i in range(10):
                x = s * (5.3 + 3.88 * i)
                y = (row - 1) * 4.6
                r = rng.uniform(1.28, 1.71)
                top = (
                    4
                    + row * 8
                    + 15 * (0.5 + 0.5 * cos(i * 0.87 + row * 0.49))
                    + rng.uniform(-2, 2)
                )
                base = -30 - rng.uniform(0, 4)
                n = 32
                split = rng.randrange(n)
                slope = rng.uniform(0.48, 1.7)
                lip = [
                    top
                    + slope * cos(j * tau / n + i)
                    + rng.uniform(-0.3, 0.3)
                    - 2.4 * max(0, 1 - min((j - split) % n, (split - j) % n) / 3)
                    for j in range(n)
                ]

                # Outer, fracture surface and black inner wall share rim samples.
                def skin(z0, z1, r0, r1, m, x=x, y=y, n=n):
                    mesh(
                        [
                            (
                                x + radius * cos(j * tau / n),
                                y + radius * sin(j * tau / n),
                                zs[j],
                            )
                            for radius, zs in [(r0, z0), (r1, z1)]
                            for j in range(n)
                        ],
                        [(j, (j + 1) % n, (j + 1) % n + n, j + n) for j in range(n)],
                        m,
                    )

                skin([base] * n, lip, r, r, rng.choice([paint, brass, tin, paint]))
                skin(lip, lip, r, r - 0.123, edge)
                skin(lip, [base] * n, r - 0.123, r - 0.123, ink)
                skin([base] * n, [base] * n, r - 0.123, r, iron)
                for z in [-28, -19, -8, top - 5]:
                    profile(
                        [
                            (z - 0.34, r - 0.03),
                            (z - 0.27, r + 0.16),
                            (z + 0.27, r + 0.16),
                            (z + 0.34, r - 0.03),
                        ],
                        iron,
                        lambda p, x=x, y=y: Vector(p) + Vector((x, y, 0)),
                        n,
                    )
                    hoop(
                        z,
                        r + 0.16,
                        0.072,
                        brass,
                        lambda p, x=x, y=y: Vector(p) + Vector((x, y, 0)),
                        24,
                    )
                if row == 0:
                    # Wind slots and tuning slides below the torn crowns.
                    z = top - 6
                    panel(x, y - r - 0.032, z, 1.27, 1.12, 0.13, 0.3, iron)
                    box(x, y - r - 0.07, z, 0.98, 0.081, 0.42, ink)
                    box(x, y - r - 0.14, z + 0.28, 1.17, 0.24, 0.14, edge, 0.23)
                    box(x, y - r - 0.12, z - 0.21, 0.91, 0.08, 0.043, acid)
                    plaque(
                        x,
                        y - r - 0.04,
                        -11,
                        1.68,
                        0.95,
                        f"{(1 if s < 0 else 11) + i:02}",
                        0.74,
                        cream,
                    )
                    for j in [-1, 1]:
                        cylinder(x + j * 0.74, y - r + 0.14, -22, -8, 0.093, brass, 12)
                finish(f"Flue {(row * 20 + (0 if s < 0 else 10) + i + 1):02}")
        center = s * 22.76
        for z in (-27, -19, -8):
            for y in [-6.53, -2.3, 2.3, 6.53]:
                box(center, y, z, 39, 0.68, 1.32, iron)
                box(center, y - 0.35, z, 39, 0.11, 0.21, brass)
            for j in range(11):
                box(s * (3.36 + 3.88 * j), 0, z, 0.44, 13.6, 1.07, steel)
            for j in range(10):
                box(s * (5.3 + 3.88 * j), -6.92, z, 2.52, 0.16, 0.113, acid)
        for x in (s * 3.36, s * 22.76, s * 42.16):
            for y in [-6.6, 6.6]:
                box(x, y, -19, 0.72, 0.92, 31, paint)
                for z in (-24, -13):
                    pipe((x, y, z - 4.6), (x, -y, z + 4.6), 0.21, brass)
        walk(center, -8.11, -19, 39)
        for z in (-5, -6, -6.42):
            cable((s * 3.36, -6.74, z), (s * 22.76, -6.74, z), rng.uniform(1, 3), 0.074)
            cable(
                (s * 22.76, -6.74, z), (s * 42.16, -6.74, z), rng.uniform(1, 3), 0.074
            )
        for z in [-11, -14, -17]:
            box(s * 3.32, -7.08, z, 0.64, 0.23, 1.78, acid)
            box(s * 3.32, -6.71, z, 1, 0.54, 2.28, iron)
        finish("Wind chest west" if s < 0 else "Wind chest east")


def seven():
    # Build up the inbound chute, then pitch the whole mouth onto the route.
    # The first 1.7 m above the marker is reserved for the Big Pipe header.
    from math import atan2

    from frontage import place, save
    from mathutils import Matrix

    for i in range(4):
        box(0, -2.86, 11.4, 6.1, 0.68, 15.2, paint)
        for j in range(8):
            z = 4.74 + j * 1.9
            box(0, -2.51, z, 4.98, 0.02, 1.78, iron)
            for s in [-1, 1]:
                box(1.97 * s, -2.504, z, 0.143, 0.012, 1.57, amber if j % 2 else steel)
                box(s * 2.52, -3.21, z, 0.48, 0.38, 1.84, brass)
            box(0, -3.28, z - 0.89, 6.57, 0.43, 0.26, iron)
            box(0, -3.49, z - 0.88, 5.21, 0.06, 0.073, edge)
        # Square bell, with a continuous mitre at each corner.
        for m, rows in [
            (
                iron,
                [
                    (3.8, 2.5),
                    (1.88, 3.71),
                    (1.72, 3.94),
                    (1.72, 4.84),
                    (2.08, 4.84),
                    (4.24, 3.2),
                    (3.8, 2.5),
                ],
            ),
            (brass, [(1.88, 4.85), (2.22, 4.85), (2.36, 4.64)]),
            (paint, [(2.34, 4.66), (3.77, 3.59)]),
        ]:
            mesh(
                [(s * r, -r, z) for z, r in rows for s in [-1, 1]],
                [(j, j + 1, j + 3, j + 2) for j in range(0, 2 * len(rows) - 2, 2)],
                m,
            )
        hazard(0, -4.91, 2.11, 9.76, 0.55)
        for k in range(-4, 5):
            box(0.96 * k, -4.34, 1.69, 0.56, 0.5, 0.17, iron)
            box(0.96 * k, -4.34, 1.59, 0.41, 0.18, 0.073, acid if k % 3 else stop)
            pipe((k * 0.66, -3.38, 3.7), (k * 0.88, -4.51, 2.24), 0.074, brass)
        for s in [-1, 1]:
            x = s * 3.89
            if s < 0:
                continue
            cylinder(x, -3.88, 2.33, 18.96, 0.38, tin)
            for z in (3.09, 10, 16):
                cylinder(x, -3.88, z, z + 2.72, 0.64, paint)
                for h in [z, z + 2.66]:
                    flange(x, -3.88, h, 0.61, 8)
                box(s * 3.44, -3.48, z + 0.32, 1.69, 1.58, 0.43, iron)
            for j in range(4):
                box(3.05 * s, -3.22, 5.13 + j * 3.8, 0.18, 0.52, 2.72, acid)
        if i % 2 == 0:
            panel(0, -3.82, 9.17, 5.93, 9.28, 0.72, 0.53, brass)
            panel(0, -3.9, 9.17, 5.69, 9.02, 0.64, 0.24, ink)
            lettering("07", 0, -3.94, 10.04, 4.57, amber)
            lettering("REFUSE", 0, -3.95, 12.62, 1.04, cream)
            hazard(0, -3.97, 7.88, 5.33, 0.35)
            plaque(0, -4, 5.58, 5.27, 0.96, "KEEP  CLEAR", 0.63, cream)
            for j in range(2):
                for s in [-1, 1]:
                    box(
                        s * 0.84,
                        -4.01,
                        6.25 + j * 0.69,
                        1.9,
                        0.173,
                        0.241,
                        stop,
                        -s * 0.38,
                        "Y",
                    )
        else:
            for j in range(11):
                box(0, -3.54, 6.36 + j * 0.5, 4.57, 0.58, 0.17, steel, -0.36)
        save(f"Bell {i + 1}")
        place(f"Bell {i + 1}", angle=i * pi / 2)
    for ob in sc.objects:
        ob.matrix_world = (
            Matrix.Rotation(-atan2(60, 665), 4, "Y")
            @ Matrix.Rotation(ob.rotation_euler.z, 4, "Z")
            @ Matrix.Translation((0, 0, 1.7))
        )


if __name__ == "__main__":
    name = sys.argv[-1]
    {"organ": organ, "heart": heart, "seven": seven}[name]()
    if name == "heart":
        animate()
    export(name, list(sc.objects), here)
    bpy.ops.wm.save_as_mainfile(filepath=str(here / (name + ".blend")), compress=True)
