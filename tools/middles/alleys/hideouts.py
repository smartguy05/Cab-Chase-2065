"""Pipeworks and hiding places. Local coordinates in metres, Z up."""

import itertools
import json
import sys
from math import atan2, cos, sin, tau
from pathlib import Path
from random import Random

import bpy
from mathutils import Vector

here = Path(__file__).resolve().parent
maps = here.parents[2] / "content/map"
sys.path[:0] = [str(here), str(maps), str(here.parent / "landmarks"), str(here.parent)]

from big_scale import brass, edge, paint
from build import finish, hoop, profile
from cross import basalt, lettering
from frontage import (
    box,
    cotton,
    cream,
    export,
    glass,
    ink,
    iron,
    mat,
    mesh,
    pipe,
    place,
    save,
    sc,
    steel,
    wire,
    wood,
)
from map_shapes import path_of

from make import amber, disc, hazard, mint, motor, ochre, plaque, stop

routes = json.loads((maps / "routes.json").read_text())
rng = Random(468)
blue = mat("Polar blue", (0.12, 0.52, 1), 0.28, 3)
green = mat("Acid", (0.35, 1, 0.094), 0.3, 3)
marble = mat("Marble", (0.68, 0.664, 0.59), 0.32)
wine = mat("Wine enamel", (0.26, 0.026, 0.033), 0.33, 0.0, 0.26)


tunnels = {
    "big_pipe": "SHA_PW_A01",
    "dead_letter": "SUM_OF_A06",
    "overflow_link": "SHA_XX_L040",
    "pool_link": "SUM_OF_L002",
}


