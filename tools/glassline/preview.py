"""Night-time arrival views for the two Glassline stops."""

import os
import sys
from pathlib import Path

import bpy
from mathutils import Vector

here = Path(__file__).resolve().parent
name = sys.argv[-1]
bpy.ops.wm.open_mainfile(filepath=str(here / (name + ".blend")))
sc = bpy.context.scene
sc.world = bpy.data.worlds.new("Dusk")
sc.world.use_nodes = True
bg = next(n for n in sc.world.node_tree.nodes if n.type == "BACKGROUND")
bg.inputs[0].default_value = (0.054, 0.132, 0.235, 1)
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


draft = os.getenv("DRAFT")
sc.render.resolution_x = 960 if draft else 3200
sc.render.resolution_y = 600 if draft else 2000
sc.cycles.samples = 5 if draft else 16
sc.cycles.adaptive_threshold = 0.065
if name == "posys_door":
    pos, target, lens = (0.19, -6.12, 1.612), (-0.36, -0.49, 1.488), 30
    light((-0.587, -0.587, 2.603), 27, 0.193, (1, 0.524, 0.195))
    light((-1.96, -2.597, 1.413), 54, 2, (1, 0.098, 0.382), (0, 0, 1.641))
    light((2.268, -2.561, 1.86), 92, 2, (0.214, 0.531, 1), (0, 0, 1.341))
    light((1.68, -0.48, 1.771), 24, 0.479)
    light((0, -3.544, 2.82), 48, 2, cool, (0, 0, 1.4))
else:
    pos, target, lens = (-8.2, -21.6, 3.536), (0, 2.6, 1.694), 35
    for x in (-8.56, 8.56):
        light((x, 2.285, 1.946), 224, 1, (1, 0.207, 0.337), (x, 3.41, 4))
        light((x, 0.251, 3.8), 282, 2, cool, (x, 3, 1))
    for x in (-4.45, 0, 4.45):
        light((x, 5.645, 5.816), 525, 3.5, (1, 0.707, 0.397), (x, 5, 1))
        light((x, 9.522, 2.38), 146, 1.567)
    light((0, 6.871, 3.68), 237, 1.76)
    light((-3, -4.571, 4), 717, 6, cool, (0, 4, 1.2))
    with bpy.data.libraries.load(str(here.parent / "middles/middles.blend")) as (
        src,
        dst,
    ):
        dst.objects = [n for n in src.objects if n.startswith(("rise_", "core"))]
    for j in range(9):
        for obj in dst.objects:
            ob = obj.copy()
            ob.location += Vector(((j - 4) * 32, 47 + 18 * (j % 3), -7 - j % 4))
            sc.collection.objects.link(ob)
cam.location = pos
cam.data.lens = lens
cam.rotation_euler = (Vector(target) - cam.location).to_track_quat("-Z", "Y").to_euler()
sc.render.filepath = str((Path("/tmp") if draft else here) / (name + ".jpg"))
bpy.ops.render.render(write_still=True)
