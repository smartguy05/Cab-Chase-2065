"""Tangle Market. Modules face -Y, with deck height at zero."""

import sys
from math import cos, pi, sin, tau
from pathlib import Path

import bmesh
import bpy
from mathutils import Vector

here = Path(__file__).resolve().parent
sys.path[:0] = [str(here.parent), str(here.parent / "last_call")]
from forms import tube, turn
from frontage import (
    assets,
    box,
    cotton,
    export,
    ink,
    iron,
    leaf,
    mat,
    mesh,
    pipe,
    place,
    red,
    rng,
    rust,
    sage,
    save,
    sc,
    steel,
)

with bpy.data.libraries.load(str(here.parent / "last_call/last_call.blend")) as (
    _,
    dst,
):
    dst.materials = ["timber", "alloy", "enamel", "baize"]
wood, brass, patina, cloth = dst.materials
bronze = mat("Dark bronze", (0.184, 0.097, 0.046), 0.61, 0, 0.52)


def part(name, xyz=(0, 0, 0), width=0.006):
    save(name)
    d = assets[name]
    uv = d.uv_layers.active.data
    for p in d.polygons:
        m = d.materials[p.material_index]
        scale = {wood: 2.4, brass: 5.1, patina: 1.87}.get(m)
        if scale:
            for k in p.loop_indices:
                uv[k].uv *= scale
    if width:
        bm = bmesh.new()
        bm.from_mesh(d)
        edges = [
            e
            for e in bm.edges
            if e.is_manifold
            and e.calc_face_angle() > 1.32
            and all(
                a.calc_length() > width * 2.5 for v in e.verts for a in v.link_edges
            )
        ]
        bmesh.ops.bevel(bm, geom=edges, offset=width, segments=2, affect="EDGES")
        bm.to_mesh(d)
        bm.free()
        d.update()
    d.shade_smooth()
    d.set_sharp_from_angle(angle=0.87)
    return place(name, *xyz)


serif = bpy.data.fonts.load("/usr/share/fonts/truetype/dejavu/DejaVuSerif-Bold.ttf")


def letters(s, x, y, z, w, m, depth=0.005, font=None):
    d = bpy.data.curves.new("Type", "FONT")
    d.body = s
    d.align_x = d.align_y = "CENTER"
    d.space_character = 1.1
    d.extrude = depth
    d.resolution_u = 4
    if font:
        d.font = font
    o = bpy.data.objects.new("Type", d)
    sc.collection.objects.link(o)
    bpy.context.view_layer.update()
    g = o.to_mesh()
    k = w / o.dimensions.x
    mesh(
        [(x + v.co.x * k, y - v.co.z, z + v.co.y * k) for v in g.vertices],
        [tuple(f.vertices) for f in g.polygons],
        m,
    )
    o.to_mesh_clear()
    bpy.data.objects.remove(o, do_unlink=True)
    bpy.data.curves.remove(d)


def arc(x, y, z, r, b, m, a=0, end=tau, n=56):
    tube(
        [
            (x + r * cos(a + (end - a) * i / n), y, z + r * sin(a + (end - a) * i / n))
            for i in range(n + 1)
        ],
        b,
        m,
    )


def roundel(x, y, z, r, h, m):
    turn(
        (x, y, z),
        [(0, r * 0.95), (0.18 * h, r), (0.82 * h, r), (h, r * 0.937)],
        m,
        48,
        pi / 2,
    )


from forms import loft
from frontage import clay, jade


def texture(key):
    im = bpy.data.images.load(str(here / "maps" / (key + ".jpg")))
    im.pack()
    return im


cream = mat("Old ivory", (0.79, 0.678, 0.434))
twill = texture("twill")
twill.colorspace_settings.name = "Non-Color"


def canvas(name):
    m = mat(name, (0.4, 0.3, 0.2), 0.91)
    t = m.node_tree
    bs = t.nodes.get("Principled BSDF")
    for im, socket in [(texture(name), "Base Color"), (twill, "Normal")]:
        node = t.nodes.new("ShaderNodeTexImage")
        node.image = im
        out = node.outputs[0]
        if socket == "Normal":
            bump = t.nodes.new("ShaderNodeNormalMap")
            t.links.new(out, bump.inputs[1])
            out = bump.outputs[0]
        t.links.new(out, bs.inputs[socket])
    return m


madder, curry, indigo, pine, flax = map(
    canvas, ["madder", "curry", "indigo", "pine", "flax"]
)
lit = mat("Porcelain light", (1, 0.68, 0.31), 0.7, 2.15)
ember = mat("Lacquered paper", (1, 0.114, 0.023), 0.8, 1.27)
blue = mat("Chute", (0.07, 0.44, 1), 0.6, 4)
gold = mat("Brushed gold", (0.83, 0.457, 0.125), 0.52, 0, 0.44)
dusk = mat("Petrol", (0.016, 0.066, 0.061))
rope = mat("Sisal", (0.434, 0.256, 0.122))
pick = rng.choice
rand = rng.uniform