def tunnel(name):
    route = next(l for l in routes["lines"] if l["id"] == tunnels[name])
    # The model is made with corners. pipeworks/outlet.py bends it round
    route = {**route, "via": route.get("corners", route.get("via", []))}
    points = [Vector(p) for p in path_of(routes)(route)]
    points = [p - points[0] for p in points]
    normals = [
        Vector((q.y - p.y, p.x - q.x, 0)).normalized()
        for p, q in itertools.pairwise(points)
    ]
    joints = (
        [normals[0]]
        + [(a + b) / (1 + a.dot(b)) for a, b in itertools.pairwise(normals)]
        + [normals[-1]]
    )
    # Share the shear of a steep bend between its incoming and outgoing
    # sections. Give the elbow extra headroom where the two grades diverge.
    flare = [1.0] * len(joints)
    for i in range(1, len(joints) - 1):

        def grade(delta, axis=joints[i]):
            return axis.dot(delta) * delta.z / delta.xy.length_squared

        incoming = grade(points[i] - points[i - 1])
        outgoing = grade(points[i + 1] - points[i])
        if abs(outgoing - incoming) > 0.55:
            joints[i].z = (incoming + outgoing) / 2
            flare[i] += 0.62 * abs(outgoing - incoming)
    w = route["width_m"] / 2
    h = route["height_m"] / 2
    sump = name in ("dead_letter", "pool_link")
    skin = basalt if sump else paint
    glow = amber if sump else green
    n = 64
    for leg, (a, b) in enumerate(itertools.pairwise(points)):

        def pt(
            t,
            k,
            r,
            a=a,
            b=b,
            u=joints[leg],
            v=joints[leg + 1],
            f=flare[leg],
            g=flare[leg + 1],
        ):
            return (
                a.lerp(b, t)
                + u.lerp(v, t) * ((w + r) * cos(k * tau / n))
                + Vector((0, 0, (h * (f + (g - f) * t) + r) * sin(k * tau / n)))
            )

        def shell(rings, m, pt=pt):
            verts = [pt(t, i, r) for t, r in rings for i in range(n)]
            faces = [
                (
                    j * n + i,
                    j * n + (i + 1) % n,
                    (j + 1) * n + (i + 1) % n,
                    (j + 1) * n + i,
                )
                for j in range(len(rings) - 1)
                for i in range(n)
            ]
            mesh(verts, faces, m)

        shell([(0, 0.52), (0, 0.14), (1, 0.14), (1, 0.52), (0, 0.52)], skin)
        count = round((b - a).length / 12)
        for j in range(count):
            t = (j + 0.5) / count
            scale = 1 / (b - a).length
            shell(
                [
                    (t - 0.62 * scale, 0.14),
                    (t - 0.53 * scale, -0.19),
                    (t + 0.53 * scale, -0.19),
                    (t + 0.62 * scale, 0.14),
                ],
                iron,
            )
            for d in [-1, 1]:
                m = t + d * 0.41 * scale
                shell(
                    [
                        (m - 0.071 * scale, -0.19),
                        (m - 0.052 * scale, -0.26),
                        (m + 0.052 * scale, -0.26),
                        (m + 0.071 * scale, -0.19),
                    ],
                    brass,
                )
            for k in range(0, 64, 4):
                pipe(pt(t, k, -0.185), pt(t, k, -0.288), 0.101, steel, 6)
            for k in [3, 13, 19, 29, 35, 45, 51, 61]:
                pipe(
                    pt(t - 0.34 / count, k, -0.077),
                    pt(t + 0.34 / count, k, -0.077),
                    0.105,
                    glow if k % 16 in [3, 13] and k < 32 else cream,
                    8,
                )
        for k in [1, 2, 14, 18, 30, 31, 33, 34, 46, 50, 62, 63]:
            pipe(
                pt(0, k, -0.059), pt(1, k, -0.059), 0.133, brass if k % 2 else steel, 10
            )
        finish(f"Tube {leg + 1}")

    # Flared, bolted inlet with a separate name board.
    def transform(p):
        return (
            normals[0] * p[0]
            + Vector((0, 0, p[1]))
            + Vector((normals[0].y, -normals[0].x, 0)) * p[2]
        )

    # Elliptical intake flange, built in front of the first cross section.
    def inlet(r, k, z):
        return transform(((w + r) * cos(tau * k / n), (h + r) * sin(tau * k / n), z))

    for m, rings in [
        (
            iron,
            [(0.1, 0), (0.63, 1.43), (1.62, 1.43), (1.62, 0.68), (0.5, 0), (0.1, 0)],
        ),
        (brass, [(0.65, 1.426), (0.67, 1.55), (0.81, 1.55), (0.83, 1.426)]),
        (skin, [(0.84, 1.428), (0.87, 1.5), (1.52, 1.5), (1.55, 1.428)]),
    ]:
        v = [inlet(r, k, z) for r, z in rings for k in range(n)]
        mesh(
            v,
            [
                (
                    j * n + i,
                    (j + 1) * n + i,
                    (j + 1) * n + (i + 1) % n,
                    j * n + (i + 1) % n,
                )
                for i in range(n)
                for j in range(len(rings) - 1)
            ],
            m,
        )
    for k in range(0, n, 2):
        pipe(inlet(1.24, k, 1.486), inlet(1.24, k, 1.63), 0.17, steel, 12)
        pipe(inlet(1.24, k, 1.62), inlet(1.24, k, 1.727), 0.118, edge, 6)
    finish("Inlet")
    title = route.get("name", "Overflow" if not sump else "Outfall")
    plaque(0, -1.78, h + 1.12, 7.48, 1.15, title.upper(), 0.555, glow)
    ob = finish("Header")
    ob.rotation_euler.z = atan2(normals[0].y, normals[0].x)


