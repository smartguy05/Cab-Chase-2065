"""Noodle Heights, one 4 m frontage per bay. Local floor 0 is city floor 455."""

import sys
from math import cos, pi, sin
from pathlib import Path

import bpy

sys.path.insert(0, str(Path(__file__).resolve().parent))
from frontage import (
    OUT,
    assets,
    box,
    brick,
    clay,
    con,
    cool,
    cotton,
    cream,
    export,
    glass,
    gold,
    ink,
    iron,
    jade,
    lamp,
    leaf,
    lime,
    mesh,
    neon,
    pipe,
    place,
    red,
    rng,
    rust,
    sage,
    save,
    sc,
    steel,
    tile,
    warm,
    wet,
    wire,
    wood,
)


def frame(m, window):
    box(0, 0.172, 1.75, 4, 0.326, 3.5, m)
    box(-1.912, -0.029, 1.75, 0.176, 0.12, 3.5, con)
    box(0, -0.054, 3.382, 4, 0.15, 0.229, con)
    box(0.01, -0.057, 0.796, 3.11, 0.257, 0.145, con)
    box(0.01, -0.033, 1.886, 2.996, 0.085, 2.094, iron)
    for i in range(4):
        x = (i - 1.5) * 0.712
        box(x, -0.083, 1.698, 0.656, 0.029, 1.544, window)
        box(x, -0.083, 2.679, 0.656, 0.029, 0.315, window if i % 2 else glass)
        if i in (0, 3):
            for j in range(5):
                box(x, -0.106, 2.362 - j * 0.093, 0.642, 0.023, 0.053, wood)
    box(0, -0.106, 1.411, 2.907, 0.059, 0.053, iron)
    for x in [-1.411, -1.297, 0.895]:
        box(x, -0.004, 0.474, 0.074, 0.034, 0.618, rust)


for name, m, window in [
    ("flat_clay", clay, warm),
    ("flat_jade", jade, glass),
    ("flat_lime", lime, cool),
]:
    frame(m, window)
    save(name)

# Projecting cage with brackets and a rolled top rail.
box(0, -0.686, -0.079, 3.938, 1.463, 0.183, con)
for x in (-1.893, 1.893):
    pipe((x, 0, -0.997), (x, -1.315, -0.103), 0.069, iron)
    pipe((x, 0, 1.048), (x, -1.368, 1.048), 0.042, iron)
    for j in range(6):
        box(x, -0.178 - j * 0.204, 0.524, 0.032, 0.032, 1.04, iron)
box(0, -1.372, 0.463, 3.782, 0.061, 0.721, jade)
for x in (-1.893, -0.631, 0.631, 1.893):
    box(x, -1.383, 0.496, 0.062, 0.088, 1.122, iron)
    for j in range(2):
        box(x + 0.075, -1.406, 0.272 + j * 0.158, 0.054, 0.018, 0.273, rust)
for z in (0.095, 0.827, 1.049):
    pipe((-1.957, -1.384, z), (1.957, -1.384, z), 0.039, iron)
save("balcony")

for index in range(2):

    def line(t):
        return (-1.856 + 3.712 * t, -1.108, 2.78 - 0.235 * sin(pi * t))

    wire([line(i / 20) for i in range(21)], 0.011, iron)
    for k in range(4):
        col = [cotton, red, jade, gold, clay][k + index]
        t = (k + 0.12) / 4
        h = rng.uniform(0.7, 1.371)
        v = []
        for j in range(9):
            for i in range(17):
                x, y, z = line(t + i * 0.012)
                v.append(
                    (
                        x + 0.134 * (j / 8) ** 2,
                        y + 0.044 * sin(i * 1.6 + j * 0.22) - 0.308 * (j / 8) ** 2,
                        z - h * j / 8 + 0.044 * sin(i * 0.49) * j / 8,
                    )
                )
        for j in range(8):
            for i in range(16):
                a = j * 17 + i
                mesh(
                    [v[a], v[a + 1], v[a + 18], v[a + 17]],
                    [(0, 1, 2, 3)],
                    cotton if j == 6 and k % 2 else col,
                )
        for i in (1, 15):
            box(*v[i], 0.029, 0.079, 0.121, wood)
    for x in (-1.85, 1.85):
        pipe((x, 0, 2.787), (x, -1.171, 2.787), 0.029, steel)
    save("washing_" + str(index))