def lantern(x, y, top, r, m, drop=0.2):
    z = top - drop - 1.28 * r
    pipe((x, y, top), (x, y, z + r), 0.012, iron)
    turn(
        (x, y, z),
        [
            (r * 1.18 * sin(a), r * cos(a) * (1 + 0.039 * (-1) ** k))
            for k in range(33)
            for a in [(k - 16) * 0.072]
        ],
        m,
        24,
    )
    for s in (-1, 1):
        turn(
            (x, y, z + s * 1.12 * r),
            [(-0.124 * r, 0.48 * r), (0.126 * r, 0.48 * r)],
            bronze,
            20,
        )
    for j in range(7):
        a = j * tau / 7
        tube(
            [
                (
                    x + r * cos(a) * cos(b),
                    y + r * sin(a) * cos(b),
                    z + r * 1.18 * sin(b),
                )
                for b in [i * 0.165 for i in range(-7, 8)]
            ],
            0.005,
            bronze,
            5,
        )
    pipe((x, y, z - 1.19 * r), (x + 0.025, y, z - 1.94 * r), 0.015, madder, 9, 0.045)


def gate():
    for s in (-1, 1):
        x = s * 6.94
        for y in (-0.55, 0.55):
            for u in (-0.36, 0.36):
                pipe((x + u, y, -2), (x + u, y, 10), 0.136, clay, 20)
                pipe((x + u, y, 10), (x + u, y, 15), 0.047, iron)
                for i in range(7):
                    h = i * 1.7 - 1.8
                    turn(
                        (x + u, y, h),
                        [
                            (0, 0.177),
                            (0.073, 0.191),
                            (0.131, 0.166),
                            (0.29, 0.165),
                            (0.331, 0.19),
                        ],
                        brass,
                        20,
                    )
                    pipe((x + u, y, h + 0.24), (x - u, y, h + 1.7), 0.045, iron)
                    pipe((x + u, y, h + 0.24), (x + u, -y, h + 1.7), 0.041, steel)
            for h in (-1, 3, 7):
                box(x, y, h, 0.9, 0.23, 1.31, patina)
                for k in (-1, 0, 1):
                    box(x, y - 0.14, h + k * 0.32, 0.56, 0.074, 0.099, lit)
        for h in (1.4, 5.28):
            lantern(x - s * 0.59, -0.63, h, 0.31, ember, 0.32)
            pipe((x, -0.55, h), (x - s * 0.74, -0.63, h), 0.058, brass)
        for y in (-0.52, 0.52):
            tube(
                [(s * i * 0.25, y, 7.99 - 0.047 * (i * 0.25) ** 2) for i in range(29)],
                0.153,
                clay,
            )
            for i in range(14):
                u = i * 0.5
                pipe(
                    (s * u, y, 7.99 - 0.047 * u * u),
                    (s * (u + 0.25), y, 8.7),
                    0.059,
                    brass,
                )
                pipe(
                    (s * (u + 0.25), y, 8.7),
                    (s * (u + 0.5), y, 7.99 - 0.047 * (u + 0.5) ** 2),
                    0.059,
                    brass,
                )
        for h in (8.74, 9.08):
            tube(
                [
                    (s * i * 0.31, -0.08, h + max(i - 16, 0) ** 2 * 0.014)
                    for i in range(29)
                ],
                0.156,
                patina,
            )
        for x0 in (5.54,):
            roundel(s * x0, -0.6, 8.06, 0.89, 0.27, bronze)
            roundel(s * x0, -0.86, 8.06, 0.764, 0.06, dusk)
            arc(s * x0, -0.925, 8.06, 0.67, 0.035, gold)
            letters("N" if s < 0 else "7", s * x0, -0.94, 8.06, 0.77, lit, 0.036, serif)
        for j in range(3):
            lantern(
                s * (7.65 + j * 0.44),
                -0.09,
                9.17 + j * 0.16,
                0.183,
                lit,
                0.36 + j * 0.35,
            )
    box(0, -0.62, 8.118, 9.67, 0.51, 1.88, wood)
    box(0, -0.899, 8.118, 9.39, 0.082, 1.706, patina)
    box(0, -0.956, 8.118, 9.08, 0.048, 1.495, dusk)
    for s in (-1, 1):
        box(0, -0.992, 8.118 + s * 0.75, 9.15, 0.072, 0.053, brass)
    letters("TANGLE MARKET", 0, -1, 8.241, 8.71, lit, 0.066, serif)
    letters(
        "N O R T H    G A T E      /      R O P E    W A L K      /      C H U T E    7",
        0,
        -1,
        7.62,
        6.24,
        gold,
        0.021,
    )
    for j in range(2):
        z = 6.76 + j * 0.52
        tube(
            [(i * 0.25, 0.34 + j, z + 0.023 * (i * 0.25) ** 2) for i in range(-28, 29)],
            0.028,
            iron,
        )
        for k in range(-9, 10):
            x = k * 0.7
            lantern(
                x,
                0.34 + j,
                z + 0.023 * x * x,
                rand(0.116, 0.205),
                pick([ember, lit, ember]),
                rand(0.05, 0.38),
            )
    # Street camera with sun shield and lens.
    pipe((-6.94, -0.61, 4.56), (-6.94, -1.49, 4.56), 0.063, steel)
    box(-6.94, -1.39, 4.34, 0.53, 0.78, 0.387, cream)
    box(-6.94, -1.46, 4.543, 0.62, 0.99, 0.06, patina)
    for y, r, m in [
        (-1.77, 0.161, iron),
        (-1.845, 0.122, steel),
        (-1.92, 0.105, ink),
        (-1.995, 0.047, blue),
    ]:
        roundel(-6.94, y, 4.34, r, 0.08, m)
    return part("North gate", width=0.012)


