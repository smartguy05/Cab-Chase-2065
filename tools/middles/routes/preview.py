"""Inspection cameras. Vehicles and distant towers stay out of the asset exports."""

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
name = {
    "bend": "ramp_MID_XX_L036",
    "closed": "freight_lift",
    "districts": "signs",
    "ramp": "ramp_MID_XX_L036",
    "shaft": "service_spine",
}.get(shot, shot)
bpy.ops.wm.open_mainfile(filepath=str(here / f"{name}.blend"))
sc = bpy.context.scene
sc.render.engine = "CYCLES"
sc.cycles.samples = 3 if draft or clay else 8
sc.cycles.max_bounces = 4
sc.cycles.use_denoising = True
sc.render.resolution_x, sc.render.resolution_y = 3200, 2000
sc.render.resolution_percentage = 25 if draft or clay else 100
if (
    not draft
    and not clay
    and shot in ("districts", "overflow", "drop", "bend", "ramp", "shaft")
):
    sc.render.resolution_percentage = 75
    sc.cycles.samples = 6
sc.render.image_settings.file_format = "JPEG"
sc.render.image_settings.quality = 96
sc.view_settings.look = "AgX - Medium High Contrast"
sc.world = bpy.data.worlds.new("Night shift")
sc.world.use_nodes = True
bg = next(n for n in sc.world.node_tree.nodes if n.type == "BACKGROUND")
bg.inputs[0].default_value = (0.23, 0.42, 0.61, 1)
bg.inputs[1].default_value = 0.68


def light(pos, power, radius=1, color=(1, 0.69, 0.36)):
    bpy.ops.object.light_add(type="POINT", location=pos)
    data = bpy.context.object.data
    data.energy = power
    data.color = color
    data.shadow_soft_size = radius


def cab(loc, angle, model="hackney", slope=0):
    if clay:
        return
    path = here.parents[1] / "vehicles/cabs" / model / f"cab_{model}_body_v01.glb"
    bpy.ops.import_scene.gltf(filepath=str(path))
    for obj in bpy.context.selected_objects:
        if obj.parent is None:
            obj.matrix_world = (
                Matrix.Translation(loc)
                @ Matrix.Rotation(angle, 4, "Z")
                @ Matrix.Rotation(-slope, 4, "Y")
                @ obj.matrix_world
            )


def skyline(y=52, z=-14):
    if clay:
        return
    with bpy.data.libraries.load(str(here.parent / "middles.blend")) as (src, dst):
        dst.objects = [n for n in src.objects if n.startswith(("rise_", "core"))]
    for i in range(8):
        for obj in dst.objects:
            b = obj.copy()
            b.location += Vector((33 * i - 123, y + 10 * sin(i * 1.82), z + 7 * sin(i)))
            sc.collection.objects.link(b)
    bpy.ops.mesh.primitive_cube_add(size=1, location=(0, y + 35, z))
    fog = bpy.context.object
    fog.scale = (354, 125, 280)
    fog.data.materials.append(fogmat("Haze", 0.065, (0.43, 0.63, 0.72)))


if name == "freight_lift":
    pos, target, lens = (-8, -32, 8.36), (0, 1, 5.78), 41
    if shot == "closed":
        shader = (
            bpy.data.materials["Clear"].node_tree.nodes.get("Principled BSDF").inputs
        )
        for key in ["Base Color", "Emission Color"]:
            shader[key].default_value = (1, 0.035, 0.006, 1)
        for ob in sc.objects:
            if ob.name.startswith("Door "):
                ob.location.x = 0
        pos, target, lens = (8, -27, 6.9), (0, 0, 5.72), 38
    else:
        cab((-0.44, 4.37, 0.25), -1.26, "brick")
        for x in (-4.44, 4.44):
            for y in (1.62, 5.2, 9.4):
                light((x, y, 9.47), 747, 1.35)
        light((0, -1, 6), 1392, 3, (0.57, 0.8, 1))
    if not clay:
        for d in [-1, 1]:
            for i in range(3):
                bpy.ops.mesh.primitive_cylinder_add(
                    vertices=12,
                    radius=0.063,
                    depth=20,
                    location=(d * (5.53 + i * 0.344), 0.99, 25.5),
                )
                bpy.context.object.data.materials.append(bpy.data.materials["Iron"])
            for y in [1.09, 10.39]:
                bpy.ops.mesh.primitive_cube_add(size=1, location=(d * 10.68, y, 6))
                bpy.context.object.scale = (0.31, 1.33, 65)
                bpy.context.object.data.materials.append(
                    bpy.data.materials["Galvanised"]
                )
    skyline()

if name == "signs":
    if shot == "districts":
        pos, target, lens = (39.3, -23, 4.26), (39.3, 0, 4.15), 45
        for ob in sc.objects:
            if ob.name.startswith("End "):
                continue
            if ob.name in ("Limit 80", "Limit 110", "Limit 140"):
                ob.location = (
                    37.75
                    + ["Limit 80", "Limit 110", "Limit 140"].index(ob.name) * 1.98,
                    0,
                    0.096,
                )
                ob.scale = (0.64,) * 3
            elif ob.name in ("Flow", "Closed"):
                ob.location = (44.81 if ob.name == "Flow" else 42.96, 0, 0.086)
                ob.scale = (0.56,) * 3
            else:
                ob.hide_render = True
    else:
        pos, target, lens = (-1.44, -27, 1.68), (2.56, 0, 1.36), 40
        for ob in list(sc.objects):
            if ob.name.startswith(
                ("End ", "Edge ", "Divider", "Limit 80", "Limit 140")
            ):
                ob.hide_render = True
            if ob.name == "Flow":
                ob.location = (3, 5, -2.63)
            if ob.name == "Closed":
                ob.location = (-3, 5, -2.19)
        for i in range(-1, 5):
            for x in (-6, 0, 6):
                ob = sc.objects["Divider" if x == 0 else "Edge middles"].copy()
                ob.hide_render = False
                ob.location = (x, i * 25 + 9, -3.27)
                sc.collection.objects.link(ob)
        cab((2.62, -2.18, -1.31), pi / 2)
        light((2, -4, 5), 430)
    skyline()
