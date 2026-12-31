"""Reimport the crowd file for a line-up and a cab-distance park view."""

import os
import sys
from math import pi
from pathlib import Path

import bmesh
import bpy
from mathutils import Matrix, Vector

here = Path(__file__).resolve().parent
shot = globals().get("view", sys.argv[-1])
black = os.getenv("SILHOUETTE")
small = black or os.getenv("DRAFT") or os.getenv("CLAY")
bpy.ops.wm.read_factory_settings(use_empty=True)
sc = bpy.context.scene
sc.render.engine = "CYCLES"

sc.cycles.max_bounces = 3
sc.cycles.use_denoising = True

sc.render.image_settings.file_format = "JPEG"
sc.render.image_settings.quality = 97
sc.view_settings.look = "AgX - Medium High Contrast"
sc.world = bpy.data.worlds.new("Sunlit haze")
sc.world.use_nodes = True
bg = sc.world.node_tree.nodes["Background"]
bg.inputs[0].default_value = (0.59, 0.76, 1, 1)
bg.inputs[1].default_value = 0.87

assets = {}
for path in [here / "crowd.glb", here.parent / "greenery/plants.glb"]:
    bpy.ops.import_scene.gltf(filepath=str(path))
    for o in list(sc.objects):
        assets[o.name] = o
        sc.collection.objects.unlink(o)


def put(name, x, y, z=0, yaw=0, size=1):
    ob = assets[name].copy()
    ob.matrix_world = (
        Matrix.Translation((x, y, z)) @ Matrix.Rotation(yaw, 4, "Z") @ Matrix.Scale(size, 4)
    )
    sc.collection.objects.link(ob)


def slab(x, y, z, w, d, h, color):
    bpy.ops.mesh.primitive_cube_add(size=1, location=(x, y, z))
    o = bpy.context.object
    o.dimensions = (w, d, h)
    o.visible_shadow = False
    m = bpy.data.materials.new("Tile")
    m.diffuse_color = (*color, 1)
    o.data.materials.append(m)


def bench(x, y, z, left, right):
    put("Park bench", x, y, z)
    put(left, x - 0.371, y - 0.03, z)
    put(right, x + 0.371, y - 0.03, z)


names = [
    "Hail",
    "Office",
    "Shopper",
    "Student",
    "Courier",
    "Fitter",
    "Rain",
    "Runner",
    "Vendor",
    "Tourist",
    "Club",
    "Stroll",
    "Reader",
    "Lunch",
    "Listen",
    "Rest",
]
sc.render.resolution_x = 3200
sc.render.resolution_y = 1640
sc.render.resolution_percentage = 50 if small else 100
sc.cycles.samples = 3 if small else 7
scale = 9.1
if shot == "faces":
    scale = 1.92
    sc.render.resolution_y = 2880
    for i, n in enumerate(names):
        row = i // 4
        h = [
            1,
            1.075,
            0.936,
            0.968,
            1.022,
            1.04,
            0.97,
            1.035,
            0.951,
            1.017,
            1.065,
            1.035,
            1,
            1,
            1,
            1,
        ][i]
        z = (1.5 - row) * 0.432

        bm = bmesh.new()
        bm.from_mesh(assets[n].data)
        # Crop the portrait windows in the preview copy only.
        center = (1.61 if i < 12 else 1.29) * h + (0.05 if n == "Reader" else 0.022)
        if n == "Rain":
            bmesh.ops.delete(bm, geom=[v for v in bm.verts if v.co.z > 1.75], context="VERTS")
        for point, normal in [
            ((0.239, 0, 0), (1, 0, 0)),
            ((-0.239, 0, 0), (-1, 0, 0)),
            ((0, 0, center + 0.215), (0, 0, 1)),
        ]:
            bmesh.ops.bisect_plane(
                bm,
                geom=bm.verts[:] + bm.edges[:] + bm.faces[:],
                plane_co=point,
                plane_no=normal,
                clear_outer=True,
            )
        bm.to_mesh(assets[n].data)
        bm.free()
        put(n, (i % 4 - 1.5) * 0.48, -row * 2, z - center)
        slab(0, 1 - row * 2, z, 4, 0.03, 0.432, (0.162, 0.204, 0.234))
    pos, target = (0, -12, 0), (0, 0, 0)