def clothpoint(i, u, t):
    x = u * 2.43
    wave = 0.027 * sin(x * 19 + i) + 0.018 * cos(31 * x + t * 5)
    high = 3.22 + 0.21 * sin(i * 2)
    z = (
        high
        + (0.21 + 0.14 * cos(i)) * sin(t * pi)
        - 0.49 * t
        - 0.116 * (1 - u * u)
        + wave
    )
    if t > 1:
        f = (t - 1) * 4
        z = (
            high
            - 0.49
            - 0.116 * (1 - u * u)
            + wave
            - f * (0.19 + 0.061 * cos(12 * pi * u) + 0.062 * sin(i + x))
        )
    return (x, 2.57 - min(t, 1) * 3.61 + wave * min(t, 1), z)


def canopy(i, color):
    for k in range(12):
        rows = [
            [clothpoint(i, (k + a / 8) / 6 - 1, b / 24) for a in range(9)]
            for b in range(31)
        ]
        m = color if k % ([3, 2, 5, 4][i % 4]) or i == 5 else flax
        mesh(
            [v for row in rows for v in row],
            [(j, j + 9, j + 10, j + 1) for j in range(270) if j % 9 != 8],
            m,
        )
        tube([r[0] for r in rows], 0.009, rope, 6)
        tube(rows[-1], 0.011, curry if i % 2 else flax, 6)
    for u in (-1, 1):
        tube([clothpoint(i, u, j / 24) for j in range(25)], 0.033, steel)
    tube([clothpoint(i, j / 48, 1) for j in range(-48, 49)], 0.026, iron)
    for s in (-1, 1):
        for k in range(1 + i % 3):
            x = s * (2.03 - 0.33 * k)
            lantern(
                x,
                -0.904,
                clothpoint(i, x / 2.43, 1)[2],
                rand(0.108, 0.174),
                [lit, ember, lit, ember, blue, lit, ember, lit][i],
                rand(0.22, 0.54),
            )


def stand(i, color, title, sub):
    for j in range(16):
        box(
            0,
            j * 0.212 - 0.639,
            -0.06,
            4.84,
            0.207,
            0.118,
            wood,
            rand(-0.003, 0.003),
            "Z",
        )
    for y in (-0.67, 1.02, 2.54):
        box(0, y, -0.204, 5.05, 0.155, 0.242, patina)
        for x in (-2.31, 0, 2.31):
            box(x, 1, -0.36, 0.136, 3.54, 0.114, iron)
    for s in (-1, 1):
        for y in (-0.67, 2.54):
            x = 2.34 * s
            pipe(
                (x, y, -0.41),
                (x, y, 3.16 + 0.21 * sin(2 * i) if y > 0 else 2.78 + 0.21 * sin(2 * i)),
                0.054,
                brass,
                18,
            )
            pipe((x + 0.133 * s, y, -0.33), (x + 0.133 * s, y, 8), 0.036, steel, 16)
            for z in (-0.19, 0.33, 2.32, 3.5, 7.95):
                box(x + s * 0.091, y, z, 0.278, 0.175, 0.159, iron)
                roundel(x + s * 0.087, y - 0.085, z, 0.045, 0.03, brass)
                for k in range(4):
                    turn(
                        (x + s * 0.133, y, z + 0.09 + 0.024 * k),
                        [(0, 0.056), (0.019, 0.055)],
                        rope,
                        12,
                    )
            pipe((x, y, 0.28), (x, y + 0.68 * (1 if y < 0 else -1), -0.06), 0.033, iron)
        pipe(
            (s * 2.34, -0.67, 2.12),
            (s * 2.43, -1.04, 2.74 + 0.21 * sin(2 * i)),
            0.034,
            steel,
        )
    for j in range(21):
        box(
            (j - 10) * 0.217,
            2.47,
            1.39,
            0.213,
            0.087,
            2.77,
            pick([wood, wood, patina]) if i % 2 else wood,
        )
    for j in range(18):
        box(
            (j - 8.5) * 0.234,
            0.078,
            0.441,
            0.23,
            0.54,
            0.87,
            [patina, wood, clay, jade][i % 4] if j != 3 else wood,
        )
    for h in (0.11, 0.73):
        box(0, -0.204, h, 4.326, 0.07, 0.071, brass)
    box(0, 0.054, 0.89, 4.42, 0.82, 0.095, wood)
    box(0, -0.341, 0.885, 4.41, 0.025, 0.054, brass)
    box(0, -0.26, 0.423, 2.36, 0.065, 0.425, dusk)
    letters(sub, 0, -0.296, 0.432, 2, cream)
    z = 2.985 + 0.21 * sin(2 * i)
    for s in (-1, 1):
        pipe((s * 1.17, -1.074, z - 0.36), (s * 1.17, -1.074, z + 0.115), 0.021, iron)
    box(0, -1.107, z + 0.095, 3.25, 0.123, 0.597, wood)
    box(0, -1.176, z + 0.095, 3.152, 0.035, 0.513, [dusk, clay, indigo, pine][i % 4])
    letters(title, 0, -1.204, z + 0.1, 2.904, lit, 0.014, serif if i % 2 == 0 else None)
    for x in (-1.51, 1.51):
        for a in (-1, 1):
            roundel(x, -1.203, z + 0.095 + a * 0.187, 0.022, 0.012, brass)
    for j in range(3 if i else 0):
        box(0, 2.149, 0.867 + j * 0.522, 4.446, 0.52, 0.069, wood)
    for s in (-1, 1):
        box(s * 2.16, 2.206, 1.31, 0.079, 0.467, 2.274, brass)
    return part("Deck " + title)