box(0, -0.178, 0.187, 1.264, 0.401, 0.369, brick)
box(0, -0.179, 0.367, 1.33, 0.449, 0.082, clay)
for i in range(12):
    x = rng.uniform(-0.586, 0.586)
    tip = (x, -0.456, rng.uniform(0.452, 0.776))
    pipe((x, -0.16, 0.336), tip, 0.014, leaf, 5)
    for j in range(9):
        z = tip[2] - 0.098 * j
        a = (x, -0.455, z)
        end = (x + rng.uniform(-0.154, 0.154), -0.55, z - 0.119)
        pipe(a, end, 0.091, rng.choice([leaf, sage]), 5, 0.009)
        pipe(a, (x, -0.455, z - 0.098), 0.012, leaf, 5)
save("herbs")

for x, r, m in [(-0.174, 0.117, steel), (0.051, 0.055, rust), (0.196, 0.073, jade)]:
    pipe((x, -0.167, 0), (x, -0.167, 3.5), r, m, 16)
    for z in (0.241, 1.901, 3.228):
        pipe((x, -0.167, z), (x, -0.167, z + 0.092), r + 0.021, iron, 16)
        box(x, -0.081, z + 0.04, 0.085, 0.181, 0.062, iron)
save("risers")

box(0, -0.261, 0.388, 1.181, 0.546, 0.768, lime)
pipe((-0.142, -0.497, 0.393), (-0.142, -0.565, 0.393), 0.331, iron, 24)
for i in range(6):
    box(-0.142, -0.574, 0.393, 0.594, 0.036, 0.048, steel, i * pi / 6, "Y")
pipe((-0.142, -0.551, 0.393), (-0.142, -0.604, 0.393), 0.088, steel)
for i in range(9):
    box(0.387, -0.546, 0.141 + i * 0.06, 0.233, 0.052, 0.023, iron)
for x in (-0.43, 0.43):
    box(x, -0.25, -0.068, 0.072, 0.628, 0.143, iron)
save("compressor")

# Cookshop recessed into the shell, opening toward -Y.
box(0, 1.704, 1.74, 4, 0.169, 3.48, ink)
box(0, 0.71, 0.457, 4, 1.682, 0.916, jade)
box(0, 0.735, 3.094, 4, 1.622, 0.812, clay)
for x in (-1.917, 1.917):
    box(x, 0.735, 1.758, 0.166, 1.871, 3.516, iron)
for i in range(16):
    for j in range(7):
        box(
            (i - 7.5) * 0.239,
            1.592,
            0.999 + j * 0.244,
            0.228,
            0.041,
            0.232,
            rng.choice([tile, tile, lime]),
        )
    for j in range(3):
        box((i - 7.5) * 0.246, -0.147, 0.174 + j * 0.268, 0.233, 0.055, 0.252, tile)
box(0, -0.061, 0.968, 4, 0.951, 0.142, wood)
box(0, 1.321, 2.026, 3.747, 0.546, 0.074, wood)
for j in range(11):
    x = -1.624 + j * 0.312
    h = rng.uniform(0.166, 0.395)
    pipe(
        (x, 1.217, 2.053),
        (x, 1.217, 2.053 + h),
        0.099,
        rng.choice([gold, brick, jade, cream if j == 3 else steel]),
    )
    pipe((x, 1.217, 2.041 + h), (x, 1.217, 2.09 + h), 0.111, iron)
