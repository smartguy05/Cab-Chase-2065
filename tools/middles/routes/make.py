"""City route hardware. Metres, Z up, front towards -Y."""

import json
import sys
from math import atan2, cos, pi, sin
from pathlib import Path

import bpy
from mathutils import Vector

HERE = Path(__file__).resolve().parent
MAP = HERE.parents[2] / "content/map"
sys.path[:0] = [str(HERE.parent / "landmarks"), str(HERE.parent), str(MAP)]
from big_scale import brass, edge, paint
from build import finish, hoop, truss
from cross import basalt, enamel, lettering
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
    red,
    save,
    sc,
    steel,
    warm,
    wire,
)
from map_shapes import path_of

routes = json.loads((MAP / "routes.json").read_text())
districts = json.loads((MAP / "districts.json").read_text())["districts"]
ochre = mat("Safety ochre", (0.91, 0.38, 0.032), 0.47, 0, 0.2)
mint = mat("Clear", (0.092, 0.92, 0.69), 0.32, 3)
stop = mat("Hold", (1, 0.029, 0.009), 0.39, 4)
violet = mat("Ramp violet", (0.52, 0.12, 1), 0.4, 5.5)
amber = mat("Lane amber", (1, 0.424, 0.024), 0.4, 4)
blue = mat("Glassline blue", (0.041, 0.438, 1), 0.4, 3)
pale = mat("Halo pearl", (0.79, 0.89, 1), 0.32, 2)
shade = mat("Shade green", (0.18, 0.83, 0.22), 0.45, 2)
colours = {"halo": pale, "glassline": blue, "middles": amber, "shade": shade}


def plaque(x, y, z, w, h, label, size, m=cream):
    box(x, y, z, w, 0.216, h, brass)
    box(x, y - 0.099, z, w - 0.078, 0.084, h - 0.088, ink)
    if label:
        lettering(label, x, y - 0.158, z, size, m)
    for d in (-1, 1):
        for s in (-1, 1):
            pipe(
                (x + d * (w / 2 - 0.088), y - 0.132, z + s * (h / 2 - 0.092)),
                (x + d * (w / 2 - 0.088), y - 0.169, z + s * (h / 2 - 0.092)),
                0.029,
                edge,
                6,
            )


def hazard(x, y, z, w, h):
    box(x, y, z, w, 0.075, h, iron)
    n = max(int(w / h), 1)
    for i in range(n):
        box(
            x + (i - (n - 1) / 2) * w / n,
            y - 0.043,
            z,
            0.46 * w / n,
            0.025,
            0.94 * h,
            ochre,
            -0.47,
            "Y",
        )