def watch(x, y, z, j):
    r = rand(0.033, 0.048)
    rim = pick([brass, gold, steel, bronze])
    face = pick([ink, dusk, cream, flax, indigo])
    line = ink if face in (cream, flax) else cream
    strap = pick([rust, iron, wood, indigo, bronze])
    box(x, y, z, 0.041, 0.012, 0.223, strap)
    for s in (-1, 1):
        for k in range(5):
            if j % 3 == 1:
                box(x, y - 0.009, z + s * (0.052 + k * 0.012), 0.046, 0.009, 0.009, rim)
            elif s < 0:
                roundel(x, y - 0.006, z + s * (0.062 + k * 0.01), 0.002, 0.002, ink)
        box(x + s * 0.019, y - 0.006, z, 0.002, 0.002, 0.214, rope)
    for s in (-1, 1):
        box(x + s * 0.019, y - 0.009, z + 0.104, 0.005, 0.012, 0.026, rim)
    box(x, y - 0.01, z + 0.117, 0.042, 0.012, 0.007, rim)
    roundel(x, y - 0.006, z, r, 0.019, rim)
    roundel(x, y - 0.025, z, r * 0.859, 0.002, face)
    pipe((x + r * 0.95, y - 0.014, z), (x + r + 0.008, y - 0.014, z), 0.007, rim)
    for k in range(12):
        a = k * pi / 6
        box(
            x + 0.7 * r * sin(a),
            y - 0.028,
            z + 0.7 * r * cos(a),
            0.0026,
            0.001,
            0.012 if k % 3 == 0 else 0.005,
            line,
            a,
            "Y",
        )
    for a, l, m in [
        (rand(0, tau), 0.46, line),
        (rand(0, tau), 0.77, line),
        (rand(0, tau), 0.82, red),
    ]:
        pipe(
            (x, y - 0.03, z),
            (x + r * l * sin(a), y - 0.03, z + r * l * cos(a)),
            0.0014,
            m,
            6,
        )
    roundel(x, y - 0.031, z, 0.003, 0.002, gold)


def watches():
    for row in range(3):
        y = -0.25 + 0.305 * row
        z = 1.099 + 0.267 * row
        box(0, y + 0.055, (z + 1.056) / 2, 3.59, 0.08, z - 0.818, wood)
        box(0, y + 0.008, z, 3.52, 0.018, 0.249, cloth)
        for k in range(14):
            if row == 1 and k == 9:
                continue
            watch(
                (k - 6.5) * 0.245 + rand(-0.028, 0.028),
                y,
                z + rand(-0.007, 0.007),
                k + row,
            )
    for j in range(7):
        for k in range(5):
            x = (k - 2) * 0.83
            z = 0.14 + 0.283 * j
            pull = 0.222 if (k, j) == (2, 6) else 0.007 * ((k + j) % 3)
            box(x, 2.13 - pull, z, 0.791, 0.59, 0.269, wood)
            box(x, 1.813 - pull, z, 0.74, 0.057, 0.231, patina if k != 2 else wood)
            box(x, 1.78 - pull, z, 0.207, 0.017, 0.092, brass)
            roundel(x, 1.767 - pull, z, 0.029, 0.074, bronze)
    for s in (-1, 1):
        x = s * 1.972
        turn(
            (x, 0, 0.94),
            [(0, 0.111), (0.038, 0.123), (0.052, 0.048), (0.331, 0.023)],
            brass,
            24,
        )
        roundel(x, 0, 1.383, 0.173, 0.06, bronze)
        roundel(x, -0.062, 1.383, 0.15, 0.012, cream)
        for j in range(12):
            a = j * tau / 12
            box(
                x + 0.127 * sin(a),
                -0.079,
                1.383 + 0.127 * cos(a),
                0.011,
                0.009,
                0.025,
                ink,
                a,
                "Y",
            )
        for a in (pi, 1.9 * s):
            pipe(
                (x, -0.087, 1.383),
                (x + 0.115 * sin(a), -0.087, 1.383 + 0.115 * cos(a)),
                0.009,
                ink,
            )


def crate(x, y, z, w):
    box(x, y, z + 0.025, w, 0.683, 0.049, wood)
    for s in (-1, 1):
        box(x + s * (w / 2 - 0.021), y, z + 0.119, 0.043, 0.68, 0.233, wood)
        for j in range(2):
            box(x, y + s * 0.333, z + 0.061 + j * 0.114, w, 0.036, 0.089, wood)
            for t in (-1, 1):
                roundel(
                    x + t * (w / 2 - 0.053),
                    y - 0.359,
                    z + 0.061 + j * 0.114,
                    0.011,
                    0.006,
                    steel,
                )


