"""Floor 500. The Big Scale. Origin at the foot of the pedestal."""

from math import cos, sin, tau
from pathlib import Path
from random import Random

import bpy
from build import finish, hoop, profile
from frontage import (
    box,
    gold,
    ink,
    iron,
    jade,
    lamp,
    mat,
    mesh,
    pipe,
    steel,
    warm,
    wire,
    wood,
)
from mathutils import Vector

rng = Random(500)


def crate():
    # A split fruit crate tucked at the rear of the low pan.
    box(-14, 3, 5.37, 2, 1.2, 0.09, wood)
    for j in range(4):
        for d in [-1, 1]:
            box(-14, 3 + d * 0.65, 0.12 + j * 0.24 + 4.83, 2.2, 0.08, 0.19, wood)
            box(-14 + d * 1.05, 3, 0.12 + j * 0.24 + 4.83, 0.09, 1.26, 0.19, wood)
    for i in range(3):
        for j in range(2):
            x = -14.65 + i * 0.65
            y = 2.69 + j * 0.61
            r = rng.uniform(-0.08, 0.08)
            profile(
                [
                    (0.29 * sin(a), 0.305 * cos(a))
                    for a in [-1.55, -1, -0.5, 0, 0.5, 1, 1.55]
                ],
                jade if i else gold,
                lambda v, x=x, y=y, r=r: Vector(v) + Vector((x, y, 5.69 + r * 0.24)),
                16,
            )
    finish("Melon crate")


def finish_map(name):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    nodes = m.node_tree.nodes
    link = m.node_tree.links.new
    shader = nodes.get("Principled BSDF").inputs

    def image(suffix):
        tex = nodes.new("ShaderNodeTexImage")
        tex.image = bpy.data.images.load(
            str(Path(__file__).parent / "scale_maps" / f"{name}{suffix}.jpg")
        )
        if suffix:
            tex.image.colorspace_settings.name = "Non-Color"
        tex.image.pack()
        return tex.outputs[0]

    link(image(""), shader["Base Color"])
    if name == "dial":
        shader["Roughness"].default_value = 0.39
    else:
        split = nodes.new("ShaderNodeSeparateColor")
        link(image("_orm"), split.inputs[0])
        link(split.outputs[1], shader["Roughness"])
        link(split.outputs[2], shader["Metallic"])
        bump = nodes.new("ShaderNodeNormalMap")
        link(image("_normal"), bump.inputs[1])
        link(bump.outputs[0], shader["Normal"])
    return m


paint = finish_map("foundry")
brass = finish_map("bronze")
dial = finish_map("dial")
signal = mat("Vermilion needle", (0.74, 0.032, 0.008), 0.31, 0.18)
edge = mat("Polished lip", (0.79, 0.46, 0.16), 0.27, 0, 0.79)


def pedestal():
    profile(
        [
            (0, 3.38),
            (0.21, 3.38),
            (0.32, 3.23),
            (0.49, 3.23),
            (0.56, 3),
            (0.64, 2.9),
            (0.98, 2.78),
            (1.06, 2.7),
            (1.14, 2.37),
            (1.42, 2.23),
            (2.8, 1.83),
            (3, 1.62),
            (3.45, 1.6),
            (3.68, 1.4),
            (12, 1.04),
            (12.5, 1.12),
            (13.3, 1.51),
            (13.65, 1.54),
            (13.83, 1.10),
            (16, 1.0),
        ],
        paint,
        n=96,
    )
    for z, r, w in [
        (0.29, 3.25, 0.08),
        (0.98, 2.75, 0.09),
        (1.21, 2.35, 0.1),
        (2.95, 1.73, 0.13),
        (3.4, 1.62, 0.087),
        (3.63, 1.45, 0.08),
        (11.94, 1.06, 0.083),
        (12.38, 1.17, 0.12),
        (13, 1.44, 0.15),
    ]:
        hoop(z, r, w, brass, n=80)
    for i in range(16):
        a = tau * i / 16

        def xy(r, z, a=a):
            return (r * cos(a), r * sin(a), z)

        pipe(xy(3.03, 0.47), xy(3.03, 0.73), 0.142, steel, 6)
        pipe(xy(2.23, 1.17), xy(1.73, 2.94), 0.135, brass, 12, 0.08)
        pipe(
            xy(1.37, 3.52),
            xy(1.025, 12.13),
            0.115,
            brass if i % 4 == 0 else iron,
            12,
            0.074,
        )
        if i % 4 == 2:
            pipe(xy(1.44, 3.86), xy(1.11, 11.66), 0.051, warm)
        for z, r in [(2.15, 2.01), (13, 1.46)]:
            pipe(xy(r - 0.13, z), xy(r + 0.135, z), 0.104, edge, 6)
    finish("Bolted pedestal")