def tower(name):
    title, skin, glow = {
        "soup": ("SOUP   STREET", paint, amber),
        "shareholder": ("SHAREHOLDER", steel, blue),
        "carriage": ("CARRIAGE   HOUSE", marble, cream),
    }[name]
    # Full-height lift court. Rear stalls repeat every five metres vertically.
    box(0, 10.5, -0.42, 26, 22, 0.82, basalt)
    box(0, 10.5, 40.26, 26, 22, 0.76, skin)
    box(0, 21.18, 20, 26, 0.61, 40, iron)
    for d in [-1, 1]:
        box(d * 12.72, 10.5, 20, 0.47, 21, 40, skin)
        for j in range(5):
            y = j * 4 + 2.3
            box(
                d * 13,
                y,
                20,
                0.27,
                3.86,
                39.93,
                glass if name == "shareholder" else basalt,
            )
            for k in range(8):
                z = k * 5 + 2.46
                for s in [-1, 1]:
                    box(13.22 * d, y + 0.916 * s, z, 0.15, 1.64, 3.96, skin)
                    box(
                        13.31 * d,
                        y + 0.916 * s,
                        z,
                        0.11,
                        0.87,
                        2.97,
                        glass if name != "soup" else iron,
                    )
                    box(13.41 * d, y + 0.916 * s, z + 1.62, 0.16, 1.47, 0.084, glow)
        for y in [0, 10.5, 20.61]:
            box(d * 13.63, y, 20, 0.846, 0.71, 41.36, skin)
            pipe((d * 13.63, y - 0.43, 0), (d * 13.63, y - 0.43, 40), 0.143, brass, 16)
    finish("Shell")
    box(0, 16, -0.24, 25, 10, 0.47, basalt)
    box(0, 11, -0.271, 25, 0.39, 0.46, skin)
    for j in range(7):
        x = (j - 3) * 4
        box(x, 15.93, 0.012, 0.106, 9.79, 0.023, cotton)
        box(x, 20.45, 2.24, 0.31, 0.65, 4.81, skin)
        for k in range(3):
            box(x, 20.075, 0.55 + k * 0.52, 0.324, 0.16, 0.161, ochre)
    for j in range(6):
        x = (j - 2.5) * 4
        box(x, 20.24, 2.4, 3.43, 0.21, 4.31, paint if name == "soup" else glass)
        box(x, 20.082, 2.34, 2.66, 0.19, 0.99, ink)
        lettering(f"{j + 1:02}", x, 19.975, 2.34, 0.969, glow)
        for d in [-1, 1]:
            box(x + d * 1.62, 15.65, 4.46, 0.127, 7.6, 0.107, cream)
            box(x + d * 1.41, 19.16, 0.079, 0.58, 0.27, 0.124, ochre)
            box(x + d * 1.41, 11.51, 0.018, 0.71, 0.37, 0.03, mint)
        box(x, 15.65, 4.44, 3.61, 7.71, 0.117, skin)
        box(x, 11.27, 4.23, 2.76, 0.237, 0.141, glow)
    save("Stalls")
    for k in range(8):
        z = k * 5
        place("Stalls", 0, 0, z)
        for d in [-1, 1]:
            x = d * 8.63
            box(x, 0.022, z + 2.48, 8.42, 0.51, 4.975, skin)
            for j in range(4):
                u = d * (5.53 + j * 2.012)
                box(u, -0.298, z + 2.44, 1.827, 0.257, 3.93, iron)
                if name == "soup":
                    for s in range(10):
                        box(
                            u,
                            -0.494,
                            z + 0.814 + s * 0.357,
                            1.69,
                            0.297,
                            0.158,
                            steel,
                            -0.35,
                        )
                else:
                    box(u, -0.471, z + 2.44, 1.56, 0.16, 3.78, glass)
                    for s in [-1, 1]:
                        box(u + 0.646 * s, -0.586, z + 2.44, 0.056, 0.111, 3.78, brass)
                box(u, -0.516, z + 4.56, 1.89, 0.327, 0.111, glow)
            box(d * 4.29, -0.27, z + 2.47, 0.58, 0.96, 4.998, brass)
            box(
                d * 4.29, -0.763, z + 2.47, 0.199, 0.131, 4.13, mint if k == 0 else glow
            )
            plaque(d * 11.56, 7.79, z + 3.56, 1.59, 1.36, f"L{k + 1}", 0.742, glow)
            box(d * 12.29, 7.97, z + 3.56, 0.43, 0.35, 1.51, skin)
        if k:
            box(0, 0, z + 2.49, 8.39, 0.52, 4.98, ink)
            for d in [-1, 1]:
                box(1.91 * d, -0.271, z + 2.49, 3.62, 0.22, 4.42, glass)
                for t in [-1, 1]:
                    box(
                        1.91 * d + t * 0.84, -0.411, z + 2.49, 0.049, 0.082, 4.35, steel
                    )
            box(0, -0.43, z + 0.112, 8.17, 0.35, 0.31, skin)
            if k == 4:
                plaque(0, -0.58, z + 2.41, 5.63, 5.63, "P", 5.72, glow)
            else:
                for t in [-1, 1]:
                    box(
                        t * 0.756,
                        -0.605,
                        z + 2.48,
                        1.88,
                        0.173,
                        0.263,
                        glow,
                        t * -0.558,
                        "Y",
                    )
        finish(f"Level {k + 1}")
    plaque(0, -0.61, 6, 8.22, 1.69, title, 0.746, glow)
    for d in [-1, 1]:
        hazard(d * 3.38, -0.48, -0.247, 5.67, 0.39)
        motor(4.3 * d, -0.73, 4.88, 0.431)
    finish("Entry")