def fruit():
    for row in range(4):
        y = 0.03 if row == 0 else 2.105
        z = 0.938 if row == 0 else 0.902 + (row - 1) * 0.522
        for k in range(3):
            x = 1.421 * (k - 1)
            crate(x, y, z, 1.39)
            for level in range(2):
                for a in range(5 - level):
                    for b in range(2 - level):
                        r = rand(0.109, 0.138)
                        cx = x + (a - 2 + level * 0.5) * 0.261 + rand(-0.016, 0.016)
                        cy = y + (b - 0.5 + level * 0.5) * 0.29
                        cz = z + 0.051 + r + level * 0.172
                        m = pick(
                            [
                                [leaf, sage, pine],
                                [curry, clay, red],
                                [leaf, sage, jade],
                            ][k]
                        )
                        turn(
                            (cx, cy, cz),
                            [
                                (r * sin(t), r * cos(t))
                                for t in [(q - 5) * 0.295 for q in range(11)]
                            ],
                            m,
                            16,
                        )
                        pipe(
                            (cx, cy, cz + 0.91 * r),
                            (cx + 0.012, cy, cz + r + 0.033),
                            0.008,
                            bronze,
                        )
                        if k != 1 and row == 0:
                            for j in range(8):
                                t = j * pi / 4
                                tube(
                                    [
                                        (
                                            cx + r * cos(t) * cos(p),
                                            cy + r * sin(t) * cos(p),
                                            cz + r * sin(p),
                                        )
                                        for p in [(q - 5) * 0.28 for q in range(11)]
                                    ],
                                    0.005,
                                    dusk,
                                    5,
                                )
            if row == 0:
                box(x, -0.354, z + 0.14, 0.413, 0.025, 0.174, flax)
                letters(["3 / 5", "1.20", "2 / 3"][k], x, -0.373, z + 0.14, 0.278, ink)


def fish():
    for j in range(9):
        x = (j - 4) * 0.447
        z = rand(1.09, 1.34)
        pipe((x, 0.255, z + 0.837), (x, 0.255, 2.71), 0.008, rope)
        # Oval body tapers into two fins at the bound tail.
        loft(
            [
                [
                    (
                        x + r * cos(t * pi / 12),
                        0.255 + 0.68 * r * sin(t * pi / 12),
                        z + h,
                    )
                    for t in range(24)
                ]
                for h, r in [
                    (0, 0.016),
                    (0.072, 0.094),
                    (0.235, 0.157),
                    (0.421, 0.169),
                    (0.61, 0.129),
                    (0.827, 0.036),
                    (0.892, 0.046),
                ]
            ],
            pick([steel, jade, sage]),
        )
        for s in (-1, 1):
            tube(
                [
                    (x, 0.255, z + 0.838),
                    (x + s * 0.063, 0.255, z + 0.929),
                    (x + s * 0.157, 0.255, z + 1.043),
                ],
                [0.038, 0.061, 0.008],
                jade,
            )
            tube(
                [
                    (x + s * 0.086, 0.194, z + 0.281),
                    (x + s * 0.142, 0.122, z + 0.323),
                    (x + s * 0.17, 0.091, z + 0.512),
                ],
                [0.023, 0.054, 0.004],
                bronze,
            )
        roundel(x, 0.161, z + 0.14, 0.031, 0.019, gold)
        roundel(x, 0.141, z + 0.14, 0.019, 0.009, ink)
        for b in range(3):
            tube(
                [
                    (
                        x + 0.154 * sin(a),
                        0.254 - 0.107 * cos(a),
                        z + 0.219 + 0.018 * b + 0.04 * sin(a) ** 2,
                    )
                    for a in [(k - 6) * 0.21 for k in range(13)]
                ],
                0.005,
                iron,
                6,
            )
    pipe((-2.33, 0.255, 2.71), (2.33, 0.255, 2.71), 0.045, steel)
    for sign in (-1, 1):
        pipe((sign * 2.33, 0.255, 2.71), (sign * 2.33, -0.67, 2.71), 0.042, steel)
    for k in range(4):
        x = (k - 1.5) * 1.04
        crate(x, 0.032, 0.938, 1.012)
        for j in range(85):
            box(
                x + rand(-0.424, 0.424),
                rand(-0.24, 0.308),
                rand(1.052, 1.17),
                0.094,
                0.103,
                0.101,
                pick([cotton, cream, sage]),
                rand(-1, 1),
                "Y",
            )


def jars(x, y, z, r, h, m, k):
    profile = [
        [
            (0, 0.57),
            (0.06, 0.61),
            (0.27, 0.96),
            (0.47, 1),
            (0.74, 0.81),
            (0.89, 0.36),
            (0.96, 0.34),
        ],
        [(0, 0.65), (0.05, 0.68), (0.39, 0.71), (0.78, 0.9), (0.94, 1)],
        [(0, 0.55), (0.08, 0.62), (0.34, 1), (0.57, 0.94), (0.7, 0.4), (0.96, 0.36)],
    ][k % 3]
    lip = profile[-1][1]
    turn(
        (x, y, z),
        [
            (h * a, r * b)
            for a, b in profile
            + [
                (0.983, lip + 0.06),
                (1, lip + 0.03),
                (1, lip - 0.062),
                (0.91, lip - 0.077),
                (0.76, lip - 0.14),
            ]
        ],
        m,
        28,
    )
    for a, b in profile[1:3]:
        turn(
            (x, y, z + h * a),
            [(-0.007, r * b), (0.001, r * b + 0.006), (0.011, r * b + 0.004)],
            brass if k % 2 else cream,
            28,
        )


