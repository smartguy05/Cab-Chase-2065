"""Tangle Market assembly and counter studies."""

import os
import sys
from pathlib import Path

import bpy
from mathutils import Vector

here = Path(__file__).resolve().parent
draft = os.getenv("DRAFT")
views = {
    "gate": ((-2.23, -24.86, 3.05), (0, 1.7, 4.141), 33),
    "watch": ((1.63, -3.76, 1.962), (-0.11, 0.01, 1.42), 49),
    "lane": ((-1.52, 2.54, 1.58), (0.94, 13.82, 1.618), 19),
    **{
        name: ((-0.83, -11.91, 2.282), (0, 0.23, 1.504), 33)
        for name in ["front", "light", "landing", "salvage"]
    },
}
pairs = [
    ("SECOND HAND", "MELON CLUB"),
    ("NIGHT LIGHT", "SEVEN SPICES"),
    ("BLUE FIN", "KILN NINE"),
    ("STEM & LEAF", "SHORT WAVE"),
]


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
    bpy.ops.wm.open_mainfile(filepath=str(here / "market.blend"))
    sc = bpy.context.scene
    sc.world = bpy.data.worlds.new("Clear skies")
    sc.world.use_nodes = True
    bg = next(n for n in sc.world.node_tree.nodes if n.type == "BACKGROUND")
    bg.inputs[0].default_value = (0.269, 0.412, 0.592, 1)
    bg.inputs[1].default_value = 0.84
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
    cam.data.dof.use_dof = state == "watch"
    cam.data.dof.focus_distance = (Vector(target) - cam.location).length
    cam.data.dof.aperture_fstop = 4
    light((0, 0, 0), 2.58, 0.145, (1, 0.692, 0.432), (0.61, 0.84, -0.42))
    for ob in list(sc.objects):
        if ob.type != "MESH":
            continue
        if state not in ("gate", "lane"):
            names = (
                ["SECOND HAND"]
                if state == "watch"
                else pairs[["front", "light", "landing", "salvage"].index(state)]
            )
            if ob.name.partition(" ")[2] not in names:
                ob.hide_render = True
                continue
            idx = names.index(ob.name.partition(" ")[2])
            ob.location = (
                0 if state == "watch" else (idx - 0.5) * 5.68,
                idx * 0.63,
                idx * 0.29,
            )
            ob.rotation_euler.z = 0.126 - 0.31 * idx
        if ob.name.startswith("Deck"):
            light(ob.location + Vector((0, 0.31, 2.22)), 84, 0.61, (1, 0.64, 0.37))
        if ob.name.startswith("North"):
            for x in (-6, 0, 6):
                light((x, -1, 6), 146, 0.81)
    if state in ("gate", "lane"):
        for ob in list(sc.objects):
            if ob.type == "MESH" and not ob.name.startswith("North"):
                for dy, dz in [
                    (0, -12.72),
                    (0, 12.72),
                    (26, 0),
                    (26, -12.72),
                    (26, 12.72),
                ]:
                    copy = ob.copy()
                    copy.location += Vector((0, dy, dz))
                    sc.collection.objects.link(copy)
    with bpy.data.libraries.load(str(here.parent / "middles.blend")) as (src, dst):
        dst.objects = [n for n in src.objects if n.startswith(("core", "rise_"))]
    for j in range(6):
        for obj in dst.objects:
            ob = obj.copy()
            ob.location += Vector(((j - 2.5) * 33, 75 + 11 * (j % 2), -35 - j))
            sc.collection.objects.link(ob)
    sc.render.filepath = str(
        (Path("/tmp") if draft else here) / ("market_" + state + ".jpg")
    )
    bpy.ops.render.render(write_still=True)
