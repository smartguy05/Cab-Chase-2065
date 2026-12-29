"""Isolated review of the tower and its assembled boarding corner."""

from pathlib import Path

import bpy
from mathutils import Vector

here = Path(__file__).resolve().parent
bpy.ops.wm.open_mainfile(filepath=str(here / "middles.blend"))
sc = bpy.context.scene
sc.world = bpy.data.worlds.new("Cloud")
sc.world.use_nodes = True
bg = next(n for n in sc.world.node_tree.nodes if n.type == "BACKGROUND")
bg.inputs[0].default_value = (0.376, 0.525, 0.59, 1)
bg.inputs[1].default_value = 0.77
lamp = bpy.data.lights.new("Key", "SUN")
lamp.energy = 3
lamp.angle = 0.22
sun = bpy.data.objects.new("Key", lamp)
sc.collection.objects.link(sun)
sun.rotation_euler = Vector((-0.41, 0.612, -0.663)).to_track_quat("-Z", "Y").to_euler()
cam = bpy.data.objects.new("Review", bpy.data.cameras.new("Review"))
sc.collection.objects.link(cam)
sc.camera = cam
cam.data.type = "ORTHO"
sc.render.engine = "CYCLES"
sc.cycles.samples = 6
sc.cycles.use_denoising = True
sc.render.image_settings.file_format = "JPEG"
sc.render.image_settings.quality = 96
sc.view_settings.look = "AgX - Medium High Contrast"
for name, centre, offset, w, h, scale in [
    ("tower", (-12, 12, -13), (172, -258, 89), 550, 2400, 308),
    ("corner", (-7, 0, 2), (17, -36, 16), 1600, 1050, 31),
]:
    cam.location = Vector(centre) + Vector(offset)
    cam.rotation_euler = (-Vector(offset)).to_track_quat("-Z", "Y").to_euler()
    cam.data.ortho_scale = scale
    sc.render.resolution_x = w
    sc.render.resolution_y = h
    sc.render.filepath = str(here / f"{name}.jpg")
    bpy.ops.render.render(write_still=True)