def goods(i):
    if i == 0:
        watches()
        return
    if i == 1:
        fruit()
        return
    if i == 2:
        pipe((-2.33, 0.381, 2.81), (2.33, 0.381, 2.81), 0.028, iron)
        for side in (-1, 1):
            pipe((side * 2.33, -0.67, 2.54), (side * 2.33, 0.381, 2.81), 0.029, iron)
    if i == 4:
        fish()
    for row in range(4):
        y = 0.042 if not row else 2.136
        z = 0.938 if not row else 0.902 + (row - 1) * 0.522
        count = [0, 0, 8, 7, 8, 9, 7, 6][i]
        for k in range(count):
            x = (k - (count - 1) / 2) * 4.181 / count + rand(-0.029, 0.029)
            m = pick([jade, clay, indigo, flax, patina, cream])
            if i == 2:
                if (k + row) % 3:
                    lantern(x, y, z + 0.458, 0.16, pick([ember, lit]), 0.05)
                else:
                    turn(
                        (x, y, z),
                        [(0.044, 0.105), (0.08, 0.042), (0.248, 0.021)],
                        brass,
                        24,
                    )
                    turn(
                        (x, y, z),
                        [(0.171, 0.189), (0.196, 0.17), (0.34, 0.099), (0.39, 0.066)],
                        pick([lit, ember]),
                        24,
                    )
                    for h, r in [(0.178, 0.192), (0.376, 0.082)]:
                        turn((x, y, z + h), [(0, r), (0.014, r)], bronze, 24)
                turn((x, y, z), [(0, 0.118), (0.045, 0.11)], bronze, 24)
                if not row:
                    lantern(
                        x,
                        0.381,
                        2.81,
                        rand(0.154, 0.227),
                        pick([lit, ember]),
                        rand(0.22, 0.78),
                    )
            elif i == 3:
                h = rand(0.223, 0.31)
                jars(x, y, z, 0.226, h, flax, k * 3 + 1)
                turn(
                    (x, y, z + h),
                    [(-0.03, 0.21), (0.04, 0.164), (0.126, 0.065), (0.138, 0.018)],
                    pick([curry, madder, leaf, rust, rope]),
                    28,
                )
                if not row:
                    for t in range(100):
                        a = rand(0, tau)
                        r = rand(0.014, 0.19)
                        pipe(
                            (x + r * cos(a), y + r * sin(a), z + h + 0.139 - r * 0.72),
                            (
                                x + r * cos(a) + 0.009,
                                y + r * sin(a),
                                z + h + 0.146 - r * 0.72,
                            ),
                            0.005,
                            rope,
                            5,
                        )
                    pipe(
                        (x + 0.087, y, z + h), (x + 0.178, y, z + h + 0.32), 0.013, wood
                    )
                    box(x + 0.176, y, z + h + 0.324, 0.22, 0.022, 0.118, cream)
                    letters(
                        [
                            "ANISE",
                            "CHILLI",
                            "CUMIN",
                            "NUTMEG",
                            "SALT",
                            "SUMAC",
                            "CLOVE",
                        ][k],
                        x + 0.176,
                        y - 0.015,
                        z + h + 0.325,
                        0.179,
                        ink,
                    )
            elif i in (4, 5):
                jars(
                    x,
                    y,
                    z,
                    rand(0.135, 0.196),
                    rand(0.21, 0.41) if row else rand(0.291, 0.694),
                    m,
                    k + row,
                )
            elif i == 6:
                jars(x, y, z, 0.205, 0.274, clay, k * 3 + 1)
                for j in range(12):
                    a = rand(0, tau)
                    l = rand(0.062, 0.311)
                    h = rand(0.334, 0.476) if row else rand(0.48, 1.19)
                    end = (x + l * cos(a), y + l * sin(a), z + h)
                    tube(
                        [
                            (x, y, z + 0.17),
                            (
                                x + l * 0.271 * cos(a),
                                y + l * 0.271 * sin(a),
                                z + 0.72 * h,
                            ),
                            end,
                        ],
                        0.006,
                        leaf,
                        5,
                    )
                    p = Vector(end)
                    side = Vector((-sin(a), cos(a), 0)) * 0.064
                    root = Vector((x, y, z + 0.224))
                    mid = (root + p) * 0.5 + Vector((0, 0, 0.058))
                    mesh(
                        [root, mid + side, p, mid - side, mid],
                        [(q, (q + 1) % 4, 4) for q in range(4)],
                        pick([leaf, sage, pine]),
                    )
                    if not row:
                        m = pick([flax, curry, madder])
                        for k0 in range(6):
                            u = k0 * pi / 3
                            pipe(
                                end,
                                p + Vector((0.061 * cos(u), 0.049 * sin(u), 0.027)),
                                0.012,
                                m,
                                8,
                                0.033,
                            )
                        turn(end, [(0, 0.032), (0.05, 0.019)], curry, 10)
            else:
                # Salvaged valve radios.
                box(x, y, z + 0.195, 0.589, 0.34, 0.38, m)
                box(x, y - 0.182, z + 0.19, 0.552, 0.037, 0.33, wood)
                for j in range(10):
                    box(
                        x - 0.092,
                        y - 0.205,
                        z + 0.058 + j * 0.028,
                        0.311,
                        0.023,
                        0.014,
                        bronze,
                    )
                box(x + 0.163, y - 0.211, z + 0.263, 0.171, 0.024, 0.069, lit)
                for s in (-1, 1):
                    roundel(
                        x + 0.162 + s * 0.049, y - 0.209, z + 0.117, 0.04, 0.049, iron
                    )
                    roundel(
                        x + 0.162 + s * 0.049, y - 0.258, z + 0.117, 0.026, 0.015, brass
                    )
                tube(
                    [
                        (x - 0.146, y, z + 0.38),
                        (x - 0.126, y, z + 0.461),
                        (x + 0.126, y, z + 0.461),
                        (x + 0.146, y, z + 0.38),
                    ],
                    0.016,
                    iron,
                )
                if not row:
                    pipe(
                        (x + 0.21, y, z + 0.381),
                        (x + rand(0.012, 0.39), y, z + rand(0.75, 1.12)),
                        0.009,
                        steel,
                    )