if name.startswith("ramp_"):
    stations = [
        o for o in sc.objects if o.name.startswith("Rise arrow") and o.location.z > 40
    ]
    for o in stations:
        if o.name not in [
            "Rise arrow.002",
            "Rise arrow.004",
            "Rise arrow.005",
            "Rise arrow.007",
            "Rise arrow.008",
            "Rise arrow.011",
            "Rise arrow.014",
            "Rise arrow.024",
            "Rise arrow.025",
        ]:
            continue
        loc = o.location + Vector((0, 0, 2.97))
        heading = o.rotation_euler.z + pi / 2
        cab(loc, heading, slope=o.rotation_euler.x)
    if shot == "ramp":
        sc.render.resolution_x, sc.render.resolution_y = 2000, 3200
        pos, target, lens = (555, -1220, 840), (97, 60, 420), 51
    else:
        station = sc.objects["Rise arrow.002"]
        rotation = station.matrix_world.to_3x3()
        pos = station.location + rotation @ Vector((-12, -27, 13))
        target = station.location + rotation @ Vector((-3, 7, 2.17))
        lens = 34
        light(station.location + Vector((1, 1, 6)), 702, 2)
    bg.inputs[1].default_value = 0.29
    if not clay and shot == "bend":
        bpy.ops.mesh.primitive_cube_add(size=1, location=(105, 44, -92))
        bpy.context.object.scale = (1400, 1400, 340)
        bpy.context.object.data.materials.append(
            fogmat("Depth", 0.014, (0.047, 0.117, 0.19))
        )
        with bpy.data.libraries.load(str(here.parent / "middles.blend")) as (src, dst):
            dst.objects = [n for n in src.objects if n.startswith(("rise_", "core"))]
        for j in range(10):
            for ob in dst.objects:
                other = ob.copy()
                other.location += Vector(
                    (258 + 9 * sin(j), -25 + 33 * j, 35 + 23 * sin(j))
                )
                sc.collection.objects.link(other)
        bpy.ops.mesh.primitive_cube_add(size=1, location=(298, 151, 59))
        bpy.context.object.scale = (142, 480, 420)
        bpy.context.object.data.materials.append(
            fogmat("Mist", 0.054, (0.27, 0.39, 0.52))
        )
    if shot == "ramp":
        bg.inputs[1].default_value = 0.098
if name in ("service_spine", "overflow", "drop"):
    w = {"service_spine": 12, "overflow": 60, "drop": 160}[name]
    stack = list(sc.objects)
    for j in range(1, 6 if w == 12 else 9):
        for obj in stack:
            other = obj.copy()
            other.location.z -= 35 * j
            sc.collection.objects.link(other)
    if name == "service_spine":
        pos, target, lens = (-3, -3.5, 28), (0.4, 1.5, 12), 23
        cab((0.73, 0.97, 15.52), 0.62, "wasp")
    elif name == "overflow":
        pos, target, lens = (8, 12, 29), (2, 27, 6), 25
        cab((0, 23, 11), 0.25, "hackney")
    else:
        pos, target, lens = (16, 51, 27), (7, 82, -38), 24
        cab((9, 64, 7), 0.35, "brick")
    if not clay:
        for j in range(5):
            light(
                (0, 0, 21 - j * 17.5),
                w * w * (4 if w == 160 else 13),
                w * 0.2,
                (0.53, 0.73, 1),
            )
        if name == "overflow":
            light((0, 25, 15), 1558, 3)
        bpy.ops.mesh.primitive_cube_add(size=1, location=(0, 0, -210 - w * 0.19))
        bpy.context.object.scale = (w + 5, w + 5, 420)
        bpy.context.object.data.materials.append(
            fogmat("Plunge", 1.52 / w, (0.11, 0.21, 0.29))
        )
bpy.ops.object.camera_add(location=pos)
cam = sc.camera = bpy.context.object
cam.data.lens = lens
cam.data.clip_end = 3500
cam.rotation_euler = (Vector(target) - cam.location).to_track_quat("-Z", "Y").to_euler()
bpy.ops.object.light_add(type="SUN")
sun = bpy.context.object
sun.data.energy = 2.76
sun.data.color = (1, 0.703, 0.47)
sun.data.angle = 0.19
sun.rotation_euler = Vector((0.68, 0.75, -0.57)).to_track_quat("-Z", "Y").to_euler()
if clay:
    sc.view_layers[0].material_override = bpy.data.materials.new("Clay")
sc.render.filepath = str(
    (Path("/tmp") if draft or clay else here)
    / ("route_" + shot + ("_clay" if clay else "") + ".jpg")
)
bpy.ops.render.render(write_still=True)
