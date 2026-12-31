"""Small stationary street figures, Z up, -Y forward. Scale in metres."""

from itertools import pairwise
from math import cos, exp, pi, sin, sqrt, tau
from pathlib import Path

import bmesh
import bpy
from mathutils import Matrix
from mathutils import Vector as V

here = Path(__file__).resolve().parent
bpy.ops.wm.read_factory_settings(use_empty=True)
sc = bpy.context.scene
sc.unit_settings.system = "METRIC"
bpy.context.preferences.filepaths.save_version = 0
# height multiplier, hip width multiplier, complexion, hair, outerwear,
# accent, trousers, hairstyle, stride, glance in radians
cast = {
    "Hail": (1, 0.94, "9f5437", "251728", "ad4230", "e1a53e", "27314c", "puff", 0.055, 0.3),
    "Office": (
        1.075,
        1.02,
        "e9a974",
        "50322d",
        "293950",
        "77aebe",
        "1b2439",
        "crop",
        -0.105,
        -0.27,
    ),
    "Shopper": (0.936, 1.12, "63352b", "181421", "327767", "e2c489", "332443", "wrap", 0.04, 0.19),
    "Student": (0.968, 0.93, "e9a978", "271829", "694985", "dbac38", "282945", "cap", -0.13, -0.12),
    "Courier": (
        1.022,
        1.1,
        "724336",
        "18171f",
        "b45927",
        "c1c791",
        "24263a",
        "helmet",
        0.212,
        0.28,
    ),
    "Fitter": (
        1.04,
        1.12,
        "c27b50",
        "422124",
        "356071",
        "d6a338",
        "243950",
        "helmet",
        -0.06,
        -0.28,
    ),
    "Rain": (0.97, 1, "efb785", "452537", "c59324", "ae3443", "373954", "bob", 0.11, -0.28),
    "Runner": (1.035, 0.9, "814632", "281827", "277b8e", "da6331", "252446", "tail", -0.255, 0.08),
    "Vendor": (0.951, 1.16, "c88a59", "eee3d8", "a44043", "dcd0aa", "3e2141", "wrap", 0, 0.38),
    "Tourist": (1.017, 1.1, "edbb8e", "8e4926", "be654f", "d6bb88", "597195", "hat", -0.04, -0.29),
    "Club": (1.065, 0.955, "562e24", "a44477", "513569", "5fc0bb", "22162f", "crest", 0.05, 0.39),
    "Stroll": (1.035, 1, "d98a52", "191929", "d3ccba", "b34b30", "254258", "bob", 0.194, -0.18),
    "Reader": (1, 0.98, "99583d", "2a1716", "326a70", "d9ac49", "302541", "puff", 0, 0.04),
    "Lunch": (1, 1.11, "edb77f", "743727", "9d402d", "dc9839", "37416a", "cap", 0, -0.42),
    "Listen": (1, 0.94, "76402e", "201928", "ad4a72", "dfc8a7", "392458", "tail", 0, 0.46),
    "Rest": (1, 1.12, "c0744d", "dfd8ce", "424f72", "cc9b39", "262432", "crop", 0, -0.35),
}
seated = {"Reader", "Lunch", "Listen", "Rest"}


def material(name, rough):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    vc = m.node_tree.nodes.new("ShaderNodeVertexColor")
    vc.layer_name = "Pigment"
    bs = m.node_tree.nodes.get("Principled BSDF")
    bs.inputs["Roughness"].default_value = rough
    m.node_tree.links.new(vc.outputs["Color"], bs.inputs["Base Color"])
    return m


materials = [material("Textile", 0.84), material("Complexion", 0.56), material("Trim", 0.31)]
ink = "20212a"
white = "e4dcc8"
leather = "49342d"


def tone(c, k):
    return bytes(min(255, round(v * k)) for v in bytes.fromhex(c)).hex()


def vertex(p):
    verts.append(matrix @ V(p))
    return len(verts) - 1


def face(ids, c, m=0):
    faces.append(tuple(ids))
    colors.append((c, m))


def bridge(a, b, c, m=0):
    for i in range(len(a)):
        face((a[i - 1], a[i], b[i], b[i - 1]), c, m)


def surface(rows, c, m=0, root=None):
    prev = root
    for j, row in enumerate(rows):
        ids = [vertex(p) for p in row]
        if prev is None:
            face(ids[::-1], c[0] if isinstance(c, list) else c, m)
        else:
            if j == 0:
                # Match the armhole or crotch seam to the first cross section.
                def error(k, ids=ids, prev=prev):
                    return sum(
                        (verts[t] - verts[ids[(i + k) % len(ids)]]).length_squared
                        for i, t in enumerate(prev)
                    )

                k = min(range(len(ids)), key=error)
                prev = prev[-k:] + prev[:-k]
            bridge(prev, ids, c[j - 1] if isinstance(c, list) else c, m)
        prev = ids
    face(prev, c[-1] if isinstance(c, list) else c, m)


def loft(x, y, sections, c, n=12, m=0, power=1):
    def curve(t):
        return (1 if t >= 0 else -1) * abs(t) ** power

    surface(
        [
            [
                (x + w * curve(cos(i * tau / n)), y + d * curve(sin(i * tau / n)), z)
                for i in range(n)
            ]
            for z, w, d in sections
        ],
        c,
        m,
    )


def oval(p, r, c, n=10, m=0, l=5):
    x, y, z = p
    a, b, d = r
    loft(
        x,
        y,
        [
            (z - d * cos(i * pi / (l + 1)), a * sin(i * pi / (l + 1)), b * sin(i * pi / (l + 1)))
            for i in range(1, l + 1)
        ],
        c,
        n,
        m,
    )


def box(x, y, z, w, d, h, c, m=0):
    a, b, t = w / 2, d / 2, h / 2
    e = min(a, b, t) * 0.24
    loft(
        x,
        y,
        [(z - t, a - e, b - e), (z - t + e, a, b), (z + t - e, a, b), (z + t, a - e, b - e)],
        c,
        8,
        m,
        0.2,
    )


X, Y, Z = map(V, [(1, 0, 0), (0, 1, 0), (0, 0, 1)])


def sweep(points, radii, c, n=8, m=0, ref=X, root=None):
    pts = list(map(V, points))
    rings = []
    u = ref
    for i, (p, r) in enumerate(zip(pts, radii, strict=True)):
        a = (p - pts[i - 1]).normalized() if i else V()
        b = (pts[i + 1] - p).normalized() if i < len(pts) - 1 else V()
        axis = (a + b).normalized()
        if abs(axis.dot(u)) > 0.98:
            u = axis.orthogonal()
        v = axis.cross(u).normalized()
        u = v.cross(axis)
        w, d = r if isinstance(r, tuple) else (r, r)
        rings.append(
            [p + u * (w * cos(j * tau / n)) + v * (d * sin(j * tau / n)) for j in range(n)]
        )
    surface(rings, c, m, root)


def strand(points, r, c, n=6, m=0):
    sweep(points, [r] * len(points), c, n, m)