def extras(i):
    # Different ways of hanging the day's stock and securing the loose gear.
    s = (-1) ** i
    for t in (-1, 1):
        x = t * 2.34
        tube(
            [(x, -0.67, 0.53), (x, 0.14, 0.423), (x, 1.492, 0.382), (x, 2.54, 0.58)],
            0.028,
            rope,
        )
        for j in range(8):
            turn(
                (x, -0.67, 0.51 + 0.031 * j),
                [(0, 0.083), (0.012, 0.091), (0.03, 0.081)],
                rope,
                18,
            )
        pipe((x, -0.67, 1.79), (x, -0.67, 2.091), 0.068, patina)
    # Coiled mooring rope.
    for j in range(7):
        tube(
            [
                (
                    s * 1.94 + (0.26 + 0.013 * sin(k)) * cos(k * pi / 20),
                    -0.547 + 0.093 * sin(k * pi / 20),
                    0.018 + j * 0.03 + 0.011 * sin(k * 0.45),
                )
                for k in range(41)
            ],
            0.018,
            rope,
            7,
        )
    tube(
        [
            (s * 2.2, -0.55, 0.17),
            (s * 2.247, -0.77, 0.039),
            (s * 2.245, -0.79, -0.391),
            (s * 2.082, -0.831, -0.645),
            (s * 1.87, -0.856, -0.679),
            (s * 1.78, -0.781, -0.429),
            (s * 1.83, -0.698, 0.064),
        ],
        0.024,
        rope,
    )
    if i in (1, 3, 6):
        for t in range(3):
            x = -1.92 + t * 0.34
            z = 1.58 + t * 0.12
            for a in (-1, 1):
                pipe((x + a * 0.142, -0.14, z), (x, -0.14, 2.57), 0.007, rope)
            jars(x, -0.14, z - 0.133, 0.164, 0.153, bronze, 1)
            for j in range(12):
                b = j * tau / 12
                p = Vector((x, -0.14, z))
                v = Vector((cos(b), sin(b), 0))
                side = Vector((-sin(b), cos(b), 0)) * 0.043
                tip = p + v * 0.236 + Vector((0, 0, rand(-0.36, 0.124)))
                mid = p + v * 0.195 + Vector((0, 0, 0.088))
                mesh(
                    [p, mid + side, tip, mid - side, mid],
                    [(k, (k + 1) % 4, 4) for k in range(4)],
                    pick([leaf, sage, pine]),
                )
        pipe((-2.36, -0.14, 2.57), (-0.96, -0.14, 2.57), 0.025, brass)
        pipe((-2.34, -0.67, 2.57), (-2.34, -0.14, 2.57), 0.025, brass)
    if i == 0:
        # A held item, repair tickets and the seller's hinged magnifier.
        box(0.612, 0.032, 1.385, 0.181, 0.008, 0.102, cotton, -0.12, "Y")
        letters("SOLD", 0.612, 0.024, 1.39, 0.141, rust, 0.001)
        roundel(0.609, 0.019, 1.428, 0.007, 0.006, brass)
        for k in (-5, -2, 1, 4):
            x = k * 0.249
            tube(
                [
                    (x, -0.263, 1.113),
                    (x + 0.07, -0.277, 1.141),
                    (x + 0.093, -0.291, 1.069),
                ],
                0.0016,
                rope,
            )
            box(x + 0.091, -0.291, 1.048, 0.049, 0.004, 0.072, cotton, 0.19, "Y")
            letters(str(70 + k), x + 0.091, -0.296, 1.049, 0.034, ink, 0.001)
        tube(
            [
                (-1.82, 0.161, 0.95),
                (-1.82, 0.161, 1.732),
                (-1.579, -0.152, 1.87),
                (-1.279, -0.253, 1.883),
            ],
            0.021,
            bronze,
        )
        for x, y, z in [(-1.82, 0.161, 1.732), (-1.579, -0.152, 1.87)]:
            roundel(x, y, z, 0.046, 0.054, brass)
        arc(-1.17, -0.253, 1.883, 0.111, 0.011, brass)
    if i == 7:
        for j in range(6):
            x = (j - 2.5) * 0.697
            roundel(x - 0.092, -0.169, 1.13, 0.136, 0.037, iron)
            for r in (0.126, 0.081, 0.042):
                arc(x - 0.092, -0.211, 1.13, r, 0.006, brass)
            for k in range(7):
                box(x + 0.092 + 0.023 * k, -0.184, 1.197, 0.004, 0.008, 0.033, ink)
    if i == 5:
        for j in range(4):
            x = -1.69 + j * 0.83
            for k in range(6 - j):
                turn(
                    (x, -0.59, k * 0.053),
                    [
                        (0, 0.138),
                        (0.024, 0.181),
                        (0.061, 0.194),
                        (0.066, 0.183),
                        (0.038, 0.119),
                    ],
                    pick([clay, jade, cotton]),
                    32,
                )