elif shot in ["lineup", "back", "side"]:
    for i, n in enumerate(names):
        x = (i % 8 - 3.5) * 1.08
        z = 2.09 if i < 8 else 0
        put(n, x, 0, z, {"lineup": 0, "back": pi, "side": pi / 2}[shot])
        if i in (12, 14) and shot != "side" and not black:
            put(
                "Park bench",
                x + 0.54,
                0.03 if shot == "lineup" else -0.03,
                z,
                pi if shot == "back" else 0,
            )
    if not black:
        for z in [0, 2.09]:
            slab(0, 0, z - 0.05, 14, 3, 0.10, (0.22, 0.28, 0.31))
        slab(0, 1.6, 2, 15, 0.1, 7, (0.162, 0.204, 0.234))
    pos, target = (0, -20, 2.55), (0, 0, 2.056)
elif shot == "park":
    slab(0, 4, -0.085, 50, 18, 0.17, (0.34, 0.335, 0.31))
    for y in [-3, 2.4, 7.8]:
        slab(0, y, 0.005, 47, 0.145, 0.01, (0.73, 0.46, 0.117))
    for x in range(-12, 14, 5):
        put("Cherry" if x % 3 else "Cloud pine", x, 8, 0, 1.24 * x, 0.91)
        put("Flower bed", x, 6.85)
        put("Hedge", x, 10)
        put("Park lamp", x + 2, 5.65)
    bench(-2.8, 2, 0, "Reader", "Lunch")
    bench(2.6, 2, 0, "Listen", "Rest")
    for i, (x, y, a) in enumerate(
        [
            (-0.8, -0.7, -0.32),
            (-4.6, 0.1, 1.1),
            (1.26, 0.1, -0.53),
            (-2.5, 4, 0.4),
            (4.14, 1, -1.02),
            (3, 4, -0.72),
            (0.31, 2, 0.3),
            (-3.02, -1, 1.27),
            (-1.42, 3, 0),
            (-0.38, 4, -0.4),
            (2.01, 3, 0.76),
            (3, -0.91, -1.34),
        ]
    ):
        put(names[i], x, y, 0, a)
    pos, target = (0, -10, 1.54), (0, 0, 1)
else:
    raise ValueError(shot)
bpy.ops.object.light_add(type="SUN")
sun = bpy.context.object
sun.data.energy = 3.65
sun.data.angle = 0.24
sun.data.color = (1, 0.851, 0.737)
sun.rotation_euler = Vector((0.69, 0.91, -1)).to_track_quat("-Z", "Y").to_euler()
bpy.ops.object.camera_add(location=pos)
cam = sc.camera = bpy.context.object
cam.rotation_euler = (Vector(target) - cam.location).to_track_quat("-Z", "Y").to_euler()
cam.data.lens = 36
if shot != "park":
    cam.data.type = "ORTHO"
    cam.data.ortho_scale = scale
if os.getenv("CLAY"):
    sc.view_layers[0].material_override = bpy.data.materials.new("Clay")
if black:
    sc.view_settings.view_transform = "Standard"
    sc.view_settings.look = "None"
    sc.cycles.samples = 1
    sc.cycles.use_denoising = False
    bg.inputs[0].default_value = (1, 1, 1, 1)
    matte = bpy.data.materials.new("Silhouette")
    matte.use_nodes = True
    tree = matte.node_tree
    shader = tree.nodes.new("ShaderNodeEmission")
    shader.inputs[0].default_value = (0, 0, 0, 1)
    tree.links.new(shader.outputs[0], tree.nodes.get("Material Output").inputs[0])
    sc.view_layers[0].material_override = matte
    sun.data.energy = 0
folder = here / "_work" if small or shot == "side" else here
folder.mkdir(exist_ok=True)
sc.render.filepath = str(
    folder / ("crowd_" + shot + ("_clay" if os.getenv("CLAY") else "") + ".jpg")
)
bpy.ops.render.render(write_still=True)
