"""Cab Chase park library. All dimensions in metres."""

import itertools
from math import cos, pi, sin, tau
from pathlib import Path
from random import Random

import bpy
from mathutils import Vector as V

here = Path(__file__).resolve().parent
bpy.ops.wm.read_factory_settings(use_empty=True)
sc = bpy.context.scene
sc.unit_settings.system = "METRIC"
sc.render.threads_mode = "FIXED"
sc.render.threads = 6
bpy.context.preferences.filepaths.save_version = 0
rng = Random(2165)
u = rng.uniform
cursor = 0
pieces = []


def paint(name, color, glow=False):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    rgb = tuple((v / 255) ** 2.2 for v in bytes.fromhex(color)) + (1,)
    m.diffuse_color = rgb
    p = m.node_tree.nodes.get("Principled BSDF").inputs
    p["Base Color"].default_value = rgb
    p["Roughness"].default_value = 0.76
    if glow:
        p["Emission Color"].default_value = rgb
        p["Emission Strength"].default_value = 3
    return m


def start(name, colors):
    global title, verts, faces, slots, mats
    title = name
    verts = []
    faces = []
    slots = []
    mats = [
        paint(f"{name} {i}", c.strip("*"), c.endswith("*"))
        for i, c in enumerate(colors.split())
    ]


def finish(width=None, depth=None, height=None, wall=False):
    global cursor
    for i, target in enumerate((width, depth, height)):
        lo = min(v[i] for v in verts)
        hi = max(v[i] for v in verts)
        offset = (
            (hi + lo) / 2
            if i == 0 or (i == 1 and not wall)
            else hi
            if i == 1 or title == "Ivy"
            else lo
        )
        for v in verts:
            v[i] = (v[i] - offset) * (target / (hi - lo) if target else 1)
    mesh = bpy.data.meshes.new(title)
    mesh.from_pydata(verts, [], faces)
    for m in mats:
        mesh.materials.append(m)
    for p, k in zip(mesh.polygons, slots):
        p.material_index = k
    mesh.update()
    obj = bpy.data.objects.new(title, mesh)
    sc.collection.objects.link(obj)
    span = max(v.x for v in verts)
    obj.location.x = cursor + span
    cursor += 2 * span + 0.86
    pieces.append(obj)
    print(title, len(mesh.loop_triangles), tuple(round(x, 2) for x in obj.dimensions))


def vertex(p):
    verts.append(V(p))
    return len(verts) - 1


def face(k, *ids):
    faces.append(ids)
    slots.append(k)


def radial(a, r=1, z=0):
    return V((cos(a) * r, sin(a) * r, z))


# Rings run counterclockwise seen from above. A single point closes a tip.
def bridge(a, b, k):
    n = max(len(a), len(b))
    for i in range(n):
        if len(a) == 1:
            face(k, a[0], b[i], b[i - 1])
        elif len(b) == 1:
            face(k, a[i - 1], a[i], b[0])
        else:
            face(k, a[i - 1], a[i], b[i], b[i - 1])


def solid(rings, k, caps=True):
    for i, (a, b) in enumerate(itertools.pairwise(rings)):
        bridge(a, b, k[i] if isinstance(k, list) else k)
    if caps:
        for ring, j in ((rings[0][::-1], 0), (rings[-1], -1)):
            if len(ring) > 1:
                face(k[j] if isinstance(k, list) else k, *ring)


def turn(c, profile, n, k, caps=True, phase=0):
    solid(
        [
            [
                vertex(V(c) + radial(phase + tau * i / n, r, z))
                for i in range(n if r else 1)
            ]
            for z, r in profile
        ],
        k,
        caps,
    )


def rod(a, b, r, k=0, n=5, end=None):
    a, b = V(a), V(b)
    q = (b - a).to_track_quat("Z", "Y")
    solid(
        [
            [vertex(c + q @ radial(tau * i / n, s)) for i in range(n)]
            for c, s in ((a, r), (b, end if end else r))
        ],
        k,
    )


def box(c, size, k):
    x, y, z = V(size) / 2
    solid(
        [
            [
                vertex(V(c) + V((i, j, h)))
                for i, j in ((-x, -y), (x, -y), (x, y), (-x, y))
            ]
            for h in (-z, z)
        ],
        k,
    )