def finish():
    geo = bpy.data.meshes.new(name)
    geo.from_pydata([(x, y, z * h) for x, y, z in verts], [], faces)
    # Named selections survive removal of unused construction vertices.
    for label, ids in landmarks.items():
        attr = geo.attributes.new(label, "BOOLEAN", "POINT")
        for i in ids:
            attr.data[i].value = True
    for mat in materials:
        geo.materials.append(mat)
    color = geo.color_attributes.new(name="Pigment", type="BYTE_COLOR", domain="CORNER")
    for poly, (c, m) in zip(geo.polygons, colors, strict=True):
        poly.material_index = m
        poly.use_smooth = True
        rgba = tuple(v / 255 for v in bytes.fromhex(c)) + (1,)
        for i in poly.loop_indices:
            k = beard.get(geo.loops[i].vertex_index, 1)
            color.data[i].color_srgb = tuple(x * k for x in rgba[:3]) + (1,)
    bm = bmesh.new()
    bm.from_mesh(geo)
    # Unused vertices inside the two armholes are construction guides.
    bmesh.ops.delete(bm, geom=[v for v in bm.verts if not v.link_faces], context="VERTS")
    assert all(e.is_manifold for e in bm.edges), name
    bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
    bm.to_mesh(geo)
    bm.free()
    geo.update()
    obj = bpy.data.objects.new(name, geo)
    sc.collection.objects.link(obj)
    obj.location = ((index % 6) * 1.48, (index // 6) * 2.15, 0)
    print(name, len(geo.loop_triangles), round(obj.dimensions.z, 3))


def legs():
    # One trouser shell splits into two loops along the inseam.
    rings = []
    width = (0.187 if female else 0.158) * w
    for z, r, d in [(0.084, 0.82, 0.088), (0.025, 0.94, 0.104), (-0.046, 0.97, 0.11)]:
        rings.append(
            [
                vertex(
                    (shift + width * r * cos(i * pi / 10), 0.01 + d * sin(i * pi / 10), base + z)
                )
                for i in range(20)
            ]
        )
    face(rings[0], pants)
    for a, b in pairwise(rings):
        bridge(b, a, pants)
    middle = [
        vertex((shift, 0.01 + t * 0.064, base - (0.088 if sit else 0.107) + 0.015 * t * t))
        for t in [-1, 0, 1]
    ]
    for s in (-1, 1):
        root = [rings[-1][(5 - s * i) % 20] for i in range(11)] + middle
        if s < 0:
            root.reverse()
        hip = V((shift + s * 0.091 * w, 0, base))
        knee = V(
            (
                s * (0.115 + 0.021 * cos(index) if sit else 0.077 if female else 0.095) * w
                + shift * 0.5,
                -0.43 if sit else s * stride * 0.52 - 0.036,
                0.575 if sit else 0.499,
            )
        )
        ankle = V(
            (
                s * (0.121 + 0.046 * cos(index + 0.6) if sit else stance) * w,
                -0.49 + 0.064 * s * sin(index) if sit else s * stride,
                0.092,
            )
        )
        if not sit:
            knee.y -= max(0, s * stride - 0.08) * 0.56
            if name == "Runner" and s * stride > 0:
                ankle.z += 0.053
                knee.z -= 0.033
            if abs(stride) < 0.13 and s * shift < 0 and abs(shift) > 0.02:
                knee.y -= 0.039
                knee.x += shift * 0.48
                ankle.x -= shift * (0.88 if name in ("Office", "Tourist", "Fitter") else 0.34)
                if name in ("Hail", "Club", "Rain"):
                    ankle.x += shift * 0.64
                    knee.x += shift * 0.38

        def leg(t, hip=hip, knee=knee, ankle=ankle):
            return hip.lerp(knee, t) if t < 1 else knee.lerp(ankle, t - 1)

        loose = name in ("Fitter", "Vendor", "Student", "Lunch", "Courier", "Rest")
        k = 1.065 if loose else 0.84 if name in ("Runner", "Club", "Listen") else 1
        if sit:
            # Keep the underside flat on the seat, round the bend over the patella.
            pts = [
                hip + V((0, -0.105, 0.009)),
                leg(0.46) + Z * 0.019,
                leg(0.72) + Z * 0.026,
                leg(0.86) + Z * 0.019,
                leg(0.96) + Z * 0.012,
                leg(1.08),
                leg(1.17),
            ]
        else:
            pts = [leg(t) for t in [0.28, 0.45, 0.68, 0.83, 0.94, 1.02, 1.12]]
        pts.extend(leg(t) for t in [1.23, 1.38, 1.55, 1.78, 1.84, 1.9, 1.97, 2])
        radii = [
            ((0.097 if female else 0.088) * w, 0.098),
            (0.086 * w, 0.096),
            (0.077 * w, 0.088),
            (0.071 * k, 0.077 * k),
            (0.066 * k, 0.071 * k),
            (0.059 * k, 0.068 * k),
            (0.054 * k, 0.059 * k),
            (0.061 * k, 0.072 * k),
            (0.064 * k, 0.074 * k),
            (0.054 * k, 0.066 * k),
            (0.046 * k, 0.05 * k),
            (0.05 * k, 0.055 * k),
            (0.045 * k, 0.049 * k),
            (0.051 * k, 0.054 * k),
            (0.049 * k, 0.053 * k),
        ]
        if name in ("Fitter", "Student", "Office", "Vendor", "Tourist", "Rest"):
            # Straight workwear, roomy denim and a finer tailored trouser.
            ease = {"Office": 0.006, "Student": 0.013, "Vendor": 0.015}.get(name, 0.01)
            for j in range(6, len(radii)):
                rx, ry = radii[j]
                extra = ease * min(1, (j - 5) / 5)
                radii[j] = (rx + extra, ry + extra)
            pts[-4].y -= 0.009
        if name in ("Hail", "Runner", "Listen"):
            radii[-5:] = [(r * k, r * k * 1.1) for r in (0.042, 0.039, 0.037, 0.037, 0.037)]
        else:
            pts[-3].y -= 0.006
            # The back of the cuff clears the heel as the front folds over the instep.
            for j in (-3, -2, -1):
                rx, ry = radii[j]
                radii[j] = (rx, max(ry, 0.067))
            pts[-1].z -= 0.012
        start = len(verts)
        sweep(pts, radii, pants, 14, root=root)
        # Bias the creases diagonally across the inside of the knee.
        for j in (3, 4, 5, 6) if name in ("Hail", "Runner", "Listen") else (3, 4, 5, 6, 11, 12, 13):
            for v in verts[start + 14 * j : start + 14 * (j + 1)]:
                v.z += s * (v.x - pts[j].x) * 0.128
                v.y += (-0.008 if j % 2 else 0.004) * cos((v.x - pts[j].x) * 27)
        if name in ("Fitter", "Courier"):
            x, y, z = leg(0.53)
            box(x + s * 0.081 * w, y, z, 0.047, 0.124, 0.15, tone(pants, 1.27))
            box(x + s * 0.095 * w, y, z + 0.051, 0.034, 0.134, 0.039, tone(pants, 1.55))
        shoe(ankle, s)


def shoe(a, s):
    global matrix
    old = matrix
    lift = max(0, s * stride - 0.125) * 0.45 if not sit else 0
    matrix = (
        Matrix.Translation(a.xy.to_3d())
        @ Matrix.Rotation(s * (0.21 + 0.065 * sin(index + s)), 4, "Z")
        @ Matrix.Translation((0, -0.185, 0))
        @ Matrix.Rotation(lift / 0.185, 4, "X")
        @ Matrix.Translation((0, 0.185, 0))
    )
    sport = name in ("Student", "Runner", "Club", "Courier", "Listen", "Tourist")
    sole = white if sport else "19191d"
    upper = ink if sport or female else leather
    rows = []
    for z, r, front, rear in [
        (0, 0.94, -0.187, 0.069),
        (0.009, 1, -0.191, 0.072),
        (0.03, 1, -0.191, 0.072),
        (0.036, 0.97, -0.19, 0.07),
        (0.061, 0.96, -0.178, 0.068),
        (0.076, 0.88, -0.143, 0.064),
        (0.107, 0.82, -0.078, 0.06),
        (0.129, 0.78, -0.055, 0.056),
    ]:
        row = []
        for i in range(14):
            t = sin(i * tau / 14)
            y = (front + rear + (rear - front) * t) / 2
            row.append(
                (
                    0.059 * r * cos(i * tau / 14) * (1 - 0.12 * t),
                    y,
                    z + (0.012 * max(0, -t) ** 6 if z < 0.06 else 0),
                )
            )
        rows.append(row)
    surface(rows, [sole, sole, accent if sport else ink] + [upper] * 4)
    box(0, 0.031, 0.013, 0.084, 0.075, 0.026, sole)
    for i in range(3):
        strand(
            [
                (-0.031, -0.104 + 0.014 * i, 0.086 + i * 0.007),
                (0, -0.109 + 0.014 * i, 0.095 + i * 0.007),
                (0.031, -0.104 + 0.014 * i, 0.086 + i * 0.007),
            ],
            0.003,
            white if sport else tone(upper, 1.45),
            4,
        )
    matrix = old


def torso():
    scarf = name in ("Hail", "Rain", "Stroll", "Shopper", "Reader", "Rest")
    # Half breadths in millimetres, independent of leg and shoulder widths.
    hip, waist, chest, belly = (v * 0.001 for v in shape)
    depth = chest * 0.68
    hem = {"Stroll": -0.237, "Hail": -0.36, "Rain": -0.095}.get(name, 0.009 if sit else -0.04)
    bottom = hip + (0.026 if name == "Hail" else 0.006 if name == "Stroll" else -0.003)
    if name in ("Hail", "Stroll"):
        bottom += 0.011
    sections = [
        (hem, bottom, hip * 0.64 + max(0, -hem - 0.08) * 0.18),
        (hem + 0.016, bottom + 0.001, hip * 0.65 + max(0, -hem - 0.08) * 0.18),
        (0.031, hip, hip * 0.65),
        (0.077, hip * 0.78 + waist * 0.22, hip * 0.63 + belly * 0.28),
        (0.12, hip * 0.36 + waist * 0.64, waist * 0.68 + belly * 0.65),
        (0.155, waist + 0.004, waist * 0.68 + belly * 0.87),
        (0.19, waist, waist * 0.68 + belly),
        (0.253, (waist + chest) * 0.5, depth * 0.94 + belly * 0.64),
        (0.326, chest, depth + 0.007 + belly * 0.32),
        (0.389, chest * 0.99, depth + 0.004),
        (0.441, chest * 0.94, depth * 0.76 + 0.017),
        (0.474, chest * 0.79, depth * 0.48 + 0.031),
        (0.502, 0.087, 0.067),
        (0.525, 0.055, 0.057),
    ]
    rings = []

    def point(z, r, d, t):
        x = r * cos(t)
        y = d * sin(t) - belly * exp(-(((z - 0.176) / 0.13) ** 2))
        y += 0.009 * cos(15 * z + 0.54)
        if z < 0:
            y += (0.012 if z < -0.20 else 0.005) * cos(t * 7) + stride * cos(t) * (-z) * 1.62
            if hem < -0.20:
                y -= 0.042 * (-z) / (-hem)
                x -= shift * min(1, -z * 2.6)
            x += 0.018 * cos(t * 6) * (-z)
        # Let loose cloth gather on the compressed side of the waist.
        if 0.04 < z < 0.25:
            gathers = 0.005 * sin(5 * t + index + z * 59) * (1 + tilt * 4 * cos(t))
            x += gathers * cos(t)
            y += gathers * sin(t)
        if female and sin(t) < 0:
            y -= 0.017 * exp(-(((z - 0.342) / 0.051) ** 2)) * sin(t) ** 2
        return (
            shift * (1 - max(z, 0)) + x,
            y - lean * max(z, 0),
            base
            + z
            + tilt * x * max(-0.78, z * 4 - 0.85)
            + (0.009 if z < -0.20 else 0.004) * sin(3 * t + z * 32) * (z < 0.17),
        )

    for j, (z, r, d) in enumerate(sections):
        row = [vertex(point(z, r, d, i * pi / 10)) for i in range(20)]
        rings.append(row)
        if j == 0:
            face(row[::-1], coat)
        else:
            for i in range(20):
                if 9 <= j <= 11 and i % 10 in (0, 1, 8, 9):
                    continue
                c = tone(coat, 0.79) if j == 1 else coat
                if name in ("Vendor", "Courier", "Fitter") and 13 <= i < 17 and j <= 10:
                    c = accent
                if name in ("Office", "Stroll") and 14 <= i < 16:
                    c = "dad5c9" if j >= 7 or name == "Office" else pants
                if name == "Fitter" and (j < 9 or i in (13, 16) and j < 12):
                    c = pants
                face((rings[-2][i], rings[-2][(i + 1) % 20], row[(i + 1) % 20], row[i]), c)
    face(rings[-1], coat)
    landmarks["Neckline"] = rings[-1]
    for s in (-1, 1):
        k = 0 if s == 1 else 10
        root = [
            rings[j][(k + i) % 20]
            for j, i in [
                (8, -2),
                (8, -1),
                (8, 0),
                (8, 1),
                (8, 2),
                (9, 2),
                (10, 2),
                (11, 2),
                (11, 1),
                (11, 0),
                (11, -1),
                (11, -2),
                (10, -2),
                (9, -2),
            ]
        ]
        landmarks["Seam" + str(s)] = [rings[11][k]]
        arm(s, root)
    x = shift * 0.6

    # Follow the front of the garment with the fastening and pocket welts.
    def seam(t, start, end, offset=0.006):
        return [V(point(z, r, d, t)) - Y * offset for z, r, d in sections[start:end]]

    if name in ("Office", "Stroll"):
        for sign in (-1, 1):
            strand(seam(-pi / 2 + sign * pi / 10, 0, 12), 0.009, tone(coat, 0.75))
    elif name not in ("Hail", "Fitter"):
        strand(seam(-pi / 2, 1, 11), 0.004, tone(coat, 0.56), 5)
    for s in (-1, 1):
        strand(seam(-pi / 2 + s * 0.72, 2, 7, 0.002), 0.008, tone(coat, 0.76), 5)
    if name in ("Vendor", "Courier", "Fitter"):
        pocket = tone(pants, 1.24) if name == "Fitter" else coat
        y = point(*sections[6], -pi / 2)[1]
        box(x, y, base + 0.174, 0.19, 0.03, 0.117, pocket)
        box(x, y - 0.017, base + 0.212, 0.192, 0.01, 0.023, tone(pocket, 0.8))
    if name == "Rain":
        for s in [-1, 1]:
            for j in (2, 5, 7):
                oval(
                    V(point(*sections[j], -pi / 2 + s * pi / 10)) - Y * 0.004,
                    (0.009, 0.006, 0.009),
                    leather,
                    7,
                    2,
                    3,
                )
        loft(
            shift * 0.87,
            -lean * 0.13,
            [(base + z, waist + 0.021, 0.111) for z in (0.117, 0.149)],
            "946223",
            20,
        )
        box(shift * 0.87, -0.118, base + 0.132, 0.059, 0.014, 0.039, leather, 2)
    if name in ("Student", "Runner", "Listen", "Lunch"):
        # Hood draped down the back.
        if name != "Student":
            loft(
                x,
                0.046 - lean * 0.39,
                [
                    (base + z, r, d)
                    for z, r, d in [
                        (0.243, 0.043, 0.071),
                        (0.31, 0.122, 0.106),
                        (0.399, 0.143, 0.109),
                        (0.463, 0.129, 0.098),
                        (0.503, 0.105, 0.084),
                    ]
                ],
                tone(coat, 0.89),
                16,
            )
        for s in [-1, 1]:
            strand(
                [
                    (x + s * 0.056, -0.104 - lean * 0.45, base + 0.456),
                    (x + s * 0.046, -depth - 0.024 - lean * 0.39, base + 0.398),
                    (x + s * 0.039, -depth - 0.026 - lean * 0.29, base + 0.291 + s * 0.021),
                ],
                0.004,
                accent,
            )
    if scarf:
        start = len(verts)
        loft(
            x,
            -lean * 0.48,
            [
                (base + z, r, d)
                for z, r, d in [
                    (0.442, 0.094, 0.105),
                    (0.46, 0.115, 0.117),
                    (0.484, 0.118, 0.118),
                    (0.498, 0.112, 0.115),
                    (0.515, 0.113, 0.111),
                    (0.534, 0.109, 0.104),
                    (0.542, 0.101, 0.096),
                    (0.546, 0.085, 0.079),
                    (0.539, 0.058, 0.057),
                ]
            ],
            accent,
            32,
        )
        for v in verts[start:]:
            v.z += (v.x - x) * 0.11 * sin(index + 1) + 0.01 * sin((v.y + lean * 0.48) * 24)
        sweep(seam(-1.28, 6, 12, 0.012), [(0.034, 0.012)] * 6, accent)
    else:
        for s in (-1, 1):
            sweep(
                [
                    V((x + s * a, -lean * z - y, base + z))
                    for a, y, z in [
                        (0.012, depth + 0.017, 0.31),
                        (0.062, depth + 0.012, 0.401),
                        (0.086, 0.095, 0.47),
                        (0.061, 0.054, 0.524),
                        (0.042, -0.052, 0.516),
                    ]
                ],
                [(0.006, 0.004), (0.034, 0.012), (0.023, 0.014), (0.026, 0.014), (0.019, 0.012)],
                tone(coat, 1.23),
            )
        if name == "Office":
            sweep(seam(-pi / 2, 5, 12, 0.014), [(0.019, 0.009)] * 7, accent)
        else:
            box(x, -depth - 0.022 - lean * 0.32, base + 0.318, 0.014, 0.01, 0.036, accent, 2)


def arm(s, root):
    arms = {
        "Hail": {1: (0.392, -0.05, 0.698, 0.45, -0.075, 0.983)},
        "Office": {-1: (0.296, -0.16, 0.22, 0.089, -0.328, 0.362)},
        "Student": {
            1: (0.302, -0.103, 0.209, 0.071, -0.33, 0.325),
            -1: (0.287, -0.106, 0.182, 0.062, -0.33, 0.28),
        },
        "Courier": {
            1: (0.292, 0.13, 0.184, 0.239, 0.194, -0.078),
            -1: (0.307, -0.159, 0.196, 0.224, -0.392, 0.308),
        },
        "Fitter": {
            1: (0.44, 0.005, 0.181, 0.211, -0.072, 0.093),
            -1: (0.453, 0.02, 0.182, 0.211, -0.076, 0.09),
        },
        "Rain": {-1: (0.302, -0.105, 0.22, 0.231, -0.266, 0.407)},
        "Runner": {
            1: (0.266, -0.208, 0.242, 0.213, -0.411, 0.423),
            -1: (0.23, 0.214, 0.251, 0.197, 0.065, 0.029),
        },
        "Vendor": {
            1: (0.297, -0.081, 0.173, 0.134, -0.344, 0.201),
            -1: (0.297, -0.081, 0.173, 0.134, -0.344, 0.201),
        },
        "Tourist": {s: (0.328, -0.16, 0.351, 0.131, -0.284, 0.593) for s in (-1, 1)},
        "Club": {
            1: (0.372, -0.025, 0.302, 0.464, -0.215, 0.47),
            -1: (0.343, -0.119, 0.206, 0.167, -0.296, 0.302),
        },
        "Stroll": {
            -1: (0.259, -0.126, 0.219, 0.16, -0.313, 0.028),
            1: (0.231, 0.163, 0.186, 0.214, 0.231, -0.069),
        },
        "Reader": {s: (0.24, -0.157, 0.21, 0.179, -0.382, 0.26) for s in (-1, 1)},
        "Lunch": {-1: (0.335, -0.126, 0.252, 0.1, -0.247, 0.496)},
        "Listen": {1: (0.351, -0.143, 0.403, 0.156, -0.099, 0.648)},
    }
    rest = (
        (0.256, -0.104, 0.173, 0.14, -0.354, 0.119)
        if sit
        else (0.26 * w, -0.006, 0.146, 0.274 * w, -0.096, -0.125)
    )
    ex, ey, ez, wx, wy, wz = arms.get(name, {}).get(s, rest)
    if name == "Shopper":
        wx = 0.335
        wy += s * 0.081
        wz += s * 0.019
    if name == "Fitter":
        wx -= 0.022
        wz += s * 0.024
        ez -= s * 0.023
    if name == "Rest":
        wx = 0.106
        wy = -0.378
        wz = 0.105
    if name == "Listen" and s < 0:
        wx = 0.169
        wy = -0.301
        wz = 0.117
    if name == "Vendor":
        wx = 0.228
        wy = -0.356
    if name == "Tourist":
        wz = 0.486
        wy = -0.326
        ez = 0.222
        wx = 0.136
    if name == "Listen" and s == 1:
        wx = 0.145
        wy = -0.025
        wz = 0.631
    if name == "Hail" and s == 1:
        wz = 0.953
    radius = 0.0548 * h * (1.12 if winter else 1)
    shoulder = V((s * (span - radius) + shift * 0.56, -lean * 0.41, base + 0.407 + s * tilt * span))
    if arms.get(name, {}).get(s) is None:
        ex = max(span + 0.022, shape[1] * 0.001 + radius - 0.002)
        if not sit and name != "Shopper":
            wx = shape[0] * 0.001 + 0.054 + s * shift * 0.76
            wy += s * stride * 0.65
            ey += s * stride * 0.52 + 0.024
            wz -= 0.031
    else:
        ex *= 0.76 if name != "Fitter" else 0.70
    elbow = V((s * ex + shift * 0.52, ey, base + ez))
    hand = V((s * wx, wy, base + wz))
    axis = (hand - elbow).normalized()
    wrist = hand - axis * 0.073

    def armpt(t):
        return shoulder.lerp(elbow, t) if t < 1 else elbow.lerp(wrist, t - 1)

    ts = [
        0.05,
        0.12,
        0.22,
        0.39,
        0.59,
        0.78,
        0.91,
        0.98,
        1.07,
        1.22,
        1.41,
        1.66,
        1.82,
        1.86,
        1.98,
        2,
    ]
    rs = [1, 1, 1, 1, 1, 0.93, 0.86, 0.93, 0.89, 0.86, 0.765, 0.70, 0.63, 0.66, 0.65, 0.57]
    shades = [coat] * 14 + [
        accent if name in ("Runner", "Student", "Club", "Courier", "Fitter") else tone(coat, 0.78)
    ] * 2
    start = len(verts)
    pts = [armpt(t) for t in ts]
    for j in (6, 7, 8):
        t = (ts[j] - 0.78) / 0.44
        pts[j] = pts[5].lerp(elbow, t).lerp(elbow.lerp(pts[9], t), t)
    sweep(pts, [r * radius for r in rs], shades, 14, ref=Y, root=root)
    # Oblique compression folds either side of the elbow and above the cuff.
    for j in (5, 6, 8, 9, 11, 12):
        for i in range(14):
            v = verts[start + 14 * j + i]
            angle = i * tau / 14
            v += (v - pts[j]) * (0.063 * cos(3 * angle + index + j * 2))
            v += (pts[j + 1] - pts[j - 1]).normalized() * (0.006 * sin(angle + s * 0.6))
    # Curve from the sloping armhole into each generator of the upper sleeve.
    # The outside follows the shoulder tangent, the underside folds into the axilla.
    edge = [f[0] for f in faces[-(14 * len(ts) + 1) :][:14]]
    edge = edge[1:] + edge[:1]
    for i, idx in enumerate(edge):
        a = verts[idx]
        b = verts[start + 42 + i]
        lift = min(1, max(0, (a.z - shoulder.z + 0.07) / 0.14))
        c = a.lerp(b, 0.32)
        d = b.lerp(verts[start + 56 + i], -0.52)
        c = c.lerp(V((shift * 0.56 + s * span, a.y, a.z - 0.012)), lift**2)
        d.x += s * 0.009 * lift
        for j, t in enumerate((0.27, 0.55, 0.8)):
            u = 1 - t
            verts[start + j * 14 + i] = (
                a * u**3 + c * (3 * t * u * u) + d * (3 * t * t * u) + b * t**3
            )
    # Blend the seam with its neighbours on both sides of the armhole.
    border = set(root) | set(range(start, start + 28))
    neighbors = {v: set() for v in border}
    for poly in faces:
        for a, b in zip(poly, poly[1:] + poly[:1]):
            if a in border:
                neighbors[a].add(b)
            if b in border:
                neighbors[b].add(a)
    for _ in range(3):
        updated = {
            i: verts[i].lerp(sum((verts[j] for j in adj), V()) / len(adj), 0.52)
            for i, adj in neighbors.items()
        }
        for i, p in updated.items():
            verts[i] = p
    for label, j, end in (
        ("Shoulder", 0, 3),
        ("Biceps", 4, 5),
        ("Elbow", 7, 8),
        ("Forearm", 10, 11),
        ("Wrist", 14, 15),
    ):
        landmarks[label + str(s)] = range(start + 14 * j, start + 14 * end)
    grip = (
        name == "Shopper"
        or (name == "Office" and s == 1)
        or (name in ("Club", "Lunch", "Rain") and s == -1)
        or name in ("Tourist", "Student", "Reader", "Vendor")
    )
    if name == "Shopper" or (name == "Office" and s == 1):
        x, y, z = hand
        x -= s * 0.018
        case = name == "Office"
        strand(
            [
                (x, y - 0.087, z - 0.117),
                (x, y - 0.041, z),
                (x, y + 0.041, z),
                (x, y + 0.087, z - 0.117),
            ],
            0.009,
            leather,
        )
        box(
            x,
            y,
            z - 0.244,
            0.111 if case else 0.169,
            0.39 if case else 0.298,
            0.272,
            leather if case else (accent if s == 1 else "ad5442"),
        )
        box(
            x,
            y,
            z - 0.141,
            0.12 if case else 0.174,
            0.396 if case else 0.304,
            0.035,
            "92643e" if case else coat,
        )
    if grip and name in ("Rain", "Club", "Lunch", "Reader", "Student", "Tourist", "Vendor"):
        palm = V((s, 0, 0))
        along = V((0, 0, 1))
        forward = -Y
        if name in ("Lunch", "Club"):
            hand.x -= 0.055
        if name == "Tourist":
            hand.y -= 0.026
        if name == "Reader":
            hand.y -= 0.019
        if name == "Student":
            hand.y -= 0.016
    else:
        forward = axis
        along = forward.cross(X).normalized()
        if along.y < 0:
            along = -along
        palm = along.cross(forward).normalized() * s
    if name == "Hail" and s == 1:
        along = V((0.91, 0.4, -0.19)).normalized()
        palm = forward.cross(along).normalized()
    if sit and s not in arms.get(name, {}):
        forward = V((0.06 * s, -0.88, -0.46))
        along = X
        palm = Z

    def p(a, b, c):
        return hand + forward * a + along * b + palm * c

    sweep(
        [wrist - axis * 0.023, wrist, hand - forward * 0.031, hand, hand + forward * 0.018],
        [(0.029, 0.023), (0.028, 0.022), (0.037, 0.023), (0.041, 0.021), (0.035, 0.016)],
        skin,
        9,
        1,
        along,
    )
    for i in range(4):
        b = (i - 1.5) * 0.019
        length = [0.068, 0.081, 0.077, 0.061][i]
        coords = (
            [
                p(0.004, b, 0),
                p(0.034, b, 0),
                p(0.043, b, -0.025),
                p(0.028, b, -0.052),
                p(0.014, b, -0.057),
            ]
            if grip
            else [
                p(0.009, b, 0),
                p(0.037, b * 1.06, -0.004),
                p(length, b * 1.12, -0.019),
                p(length + 0.007, b * 1.12, -0.026),
            ]
        )
        if s == -1 and name in ("Club", "Lunch"):
            coords = [
                p(0.004, b, 0),
                p(0.022, b, -0.004),
                p(0.038, b, -0.014),
                p(0.054, b, -0.032),
                p(0.06, b, -0.054),
            ]
        if name == "Reader":
            coords = [
                p(0.003, b, 0),
                p(0.023, b, -0.005),
                p(0.029, b, -0.023),
                p(0.038, b, -0.046),
                p(0.046, b, -0.061),
            ]
        if name == "Shopper" or (name == "Office" and s == 1):
            coords = [
                p(-0.018, b, 0.003),
                p(0.014, b, 0),
                p(0.023, b, -0.02),
                p(0.012, b, -0.037),
                p(-0.008, b, -0.038),
            ]
        sweep(coords, [0.0105, 0.010, 0.009, 0.007, 0.004][: len(coords)], skin, 6, 1, along)
    side = 1 if grip and forward == -Y else -1
    sweep(
        [
            p(-0.034, 0.023 * side, 0),
            p(-0.019, 0.045 * side, -0.012),
            p(0.001, 0.049 * side, -0.032),
            p(0.018, 0.044 * side, -0.04),
        ],
        [0.018, 0.014, 0.011, 0.007],
        skin,
        7,
        1,
    )


def props():
    if name == "Office":
        box(-0.1, -0.335, base + 0.358, 0.062, 0.037, 0.065, accent, 2)
    if name == "Student":
        box(0.009, -0.363, base + 0.353, 0.103, 0.023, 0.164, ink, 2)
        box(0.032, -0.376, base + 0.407, 0.035, 0.009, 0.032, "596070", 2)
    if name in ("Courier", "Student"):
        box(0, 0.156, base + 0.253, 0.323, 0.236, 0.46, accent)
        box(0, 0.273, base + 0.303, 0.31, 0.057, 0.157, ink)
        box(0, 0.304, base + 0.337, 0.302, 0.013, 0.025, coat)
        for s in [-1, 1]:
            strand(
                [
                    (0.173 * s, 0.068, base + 0.161),
                    (0.172 * s, -0.079, base + 0.215),
                    (0.119 * s, -0.136, base + 0.334),
                    (0.112 * s, -0.119, base + 0.445),
                    (0.118 * s, -0.039, base + 0.47),
                    (0.15 * s, 0.122, base + 0.391),
                ],
                0.023,
                ink,
                8,
            )
    if name == "Rain":
        x, y = -0.204, -0.283
        strand([(x, y, base + 0.335), (x, y, 2.084)], 0.011, ink, 10, 2)
        loft(
            x,
            y,
            [
                (1.821, 0.636, 0.636),
                (1.931, 0.509, 0.509),
                (2.009, 0.299, 0.299),
                (2.046, 0.029, 0.029),
            ],
            accent,
            24,
        )
        for i in range(8):
            strand(
                [
                    (x + r * cos(i * pi / 4), y + r * sin(i * pi / 4), z)
                    for z, r in [(1.82, 0.64), (1.934, 0.51), (2.012, 0.3), (2.049, 0.018)]
                ],
                0.004,
                tone(accent, 0.66),
                4,
            )
    if name == "Tourist":
        for s in (-1, 1):
            strand(
                [
                    (s * 0.055, 0.02, base + 0.521),
                    (s * 0.094, -0.088, base + 0.487),
                    (s * 0.113, -0.315, base + 0.501),
                ],
                0.009,
                leather,
            )
        box(0, -0.337, base + 0.48, 0.236, 0.102, 0.132, ink, 2)
        sweep(
            [(0, y, base + 0.483) for y in [-0.371, -0.416, -0.437, -0.471, -0.475]],
            [0.069, 0.067, 0.072, 0.071, 0.059],
            [ink, "737478", ink, "31485e"],
            16,
            2,
        )
        box(0.069, -0.335, base + 0.551, 0.042, 0.033, 0.015, accent)
    if name == "Vendor":
        box(0, -0.36, base + 0.183, 0.431, 0.263, 0.059, "78422b")
        box(0, -0.36, base + 0.214, 0.408, 0.24, 0.01, "c6996b")
        for i in range(4):
            oval((-0.15 + i * 0.1, -0.37, base + 0.241), (0.043, 0.078, 0.034), "c98845", 8, l=4)
    if name == "Reader":
        for s in [-1, 1]:
            sweep(
                [(0, -0.461, base + 0.292), (0.162 * s, -0.402, base + 0.292)],
                [(0.105, 0.015)] * 2,
                white,
                8,
                ref=Z,
            )
            sweep(
                [(0, -0.479, base + 0.292), (0.161 * s, -0.421, base + 0.292)],
                [(0.103, 0.005)] * 2,
                "703d31",
                8,
                ref=Z,
            )
            if s == 1:
                for dz in (0.028, 0.044):
                    strand(
                        [(0.035, -0.473, base + 0.292 + dz), (0.131, -0.436, base + 0.292 + dz)],
                        0.004,
                        accent,
                        4,
                    )
            strand(
                [
                    (0, -0.477, base + 0.192),
                    (0.163 * s, -0.415, base + 0.192),
                    (0.163 * s, -0.415, base + 0.399),
                    (0, -0.477, base + 0.399),
                ],
                0.008,
                accent,
            )
    if name in ("Club", "Lunch"):
        x, y, z = (
            (-0.163, -0.316, base + 0.336) if name == "Club" else (-0.093, -0.268, base + 0.533)
        )
        loft(
            x,
            y,
            [
                (z - 0.081, 0.044, 0.044),
                (z - 0.042, 0.046, 0.046),
                (z + 0.034, 0.051, 0.051),
                (z + 0.074, 0.055, 0.055),
                (z + 0.083, 0.059, 0.059),
            ],
            [white, accent, white, ink],
            14,
        )


def head():
    global matrix
    pitch = {
        "Reader": 0.42,
        "Student": 0.37,
        "Office": 0.34,
        "Hail": -0.135,
        "Lunch": 0.13,
        "Vendor": 0.12,
        "Tourist": 0.31,
        "Rest": 0.14,
    }.get(name, 0.04)
    origin = V((shift * 0.5, -lean * 0.5 - 0.042, base + 0.529))
    sweep(
        [origin + V((0, 0.043, -0.076)), origin, origin + Z * 0.093 - Y * 0.014],
        [0.065, 0.042 if female else 0.049, 0.052],
        skin,
        14,
        1,
    )
    landmarks["NeckBase"] = range(len(verts) - 42, len(verts) - 28)
    landmarks["Neck"] = range(len(verts) - 28, len(verts) - 14)
    matrix = (
        Matrix.Translation(origin)
        @ Matrix.Rotation(0 if name == "Tourist" else yaw, 4, "Z")
        @ Matrix.Rotation(0.074 * sin(index * 1.7 + 1), 4, "Y")
        @ Matrix.Rotation(pitch, 4, "X")
        @ Matrix.Translation((0, -0.008, 0.024))
        @ Matrix.Scale(0.001045, 4)
    )
    old = name in ("Rest", "Vendor", "Shopper")
    jaw = (0.91 if female else 1.07) + 0.054 * (index % 3 - 1)
    if name in ("Shopper", "Vendor"):
        jaw = 1.14
    if name in ("Hail", "Listen", "Runner"):
        jaw = 0.97
    nose = [
        0.93,
        1.22,
        0.86,
        1.03,
        0.94,
        1.24,
        1.13,
        0.85,
        1.14,
        1.25,
        0.91,
        1.07,
        1,
        0.98,
        0.89,
        1.23,
    ][index]
    # Chin to crown in millimetres. The front half has extra samples down the nasal ridge.
    profiles = [
        (0, 20 * jaw, -71, -42),
        (6, 35 * jaw, -86, -14),
        (16, 49 * jaw, -91, 14),
        (26, 54 * jaw, -88, 37),
        (35, 57 * jaw, -91, 52),
        (43, 59 * jaw, -92, 62),
        (51, 61 * jaw, -92, 69),
        (59, 63 * jaw, -91, 76),
        (65, 65 * jaw, -90, 80),
        (70, 67 * jaw, -90, 83),
        (76, 68 * jaw, -90, 86),
        (84, 72, -90, 89),
        (94, 75, -90, 92),
        (102, 76, -88, 94),
        (110, 76, -87, 96),
        (118, 76, -89, 97),
        (126, 76, -94, 98),
        (133, 76, -95, 99),
        (143, 77, -94, 99),
        (161, 77, -89, 97),
        (180, 74, -81, 91),
        (199, 64, -69, 79),
        (215, 47, -52, 61),
        (225, 26, -28, 35),
        (228, 11, -9, 16),
    ]

    def front(x, j):
        z, r, f, b = profiles[j]
        u = abs(x)
        y = f + (b - f) * 0.45 * (1 - sqrt(max(0, 1 - (x / r) ** 2))) ** 1.32
        y -= (5 if name in ("Shopper", "Vendor", "Lunch", "Reader") else 1) * exp(
            -(((u - 40) / 24) ** 2) - ((z - 62) / 31) ** 2
        )
        y += 7 * exp(-(((u - 32) / 19) ** 2) - ((z - 111) / 12) ** 2)
        y -= 3 * exp(-(((u - 41) / 18) ** 2) - ((z - 88) / 15) ** 2)
        y -= 4 * exp(-(((u - 29) / 24) ** 2) - ((z - 128) / 7) ** 2)
        y -= (
            nose
            * [0, 0, 0, 0, 0, 0, 0, 2, 10, 22, 25, 19, 15, 12, 10, 8, 4, 1, 0, 0, 0, 0, 0, 0, 0][j]
            * exp(-((x / (10 if female else 12)) ** 2))
        )
        y -= 10 * exp(-(((u - 12) / 6) ** 2) - ((z - 70) / 6) ** 2)
        return y

    def depth(x, z):
        for j in range(len(profiles) - 1):
            a, b = profiles[j][0], profiles[j + 1][0]
            if a <= z <= b:
                return front(x, j) + (front(x, j + 1) - front(x, j)) * (z - a) / (b - a)

    rows = []
    for j, (z, r, f, b) in enumerate(profiles):
        xs = [0.075, 0.14, 0.2, 0.265, 0.34, 0.42, 0.51, 0.61, 0.72, 0.84, 0.94, 1]
        row = [(x * r, front(x * r, j), z) for x in [-q for q in xs[::-1]] + [0] + xs]
        row.extend(
            (r * cos(i * pi / 12), f + (b - f) * (0.45 + 0.55 * sin(i * pi / 12)), z)
            for i in range(2, 12, 2)
        )
        rows.append(row)
    if name in ("Fitter", "Lunch", "Office", "Rest"):
        for j, row in enumerate(rows):
            for i, (x, y, z) in enumerate(row):
                v = len(verts) + j * len(row) + i
                weight = min(1, max(0, (47 + 0.42 * abs(x) - z) / 23))
                beard[v] = 1 - weight * (0.46 if name == "Fitter" else 0.19)
    first = len(verts)
    surface(rows, skin, 1)
    landmarks["Chin"] = range(first, first + len(rows[0]))
    landmarks["Crown"] = range(len(verts) - len(rows[-1]), len(verts))
    for s in [-1, 1]:
        oval((s * 75, -5, 86), (12, 15, 28), skin, 9, 1)
        oval((s * 84, -11, 88), (4, 8, 16), tone(skin, 0.76), 7, 1, 4)
        strand(
            [(s * 81, -19, 75), (s * 86, -20, 97), (s * 83, -12, 107), (s * 81, 1, 101)],
            2.5,
            skin,
            5,
            1,
        )
        oval((s * 10, -102, 66), (4, 3, 1.8), tone(skin, 0.44), 7, 1, 3)
        eye = 31 + (index % 4 - 1.5) * 1.2
        lid = 3.4 if old else 4.5 if female else 4.1
        # Curved palpebral opening with dark upper lash and a shaded lower lid.
        top = []
        bottom = []
        brow = []
        for i in range(9):
            t = i / 4 - 1
            x = s * (eye + t * 15)
            z = 109 + t * (2.5 if female else -1 if old else 0.4)
            q = (1 - t * t) ** 0.8
            top.append((x, depth(x, z + lid * q) - 2, z + lid * q))
            bottom.append((x, depth(x, z - 3 * q) - 2, z - 3 * q))
            zz = 125 + (4 if female else 0) + 4 * sin(i * pi / 8) - t * 1.6
            brow.append((x + s * t * 6, depth(x + s * t * 6, zz) - 2, zz))
        # Close each almond behind the lids, including the tear ducts.
        rows = []
        for a, b in zip(top, bottom):
            u = V(a) + Z * 0.24
            v = V(b) - Z * 0.24
            rows.append([u, (u + v) / 2 - Y * 0.9, v, v + Y * 4, u + Y * 4])
        surface(rows, "b0a394", 1)
        oval((s * eye, depth(s * eye, 109) - 4.5, 109), (5.6, 2.9, 4.75), "302425", 10, 2, 4)
        strand(top, 1.15, tone(hair, 0.55) if style != "crest" else ink, 5, 1)
        strand(bottom, 1.2, tone(skin, 0.87), 5, 1)
        sweep(brow[::2], [2, 3, 3, 2, 1], tone(hair, 0.72) if style != "crest" else ink, 6, 1)
        if old:
            strand([(x, y - 1, z - 5) for x, y, z in bottom[2::2]], 0.95, tone(skin, 0.75), 4, 1)
    lip = bytes([min(255, int(v * k)) for v, k in zip(bytes.fromhex(skin), (1, 0.72, 0.88))]).hex()
    for dz, r, c in [(2.4, 2.8, lip), (-2.2, 3.2, tone(lip, 1.08)), (0, 1.1, tone(lip, 0.51))]:
        pts = []
        for i in range(-4, 5):
            t = i / 4
            x = t * (24 + index % 3)
            z = (
                41
                + dz * (1 - t * t)
                + (1.8 if abs(i) == 1 and dz > 0 else 0)
                + t * t * ([4, -2, 3, 0, -1, -3, 1, 1, 3, 0, 1, 3, 0, 0, 4, -2][index])
            )
            pts.append((x, depth(x, z) - 2 - (3 if dz == 0 else 1) * (1 - t * t), z))
        sweep(pts, [max(0.65, r * (1 - (i / 4) ** 2)) for i in range(-4, 5)], c, 6, 1, Y)
    hairdo()
    matrix = Matrix.Identity(4)


def rounded(rows):
    # Corner cutting along meridians, retaining the open endpoints.
    result = [rows[0]]
    for a, b in pairwise(rows):
        for u in (0.2, 0.8):
            result.append([V(p).lerp(V(q), u) for p, q in zip(a, b)])
    return result + [rows[-1]]


def hairdo():
    rows = []

    def lock(t, j, extra=0):
        front = max(0, -sin(t))
        edge = 59 + 104 * front**1.45 + 7 * sin(4 * t + index) + 9 * cos(t)
        if style in ("crop", "tail", "crest", "helmet", "cap", "wrap", "hat", "puff"):
            edge += 32 * abs(cos(t)) ** 3 + 13 * front
        if style == "crop":
            edge += 12 * front
        if style == "bob":
            edge -= (81 + 15 * cos(t + index)) * (1 - front**3.2)
            edge += 14 * sin(t * 3) + 15 * front**2
        r = [0.94, 1, 1.02, 0.97, 0.76, 0.42, 0.11][j]
        z = [
            edge,
            edge + 0.26 * (211 - edge),
            edge + 0.62 * (211 - edge),
            max(197, edge + 8),
            227,
            239,
            242,
        ][j]
        if style == "bob":
            r *= [1.01, 1.14, 1.12, 1.035, 1.04, 1, 1][j]
        if style in ("tail", "crop", "helmet", "cap", "wrap", "hat", "crest", "puff"):
            r *= 1.012
        return ((87 * r + extra) * cos(t) + j * 0.6, (109 * r + extra) * sin(t) + 4, z)

    for j in range(7):
        n = (
            24
            if style in ("helmet", "hat", "cap", "wrap", "puff")
            else 34
            if style == "bob"
            else 40
        )
        rows.append([lock(i * tau / n, j) for i in range(n)])
    if style in ("bob", "tail", "crop", "crest"):
        rows = rounded(rows)
    # Bring the lower edge into the scalp without a cap crossing the face.
    rows.insert(0, [(x * 0.68, y * 0.64, z + 14) for x, y, z in rows[0]])
    surface(rows, hair)
    count = 0 if style in ("helmet", "hat", "cap", "wrap") else 8
    for i in range(count):
        t = i * tau / count
        sweep(
            [lock(t + 0.136 * j, j, 1) for j in [0, 1, 2, 3, 4]],
            [1, 3, 4, 3, 1],
            tone(hair, 1.23 if i % 2 else 0.83),
            5,
        )
    if style == "crop":
        for i in range(6):
            sweep(
                [
                    (-68 + i * 16, -49, 188),
                    (-53 + i * 18, -66, 210),
                    (-14 + i * 15, -47, 234),
                    (25 + i * 8, 8, 237),
                ],
                [4, 16, 17, 7],
                tone(hair, 1.1 if i % 2 else 0.97),
                7,
            )
    if style == "puff":
        for i in range(10):
            t = i * pi / 5
            oval((82 * cos(t), 44 + 83 * sin(t), 211 + 17 * sin(3 * t)), (55, 65, 62), hair, 9, l=5)
        oval((0, 58, 268), (119, 127, 76), tone(hair, 1.1), 22, l=8)
    if style == "tail":
        sweep(
            [
                (0, 75, 205),
                (0, 132, 202),
                (13, 170, 154),
                (31, 187, 72),
                (47, 183, 28),
                (54, 161, -14),
            ],
            [32, 46, 45, 34, 24, 6],
            hair,
            10,
        )
        oval((0, 107, 207), (42, 23, 41), accent)
    if style == "crest":
        sweep(
            [
                (0, -83, 175),
                (0, -68, 218),
                (0, -43, 255),
                (0, -13, 279),
                (0, 12, 281),
                (0, 43, 263),
                (0, 71, 220),
                (0, 102, 158),
            ],
            [13, 29, 38, 42, 41, 38, 30, 6],
            hair,
            10,
        )
    if style in ("cap", "helmet", "hat", "wrap"):
        hat_start = len(verts)
        loft(
            0,
            3,
            [
                (157, 97, 118),
                (166, 101, 120),
                (194, 101, 119),
                (216, 96, 113),
                (236, 85, 99),
                (251, 69, 81),
                (260, 47, 58),
                (264, 15, 16),
            ],
            coat if style == "wrap" else accent,
            28,
        )
        if style == "hat":
            loft(0, 0, [(158, 175, 184), (168, 178, 187), (177, 97, 111)], accent, 44)
            loft(0, 0, [(177, 104, 122), (199, 103, 121)], leather, 36)
        elif style == "wrap":
            loft(
                0,
                3,
                [(147, 97, 118), (151, 105, 126), (180, 105, 126), (187, 99, 119)],
                tone(coat, 1.23),
                36,
            )
            oval((0, 18, 291), (46, 46, 47), accent, 20, l=9)
            for v in verts[hat_start:]:
                local = matrix.inverted() @ v
                t = min(1, max(0, (local.z - 173) / 97))
                local.x += (14 if name == "Shopper" else -10) * t * t
                local.y += 14 * t
                local.z += (0.06 if name == "Shopper" else -0.047) * local.x
                v.xyz = (matrix @ local).xyz
        else:
            oval((0, -97, 162), (94, 87, 8), accent, 24, l=4)
    if style == "helmet" or name in ("Club", "Rest", "Stroll"):
        for s in (-1, 1):
            oval((s * 36, -99, 110), (36, 9, 23), "27313c", 12, 2, 4)
            strand([(0, -106, 117), (s * 68, -101, 122), (s * 82, -7, 112)], 4, ink, 6, 2)
    if style in ("helmet", "cap"):
        loft(0, 3, [(160, 102, 122), (172, 102, 122)], tone(accent, 0.73), 32)
        oval((0, -115, 194), (28, 6, 13), coat, 10, l=4)
        if style == "helmet":
            loft(0, 3, [(152, 105, 125), (161, 107, 127), (167, 101, 121)], accent, 36)
    if name == "Listen":
        for s in (-1, 1):
            oval((s * 93, -5, 89), (23, 42, 48), accent, 12)
            strand(
                [(s * 99, -6, 100), (s * 101, -6, 188), (s * 67, -6, 233), (0, -6, 250)],
                9,
                accent,
                7,
            )


for index, (name, params) in enumerate(cast.items()):
    h, w, skin, hair, coat, accent, pants, style, stride, yaw = params

    female = name in ("Hail", "Shopper", "Rain", "Runner", "Stroll", "Reader", "Listen", "Student")
    sit = name in seated
    base = 0.62 if sit else 0.928
    shift = [
        0.052,
        -0.055,
        0.048,
        -0.045,
        0.012,
        -0.041,
        0.042,
        -0.011,
        0.044,
        -0.051,
        0.066,
        0.018,
        0,
        0,
        0,
        0,
    ][index]
    # Shoulder half-span, stance half-width, hip, waist, rib cage, abdominal fullness (mm).
    breadth, feet, *shape = [
        (193, 85, 191, 133, 153, 0),
        (207, 108, 162, 147, 167, 0),
        (190, 110, 218, 191, 185, 12),
        (186, 82, 182, 141, 149, 0),
        (216, 114, 173, 160, 184, 0),
        (231, 131, 192, 193, 201, 10),
        (196, 86, 194, 139, 158, 0),
        (185, 74, 172, 122, 146, 0),
        (213, 114, 199, 211, 194, 13),
        (223, 109, 187, 200, 190, 16),
        (202, 91, 157, 135, 161, 0),
        (191, 88, 191, 146, 154, 0),
        (198, 110, 195, 152, 168, 0),
        (225, 110, 187, 194, 190, 9),
        (186, 110, 180, 130, 150, 0),
        (212, 110, 180, 174, 179, 6),
    ][index]
    # Allow for outward travel from shoulder joint to upper arm.
    allowance = [26, 16, 33, 25, 23, 50, 30, 17, 21, 29, 32, 18, 23, 28, 18, 21][index]
    span, stance = (breadth - allowance) * h / 1000, feet / 1000
    winter = name in ("Shopper", "Rain", "Stroll", "Rest")

    def fabric(c, name=name):
        rgb = bytes.fromhex(c)
        mix = 0.1 if name in ("Rain", "Courier", "Club") else 0.37
        return bytes(round(v * (1 - mix) + mix * sum(rgb) / 3) for v in rgb).hex()

    coat, accent, pants = map(fabric, (coat, accent, pants))
    lean = (
        0.17
        if name in ("Runner", "Reader")
        else 0.094
        if name in ("Student", "Lunch", "Courier")
        else 0.21
        if name in ("Rest", "Vendor")
        else 0.025
    )
    tilt = [
        0.12,
        -0.09,
        0.08,
        -0.1,
        -0.16,
        0.038,
        -0.11,
        0.18,
        0.042,
        -0.063,
        0.16,
        -0.13,
        0.048,
        -0.1,
        0.106,
        -0.085,
    ][index]
    verts, faces, colors = [], [], []
    landmarks = {}
    beard = {}
    matrix = Matrix.Identity(4)
    legs()
    for v in verts:
        if sit and v.y > -0.32 and 0.44 < v.z < 0.59:
            v.z = max(0.5275, v.z - 0.007)
        if not sit and v.z > base - 0.17:
            v.y *= 1 - 0.14 * min(1, (v.z - base + 0.17) / 0.11)
        if not sit:
            v.z -= tilt * (v.x - shift) * 0.78 * max(0, min(1, (v.z - 0.56) / 0.27))
        if name in ("Hail", "Stroll"):
            # Compress cloth hidden under the skirt/cardigan above the hem.
            edge = base - (0.36 if name == "Hail" else 0.237)
            t = min(1, max(0, (v.z - edge + 0.022) / 0.062))
            v.x = v.x * (1 - 0.15 * t) + shift * 0.15 * t
            v.y *= 1 - 0.19 * t
    torso()
    props()
    head()
    # Turn the chest into the gesture and counter-rotate the pelvis.
    twist = [
        -0.16,
        0.18,
        -0.084,
        0.06,
        -0.195,
        -0.066,
        0.105,
        0.25,
        -0.08,
        0.08,
        0.21,
        -0.22,
        0.062,
        0.17,
        -0.12,
        -0.076,
    ][index]
    for v in verts:
        # Apply a constant turn above the ribs to keep rigid held objects straight.
        t = max(0, min(1, (v.z - base + 0.16) / 0.29))
        v.rotate(Matrix.Rotation(twist * (t - 0.2), 3, "Z"))
    finish()

bpy.ops.export_scene.gltf(
    filepath=str(here / "crowd.glb"), export_yup=True, export_all_vertex_colors=True
)
bpy.ops.wm.save_as_mainfile(filepath=str(here / "crowd.blend"), compress=True)