box(0, 0.767, 2.614, 2.763, 0.115, 0.09, cream)
for x in (-1.39, -0.626, 0.271, 1.284):
    pipe((x, 0.25, 1.032), (x, 0.25, 1.471), 0.297, steel, 24)
    pipe((x, 0.25, 1.46), (x, 0.25, 1.502), 0.33, iron, 24)
    pipe((x, 0.25, 1.497), (x, 0.25, 1.586), 0.317, steel, 24, 0.094)
    box(x, 0.25, 1.608, 0.168, 0.082, 0.063, iron)
    for s in (-1, 1):
        box(x + 0.326 * s, 0.25, 1.382, 0.131, 0.058, 0.062, iron)
save("cookshop")
for i in range(16):
    x = (i - 7.5) * 0.25
    m = red if i % 4 in (0, 1) else cotton
    box(x, -0.722, 2.857, 0.25, 1.592, 0.08, m, 0.306)
    box(x, -1.471, 2.509, 0.25, 0.062, 0.246, m)
for x in (-1.92, 1.92):
    pipe((x, 0, 1.92), (x, -1.444, 2.566), 0.031, iron)
    pipe((x, 0, 3.104), (x, -1.474, 2.593), 0.036, iron)
save("awning")

pipe((0, 0, 0), (0, 0, -0.383), 0.023, iron)
for i in range(10):
    z = -0.383 - i * 0.055
    r = 0.159 + 0.111 * sin(i * pi / 10)
    pipe(
        (0, 0, z),
        (0, 0, z - 0.055),
        r,
        lamp,
        24,
        0.159 + 0.111 * sin((i + 1) * pi / 10),
    )
    if not i % 2:
        pipe((0, 0, z), (0, 0, z - 0.012), r + 0.008, rust, 24)
for z in (-0.368, -0.945):
    pipe((0, 0, z - 0.032), (0, 0, z + 0.032), 0.175, iron)
save("lantern")

box(0, -1.721, -0.176, 4, 3.468, 0.32, con)
for i in range(8):
    for j in range(7):
        box(
            (i - 3.5) * 0.5,
            -0.246 - j * 0.491,
            -0.006,
            0.485,
            0.477,
            0.041,
            wet if (i + j) % 7 else tile,
        )
box(0, -3.462, -0.222, 4, 0.156, 0.488, jade)
for x in (-1.849, 1.849):
    pipe((x, 0, -2.255), (x, -3.307, -0.237), 0.126, iron)
    box(x, -3.558, -0.207, 0.219, 0.051, 0.437, rust)
    for z in (-0.345, -0.089):
        pipe((x, -3.553, z), (x, -3.606, z), 0.045, steel, 6)
for x in (-1.316, 1.316):
    box(x, -3.548, -0.182, 0.449, 0.039, 0.072, cream)
save("landing")
for i in range(5):
    box(-1.96 + i * 0.98, 0, 0.528, 0.058, 0.072, 1.091, iron)
for z in (0.376, 0.714, 1.074):
    pipe((-2, 0, z), (2, 0, z), 0.031, steel)
save("barrier")

# Side-hung neon bowl with dual faces.
box(0, 0, 0, 1.802, 0.247, 2.138, iron)
for s in (-1, 1):
    y = 0.141 * s
    box(0, y, 0, 1.685, 0.066, 2.007, jade)
    wire(
        [
            (-0.724, y * 1.4, 0.82),
            (-0.724, y * 1.4, -0.82),
            (0.724, y * 1.4, -0.82),
            (0.724, y * 1.4, 0.82),
            (-0.724, y * 1.4, 0.82),
        ],
        0.021,
        lamp,
    )
    wire(
        [
            (0.51 * cos(a * pi / 16), y * 1.5, -0.105 - 0.474 * sin(a * pi / 16))
            for a in range(17)
        ],
        0.043,
        neon,
    )
    pipe((-0.541, y * 1.5, -0.099), (0.541, y * 1.5, -0.099), 0.034, cream)
    for x in (-0.29, 0, 0.29):
        wire(
            [
                (x + 0.061 * sin(i * 0.596), y * 1.5, 0.062 + i * 0.052)
                for i in range(11)
            ],
            0.024,
            lamp,
        )