def crown(c, rx, ry, h, k, n=7, small=False):
    # Staggered skirts with randomly projecting corners and a lighter top.
    c = V(c)
    a = u(0, tau)
    rings = [[vertex(c + V((0, 0, -h)))]]
    levels = (
        [(-0.38, 0.9), (0.45, 0.83)]
        if small
        else [(-0.57, 0.77), (-0.04, 1), (0.57, 0.79)]
    )
    for j, (z, r) in enumerate(levels):
        row = []
        for i in range(n):
            p = radial(a + tau * (i + 0.32 * (j % 2)) / n, r * u(0.82, 1.19))
            row.append(vertex(c + V((rx * p.x, ry * p.y, h * (z + u(-0.18, 0.18))))))
        rings.append(row)
    rings.append([vertex(c + V((rx * 0.1, 0, h)))])
    solid(rings, [max(1, k - 1)] + [k] * len(levels))


def tree(cherry):
    if cherry:
        start("Cherry", "56383c b95271 e88298 ffabb5 ffd3c9")
    else:
        start("Oak", "684332 23553d 35783e 66a336 9aba42")
    fork = V((-0.1, 0, 2.17))
    turn((0, 0, 0), [(0, 0.68), (0.4, 0.43), (2.5, 0.31)], 7, 0)
    rod((0, 0, 2.33), (0.23, 0, 6.2), 0.31, end=0.13)
    for i in range(5):
        a = tau * i / 5
        rod(radial(a, 0.2, 1), radial(a, 0.94, 0.09), 0.24, end=0.08)
    for layer, count in enumerate((7, 5, 1)):
        for i in range(count):
            a = tau * i / count + 0.6 * layer
            c = radial(
                a, [2.83, 1.57, 0][layer], [5.28, 6.53, 7.62][layer] + u(-0.42, 0.42)
            )
            if not layer:
                knee = radial(a + 0.21, 1.74, u(2.65, 3.49))
                rod(fork, knee, 0.225, end=0.15)
                rod(knee, c, 0.165, end=0.09)
            k = rng.choice([2, 3]) if layer == 0 else rng.choice([3, 4])
            crown(c, 1.84, 1.77, 1.25 if not layer else 1.59, k)
            if not cherry or layer == 0:
                crown(c + radial(a + 0.68, 1.48, -0.13), 0.93, 0.98, 0.88, k, 5, True)
    finish(6.45 if cherry else 8, 5.4 if cherry else 7.8, 6 if cherry else 9)


tree(False)
tree(True)
start("Poplar", "735641 315d37 518037 80a937 b8ca4e")
turn((0, 0, 0), [(0, 0.36), (0.5, 0.21), (10, 0.075)], 7, 0)
for i in range(18):
    z = 2.7 + i * 0.465
    r = 1 - 0.42 * ((z - 5) / 6) ** 2
    crown(radial(i * 2.4, 0.56 * r, z), r, r, 1.79, rng.choice((2, 3, 3, 4)), 7)
finish(2.85, 2.8, 12)

start("Cloud pine", "533834 103f38 136053 248460 69a94d")
last = V((0, 0, 0))
for i, (x, y, z) in enumerate(
    [(0.48, 0, 1.22), (-0.33, 0, 2.36), (0.39, 0, 3.54), (0.02, 0, 4.59)]
):
    p = V((x, y, z))
    rod(last, p, 0.255 - i * 0.049, end=0.21 - i * 0.049, n=7)
    last = p
    for j in range(2 if i < 3 else 1):
        a = pi * j + 0.94 * i
        c = p + radial(a, 1.57 - 0.24 * i if i < 3 else 0, 0.54 if i < 3 else 0.1)
        if i < 3:
            elbow = c - radial(a, 0.28, 0.41)
            rod(p, elbow, 0.12, end=0.07)
            rod(elbow, c, 0.08)
        crown(c, 1.05, 0.92, 0.43, 2 + i % 2, 8)
        for t in range(3):
            crown(
                c + radial(t * tau / 3, 0.67, u(-0.11, 0.14)),
                0.69,
                0.65,
                0.32,
                3 + t % 2,
                5,
                True,
            )
finish(height=5)

start("Palm", "89603f 214f39 278151 59a634 99be39")


def stem(z):
    return V((0.013 * z * z - 0.16 * z, 0, z))


for i in range(12):
    rod(stem(i * 0.55), stem(i * 0.55 + 0.58), 0.31 - 0.009 * i, 0, 7, 0.26 - 0.009 * i)
