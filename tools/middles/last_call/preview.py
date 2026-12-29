"""Render the dispatch office, workshop and shopfront with the Hackney for scale."""

import os
import sys
from pathlib import Path

import bpy
from mathutils import Vector

here = Path(__file__).resolve().parent
bpy.ops.wm.open_mainfile(filepath=str(here / "last_call.blend"))
sc = bpy.context.scene
sc.world = bpy.data.worlds.new("Dusk")
sc.world.use_nodes = True
bg = next(n for n in sc.world.node_tree.nodes if n.type == "BACKGROUND")
bg.inputs[0].default_value = (0.19, 0.34, 0.53, 1)
bg.inputs[1].default_value = 0.67
sc.render.engine = "CYCLES"
sc.cycles.samples = 14
sc.cycles.max_bounces = 5
sc.cycles.use_denoising = True
sc.render.resolution_x = 1400
sc.render.resolution_y = 875
sc.render.image_settings.file_format = "JPEG"
sc.render.image_settings.quality = 96
sc.view_settings.look = "AgX - Medium High Contrast"
cam = bpy.data.objects.new("Inspection", bpy.data.cameras.new("Inspection"))
sc.collection.objects.link(cam)
sc.camera = cam
warm = (1, 0.55, 0.265)
cool = (0.48, 0.76, 1)


def light(pos, energy, r, color=warm, target=None):
    data = bpy.data.lights.new("Practical", "AREA" if target else "POINT")
    data.energy = energy
    data.color = color
    ob = bpy.data.objects.new("Lamp", data)
    sc.collection.objects.link(ob)
    ob.location = pos
    if target:
        data.size = r
        ob.rotation_euler = (
            (Vector(target) - ob.location).to_track_quat("-Z", "Y").to_euler()
        )
    else:
        data.shadow_soft_size = r


for x in (-4.43, 0, 4.426):
    for y in (-3.28, 3.28):
        light((x, y, 3.94), 185, 1.2, (1, 0.74, 0.48), (x, y, 0))
for x in (-2.312, 1.544, 5.812):
    light((x, 5.82, 3.45), 85, 0.46)
light((1, -5, 3), 425, 4, cool, (0, 0, 1))
light((-7, 0, 3), 570, 4, cool, (0, 0, 1))
light((-5.248, 9.267, 1.295), 11, 0.14)
light((-4, 10.55, 2.98), 22, 1.1, warm, (-4, 11.3, 1.7))
light((-6.9, 9.45, 2.3), 41, 2, cool, (-4, 9, 1))
light((-3, 7.7, 2.7), 11, 2, (1, 0.79, 0.58), (-4, 9, 1))
light((-5, -7.5, 2.16), 86, 0.6)
for x in (-3, 6.861):
    light((x, -7.12, 3.68), 48, 0.32)
light((1, -11, 7), 840, 6, cool, (0, -6, 2))
with bpy.data.libraries.load(str(here.parent / "middles.blend")) as (src, dst):
    dst.objects = [n for n in src.objects if n.startswith(("rise_", "core"))]
for pos in [(-27, 0, -9), (-32, 33, -12), (1, 34, -13), (33, 31, -10), (28, 0, -7)]:
    for obj in dst.objects:
        b = obj.copy()
        b.location += Vector(pos) * 1.65
        sc.collection.objects.link(b)
bpy.ops.import_scene.gltf(
    filepath=str(here.parents[1] / "vehicles/cabs/hackney/cab_hackney_body_v01.glb")
)
for ob in bpy.context.selected_objects:
    if ob.parent is None:
        ob.location += Vector((0, 0, 0.43))
        ob.rotation_euler.z -= 0.29
light((-3.46, 9.91, 1.69), 0.8, 0.21)
light((-3.93, 9.88, 1.45), 3, 0.14, cool, (-3.5, 9.8, 0.93))
light((-2.596, 10.66, 2.332), 3, 0.47, cool, (-3.141, 11.171, 2.08))
light((-5, -7.64, 2.2), 49, 1.6, warm, (-5, -6, 1.2))
light((-5, -8.49, 4.4), 38, 1.8, warm, (-5, -6.85, 3.321))
light((-8.38, 8.039, 2.886), 408, 1.02, (0.582, 0.779, 1), (-3.71, 10.316, 0.93))
light((-4.765, 10.836, 2.521), 8, 0.36, warm, (-3.28, 11.141, 2.039))
light((-3.234, 9.624, 1.426), 2.8, 0.107, warm, (-3.547, 9.827, 0.948))
light((-6.77, 10.156, 2.764), 13, 1.1, (1, 0.751, 0.511), (-6.29, 11.19, 1.94))
clay = os.getenv("CLAY")
if clay:
    m = bpy.data.materials.new("Modelling clay")
    m.use_nodes = True
    m.node_tree.nodes.get("Principled BSDF").inputs["Base Color"].default_value = (
        0.46,
        0.46,
        0.46,
        1,
    )
    sc.view_layers[0].material_override = m
    # Use a single raking key to inspect surface continuity without the local lamps.
    for o in sc.objects:
        if o.type == "LIGHT":
            o.hide_render = True
    bg.inputs[1].default_value = 0.21
    light((-5.91, 8.819, 1.976), 42, 0.51, (1, 0.935, 0.85), (-4.85, 9.37, 1.05))
    light((-3.49, 10.25, 2.554), 46, 0.8, cool, (-4.77, 9.39, 1.11))
    light((-3.92, 10.571, 2.247), 8, 0.24, (1, 0.935, 0.85), (-3.14, 11.17, 2.07))
views = {
    "shelf": ((-5.29, 8.965, 1.914), (-6.251, 11.049, 2.005), 28),
    "detail": ((-5.26, 8.309, 1.616), (-4.758, 9.218, 1.036), 40),
    "garage": ((5.72, -6.22, 2.19), (-0.64, 0, 1.44), 31),
    "office": ((-3.63, 7.058, 1.637), (-4.628, 9.558, 1.467), 22.8),
    "hook": ((-3.863, 10.416, 2.224), (-3.159, 11.146, 2.035), 62),
    "drawer": ((-3.183, 10.176, 1.694), (-3.537, 9.789, 0.954), 44),
    "front": ((-7.39, -14.117, 2.046), (-3.16, -6.676, 2.506), 23),
}
for name in sys.argv[2:] or [key for key in views if key != "garage"]:
    cam.location, target, cam.data.lens = views[name]
    cam.rotation_euler = (
        (Vector(target) - cam.location).to_track_quat("-Z", "Y").to_euler()
    )
    draft = os.getenv("DRAFT")
    if name != "garage":
        sc.render.resolution_x = 960 if draft else 3200
        sc.render.resolution_y = 600 if draft else 2000
        sc.cycles.samples = 5 if draft else (8 if clay else 10)
        sc.cycles.adaptive_threshold = 0.06
        cam.data.dof.use_dof = name in ("drawer", "hook", "office", "detail")
        cam.data.dof.focus_distance = (Vector(target) - cam.location).length
        cam.data.dof.aperture_fstop = {"drawer": 7, "hook": 10, "office": 2.8}.get(
            name, 6
        )
    sc.render.filepath = str(
        (Path("/tmp") if draft else here) / f"{name}{'_clay' if clay else ''}.jpg"
    )
    bpy.ops.render.render(write_still=True)