for z in (-0.741, 0.741):
    box(-1.134, 0, z, 0.542, 0.224, 0.112, iron)
save("bowl_sign")

box(0, 0, 0, 2.631, 0.246, 0.828, iron)
box(0, -0.123, 0, 2.479, 0.052, 0.696, jade)
for x in (-0.845, 0, 0.845):
    for s in (-1, 1):
        pipe((x - 0.231, -0.174, s * 0.227), (x + 0.169, -0.174, 0), 0.059, cream)
for x in (-1.17, 1.17):
    pipe((x, 0.096, 0), (x, 0.86, 0), 0.057, steel)
save("turn_sign")

pipe((0, 0, 0), (0, 0, 3.587), 0.093, iron, 16)
wire(
    [(0, 0, 3.571), (0, -0.228, 3.857), (0, -1.325, 3.857), (0, -1.513, 3.638)],
    0.071,
    iron,
)
pipe((0, -1.513, 3.652), (0, -1.513, 3.434), 0.112, iron, 20, 0.431)
pipe((0, -1.513, 3.401), (0, -1.513, 3.443), 0.384, cream, 24)
for z in (0.117, 0.991, 3.382):
    pipe((0, 0, z), (0, 0, z + 0.133), 0.134, steel)
save("streetlamp")

for z in (0.208, 1.724, 3.152):
    box(0, -0.299, z, 0.349, 0.721, 0.103, iron)
    pipe((0, -0.628, z), (0, -0.628, z + 0.136), 0.38, rust, 24)
pipe((0, -0.628, 0), (0, -0.628, 3.5), 0.328, steel, 24)
save("flue")

for i in range(20):
    box(-1.921 + i * 0.2, -0.677, i * 0.175, 0.227, 1.313, 0.07, steel)
    if i % 2 == 0:
        pipe(
            (-1.921 + i * 0.2, -1.29, i * 0.175),
            (-1.921 + i * 0.2, -1.29, i * 0.175 + 1),
            0.029,
            iron,
        )
pipe((-2, -1.29, 0.945), (2, -1.29, 4.445), 0.044, iron)
for y in (-0.073, -1.249):
    pipe((-2, y, -0.156), (2, y, 3.344), 0.108, iron)
save("stair")


# Link the two landings with a tiled square and outside railing.
box(1.735, -1.735, -0.175, 3.47, 3.47, 0.318, con)
for i in range(7):
    for j in range(7):
        box(
            0.248 + i * 0.495,
            -0.248 - j * 0.495,
            -0.006,
            0.479,
            0.479,
            0.041,
            wet if i != j else tile,
        )
for z in (0.392, 0.722, 1.062):
    wire([(0, -3.297, z), (3.297, -3.297, z), (3.297, 0, z)], 0.035, steel)
for i in range(5):
    for x, y in [(i * 0.824, -3.297), (3.297, -i * 0.824)]:
        if i == 4 and x == 3.297:
            continue
        box(x, y, 0.516, 0.067, 0.067, 1.09, iron)
for x, y in [(1.735, -3.466), (3.466, -1.735)]:
    box(
        x,
        y,
        -0.183,
        3.476 if y < -3 else 0.149,
        0.149 if y < -3 else 3.476,
        0.438,
        jade,
    )
pipe((0, 0, -2.34), (3.173, -3.173, -0.142), 0.137, iron)
save("elbow")

# Roll-down serving shutter and steel guides.
for i in range(16):
    box(0, -0.24, 1.069 + 0.112 * i, 3.746, 0.097, 0.105, steel if i % 4 else jade)