top = stem(6.6)
for i in range(15):
    a = 2.4 * i
    d = radial(a)
    w = radial(a + pi / 2)
    length = 3.73 - 0.095 * i

    # Ridged fronds with notches along both edges

    rows = []
    for j in range(11):
        t = j / 10
        p = top + d * (length * t) + V((0, 0, (2.6 + 0.23 * i) * t - 4 * t * t))
        if j in (0, 10):
            rows.append([vertex(p)] * 3)
        else:
            s = 0.68 * sin(pi * t) ** 0.65 * (1 if j % 2 else 0.34)
            rows.append(
                [
                    vertex(
                        p + w * (s * b) + d * (0.25 * abs(b)) - V((0, 0, 0.22 * abs(b)))
                    )
                    for b in (-1, 0, 1)
                ]
            )
    for left, right in itertools.pairwise(rows):
        for j in range(2):
            face(
                1 + i // 4,
                *dict.fromkeys((left[j], right[j], right[j + 1], left[j + 1])),
            )
finish(height=8)

start("Hedge", "53362c 1f5737 33794b 489852 80b953")
for x in (-1.5, 0, 1.5):
    box((x, 0, 0.2), (0.17, 0.17, 0.4), 0)
solid(
    [
        [
            vertex((x * s, y * s, z))
            for x, y in (
                (-2, -0.34),
                (-1.82, -0.55),
                (1.82, -0.55),
                (2, -0.34),
                (2, 0.34),
                (1.82, 0.55),
                (-1.82, 0.55),
                (-2, 0.34),
            )
        ]
        for z, s in ((0.14, 0.94), (0.28, 1), (1.1, 1), (1.28, 0.94))
    ],
    [1, 2, 3],
)
for i in range(10):
    crown(
        (-1.76 + i * 0.39, u(-0.52, -0.29), 1.08), 0.32, 0.28, 0.21, 3 + i % 2, 5, True
    )
finish(4, 1.1, 1.3)

start("Shrub", "453224 185443 257956 49a458 88be53")
for i in range(9):
    crown(
        radial(i * 2.4, 0.54 if i < 6 else 0.24, 0.51 if i < 6 else 0.91),
        0.51,
        0.52,
        0.55,
        2 + i % 3,
        6,
    )
finish(1.6, 1.55, 1.6)


def leaf(c, w, h, k):
    # Raised midrib and pointed tip. Front faces -Y.
    c = V(c)
    lean = u(-0.36, 0.36)
    edge = [
        vertex(c + V(((x + lean * z) * w, 0, z * h)))
        for x, z in ((0, -1), (1, -0.36), (0.6, 0), (-0.6, 0), (-1, -0.36))
    ]
    solid(
        [
            [vertex(c + V((0, 0.16 * w, -0.39 * h)))],
            edge,
            [vertex(c + V((0, -0.48 * w, -0.39 * h)))],
        ],
        k,
    )


def flower(p, r, k):
    rim = [
        vertex(
            V(p)
            + radial(
                i * pi / 5, r * (1 if i % 2 else 0.58), r * (0.52 if i % 2 else 0.19)
            )
        )
        for i in range(10)
    ]
    bridge(rim, [vertex(p)], k)


start("Flower bed", "396039 77a736 ff6950 ffd043 fff2d6")
for i in range(8):
    for j in range(3):
        c = V((i * 0.5, j * 0.53, u(0.16, 0.29)))
        crown(c, 0.45, 0.42, 0.27, 1, 4, True)
        flower(c + V((0, 0, 0.25)), 0.233, 2 + (i + j * 2) % 3)
finish(4, 1.6, 0.62)

start("Meadow tuft", "397642 8cbf41 ffc53e fff6dc")
for i in range(36):
    p = V((u(-1, 1), u(-1, 1), 0))
    for j in range(5):
        a = j * 2.4 + i
        w = radial(a + pi / 2, 0.045)
        face(
            j % 2,
            vertex(p - w),
            vertex(p + w),
            vertex(p + radial(a, u(0.09, 0.26), u(0.2, 0.48))),
        )
    if i < 6:
        rod(p, p + V((0, 0, 0.45)), 0.013, 0, 3)
        flower(p + V((0, 0, 0.45)), 0.11, 2 + i % 2)
finish(2, 2, 0.5)

