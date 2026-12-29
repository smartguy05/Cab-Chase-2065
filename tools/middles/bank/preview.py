"""Arrival, bell detail and departure in clear late-afternoon light."""

import os
import sys
from pathlib import Path

import bpy
from mathutils import Vector

here = Path(__file__).resolve().parent
draft = os.getenv("DRAFT")
views = {
    "shut": ((-7.24, -16.92, 3.314), (-0.564, 3.55, 2.946), 40),
    "ringing": ((0.201, 0.544, 2.123), (1.789, 3.641, 2.765), 39),
    "open": ((3.464, -6.615, 2.128), (0.222, 4.002, 2.214), 36),
}


def light(pos, power, r, color=(1, 0.49, 0.199), direction=None):
    d = bpy.data.lights.new("Fixture", "SUN" if direction else "POINT")
    d.energy = power
    d.color = color
    ob = bpy.data.objects.new("Practical", d)
    sc.collection.objects.link(ob)
    ob.location = pos
    if direction:
        ob.rotation_euler = Vector(direction).to_track_quat("-Z", "Y").to_euler()
        d.angle = r
    else:
        d.shadow_soft_size = r


for state in sys.argv[2:] or views:
    bpy.ops.wm.open_mainfile(filepath=str(here / (state + ".blend")))
    sc = bpy.context.scene
    sc.world = bpy.data.worlds.new("Clear skies")
    sc.world.use_nodes = True
    bg = next(n for n in sc.world.node_tree.nodes if n.type == "BACKGROUND")
    bg.inputs[0].default_value = (0.269, 0.412, 0.592, 1)
    bg.inputs[1].default_value = 0.75
    sc.render.engine = "CYCLES"
    sc.cycles.samples = 5 if draft else 11
    sc.cycles.use_denoising = True
    sc.cycles.max_bounces = 5
    sc.cycles.adaptive_threshold = 0.053
    sc.render.resolution_x = 1024 if draft else 3200
    sc.render.resolution_y = 640 if draft else 2000
    sc.render.image_settings.file_format = "JPEG"
    sc.render.image_settings.quality = 96
    sc.view_settings.look = "AgX - Medium High Contrast"
    pos, target, lens = views[state]
    cam = bpy.data.objects.new("Pickup", bpy.data.cameras.new("Pickup"))
    sc.collection.objects.link(cam)
    sc.camera = cam
    cam.location = pos
    cam.rotation_euler = (
        (Vector(target) - cam.location).to_track_quat("-Z", "Y").to_euler()
    )
    cam.data.lens = lens
    cam.data.dof.use_dof = state == "ringing"
    cam.data.dof.focus_distance = (Vector(target) - cam.location).length
    cam.data.dof.aperture_fstop = 4
    light((0, 0, 0), 3.15, 0.083, (1, 0.692, 0.432), (0.68, 0.838, -0.486))
    for s in (-1, 1):
        light((s * 2.515, 2.887, 2.972), 41, 0.384)
        if state != "shut":
            light((s * 1.896, 3.447, 3.542), 66, 0.297, (1, 0.011, 0.003))
    for x in (-2.44, 0, 2.44):
        light((x, 6.273, 3.143), 193, 0.72)
    with bpy.data.libraries.load(str(here.parent / "middles.blend")) as (src, dst):
        dst.objects = [n for n in src.objects if n.startswith(("core", "rise_"))]
    for j in range(6):
        for obj in dst.objects:
            ob = obj.copy()
            ob.location += Vector(((j - 2.5) * 33, 51 + 11 * (j % 2), -10 - j))
            sc.collection.objects.link(ob)
    sc.render.filepath = str(
        (Path("/tmp") if draft else here) / ("bank_" + state + ".jpg")
    )
    bpy.ops.render.render(write_still=True)