def lift():
    # Datum at the threshold. Panels slide past each other on three parallel tracks.
    box(0, 6, -0.56, 19.9, 12.4, 0.94, iron)
    box(0, 6, 10.53, 19.9, 12.4, 0.87, iron)
    box(0, 12.15, 5, 19.9, 0.47, 10.1, paint)
    for j in range(14):
        for k in range(12):
            box(
                j - 6.5,
                k + 0.5,
                -0.047,
                0.99,
                0.989,
                0.094,
                steel if j in (2, 11) else basalt,
            )
    for d in [-1, 1]:
        for x in [2.69, 4.72, 6.64]:
            box(d * x, 6, 0.009, 0.106, 11.9, 0.018, ochre)
        for k in range(12):
            box(d * 5.9, k + 0.52, 0.013, 0.763, 0.134, 0.026, ochre, 0.43 * d, "Z")
        box(d * 7.25, 6.2, 5, 0.49, 11.6, 10, iron)
        for k in range(6):
            y = k * 1.92 + 1.4
            box(d * 7.16, y, 5, 0.25, 1.88, 9.86, paint)
            for h in (1.27, 5.04, 8.39):
                box(d * 7.011, y, h, 0.064, 1.68, 2.19, iron)
                for j in range(6):
                    box(d * 6.963, y, h - 0.8 + j * 0.31, 0.086, 1.56, 0.124, steel)
            box(d * 6.984, y, 6.91, 0.112, 1.59, 0.126, cream)
            for h in [0.93, 2.88, 7.31, 9.42]:
                pipe((d * 6.91, y - 0.95, h), (d * 6.91, y + 0.95, h), 0.07, brass)
            box(d * 4.43, y, 10.028, 0.53, 1.72, 0.149, ink)
            box(d * 4.43, y, 9.941, 0.34, 1.48, 0.052, enamel)
        for j in range(3):
            x = d * (1.33 + 2.27 * j)
            box(x, 11.89, 5, 2.16, 0.21, 9.86, basalt)
            for h in [2.5, 7.5]:
                for s in [-1, 1]:
                    pipe(
                        (x + s * 0.97, 11.712, h - 2.39),
                        (x - s * 0.97, 11.712, h + 2.39),
                        0.086,
                        steel,
                    )
            box(x, 11.5, 5, 2.24, 0.33, 0.28, ochre)
        for h in [1.2, 8.8]:
            box(5.65 * d, 11.45, h, 0.226, 0.192, 1.48, cream)
    for k in range(3):
        box(0, k * 0.16 + 0.12, 0.015, 13.8, 0.082, 0.031, edge)
    plaque(0, 11.412, 5, 7.05, 2.66, "", 0)
    lettering("KEEP CLEAR", 0, 11.244, 5.4, 0.871, amber)
    lettering("DOORS CLOSE IN 3 s", 0, 11.244, 4.54, 0.415, enamel)
    hazard(0, -0.235, -0.327, 14, 0.411)
    truss(-9.8, 9.8, -0.28, -1.48, 14, 0.82)
    finish("Carriage")
    for d in [-1, 1]:
        x = d * 8.55
        box(x, 6.2, 5, 2.85, 11.6, 10.34, paint)
        box(x, -0.79, 4.97, 2.96, 0.29, 10.46, iron)
        for side in [-1, 1]:
            u = x + 0.99 * side
            pipe((u, -1.03, -0.143), (u, -1.03, 10.25), 0.169, steel, 24)
            for h in [0.31, 1.68, 3.97, 6, 8.18, 9.91]:
                pipe((u, -1.03, h - 0.122), (u, -1.03, h + 0.122), 0.218, brass, 20)
        for j in range(5):
            h = 1 + 2 * j
            box(x, -1.055, h, 1.41, 0.288, 1.93, ochre)
            box(x, -1.208, h, 1.239, 0.097, 1.76, iron)
            for i in range(6):
                box(x, -1.305, h + 0.59 - 0.23 * i, 1.04, 0.16, 0.113, paint, -0.32)
            for u in [-0.49, 0.49]:
                pipe(
                    (x + u, -1.26, h + 0.76), (x + u, -1.33, h + 0.76), 0.052, steel, 6
                )
        for j in range(14):
            box(d * 7.215, -1.077, 0.39 + 0.703 * j, 0.123, 0.126, 0.527, mint)
        for h in [-0.28, 10.27]:
            box(x, -1.05, h, 3.18, 0.891, 0.438, brass)
        for y in [1.09, 10.39]:
            pipe((d * 10, y, -1.08), (d * 10, y, 11.87), 0.247, brass, 24)
            for z in [0.79, 9.43]:
                box(d * 10, y, z, 0.67, 1.21, 1.95, iron)
                for h in [z - 0.45, z + 0.45]:
                    pipe((d * 10.2, y, h), (d * 10.52, y, h), 0.41, steel, 24)
            pipe((d * 9.77, y, 11.68), (d * 8.41, y, 10.69), 0.181, steel)
    box(0, -0.31, 10.9, 20, 1.33, 1.72, paint)
    plaque(0, -1.08, 10.97, 10.93, 1.38, "F R E I G H T", 1.37)
    for d in [-1, 1]:
        hazard(d * 6.62, -1.05, 10.97, 1.99, 0.92)
        for i in range(3):
            x = d * (8.15 + 0.65 * i)
            pipe((x, -0.88, 10.97), (x, -1.22, 10.97), 0.303, ink, 32)
            pipe(
                (x, -1.22, 10.97),
                (x, -1.26, 10.97),
                0.216,
                mint if i == 0 else glass,
                24,
            )
        for x in [4, 7.59]:
            box(d * x, 1.7, 11.86, 1.22, 2.89, 1.81, iron)
        pipe((4 * d, 1.7, 11.98), (7.6 * d, 1.7, 11.98), 0.73, steel, 48)
        for i in range(14):
            x = d * (4.63 + i * 0.172)
            pipe((x, 1.7, 11.98), (x + 0.119 * d, 1.7, 11.98), 0.781, brass, 32)
        for i in range(3):
            x = d * (5.53 + i * 0.344)
            pipe((x, 0.99, 11.98), (x, 0.99, 15.5), 0.063, iron, 12)
    finish("Lift machinery")
    for d in [-1, 1]:
        for j in range(3):
            x = d * (7 / 6 + 7 * j / 3)
            y = -0.388 + 0.29 * j
            box(x, y, 5, 7 / 3, 0.174, 10.02, iron)
            if j < 2:
                box(x + d * 7 / 6, y + 0.092, 5, 0.14, 0.21, 9.98, ink)
            for k in range(10):
                pipe(
                    (x + d * 1.104, y - 0.084, k + 0.5),
                    (x + d * 1.104, y - 0.126, k + 0.5),
                    0.037,
                    brass,
                    6,
                )
            for h in [2.58, 7.42]:
                box(x, y - 0.094, h, 2.187, 0.082, 4.65, paint)
                for k in range(5):
                    box(x - 0.817 + k * 0.408, y - 0.142, h, 0.18, 0.034, 4.21, steel)
            hazard(x, y - 0.168, 5, 2.33, 0.49)
            box(x, y - 0.147, 8.813, 1.89, 0.062, 0.967, ink)
            lettering(
                ("L" if d < 0 else "R") + str(j + 1), x, y - 0.193, 8.813, 0.988, ochre
            )
            o = finish(f"Door {'R' if d > 0 else 'L'}{j + 1}")
            o.location.x = d * (8.355 - abs(x))
            o["closed_x"] = 0.0
            o["open_x"] = o.location.x