def ledge(name):
    signal = name == "signal_deck"
    upper = name in ("letter_o", "cradle")
    skin = steel if upper else paint
    light = blue if upper else cream
    # Same parking pad and seat datum for all six brackets.
    box(0, 3, -0.25, 12, 6, 0.37, iron)
    for j in range(16):
        box((j - 7.5) * 0.746, 3, -0.071, 0.726, 5.97, 0.142, skin)
    for s in [-1, 1]:
        for j in range(4):
            box(s * (3.96 + j * 0.248), 2.88, 0.008, 0.115, 4.77, 0.015, ochre)
        box(s * 5.78, 3, -0.48, 0.29, 6, 0.52, brass)
        for i in range(5):
            x = s * 5.79
            pipe((x, 0.17 + 1.39 * i, -0.21), (x, 0.17 + 1.39 * i, 1.32), 0.048, steel)
        for z in [0.62, 1.31]:
            pipe((x, 0.11, z), (x, 5.93, z), 0.054, brass)
        if name not in ("cradle", "letter_o"):
            pipe((s * 5.44, 0.35, -0.41), (s * 5.44, 5.67, -3.42), 0.152, steel, 12)
            box(s * 5.44, 5.81, -1.91, 0.68, 0.33, 3.42, iron)
        box(s * 5.28, -0.09, -0.31, 1.22, 0.28, 0.26, light)
    box(0, 0, -0.37, 12.1, 0.27, 0.638, iron)
    hazard(0, -0.17, -0.33, 8.94, 0.337)
    finish("Deck")
    if name == "letter_o":

        def upright(v):
            return Vector((-v[0] * 1.56, v[2], v[1] + 1.91))

        # Looking in along +Y, the counter of the O is also the entrance.
        profile(
            [
                (-0.13, 3.53),
                (-0.63, 3.77),
                (-0.63, 4.5),
                (-0.32, 4.78),
                (5.96, 4.78),
                (5.96, 3.53),
                (-0.13, 3.53),
            ],
            brass,
            upright,
            96,
        )
        for j in range(5):
            hoop(-0.714, 3.81 + 0.159 * j, 0.072, blue if j % 2 else cream, upright, 96)
        for k in range(32):
            a = k * tau / 32
            disc(7.03 * cos(a), -0.61, 1.91 + 4.51 * sin(a), 0.073, 0.146, edge, 8)
        finish("Marquee")
        return
    for d in [-1, 1]:
        x = d * 5.58
        if name == "cradle":
            for y in [0.65, 5.35]:
                pipe((x, y, 0), (x, y, 12), 0.041, steel)
                box(x, y, 0.624, 0.78, 0.69, 1.24, iron)
                motor(x, y - 0.36, 0.62, 0.322)
                hazard(x, y - 0.42, 1.11, 0.71, 0.156)
            box(x, 3, 0.633, 0.734, 1.96, 1.31, steel)
            box(x, 3, 1.349, 0.76, 2.04, 0.132, ochre)
            plaque(x, 1.961, 0.646, 0.681, 0.546, "UP", 0.255, blue)
        else:
            for y in [0.24, 5.81]:
                box(x, y, 2.22, 0.28, 0.31, 4.66, iron)
                pipe((x, y, 3.36), (x - d * 0.92, y, 4.27), 0.071, brass)
            box(x, 3, 4.35, 0.36, 6.42, 0.39, skin)
    if name == "cradle":
        for z in [0.63, 1.31]:
            pipe((-5.78, 5.73, z), (5.78, 5.73, z), 0.053, brass)
        for j in range(7):
            pipe(((j - 3) * 1.83, 5.73, 0), ((j - 3) * 1.83, 5.73, 1.31), 0.038, steel)
        finish("Hoists")
        return
    box(0, 0.24, 4.37, 11.44, 0.54, 0.51, iron)
    box(0, 5.73, 4.34, 11.44, 0.48, 0.49, iron)
    if name == "canopy":
        for j in range(17):
            x = (j - 8) * 0.67
            length = rng.uniform(3.2, 6.5) if j < 7 else 6.61
            box(x, 6 - length / 2, 4.57, 0.66, length, 0.12, steel if j % 3 else paint)
            box(x - 0.302, 6 - length / 2, 4.655, 0.045, length, 0.097, iron)
        plaque(0, -0.112, 4.32, 8.29, 0.983, "MIND    THE    GAP", 0.583, cotton)
    elif name == "laundry_shelf":
        for j in range(3):
            y = 0.29 + 2.51 * j
            wire(
                [(k * 0.47, y, 4.235 + 0.005 * k * k) for k in range(-12, 13)],
                0.024,
                wood,
            )
            for k in [-2, -1, 0, 1, 2]:
                m = cotton if (k + j) % 3 else wine
                x = k * 2.13

                def cloth(u, t, x=x, y=y, k=k):
                    X = x + 1.92 * (u - 0.5)
                    return (
                        X,
                        y + 0.061 * sin(21 * u + 2 * t) + 0.41 * t * t,
                        4.23
                        + 0.005 * (X / 0.47) ** 2
                        - t * (1.09 + 0.22 * cos(k))
                        + 0.042 * t * sin(13 * u),
                    )

                from make import grid

                grid(24, 12, cloth, lambda a, b, m=m: m)
                for s in [-0.82, 0.82]:
                    box(
                        x + s,
                        y,
                        4.24 + 0.005 * ((x + s) / 0.47) ** 2,
                        0.083,
                        0.075,
                        0.217,
                        wood,
                    )
    else:
        for j in range(12):
            x = (j - 5.5) * 0.918
            box(x, 0.24, 5.19, 0.113, 0.234, 1.47, brass, 0.674 * (-1) ** j, "Y")
        box(0, 0.24, 5.81, 11.45, 0.37, 0.22, steel)
        if signal:
            for d in [-1, 1]:
                x = d * 5.33
                box(x, -0.22, 3.38, 1.16, 0.71, 3.54, iron)
                for j, m in enumerate([mint, amber, stop]):
                    disc(x, -0.567, 2.32 + j * 1.04, 0.492, 0.277, brass)
                    disc(
                        x,
                        -0.831,
                        2.32 + j * 1.04,
                        0.393,
                        0.081,
                        m if j == (2 if d > 0 else 0) else glass,
                    )
        else:
            for x in [-4.66, -2.34, 0, 2.34, 4.66]:
                box(x, -0.12, 4.16, 1.87, 0.4, 0.37, brass)
                box(x, -0.34, 4.16, 1.59, 0.12, 0.21, cream)
            for x in [-5, 5]:
                for j in range(14):
                    box(x, 5.43, 0.148 + j * 0.31, 1.2, 0.233, 0.114, steel)
        plaque(
            0,
            -0.174,
            5.12,
            7.66,
            0.941,
            "SIGNAL   /   09" if signal else "INSPECTED     2131",
            0.575,
            light,
        )
    finish("Crown")