def beam():
    # Tapered cast girders with raised mouldings and inspection ports.
    for side in [-1, 1]:
        rows = []
        for j in range(33):
            t = j / 32
            x = side * (1 + 13 * t)
            z = 17 + 0.155 * x
            h = 0.48 + 1.49 * (1 - t) ** 2 + 0.27 * t**9
            rows.append((x, z, h))
        for y in [-0.66, 0.66]:
            for sign in [-1, 1]:
                wire([(x, y, z + sign * h) for x, z, h in rows], 0.121, brass, 12)
                wire(
                    [(x, y * 1.09, z + sign * h * 0.74) for x, z, h in rows],
                    0.038,
                    edge,
                )
            for k in range(8):
                x, z, h = rows[9 + k * 2]
                pipe((x, y, z), (x, y * 1.17, z), h * 0.34, brass, 32)
                pipe((x, y * 1.17, z), (x, y * 1.19, z), h * 0.276, iron, 32)
                pipe((x, y * 1.18, z), (x, y * 1.27, z), h * 0.16, steel, 6)
            for j in range(5, 32):
                x, z, h = rows[j]
                pipe((x, y, z + 0.92 * h), (x, y * 1.26, z + 0.92 * h), 0.051, edge, 8)
        verts = [
            (x, y, z + s * h)
            for x, z, h in rows
            for y, s in [(-0.69, -1), (0.69, -1), (0.69, 1), (-0.69, 1)]
        ]
        faces = [
            (j + i, j + (i + 1) % 4, j + 4 + (i + 1) % 4, j + 4 + i)
            for j in range(0, len(verts) - 4, 4)
            for i in range(4)
        ]
        mesh(verts, faces if side > 0 else [f[::-1] for f in faces], paint)
        for j in (7, 25, 27):
            x, z, h = rows[j]
            box(x, 0, z, 0.165, 1.71, 2 * h + 0.27, brass, -0.154, "Y")
        for x, z, h in rows[26:31]:
            box(x, 0, z + h + 0.16, 0.085, 0.88, 0.19, steel, -0.154, "Y")
    finish("Cast balance arms")


def gauge():
    pipe((0, -1.12, 17), (0, 1.12, 17), 3.29, paint, 128)
    for d in (-1, 1):

        def local(v, d=d):
            return (-d * v[0], d * v[2], 17 + v[1])

        for y, r, w, m in [
            (1, 3.27, 0.16, brass),
            (1.22, 3.16, 0.068, lamp),
            (1.46, 3.1, 0.087, edge),
            (1.52, 2.77, 0.068, brass),
            (1.48, 2.68, 0.037, warm),
        ]:
            hoop(y, r, w, m, local, 128)
        profile(
            [
                (1.02, 3.28),
                (1.25, 3.22),
                (1.45, 3.14),
                (1.53, 3.02),
                (1.53, 2.8),
                (1.49, 2.72),
                (1.33, 2.63),
                (1.03, 2.61),
            ],
            paint,
            local,
            128,
        )
        for i in range(32):
            a = tau * i / 32
            x, z = 2.929 * cos(a), 2.929 * sin(a)
            pipe(local((x, z, 1.51)), local((x, z, 1.59)), 0.075, brass, 8)
            box(*local((x, z, 1.591)), 0.091, 0.01, 0.016, ink, a * 3, "Y")
        finish("Retaining bezel")
        rim = [
            local((2.72 * cos(i * tau / 160), 2.72 * sin(i * tau / 160), 1.348))
            for i in range(160)
        ]
        mesh(rim, [tuple(range(160))], dial)
        face = finish("Porcelain register")
        for loop in face.data.loops:
            x, _, z = face.data.vertices[loop.vertex_index].co
            face.data.uv_layers.active.data[loop.index].uv = (
                0.5 - d * x / 5.44,
                0.5 + (z - 17) / 5.44,
            )
        # The pointer is permanently out of true.
        for y, r, m in [
            (1.35, 0.48, brass),
            (1.46, 0.411, iron),
            (1.53, 0.312, signal),
            (1.6, 0.218, edge),
            (1.68, 0.129, steel),
        ]:
            pipe(local((0, 0, y)), local((0, 0, y + 0.095)), r, m, 48)
        pipe(
            local((0.44, -0.37, 1.51)),
            local((-1.88, 1.56, 1.51)),
            0.139,
            signal,
            16,
            0.016,
        )
        pipe(local((0.45, -0.37, 1.41)), local((0.45, -0.37, 1.62)), 0.158, signal, 32)
        finish("False zero")


