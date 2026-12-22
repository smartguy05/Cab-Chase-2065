"""Shared section modeller and exporter for Highline traffic."""

import math
import sys
from itertools import pairwise
from pathlib import Path

import bmesh
import bpy
import numpy as np
from mathutils import Vector

OUT = Path(sys.argv[sys.argv.index("--") + 1]).resolve()
OUT.mkdir(parents=True, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version = 0
scene = bpy.context.scene


def material(name, color, metal=0, rough=0.25, emission=0):
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    node = next(n for n in mat.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
    node.inputs["Base Color"].default_value = (*color, 1)
    node.inputs["Metallic"].default_value = metal
    node.inputs["Roughness"].default_value = rough
    if emission:
        node.inputs["Emission Color"].default_value = (*color, 1)
        node.inputs["Emission Strength"].default_value = emission
    return mat


# Shape-preserving interpolation from the Hackney example.
def spline(xs, keys):
    """Smooth curve through (x, a, b, ...) keys, without overshoot."""
    k = np.array(sorted(keys), float)
    x = k[:, 0]
    res = []
    for c in range(1, k.shape[1]):
        y = k[:, c]
        h = np.diff(x)
        d = np.diff(y) / h
        s = np.zeros_like(y)
        s[0], s[-1] = d[0], d[-1]
        for i in range(1, len(y) - 1):
            if d[i - 1] * d[i] > 0:
                a, b = 2 * h[i] + h[i - 1], h[i] + 2 * h[i - 1]
                s[i] = (a + b) / (a / d[i - 1] + b / d[i])
        i = np.clip(np.searchsorted(x, xs) - 1, 0, len(h) - 1)
        t = (xs - x[i]) / h[i]
        res.append(
            (2 * t**3 - 3 * t**2 + 1) * y[i]
            + (t**3 - 2 * t**2 + t) * h[i] * s[i]
            + (-2 * t**3 + 3 * t**2) * y[i + 1]
            + (t**3 - t**2) * h[i] * s[i + 1]
        )
    return res


class Hull:
    def __init__(self, paint, trim, lift):
        self.sections = {}
        self.paint = material("paint_main", paint, 0.42, 0.21)
        self.trim = material("paint_second", trim, 0.75, 0.22)
        self.glass = material("glass", (0.009, 0.023, 0.045), 0.36, 0.105)
        self.head = material("glow_head", (0.68, 0.92, 1), emission=5)
        self.tail = material("glow_tail", (1, 0.004, 0.018), emission=4)
        self.lift = material("glow_thruster", lift, emission=4)

    def form(self, name, mat, keys, pair=False, power=0.65, detail=False):
        """Closed sections along X. Each row gives x, lateral offset, z, half-width and half-height."""
        if self.far and detail:
            return
        steps = 6 if self.far else (12 if detail else 20)
        if self.far or (detail and len(keys) == 2):
            rows = keys
        else:
            xs = np.concatenate(
                [
                    np.linspace(a[0], b[0], 4, endpoint=False)
                    for a, b in pairwise(keys)
                ]
                + [[keys[-1][0]]]
            )
            rows = list(zip(xs, *spline(xs, keys)))
        ring = []
        for i in range(steps):
            angle = math.tau * i / steps
            ring.append(
                tuple(
                    math.copysign(abs(v) ** power, v)
                    for v in (math.cos(angle), math.sin(angle))
                )
            )
        self.sections[name] = rows, ring
        for sign in [1, -1] if pair else [1]:
            vertices = [
                (x, sign * (y + w * u), z + h * v)
                for x, y, z, w, h in rows
                for u, v in ring
            ]
            faces = []
            for i in range(len(rows) - 1):
                for j in range(steps):
                    a = i * steps + j
                    b = i * steps + (j + 1) % steps
                    faces.append((a, b, b + steps, a + steps))
            faces.extend(
                [
                    tuple(range(steps)),
                    tuple(range(len(vertices) - steps, len(vertices))),
                ]
            )
            self.mesh(name, mat, vertices, faces, True)

    def band(self, surface, name, mat, path, depth=0.014, across=2):
        """Wrap an inlay around the actual hull mesh. Path rows are x and two
        section indices (0 outboard, 5 up, 10 inboard). Mirror across Y."""
        rows, ring = self.sections[surface]
        xs = [r[0] for r in rows]
        # Follow intermediate rings so long strips stay above curved panels.
        samples = []
        for left, right in pairwise(path):
            samples.append(left)
            for x in xs:
                if left[0] + 0.001 < x < right[0] - 0.001:
                    t = (x - left[0]) / (right[0] - left[0])
                    samples.append(tuple(a + t * (b - a) for a, b in zip(left, right)))
        path = samples + [path[-1]]
        verts, faces = [], []
        for x, start, end in path:
            i = min(len(xs) - 1, max(1, np.searchsorted(xs, x)))
            t = (x - xs[i - 1]) / (xs[i] - xs[i - 1])
            y, z, w, h = [
                (1 - t) * a + t * b for a, b in zip(rows[i - 1][1:], rows[i][1:])
            ]
            for j in np.linspace(start, end, across + 1):
                k = math.floor(j)
                u, v = [
                    (1 - j + k) * a + (j - k) * b
                    for a, b in zip(ring[k % 20], ring[(k + 1) % 20])
                ]
                for offset in (-0.034, depth):
                    verts.append((x, y + (w + offset) * u, z + (h + offset) * v))
        stride = 2 * (across + 1)
        for i in range(len(path)):
            for j in range(across + 1):
                a = i * stride + 2 * j
                if i and j:
                    for b in (a, a + 1):
                        faces.append((b, b - 2, b - 2 - stride, b - stride))
                if i and j in (0, across):
                    faces.append((a, a + 1, a + 1 - stride, a - stride))
                if j and i in (0, len(path) - 1):
                    faces.append((a, a + 1, a - 1, a - 2))
        for sign in (1, -1):
            self.mesh(name, mat, [(x, y * sign, z) for x, y, z in verts], faces, False)

    def lift_fins(self, start):
        for i in range(5):
            x = start + 0.138 * i
            self.band(
                "Lift shroud",
                "Heat sink",
                self.trim,
                [(x, -0.72, 1.62), (x + 0.046, -0.72, 1.62)],
                0.018,
                4,
            )

    def jets(self, x, y, z, w, h):
        """Nested octagonal exhaust bezels, with a dark central baffle."""
        for name, mat, offset, scale in [
            ("Exhaust fairing", self.glass, 0, 1),
            ("Polished rim", self.trim, 0.024, 0.88),
            ("Ceramic liner", self.glass, 0.038, 0.78),
            ("Plasma", self.lift, 0.052, 0.61),
            ("Baffle", self.glass, 0.064, 0.37),
        ]:
            self.form(
                name,
                mat,
                [
                    (x - offset, y, z, w * scale, h * scale),
                    (x + 0.18, y, z, w * scale * 1.08, h * scale * 1.08),
                ],
                True,
                0.59,
                detail=True,
            )

    @staticmethod
    def mesh(name, mat, vertices, faces, smooth):
        mesh = bpy.data.meshes.new(name)
        mesh.from_pydata(vertices, [], faces)
        bm = bmesh.new()
        bm.from_mesh(mesh)
        bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
        bm.to_mesh(mesh)
        bm.free()
        mesh.materials.append(mat)
        for p in mesh.polygons:
            p.use_smooth = smooth and len(p.vertices) == 4
        scene.collection.objects.link(bpy.data.objects.new(name, mesh))

    def drives(self, x, y, length, width):
        for name, mat, z, h, scale in [
            ("Lift shroud", self.glass, 0.235, 0.195, 1),
            ("Ion ribbon", self.lift, 0.078, 0.078, 0.88),
            ("Bezel", self.trim, 0.145, 0.025, 1.02),
        ]:
            self.form(
                name,
                mat,
                [
                    (x + length * t, y, z, width * scale * w, h * w)
                    for t, w in [(-1, 0.56), (-0.74, 1), (0.68, 0.92), (1, 0.23)]
                ],
                pair=True,
                power=0.43,
                detail=name == "Bezel",
            )


def build(model, design, paint, trim, lift, *, tall=False, preview=None, below=False):
    hull = Hull(paint, trim, lift)
    for far in (True, False):
        hull.far = far
        design(hull)
        from mathutils.bvhtree import BVHTree

        deps = bpy.context.evaluated_depsgraph_get()
        meshes = {o.name: BVHTree.FromObject(o, deps) for o in scene.objects}
        connected = {next(iter(meshes))}
        while True:
            more = {
                a
                for a in meshes.keys() - connected
                if any(meshes[a].overlap(meshes[b]) for b in connected)
            }
            if not more:
                break
            connected.update(more)
        if disconnected := meshes.keys() - connected:
            raise ValueError(f"Detached parts: {disconnected}")
        name = model + ("_simple" if far else "")
        bpy.ops.object.select_all(action="SELECT")
        points = np.array([tuple(v.co) for o in scene.objects for v in o.data.vertices])
        length, width, height = np.ptp(points, axis=0)
        print(
            name,
            width,
            height,
            length,
            sum(len(p.vertices) - 2 for o in scene.objects for p in o.data.polygons),
        )
        if far:
            bpy.context.view_layer.objects.active = scene.objects[0]
            bpy.ops.object.join()
            scene.objects[0].name = name
        else:
            bpy.ops.wm.save_as_mainfile(filepath=str(OUT / (name + ".blend")))
        bpy.ops.export_scene.gltf(
            filepath=str(OUT / (name + ".glb")), use_selection=True
        )
        if far:
            bpy.ops.object.delete()
    render(length, height, tall, preview, below)


def render(length, height, tall=False, preview=None, below=False):
    scene.world = bpy.data.worlds.new("Studio")
    scene.world.color = (0.075, 0.09, 0.125)
    target = Vector((0, 0, height * 0.48))
    for pos, energy, size in [
        ((3, 4, 6), 850, 5),
        ((-5, -2, 4), 650, 4),
        ((1, -5, 2), 450, 3),
    ]:
        light = bpy.data.lights.new("Softbox", "AREA")
        light.energy = energy
        light.shape = "RECTANGLE"
        light.size = size
        light.size_y = 1
        obj = bpy.data.objects.new("Softbox", light)
        scene.collection.objects.link(obj)
        obj.location = pos
        obj.rotation_euler = (target - obj.location).to_track_quat("-Z", "Y").to_euler()
    cam = bpy.data.objects.new("Camera", bpy.data.cameras.new("Camera"))
    scene.collection.objects.link(cam)
    scene.camera = cam
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 12
    scene.cycles.use_denoising = True
    scene.render.resolution_x = 1200
    scene.render.resolution_y = 680
    if preview:
        preview(scene)
    angles = [
        ("front", (1, 0.76, 0.55)),
        ("back", (-1, -0.8, 0.38)),
        ("side", (0, 1, 0.09)),
    ]
    if below:
        angles.append(("below", (-0.46, 0.55, -1)))
    for name, direction in angles:
        distance = length * 1.87
        if tall and name != "side":
            distance = max(distance, 1.33 * length + 2.25 * height)
        cam.location = target + Vector(direction).normalized() * distance
        cam.rotation_euler = (target - cam.location).to_track_quat("-Z", "Y").to_euler()
        scene.render.filepath = str(OUT / f"view_{name}.png")
        bpy.ops.render.render(write_still=True)
