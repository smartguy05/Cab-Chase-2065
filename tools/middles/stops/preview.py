"""Inspect the isolated kit in the Middles skyline. Cars and trams are scenery."""

import os
import sys
from math import pi, sin
from pathlib import Path

import bpy
from mathutils import Matrix, Vector

here = Path(__file__).resolve().parent
sys.path.insert(0, str(here.parent / "landmarks"))
from mist import fogmat

shot = sys.argv[-1]
draft = os.getenv("DRAFT")
clay = os.getenv("CLAY")
name = {"tea": "cab_rank", "stops": "platform", "platform_detail": "west"}.get(
    shot, shot
)
bpy.ops.wm.open_mainfile(filepath=str(here / f"{name}.blend"))
sc = bpy.context.scene
sc.render.engine = "CYCLES"
sc.cycles.samples = 3 if draft else 8
sc.cycles.max_bounces = 4
sc.cycles.use_denoising = True
sc.render.resolution_x, sc.render.resolution_y = 3200, 2000
sc.render.resolution_percentage = 25 if draft or clay else 100
sc.render.image_settings.file_format = "JPEG"
sc.render.image_settings.quality = 96
sc.view_settings.look = "AgX - Medium High Contrast"
sc.world = bpy.data.worlds.new("Tramway evening")
sc.world.use_nodes = True
bg = next(n for n in sc.world.node_tree.nodes if n.type == "BACKGROUND")
bg.inputs[0].default_value = (0.31, 0.51, 0.68, 1)
bg.inputs[1].default_value = 0.91
pos, target, lens = {
    "west": ((-9, -20, 6.65), (0, 2.58, 1.77), 35),
    "platform_detail": ((4.18, -4.1, 1.96), (1.28, 3, 1.58), 35),
    "cab_rank": ((-11, -34, 16), (0, 6, 1.42), 34),
    "tea": ((0.37, 9.24, 1.82), (-0.34, 10.81, 1.19), 53),
    "stops": ((-6, -30, 10), (0, 1.7, 1.1), 31),
    "broken_end": ((17, -9, 3.97), (9.6, 0, -0.42), 36),
}[shot]
bpy.ops.object.camera_add(location=pos)
cam = sc.camera = bpy.context.object
cam.data.lens = lens
cam.rotation_euler = (Vector(target) - cam.location).to_track_quat("-Z", "Y").to_euler()
bpy.ops.object.light_add(type="SUN")
sun = bpy.context.object
sun.data.energy = 3.47
sun.data.color = (1, 0.714, 0.49)
sun.data.angle = 0.16
sun.rotation_euler = Vector((0.68, 0.75, -0.57)).to_track_quat("-Z", "Y").to_euler()


def practical(x, y, z, power):
    bpy.ops.object.light_add(type="POINT", location=(x, y, z))
    l = bpy.context.object.data
    l.energy = power
    l.color = (1, 0.556, 0.244)
    l.shadow_soft_size = 0.62


def vehicle(model, x, y, z, a):
    path = here.parents[1] / "vehicles"
    if model == "meridian":
        path = path / "transit/vehicles/meridian/meridian.glb"
    else:
        path = path / "cabs" / model / f"cab_{model}_body_v01.glb"
    bpy.ops.import_scene.gltf(filepath=str(path))
    for obj in bpy.context.selected_objects:
        if obj.parent is None:
            obj.matrix_world = (
                Matrix.Translation((x, y, z))
                @ Matrix.Rotation(a, 4, "Z")
                @ obj.matrix_world
            )


if shot == "stops":
    for other, x in [("balcony", -11), ("steps", 11)]:
        with bpy.data.libraries.load(str(here / f"{other}.blend")) as (src, dst):
            dst.objects = src.objects
        for obj in dst.objects:
            obj.location.x += x
            sc.collection.objects.link(obj)
if clay:
    sc.view_layers[0].material_override = bpy.data.materials.new("Clay")
else:
    if name == "west":
        for side in [-1, 1]:
            extension = sc.objects["Running rail"].copy()
            extension.location.x += 20 * side
            sc.collection.objects.link(extension)
            for y in [0.7, 6.25]:
                bpy.ops.mesh.primitive_cylinder_add(
                    vertices=10, radius=0.064, depth=15, location=(side * 9.39, y, 14.5)
                )
                bpy.context.object.data.materials.append(bpy.data.materials["Iron"])
        vehicle("meridian", -1.15, 8.79, -0.367, 0)
        if shot == "west":
            vehicle("hackney", 4.43, -2.12, 0.16, -0.11)
        for x in [-4.5, -1.5, 1.5, 4.5]:
            practical(x, 2.41, 2.93, 118)
    if shot == "cab_rank":
        for i, model in enumerate(
            [
                "wasp",
                "brick",
                "comet",
                "hackney",
                "longboat",
                None,
                "niner",
                "plumbers_special",
                "hackney",
                "brick",
            ]
        ):
            if model:
                vehicle(model, i * 4 - 18, 4.93 + 0.18 * sin(i), 0.17, -pi / 2)
        for x in [-3, 3]:
            practical(x, 9.76, 3.1, 330)
    if shot == "tea":
        practical(-0.68, 10.29, 1.96, 29)
    if shot == "stops":
        vehicle("wasp", 1.64, -2, 0.4, -0.19)
    if shot == "broken_end":
        practical(10, -1, 2, 160)
    bpy.ops.mesh.primitive_cube_add(size=1, location=(0, 76, 2))
    fog = bpy.context.object
    fog.scale = (305, 119, 212)
    fog.data.materials.append(fogmat("Haze", 0.05, (0.53, 0.69, 0.72)))
    with bpy.data.libraries.load(str(here.parent / "middles.blend")) as (src, dst):
        dst.objects = [n for n in src.objects if n.startswith(("rise_", "core"))]
    for i in range(9):
        for obj in dst.objects:
            b = obj.copy()
            b.location += Vector(
                (33 * i - 123, 49 + 10 * sin(i * 1.82), -22 + 7 * sin(i))
            )
            sc.collection.objects.link(b)
sc.render.filepath = str(
    (Path("/tmp") if draft or clay else here)
    / ("stop_" + shot + ("_clay" if clay else "") + ".jpg")
)
bpy.ops.render.render(write_still=True)