def weights(z):
    for x, y, s in [
        (14, 1, 1.22),
        (12, -1.32, 0.87),
        (15, -1.72, 0.69),
        (16.56, 0.1, 0.52),
    ]:

        def local(v, x=x, y=y, s=s):
            return Vector((x, y, z)) + s * Vector(v)

        profile(
            [
                (0, 1.18),
                (0.12, 1.27),
                (0.24, 1.27),
                (0.31, 1.19),
                (1.52, 0.93),
                (1.65, 0.84),
                (1.73, 0.63),
                (1.73, 0.02),
            ],
            iron,
            local,
            64,
        )
        for h, r in [(0.24, 1.24), (1.42, 0.962), (1.63, 0.84)]:
            hoop(h, r, 0.057, brass, local)
        for d in (-1, 1):
            pipe(
                local((0.39 * d, 0, 1.66)),
                local((0.39 * d, 0, 2.21)),
                0.117 * s,
                brass,
                16,
            )
        pipe(local((-0.49, 0, 2.19)), local((0.49, 0, 2.19)), 0.13 * s, brass, 16)
    finish("Test weights")


def pan(x):
    top = 17 + 0.155 * x
    z = top - 10

    def local(v):
        return Vector(v) + Vector((x, 0, z))

    profile(
        [
            (-1.56, 0.02),
            (-1.56, 1.6),
            (-1.44, 1.83),
            (-1.29, 3.1),
            (-1.03, 4.35),
            (-0.83, 4.95),
            (-0.53, 5.43),
            (-0.39, 5.52),
            (0.22, 5.61),
            (0.34, 5.51),
            (0.31, 5.34),
            (0.05, 5.12),
            (-0.03, 4.97),
            (-0.03, 0.02),
        ],
        paint,
        local,
        128,
    )
    for h, r, w, m in [
        (-1.52, 1.66, 0.072, brass),
        (-1.29, 3.1, 0.065, brass),
        (-0.84, 4.94, 0.084, brass),
        (-0.59, 5.37, 0.092, iron),
        (-0.42, 5.53, 0.055, warm),
        (-0.31, 5.54, 0.07, brass),
        (0.18, 5.59, 0.066, brass),
        (0.31, 5.5, 0.112, edge),
        (0.065, 5.13, 0.052, brass),
    ]:
        hoop(h, r, w, m, local, 112)
    pipe((x, 0, z - 0.054), (x, 0, z), 5.1, steel, 128)
    for r in [2.14, 4.68, 4.84]:
        hoop(0.001, r, 0.017, brass, local, 96)
    for i in range(64):
        a = tau * i / 64

        def radial(r, h, a=a):
            return local((r * cos(a), r * sin(a), h))

        pipe(radial(5.53, -0.061), radial(5.66, -0.061), 0.069, brass, 8)
        if i % 4 == 0:
            wire(
                [
                    radial(r, h)
                    for r, h in [
                        (1.58, -1.52),
                        (3.1, -1.29),
                        (4.35, -1.03),
                        (4.95, -0.83),
                        (5.47, -0.42),
                    ]
                ],
                0.074,
                brass,
            )
            box(*radial(5.56, -0.085), 0.19, 0.218, 0.83, iron, a, "Z")
        if i % 16 != 8:
            continue
        bottom = radial(5.46, 0.44)
        anchor = Vector((x, 1.01 * (1 if sin(a) > 0 else -1), top))
        # Double cheek plates grip the rolled edge and carry a horizontal pin.
        tangent = Vector((-sin(a), cos(a), 0))
        for d in (-1, 1):
            box(
                *(radial(5.46, 0.16) + tangent * d * 0.184),
                0.59,
                0.128,
                1.24,
                brass,
                a,
                "Z",
            )
        pipe(bottom - tangent * 0.36, bottom + tangent * 0.36, 0.227, iron, 24)
        pipe(bottom - tangent * 0.39, bottom + tangent * 0.39, 0.121, edge, 6)
        v = anchor - bottom

        def p(t, bottom=bottom, v=v):
            return bottom + v * t

        pipe(bottom, anchor, 0.096, steel, 12)
        for t in [0.06, 0.89]:
            pipe(p(t - 0.037), p(t + 0.044), 0.183, brass, 16, 0.139)
            for offset in [-0.031, -0.012, 0.005, 0.03]:
                pipe(p(t + offset), p(t + offset + 0.006), 0.202, iron, 12)
        for t in [0.18, 0.31]:
            pipe(p(t - 0.02), p(t + 0.02), 0.157, steel, 6)
        for d in (-1, 1):
            wire(
                [
                    p(0.176),
                    p(0.202) + d * tangent * 0.18,
                    p(0.288) + d * tangent * 0.18,
                    p(0.314),
                ],
                0.071,
                brass,
            )
    for d in [-1, 1]:
        for y, r, m in [
            (0, 0.89, iron),
            (0.71, 0.79, brass),
            (0.9, 0.661, paint),
            (1.06, 0.48, brass),
            (1.27, 0.36, iron),
            (1.41, 0.22, warm),
        ]:
            pipe(
                (x, y * d, top),
                (x, (y + (0.73 if y == 0 else 0.235)) * d, top),
                r,
                m,
                48,
            )
    finish("Produce pan" if x < 0 else "Weights pan")
    if x > 0:
        weights(z)


def build_scale():
    pedestal()
    beam()
    gauge()
    pan(-14)
    pan(14)
    crate()