start("Ivy", "215942 16634b 258459 59ab55 94bb48")
for i, count in enumerate((8, 6, 9, 5, 7, 4, 8, 6, 7, 9, 6)):
    for j in range(count):
        leaf(
            (
                i * 0.33 + u(-0.054, 0.054),
                -0.15 - 0.065 * (i % 3) + u(-0.038, 0.038),
                -j * 0.599,
            ),
            u(0.23, 0.34),
            u(0.89, 1.09),
            rng.choice([1, 2, 2, 3, 4]),
        )
finish(3.6, 0.44, 6, True)

start("Balcony planter", "205453 287e50 85bb39 f2d6a4 e66e48")
box((0, 0, 0.27), (3.08, 0.64, 0.54), 3)
box((0, 0, 0.51), (3.2, 0.73, 0.12), 4)
box((0, 0, 0.11), (3.14, 0.67, 0.062), 0)
for i, count in enumerate((2, 6, 2, 1, 4, 2, 6, 2)):
    x = -1.37 + i * 0.39
    crown((x, 0, 0.68), 0.32, 0.32, 0.33, 1 + i % 2, 6, True)
    for j in range(count):
        leaf((x + u(-0.05, 0.05), -0.425, 0.77 - j * 0.28), 0.216, 0.4, 1 + (i + j) % 2)
finish(3.2, wall=True)

start("Park bench", "20434a dc8245 f6b953")
for i in range(4):
    box((0, i * 0.151 - 0.226, 0.49), (2, 0.135, 0.075), 1)
for i in range(3):
    box((0, 0.26 + i * 0.04, 0.66 + i * 0.14), (2, 0.081, 0.117), 1 if i < 2 else 2)
for x in (-0.78, 0.78):
    for sign in (-1, 1):
        rod((x, sign * 0.28, 0.025), (x, sign * 0.17, 0.45), 0.056, 0, 4)
    box((x, 0, 0.418), (0.1, 0.65, 0.08), 0)
    rod((x, 0.21, 0.4), (x, 0.31, 0.98), 0.05, 0, 4)
    rod((x, -0.21, 0.5), (x, -0.21, 0.72), 0.036, 0, 4)
    box((x, 0.024, 0.73), (0.094, 0.54, 0.059), 0)
finish()

start("Park lamp", "19404a eca549 ffd68b*")
turn(
    (0, 0, 0),
    [
        (0, 0.27),
        (0.14, 0.27),
        (0.21, 0.17),
        (0.64, 0.14),
        (0.72, 0.085),
        (2.93, 0.068),
        (3.02, 0.23),
        (3.13, 0.27),
    ],
    8,
    [0, 1, 0, 1, 0, 0, 1],
)
turn(
    (0, 0, 3.51),
    [
        (0.49 * sin(i * pi / 6), 0.49 * cos(i * pi / 6) if abs(i) < 3 else 0)
        for i in range(-3, 4)
    ],
    10,
    2,
)
finish()

start("Fountain", "af9984 f5deaf 37b6c1 94e8e0 267072")
turn(
    (0, 0, 0),
    [
        (0, 2.89),
        (0.14, 2.89),
        (0.19, 2.78),
        (0.52, 2.91),
        (0.54, 3),
        (0.72, 3),
        (0.75, 2.69),
        (0.35, 2.63),
    ],
    32,
    [0, 1, 0, 4, 1, 1, 0],
)
face(2, *(vertex(radial(i * tau / 32, 2.71, 0.601)) for i in range(32)))
turn(
    (0, 0, 0),
    [
        (0.55, 0.77),
        (0.78, 0.64),
        (0.93, 0.34),
        (1.45, 0.22),
        (1.72, 1.22),
        (1.86, 1.22),
        (1.86, 1.08),
        (1.8, 1.05),
    ],
    16,
    [1, 0, 1, 0, 4, 1, 2],
)
turn((0, 0, 0), [(1.78, 0.24), (2.42, 0.07), (2.54, 0.17), (2.69, 0)], 8, 3)
for i in range(8):
    a = i * pi / 4
    rows = [
        [vertex(radial(a + b, r, z)) for b in (-0.061, 0.061)]
        for r, z in ((1.06, 1.83), (1.31, 1.88), (1.52, 1.61), (1.77, 0.59))
    ]
    for a1, b1 in itertools.pairwise(rows):
        face(3, a1[0], b1[0], b1[1], a1[1])
finish()