trades = [
    ("watches", indigo, "SECOND HAND", "WATCHES   /   REPAIRS"),
    ("fruit", curry, "MELON CLUB", "ORCHARD   •   485"),
    ("lamps", madder, "NIGHT LIGHT", "PAPER   /   SILK"),
    ("spices", pine, "SEVEN SPICES", "WHOLE   &   GROUND"),
    ("fish", indigo, "BLUE FIN", "TODAY'S CATCH"),
    ("pots", madder, "KILN NINE", "HAND THROWN"),
    ("flowers", pine, "STEM & LEAF", "CUT FLOWERS"),
    ("radios", curry, "SHORT WAVE", "USED   /   TESTED"),
]
units = {"gate": [gate()]}
for i, (key, color, title, sub) in enumerate(trades):
    base = stand(i, color, title, sub)
    canopy(i, color)
    cover = part("Awning " + title, width=0)
    goods(i)
    extras(i)
    stock = part("Stock " + title, width=0)
    units[key] = [base, cover, stock]
for key, objects in units.items():
    export(key, objects, here)
for i, (key, *_) in enumerate(trades):
    s = 1 if i % 2 else -1
    row = i // 2
    for ob in units[key]:
        ob.location = (
            s * (9.57 if not row else 7.88),
            2.1 + row * 6.39,
            (0.09, -0.36, 0.42, -0.9, 0.06, 0.56, -0.72, 0.25)[i],
        )
        ob.rotation_euler.z = -s * (0.302 if not row else 1.318 + 0.061 * row)
# A load cable directly above each row of swaged hangers.
bpy.context.view_layer.update()
for key, *_ in trades:
    matrix = units[key][0].matrix_world
    for y in (-0.67, 2.54):
        for sign in (-1, 1):
            x = sign * 2.473
            p = matrix @ Vector((x, y, 8))
            q = matrix @ Vector((x, y, 8.22))
            pipe(p, q, 0.034, steel)
            ring = matrix @ Vector((0, 0.935, 10.16))
            pipe(q, ring, 0.046, steel)
            turn(q, [(-0.12, 0.079), (0.04, 0.081), (0.103, 0.064)], brass, 16)
    turn(ring, [(-0.171, 0.15), (0.16, 0.15)], brass, 20)
    for end in (-18, 18):
        tube(
            [
                ring + Vector(((end - ring.x) * k / 16, 0, 1.65 * (k / 16) ** 2))
                for k in range(17)
            ],
            0.071,
            iron,
        )
# Lower service lines carry lamps, pennants and drops to the decks.
for row in range(4):
    y = 2.1 + row * 6.39
    z = 5.97 + 0.45 * sin(row)
    for t in range(2):
        path = [
            (j * 0.5, y + t * 0.92, z + 0.017 * (j * 0.5) ** 2 + t * 0.49)
            for j in range(-36, 37)
        ]
        tube(path, 0.021 if t else 0.035, iron)
        for j in range(-20, 21):
            x = j * 0.61
            h = z + 0.017 * x * x + t * 0.49
            if t:
                p = y + 0.92
                mesh(
                    [
                        (x - 0.237, p, h - 0.008 * x),
                        (x + 0.24, p, h + 0.008 * x),
                        (
                            x + rand(-0.11, 0.19),
                            p + rand(0.04, 0.31),
                            h - rand(0.346, 0.736),
                        ),
                        (x, p - 0.047, h - 0.139),
                    ],
                    [(0, 3, 1), (1, 3, 2), (2, 3, 0)],
                    pick([curry, madder, pine, indigo, flax]),
                )
            elif j % 2 == 0:
                lantern(
                    x,
                    y,
                    h,
                    0.114 if j % 4 else 0.186,
                    pick([lit, ember]),
                    rand(0.1, 0.41),
                )
part("Catenaries", width=0)

export("market", list(sc.objects), here)
bpy.ops.wm.save_as_mainfile(filepath=str(here / "market.blend"), compress=True)