for x in (-1.871, 1.871):
    box(x, -0.238, 1.917, 0.071, 0.228, 1.854, iron)
box(0, -0.297, 1.088, 0.552, 0.085, 0.073, iron)
save("shutter")

# Stacked steamer baskets, bowls and condiments for the counter.
for x, n in [(-0.828, 3), (-0.338, 2)]:
    for i in range(n):
        z = 0.156 * i
        pipe((x, 0, z), (x, 0, z + 0.15), 0.208, wood, 20)
        pipe((x, 0, z + 0.11), (x, 0, z + 0.147), 0.219, gold, 20)
    pipe((x, 0, 0.156 * n - 0.013), (x, 0, 0.156 * n + 0.025), 0.219, wood, 20)
for i in range(4):
    x = 0.063 + i * 0.262
    pipe((x, 0, 0.002), (x, 0, 0.132), 0.062, cotton, 16, 0.123)
    pipe((x, 0, 0.129), (x, 0, 0.139), 0.114, clay, 16)
    for d in (-1, 1):
        pipe((x - 0.133, 0.038 * d, 0.149), (x + 0.149, 0.022 * d, 0.149), 0.009, wood)
save("service")

# Folded bamboo sun blinds hang from the window header.
for i in range(21):
    box(0, -0.129, 2.86 - i * 0.066, 1.377, 0.052, 0.061, wood if i % 3 else lime)
for x in (-0.506, 0.506):
    pipe((x, -0.162, 1.505), (x, -0.162, 2.902), 0.014, iron)
save("blind")


for name in assets:
    obj = place(name)
    export(name, [obj])
    bpy.data.objects.remove(obj, do_unlink=True)

# Each distant eight-storey run shares a mesh. Keep 1.8 m for shop interiors.
for variant in range(3):
    for j in range(8):
        z = j * 3.5
        box(0, 0.13, z + 1.75, 24, 0.26, 3.5, [clay, jade, con][variant])
        box(0, -0.092, z, 24, 0.27, 0.234, con)
        for i in range(6):
            x = -10 + 4 * i
            box(x, -0.036, z + 1.82, 2.96, 0.124, 2.221, iron)
            for d in (-1, 1):
                box(
                    x + d * 0.689,
                    -0.111,
                    z + 1.821,
                    1.258,
                    0.048,
                    1.991,
                    rng.choice([warm, cool, glass, glass, glass]),
                )
            if rng.random() < 0.29:
                box(x, -0.686, z, 3.85, 1.519, 0.164, con)
                box(x, -1.383, z + 0.442, 3.811, 0.111, 0.912, jade)
    save(f"rise_{variant}")
box(-12, 12, -17.5, 20.31, 20.31, 280, con)
box(-12, 12, 122.512, 24.44, 24.44, 0.439, iron)
box(-12, 12, -157.404, 24.2, 24.2, 0.321, iron)
for x in (-24, 0):
    for y in (0, 24):
        box(x, y, -17.5, 0.551, 0.551, 280, clay)
for x in (-6, -12, -18):
    box(x, 12, 124, 4, 6, 3.1, iron)
    for y in (10, 14):
        pipe((x, y, 125), (x, y, 132), 0.772, steel, 16)
        for z in (127, 131):
            pipe((x, y, z), (x, y, z + 0.477), 0.855, rust, 16)