def arrow(x, y, z, angle, m, size=1):
    # Bent chevron with a continuous mitred tip, facing the approach.
    points = [
        (-0.81, -0.22),
        (0, 0.55),
        (0.81, -0.22),
        (0.81, -0.63),
        (0, 0.12),
        (-0.81, -0.63),
    ]
    verts = [
        (
            x + size * (a * cos(angle) - b * sin(angle)),
            y + t,
            z + size * (a * sin(angle) + b * cos(angle)),
        )
        for t in [0, 0.063]
        for a, b in points
    ]
    faces = [(0, 5, 4, 1), (1, 4, 3, 2), (6, 7, 10, 11), (7, 8, 9, 10)]
    faces.extend((i, (i + 1) % 6, (i + 1) % 6 + 6, i + 6) for i in range(6))
    mesh(verts, faces, m)


def signs():
    # Keep one mesh per piece. Origins are local to each sign.
    for layer, col in colours.items():
        box(0, 0, 0, 0.146, 7, 0.102, col)
        for d in [-1, 1]:
            box(0, 3.73 * d, 0, 0.15, 0.231, 0.107, col)
        save("Edge " + layer)
        place("Edge " + layer, (list(colours).index(layer) - 1.5) * 2.41, 0, -8)
    for i in [-1, 1]:
        box(0, i * 1.96, 0, 0.087, 3.62, 0.065, cream)
    save("Divider")
    place("Divider", 0, 0, -8)
    for j in [-1, 0, 1]:
        arrow(0, 0, 0.78 * j, 0, amber, 0.709)
    save("Flow")
    place("Flow", -3, 0, 0)
    for a in [-pi / 4, pi / 4]:
        box(0, 0, 0, 0.34, 0.079, 3.61, stop, a, "Y")
    save("Closed")
    place("Closed", 3, 0, 0)
    for d in [-1, 1]:
        x = 6.34 * d
        box(x, 0, 0, 0.43, 0.51, 8.46, ink)
        for k in range(7):
            box(x, -0.272, (k - 3) * 1.094, 0.217, 0.087, 0.94, amber)
        for h in [-4.254, 4.254]:
            box(0, 0, h, 12.8, 0.42, 0.38, iron)
            box(0, -0.233, h, 12.27, 0.058, 0.163, amber)
            for k in range(4):
                box(
                    x,
                    -0.3,
                    h * 0.884 + 0.226 * k * (1 if h < 0 else -1),
                    0.564,
                    0.24,
                    0.093,
                    brass,
                )
            pipe((x, -0.278, h), (x, -0.421, h), 0.354, brass, 24)
            pipe((x, -0.421, h), (x, -0.477, h), 0.237, cream, 24)
        pipe((d * 4.48, 0, 4.32), (d * 4.48, 0, 5.21), 0.117, steel)
    save("Lane frame")
    place("Lane frame")
    plaque(0, 0, 0, 8.58, 1.56, "TANGLE MARKET", 0.904)
    for d in [-1, 1]:
        box(d * 4.11, -0.165, 0, 0.053, 0.04, 1.04, amber)
    save("Destination")
    place("Destination", -0.81, -0.08, 5.282)
    for j, speed in enumerate(
        sorted({e["speed_kmh"] for e in routes["lines"] if e["kind"] == "lane"})
    ):
        pipe((0, -0.089, 0), (0, 0.23, 0), 1.33, iron, 64)
        hoop(0, 1.208, 0.087, stop, lambda v: (v[0], -0.097 - v[2], v[1]), 64)
        lettering(str(speed), 0, -0.113, 0.101, 1.055, cream)
        lettering("KM/H", 0, -0.116, -0.603, 0.254, enamel)
        save(f"Limit {speed}")
        place(
            f"Limit {speed}",
            4.916 if speed == 110 else -9,
            0,
            5.84 if speed == 110 else j * 3.32,
        )
    plaque(0, 0, 0, 2.54, 1.46, "", 0)
    lettering("F L O O R", 0, -0.16, 0.407, 0.31, amber)
    lettering("468", 0, -0.16, -0.168, 0.875, cream)
    save("Floor")
    place("Floor", 7.979, 0, 2.12)
    for j, (destination, a) in enumerate(
        [("NOODLE HEIGHTS", pi / 2), ("TRAMWAY CROSS", -pi / 2)]
    ):
        plaque(0, 0, 0, 7.66, 1.33, "", 0)
        lettering(destination, 0.59, -0.164, 0, 0.689, cream)
        arrow(-2.96, -0.24, 0, a, amber, 0.644)
        piece = "Exit " + ("left" if j == 0 else "right")
        save(piece)
        place(piece, 11, 0, 5.86 - j * 1.493)
    # These physical dead-end plates also work where public holograms are absent.
    for j, district in enumerate(districts):
        m = {"sump": cotton, **colours}[district["layer"]]
        plaque(0, 0, 0, 4.96, 1.47, "", 0)
        box(-1.8, -0.17, -0.12, 0.137, 0.092, 0.74, enamel)
        box(
            -1.8,
            -0.17,
            0.273,
            0.79,
            0.091,
            0.197,
            red if district["layer"] == "sump" else stop,
        )
        lettering("DEAD END", 0.537, -0.174, 0.201, 0.66, m)
        lettering(district["name"].upper(), 0.537, -0.174, -0.341, 0.295, enamel)
        for d in [-1, 1]:
            box(d * 1.89, 0.191, 0, 0.216, 0.208, 1.697, steel)
        piece = "End " + district["id"]
        save(piece)
        place(piece, 34 + (j % 3) * 5.33, 0, 8 - j // 3 * 1.974)


def ramp(line):
    from bisect import bisect_right
    from itertools import accumulate, pairwise
    from math import atan, hypot

    from mathutils import Euler

    tune = json.loads((MAP.parent / "tuning.json").read_text())["ramps"]
    path = [Vector(p) for p in path_of(routes)(line)]
    dist = list(accumulate(((b - a).length for a, b in pairwise(path)), initial=0))
    half = line["width_m"] / 2

    def rise(s, side):
        def share(t):
            u = max(
                0,
                min(
                    1,
                    (t - tune["rise_hold_m"])
                    / (tune["rise_ease_m"] - tune["rise_hold_m"]),
                ),
            )
            return 1 - u * u * (3 - 2 * u)

        start, end = line["rise_m"]["with" if side == 1 else "against"]
        return start * share(s) + end * share(dist[-1] - s)

    def sample(s, side, offset, z):
        s = max(0, min(s, dist[-1]))
        i = min(len(dist) - 2, bisect_right(dist, s) - 1)
        p, q = path[i : i + 2]
        t = (s - dist[i]) / (dist[i + 1] - dist[i])
        right = Vector((q.y - p.y, p.x - q.x, 0)).normalized()
        return (
            p.lerp(q, t) - path[0] + right * offset + Vector((0, 0, z + rise(s, side)))
        )

    def mount(part, s, d, offset, z):
        pt = sample(s, d, offset, z)
        v = (sample(s + 3, d, offset, z) - sample(s - 3, d, offset, z)) * d
        ob = place(part, *pt)
        ob.rotation_euler = Euler(
            (atan(v.z / hypot(v.x, v.y)), 0, atan2(-v.x, v.y)), "XYZ"
        )

    # All solid parts sit outboard of the flight envelope.
    for y in [-1.3, 1.3]:
        box(0, y, 0, 0.65, 0.278, 7.71, iron)
        for z in (-3.58, 3.58):
            box(0, y, z, 0.84, 0.45, 0.481, brass)
    box(0, 0, 0, 0.441, 2.59, 7.47, paint)
    for d in [-1, 1]:
        for j in range(5):
            box(0.254 * d, 0, (j - 2) * 1.35, 0.1, 2.16, 1.159, ink)
            for k in [-1, 0, 1]:
                box(
                    0.332 * d,
                    0,
                    (j - 2) * 1.35 + 0.33 * k,
                    0.12,
                    1.84,
                    0.12,
                    steel,
                    -0.14,
                )
        box(0.406 * d, 0, 0, 0.109, 0.26, 6.79, violet)
    for z in [-3.67, 3.67]:
        pipe((0, -1.53, z), (0, 1.53, z), 0.237, iron, 12)
        pipe((0, -1.551, z), (0, 1.551, z), 0.171, violet, 12)
    save("Induction vane")
    for j in range(2):
        arrow(0, 0, 0.819 * j, 0, violet, 0.79)
    save("Rise arrow")
    for d in [-1, 1]:
        for s in range(0, line["length_m"], 25):
            x = d * (half + 1.06)
            if s % 100 == 0:
                mount("Induction vane", s, d, x, 0)
                mount("Rise arrow", s, d, d * half * 0.5, -3.78)
            for z in [-3.45, 3.45]:
                wire(
                    [sample(s + k, d, x, z) for k in range(0, 17, 4)], 0.153, violet, 6
                )
            wire(
                [sample(s + k, d, d * 0.16, -3.87) for k in [0, 4, 8, 12]],
                0.071,
                violet,
                6,
            )
        # Continuous carrier and its diffused, segmented light.
        for z in [-3.82, 3.82]:
            points = [
                sample(s, d, d * (half + 1.16), z)
                for s in range(0, line["length_m"] + 1, 5)
            ]
            wire(points, 0.134, steel, 6)
        finish("Ascent" if d > 0 else "Descent")


def shaft(kind, simple=False):
    # One 35 m stack. The inner face lies outside the published clear width.
    title = {
        "drop": "The Drop",
        "overflow": "The Overflow",
        "service_spine": "Service spine",
    }[kind]
    width = next(
        line["width_m"] for line in routes["lines"] if line.get("name") == title
    )
    count = {160: 16, 60: 5, 12: 1}[width]
    span = width / count
    surface = {"drop": basalt, "overflow": paint, "service_spine": iron}[kind]
    glow = {"drop": cream, "overflow": blue, "service_spine": warm}[kind]
    for variant in range(2 if count > 1 else 1):
        box(0, 1.61, 17.5, span, 0.57, 35, surface)
        if simple:
            for d in [-1, 1]:
                x = d * (span / 2 - 0.36)
                box(x, 0.775, 17.5, 0.45, 1.13, 35, iron)
                for j in [0, 1, 2, 5, 6, 7]:
                    box(x, 0.173, 1.75 + j * 3.5, 0.247, 0.102, 2.96, glow)
            for z in [0.87, 17.5, 34.12]:
                box(0, 0.55, z, span, 0.87, 0.74, paint)
                box(0, 0.044, z, span - 0.12, 0.031, 0.12, glow)
            if kind == "drop":
                for z in [5.35, 12.24, 19.83, 29.91]:
                    box(0, 1.1, z, 5.79, 0.47, 3.01, paint)
                    for x in [-1.735, 0, 1.735]:
                        box(x, 0.82, z, 0.28, 0.17, 2.68, enamel)
            save(f"Wall {variant}")
            continue
        for j in range(10):
            z = j * 3.5 + 1.75
            for d in [-1, 1]:
                x = d * (span * 0.25)
                box(
                    x,
                    1.284,
                    z,
                    span * 0.5 - 0.087,
                    0.209,
                    3.41,
                    steel if (j + variant) % 4 == 0 else surface,
                )
                box(x, 1.158, z, span * 0.5 - 0.36, 0.096, 3.06, iron)
                for u in [-1, 1]:
                    box(x + u * 1.08, 1.079, z, 0.062, 0.129, 3.05, steel)
                for h in [-1.28, 1.28]:
                    box(x, 0.994, z + h, span * 0.5 - 0.54, 0.138, 0.098, brass)
            box(0, 1.039, z - 1.62, span, 0.459, 0.192, iron)
            for d in [-1, 1]:
                x = d * (span * 0.5 - 0.36)
                box(x, 0.68, z, 0.46, 0.984, 3.49, iron)
                box(
                    x,
                    0.173,
                    z,
                    0.247,
                    0.102,
                    2.96,
                    glow if j % 5 in [0, 1, 2] else steel,
                )
                for h in [-1.54, 1.54]:
                    box(x, 0.191, z + h, 0.54, 0.213, 0.167, brass)
        for d in [-1, 1]:
            x = d * (span / 2 - 1.34)
            pipe(
                (x, 0.74, 0),
                (x, 0.74, 35),
                0.357,
                paint if kind != "overflow" else brass,
                20,
            )
            for k in range(10):
                z = 0.324 + k * 3.5
                pipe((x, 0.74, z), (x, 0.74, z + 0.2), 0.419, steel, 20)
                box(x, 1.049, z + 0.12, 0.972, 0.45, 0.29, steel)
        for z in [0.87, 17.5, 34.12]:
            box(0, 0.55, z, span, 0.87, 0.74, paint)
            box(0, 0.108, z, span, 0.126, 0.26, steel)
            for i in range(int(span)):
                box(i + 0.5 - span / 2, 0.044, z, 0.76, 0.031, 0.143, glow)
        if kind == "service_spine":
            for x in [-2.89, -2.24]:
                pipe((x, 0.615, 0), (x, 0.615, 35), 0.069, ochre)
                for j in range(10):
                    pipe(
                        (x, 0.57, 3.5 * j + 1.58),
                        (x, 1.27, 3.5 * j + 1.58),
                        0.056,
                        brass,
                    )
            for j in range(100):
                z = j * 0.35 + 0.17
                pipe((-2.89, 0.61, z), (-2.24, 0.61, z), 0.036, steel, 8)
            for j in range(5):
                z = j * 7 + 3.51
                box(1.64, 0.797, z, 2.33, 0.434, 4.26, paint)
                for k in range(14):
                    box(
                        1.64,
                        0.53,
                        z - 1.73 + 0.263 * k,
                        1.978,
                        0.35,
                        0.14,
                        steel,
                        -0.43,
                    )
                hazard(1.64, 0.487, z - 2.25, 2.27, 0.27)
            plaque(-0.43, 0.317, 13.83, 5.09, 1.58, "SPINE", 1.124)
            plaque(-0.43, 0.317, 12.49, 5.09, 0.94, "SERVICE ONLY", 0.489, warm)
        elif kind == "overflow":
            for j in range(3):
                x = (j - 1) * 1.78
                pipe((x, 0.863, 0), (x, 0.863, 35), 0.489, iron, 24)
                for z in [4, 14, 23, 32]:
                    pipe((x, 0.918, z), (x, 0.144, z), 0.694, brass, 32)
                    pipe((x, 0.166, z), (x, 0.104, z), 0.571, ink, 32)
                    for k in range(-2, 3):
                        box(
                            x,
                            0.06,
                            z + k * 0.172,
                            1.05 - 0.074 * k * k,
                            0.073,
                            0.046,
                            steel,
                        )
            if not variant:
                plaque(0, 0.24, 8.64, 5.82, 1.43, "OVERFLOW", 0.81, cream)
        else:
            if not variant:
                plaque(0, 0.43, 23, 5.59, 2.286, "DROP", 1.451, cream)
            for j in [5.35, 12.24, 19.83, 29.91]:
                box(0, 0.846, j, 5.79, 0.43, 3.01, paint)
                for k in range(15):
                    box(
                        (k - 7) * 0.347,
                        0.541,
                        j,
                        0.28,
                        0.187,
                        2.68,
                        glass if k % 5 else enamel,
                    )
                hazard(0, 0.47, j - 1.33, 5.5, 0.29)
        save(f"Wall {variant}")
    for side in range(4):
        a = side * pi / 2
        for j in range(count):
            x = (j - (count - 1) / 2) * span
            wall = place(
                "Wall 0" if j == count // 2 else "Wall 1",
                x * cos(a) - width / 2 * sin(a),
                x * sin(a) + width / 2 * cos(a),
                0,
                a,
            )
            wall.name = f"Side {side} panel {j:02}"


def write(name):
    export(name, list(sc.objects), HERE)
    bpy.ops.wm.save_as_mainfile(filepath=str(HERE / (name + ".blend")), compress=True)


name = sys.argv[-1]
if name == "freight_lift":
    lift()
    write(name)

elif name == "signs":
    signs()
    write(name)
elif name.startswith("ramp_"):
    line = next(e for e in routes["lines"] if e["id"] == name[5:])
    ramp(line)
    write(name)
elif name.removesuffix("_simple") in ("service_spine", "overflow", "drop"):
    shaft(name.removesuffix("_simple"), name.endswith("_simple"))
    write(name)