def vent(name):
    grille = name == "grille"
    box(0, 0, -3.37, 10, 6, 0.58, iron)
    for d in [-1, 1]:
        x = d * 4.37
        box(x, 0, -2.91, 0.99, 5.83, 0.72, paint)
        for j in range(13):
            box(x, (j - 6) * 0.404, -2.513, 0.694, 0.251, 0.12, steel)
        for y in [-2.61, 2.61]:
            pipe((x, y, -3.61), (x, y, -2.33), 0.186, brass, 8)
        pipe((d * 1.29, 0, -2.37), (d * 4.28, 0, -2.37), 0.41, brass, 24)
        for k in [2.68, 3.62]:
            pipe((d * k, 0, -2.37), (d * (k + 0.176), 0, -2.37), 0.56, steel, 24)
        box(x, -2.91, -2.19, 0.916, 0.62, 1.421, iron)
        motor(x, -3.19, -2.17, 0.399)
        for s in [-1, 1]:
            pipe(
                (x + s * 0.18, -2.86, -1.54), (x + s * 0.18, -2.86, -0.86), 0.051, steel
            )
        box(x, -2.86, -0.81, 0.63, 0.22, 0.177, green)
    hazard(0, -3.024, -3.37, 7.71, 0.431)
    finish("Service plinth")
    profile(
        [
            (-3.14, 1.93),
            (-2.95, 2.24),
            (-2.65, 2.24),
            (-2.47, 1.91),
            (-1.72, 1.91),
            (-1.55, 2.12),
            (-1.28, 2.12),
            (-1.28, 1.53),
            (-3.14, 1.53),
            (-3.14, 1.93),
        ],
        paint,
        n=64,
    )
    for z, r in [(-2.83, 2.25), (-1.43, 2.12)]:
        hoop(z, r, 0.064, brass, n=64)
    for i in range(24):
        a = i * tau / 24
        x, y = 1.953 * cos(a), 1.953 * sin(a)
        pipe((x, y, -1.31), (x, y, -1.176), 0.089, steel, 6)
    pipe((0, 0, -3.09), (0, 0, -2.97), 1.62, ink, 48)
    finish("Flange")
    if grille:
        profile(
            [
                (-1.29, 1.82),
                (-0.46, 2.51),
                (-0.17, 2.51),
                (-0.17, 2.23),
                (-0.51, 2.23),
                (-1.29, 1.51),
                (-1.29, 1.82),
            ],
            brass,
            n=64,
        )
        for j in range(-10, 11):
            x = j * 0.214
            half = (2.24**2 - x * x) ** 0.5
            box(x, 0, -0.24, 0.117, half * 2, 0.169, steel, 0.18, "Y")
            box(0, x, -0.389, half * 2, 0.063, 0.123, iron)
        for r in [0.681, 1.42, 2.24, 2.48]:
            hoop(-0.12, r, 0.052, iron, n=64)
        for j in range(6):
            a = j * tau / 6
            pipe((0, 0, -0.12), (2.3 * cos(a), 2.3 * sin(a), -0.12), 0.062, brass)
        finish("Steam outlet grille")
    else:
        # Paired rims share the tear profile so the cut edge has real wall thickness.
        n = 72
        sections = [[] for _ in range(6)]
        for j in range(n):
            a = j * tau / n
            tear = 0.365 * sin(5 * a) + 0.17 * sin(17 * a) + rng.uniform(-0.155, 0.173)
            roll = 0.26 + 0.29 * sin(5 * a) + rng.uniform(0.015, 0.185)
            for ring, (z, r) in zip(
                sections,
                [
                    (-1.28, 1.803),
                    (-0.754, 1.803),
                    (-0.066 + tear, 1.813 + roll),
                    (-0.082 + tear, 1.704 + roll),
                    (-0.754, 1.694),
                    (-1.28, 1.694),
                ],
                strict=True,
            ):
                ring.append((r * cos(a), r * sin(a), z))
        for a, b, m in zip(
            sections,
            sections[1:] + sections[:1],
            [paint, paint, edge, iron, iron, iron],
            strict=True,
        ):
            mesh(a + b, [(i, (i + 1) % n, (i + 1) % n + n, i + n) for i in range(n)], m)
        finish("Steam outlet breach")
    plaque(
        0,
        -2.54,
        -1.92,
        3.33,
        0.689,
        "RELIEF   07" if grille else "HOT   MAIN",
        0.412,
        amber,
    )
    for d in [-1, 1]:
        pipe((d * 1.31, -2.55, -3.14), (d * 1.31, -2.55, -2.11), 0.074, steel)
    finish("Service tag")


name = sys.argv[-1]
if name in tunnels:
    tunnel(name)
elif name in ("soup", "shareholder", "carriage"):
    tower(name)
elif name in ("grille", "burst"):
    vent(name)
else:
    ledge(name)
export(name, list(sc.objects), here)
bpy.ops.wm.save_as_mainfile(filepath=str(here / (name + ".blend")), compress=True)