save("core")
place("core")
for side, (ox, oy) in enumerate([(0, 0), (0, 24), (-24, 24), (-24, 0)]):
    a = side * pi / 2

    def bay(name, x, y, z, ox=ox, oy=oy, a=a):
        return place(
            name, ox + x * cos(a) - y * sin(a), oy + x * sin(a) + y * cos(a), z, a
        )

    for level in range(-45, 35, 8):
        if level != -5 or side > 1:
            bay("rise_" + str(rng.randrange(3)), -12, 0, level * 3.5)
            continue
        for j in range(-5, 3):
            for k in range(6):
                x = -2 - 4 * k
                z = j * 3.5
                shop = j == 0 and ((side == 0 and k < 4) or (side == 1 and k > 3))
                if shop:
                    continue
                bay(
                    rng.choice(["flat_clay", "flat_jade", "flat_lime", "flat_clay"]),
                    x,
                    0,
                    z,
                )
                if (k + j + side) % 3 or j == 1:
                    bay("balcony", x, 0, z)
                    if (k + side * 3 + j * 2 + 3) % 5 in (1, 3):
                        bay("washing_" + str(rng.randrange(2)), x, 0, z)
                    if rng.random() < 0.55:
                        bay("herbs", x + 0.708, -1.192, z + 0.036)
                else:
                    bay("compressor", x + 0.238, 0, z + 0.055)
                if (j * 5 + k + side) % 4 == 0:
                    bay("blind", x - 0.734, 0, z)
                if k in (1, 3, 4):
                    bay("risers", x + 1.997, 0, z)
    for k in (2, 5):
        for j in range(-5, 3):
            bay("flue", -4 * k, 0, j * 3.5)
tower = list(sc.objects)
export("tower", tower)
for k in range(5):
    x = -2 - 4 * k
    place("landing", x)
    if k < 4:
        place("cookshop", x)
        place("awning", x)
        if k == 2:
            place("shutter", x)
        else:
            place("service", x, -0.306, 1.045)
            for d in (-1, 1) if k % 2 == 0 else (0,):
                place("lantern", x + 1.22 * d, -1.184, 2.744)
    if k != 1:
        place("barrier", x, -3.291)
        place("herbs", x + 0.016, -3.031, 0.039)
    if k in (2, 4):
        place("streetlamp", x + 1.628, -3.278)
for k in range(2):
    y = 2 + 4 * k
    for part in ["landing", "cookshop", "awning"]:
        place(part, 0, y, 0, pi / 2)
    place("barrier", 3.289, y, 0, pi / 2)
    place("lantern", 1.174, y, 2.69)
place("stair", -22)
place("elbow")
place("turn_sign", -2.411, -2.067, 3.727)
place("streetlamp", 2.897, -3.078)
place("herbs", 1.488, -3.028, 0.026)
place("bowl_sign", 1.272, -0.352, 2.364)
export("corner", [o for o in sc.objects if o not in tower])
bpy.ops.wm.save_as_mainfile(filepath=str(OUT / "middles.blend"), compress=True)

# Preserve the lit windows from the actual facade rather than randomising at the swap.
bpy.context.view_layer.update()
box(-12, 12, -17.5, 24, 24, 280, con)
box(-12, 12, 122.512, 24.44, 24.44, 0.439, iron)
for x in (-6, -12, -18):
    box(x, 12, 124, 4, 6, 3.1, iron)
    for y in (10, 14):
        pipe((x, y, 125), (x, y, 132), 0.84, steel, 6)
for o in tower:
    if not o.name.startswith(("rise_", "flat_", "balcony")):
        continue
    for face in o.data.polygons:
        m = o.data.materials[face.material_index]
        if (
            face.normal.y > -0.99
            or m not in (warm, cool, glass, jade)
            or face.center.y >= 0
        ):
            continue
        mesh(
            [o.matrix_world @ o.data.vertices[i].co for i in face.vertices],
            [(0, 1, 2, 3)],
            m,
        )
for x, y, w, d in [(-10, -1.72, 20, 3.46), (1.72, 2.27, 3.46, 11.46)]:
    box(x, y, -0.141, w, d, 0.342, jade)
box(-8, -0.094, 1.58, 16, 0.218, 2.456, warm)
box(0.094, 4, 1.58, 0.218, 8, 2.456, warm)
box(1.27, -0.351, 2.36, 1.78, 0.246, 2.118, lamp)
save("tower_simple")
export("tower_simple", [place("tower_simple")])