start("Bandstand", "19565a 308a67 eac584 fff1c9 b66039")
turn(
    (0, 0, 0),
    [(0, 3.23), (0.18, 3.23), (0.18, 3.02), (0.36, 3.02), (0.36, 2.84), (0.54, 2.84)],
    16,
    [0, 2, 0, 2, 4],
)
for i in range(8):
    a = (i + 0.5) * pi / 4
    c = radial(a, 2.53)
    turn(
        c,
        [
            (0.53, 0.21),
            (0.73, 0.21),
            (0.85, 0.125),
            (3.33, 0.109),
            (3.49, 0.22),
            (3.66, 0.22),
        ],
        5,
        [0, 2, 3, 2, 0],
    )
    for s in (-1, 1):
        rod(c + V((0, 0, 2.88)), radial(a + s * 0.31, 2.56, 3.68), 0.071, 2, 4)
    if i != 5:
        b = a + pi / 4
        for z in (0.74, 1.41):
            rod(radial(a, 2.53, z), radial(b, 2.53, z), 0.06, 0, 4)
        for j in (1, 3):
            p = c.lerp(radial(b, 2.53), j / 5)
            rod(p + V((0, 0, 0.74)), p + V((0, 0, 1.42)), 0.036, 2, 3)
turn(
    (0, 0, 0),
    [
        (3.56, 2.89),
        (3.69, 3.5),
        (3.84, 3.5),
        (4.03, 2.43),
        (4.86, 0.58),
        (5, 0.45),
        (5.08, 0.45),
        (5.36, 0.15),
        (5.5, 0),
    ],
    16,
    [0, 2, 1, 1, 0, 2, 1, 2],
)
for i in range(0, 16, 2):
    a = i * pi / 8
    rod(radial(a, 2.43, 4.03), radial(a, 0.58, 4.86), 0.035, 0, 4)
finish()

bpy.ops.export_scene.gltf(
    filepath=str(here / "plants.glb"),
    export_format="GLB",
    export_yup=True,
    export_cameras=False,
    export_lights=False,
)
for area in bpy.context.screen.areas:
    if area.type == "VIEW_3D":
        view = area.spaces.active
        view.shading.color_type = "MATERIAL"
        view.region_3d.view_perspective = "ORTHO"
        view.region_3d.view_location = (cursor / 2, 0, 3)
        view.region_3d.view_distance = 47
        view.region_3d.view_rotation = V((0, 1, -0.24)).to_track_quat("-Z", "Y")
bpy.ops.wm.save_as_mainfile(filepath=str(here / "plants.blend"), compress=True)


# Preview dressing is added only after saving the library.
for obj in pieces:
    if obj.name == "Ivy":
        obj.location.z = 6.45
    if obj.name == "Balcony planter":
        obj.location.z = 1.63


def scenery(c, size, color):
    bpy.ops.mesh.primitive_cube_add(location=c)
    o = bpy.context.object
    o.dimensions = size
    o.data.materials.append(paint("Backdrop", color))


for obj, h in zip(pieces[9:11], (6.48, 2.77)):
    scenery((obj.location.x, 0.16, h / 2), (4, 0.32, h), "e7cda8")
scenery((0, 0, -0.1), (500, 500, 0.2), "b9d0d5")
sc.world = bpy.data.worlds.new("Sky")
sc.world.use_nodes = True
sky = sc.world.node_tree.nodes.get("Background")
sky.inputs[0].default_value = (0.68, 0.81, 1, 1)
sky.inputs[1].default_value = 0.86
bpy.ops.object.light_add(type="SUN")
sun = bpy.context.object
sun.rotation_euler = V((0.56, 0.48, -1)).to_track_quat("-Z", "Y").to_euler()
sun.data.energy = 2.65
sun.data.angle = 0.23
sun.data.color = (1, 0.89, 0.73)
bpy.ops.object.camera_add()
cam = sc.camera = bpy.context.object
cam.data.type = "ORTHO"
cam.data.ortho_scale = cursor + 1.8
cam.location = (cursor / 2 - 0.43, -80, 29)
cam.rotation_euler = V((0, 80, -24)).to_track_quat("-Z", "Y").to_euler()
sc.render.engine = "CYCLES"
sc.cycles.samples = 8
sc.cycles.max_bounces = 3
sc.cycles.use_denoising = True
sc.view_settings.view_transform = "Khronos PBR Neutral"
sc.render.resolution_x = 1920
sc.render.resolution_y = 456
sc.render.resolution_percentage = 100
sc.render.image_settings.file_format = "JPEG"
sc.render.image_settings.quality = 96
sc.render.filepath = str(here / "plants.jpg")
bpy.ops.render.render(write_still=True)
