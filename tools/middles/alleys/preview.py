"""Inspection cameras. Vehicles and distant towers stay out of the asset exports."""

import os
import sys
from math import atan2, pi, sin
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
    "roof": "clutter",
    "vic": "booth",
    "dreams": "booth",
    "sprayer": "booth",
    "annex": "booth",
    "workbench": "clutter",
    "bikes": "clutter",
    "garden": "clutter",
    "throat": "big_pipe",
    "inside": "soup",
    "towers": "soup",
    "chute": "rim",
    "closed": "press",
    "shut": "loading",
    "corner": "rope",
}.get(shot, shot)
bpy.ops.wm.open_mainfile(filepath=str(here / f"{name}.blend"))
sc = bpy.context.scene
sc.render.engine = "CYCLES"
sc.cycles.samples = 3 if draft or clay else 8
sc.cycles.max_bounces = 4
sc.cycles.use_denoising = True
sc.render.resolution_x, sc.render.resolution_y = 3200, 2000
sc.render.resolution_percentage = 25 if draft or clay else 100
if not (draft or clay) and shot in (
    "boiler",
    "dead_letter",
    "roof",
    "clutter",
    "dreams",
    "sprayer",
    "garden",
    "workbench",
    "bikes",
    "annex",
    "towers",
    "throat",
    "shareholder",
    "carriage",
    "signal_deck",
    "cradle",
    "grille",
    "window",
    "letter_o",
    "canopy",
    "gantry",
    "burst",
    "ticker",
    "laundry_shelf",
    "kettle",
    "stairs",
    "shut",
    "fins",
    "signal",
    "velvet",
    "deposit",
    "strainer",
    "rope",
    "vault",
    "drum",
    "halo",
    "sump",
    "glassline",
    "shade",
    "broom",
    "slot",
    "maze",
    "smiles",
    "fish",
    "market",
):
    sc.render.resolution_percentage = 75
    sc.cycles.samples = 5
if not (draft or clay) and shot in (
    "soup",
    "inside",
    "gantry",
    "letter_o",
    "cradle",
    "burst",
    "grille",
    "signal_deck",
    "canopy",
    "laundry_shelf",
    "carriage",
    "shareholder",
):
    sc.render.resolution_percentage = (
        75 if shot in ("soup", "inside", "gantry", "burst", "letter_o") else 60
    )
    sc.cycles.samples = 5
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


original = list(sc.objects)


def add(stem, xyz):
    if stem == name:
        objects = [o.copy() for o in original]
        for o in objects:
            o.location += Vector(xyz)
            sc.collection.objects.link(o)
        return objects
    with bpy.data.libraries.load(str(here / f"{stem}.blend")) as (src, dst):
        dst.objects = src.objects
    for o in dst.objects:
        o.location += Vector(xyz)
        sc.collection.objects.link(o)
    return dst.objects


if shot in ("chute", "closed"):
    if shot == "closed":
        for ob in sc.objects:
            if ob.name.startswith("Jaw"):
                ob.location.x = 0
        pos, target, lens = (3.42, -10, 1.74), (0, 0, 0), 30
        light((-2, -3, 2), 515)
    else:
        pos, target, lens = (-2.8, -16.4, 2.5), (0, 1, 0), 42
        add("press", (0, 11, 0))
        cab((0, 3.85, -0.98), pi / 2)
        light((0, 0.5, 1.88), 340)
    for y in [1, 12, 22]:
        add("duct", (0, y, 0))
        light((0, y + 5, 1.45), 155, 1, (0.41, 0.78, 1))
    skyline()
elif shot in ("cat", "slot"):
    pos, target, lens = (-1.37, -14.2, 1.03), (0, 0, 0.62), 39
    cab((0, -0.86, -0.8), pi / 2, "wasp")
    light((0, -2.67, 2.21), 169)
    light((0.2, 3, 1.7), 228, 1, (0.21, 0.84, 1))
    skyline(33)
elif shot in ("fish", "boiler"):
    for ob in sc.objects:
        ob.location.x -= 4.7
    copy = []
    for src in list(sc.objects):
        ob = src.copy()
        ob.data = src.data.copy()
        ob.location.x += 9.4
        sc.collection.objects.link(ob)
        copy.append(ob)
    for ob in copy:
        if ob.name.startswith("Signal"):
            for i, m in enumerate(ob.data.materials):
                if m.name.startswith(("Ice blue", "Go")):
                    m = m.copy()
                    ob.data.materials[i] = m
                    inputs = m.node_tree.nodes.get("Principled BSDF").inputs
                    for k in ["Base Color", "Emission Color"]:
                        inputs[k].default_value = (
                            (0.94, 0.98, 1, 1)
                            if shot == "fish"
                            else (1, 0.012, 0.006, 1)
                        )
    add("shutter", (4.7, 4, 0))
    pos, target, lens = (2.8, -24, 1.38), (0, 0, 0.66), 37
    cab((-4.5, -4.5, -1.47), 1.43)
    light(
        (-4.7, -1, 3.04), 542, 1, (0.09, 0.47, 1) if shot == "fish" else (0.13, 1, 0.31)
    )
    light((4.7, -1, 3.04), 496, 1, (0.94, 1, 1) if shot == "fish" else (1, 0.09, 0.04))
    light((4.7, 3, 1.17), 519)
    skyline()
elif shot in ("market", "washing"):
    for j in range(-1, 4):
        add("balcony", (0, j * 6, 0))
        light((0, 6 * j + 2, 3.24), 470, 2)
        light((0, 6 * j + 3, -2.8), 245, 2, (0.22, 0.53, 1))
    for j in [1, 2, 3]:
        add(name, (0, j * 6, 0.45 * sin(j * 3.8)))
    if shot == "washing":
        pos, target, lens = (-1.86, -5.6, -0.64), (0.23, 1, -0.96), 30
        cab((0.61, 4.09, -2.44), pi / 2, "wasp")
        for z in [3.17, -3.23]:
            add("washing", (0, 2.42, z))
    else:
        pos, target, lens = (-1.03, -4.66, -1.37), (0.08, 2, 0.19), 23
        for j in range(4):
            add("festoon", (0, 6 * j + 1.3, 2.53))
            light((0, 6 * j + 1.3, 1.714), 230, 1, (1, 0.31, 0.085))
        cab((0.24, 4.25, -1.61), pi / 2)
    skyline()
elif shot == "maze":
    pos, target, lens = (3.4, -9.6, 3.2), (0, 0, 2.39), 43
    skyline()
    bpy.ops.mesh.primitive_cube_add(size=1, location=(0, 0, -0.15))
    bpy.context.object.scale = (5, 5, 0.3)
    bpy.context.object.data.materials.append(bpy.data.materials["foundry"])
    light((-2, -1, 4), 520)
elif shot == "smiles":
    pos, target, lens = (57, -205, 9), (0, 0, 0), 42
    skyline(119, -30)
elif name in ("stairs", "signal", "fins"):
    for j in [-1, -2, -3, -4]:
        add(name, (0, 0, j * 17.5))
    pos, target, lens = (1.91, -4.51, 15.8), (-0.33, 0.35, 4.6), 19
    cab((-0.39, 0.1, 6.1), pi / 2)
    for j in range(8):
        light(
            (0.4, 1.26, 13 - j * 7),
            524,
            1.7,
            (0.43, 0.71, 1) if j % 2 else (1, 0.57, 0.23),
        )
    bg.inputs[1].default_value = 0.23
elif name in ("loading", "deposit", "velvet", "strainer"):
    shut = shot in ("shut", "deposit", "strainer")
    if shut:
        for ob in sc.objects:
            if ob.name.startswith(("Slide", "Vertical")):
                ob.location = Vector((0, 0, 0))
        inputs = (
            bpy.data.materials["Clear"].node_tree.nodes.get("Principled BSDF").inputs
        )
        for key in ["Base Color", "Emission Color"]:
            inputs[key].default_value = (1, 0.018, 0.001, 1)
    else:
        cab((0, -1.38, -1.08), pi / 2, "brick")
    pos, target, lens = (4.3, -22, 2.87), (0, 0, 0.04), 35
    if shot == "shut":
        pos, target, lens = (-3.04, -12, 0.65), (0, -0.6, 0.42), 35
    light((-2, -4, 3), 344)
    for d in [-1, 1]:
        bpy.ops.mesh.primitive_cube_add(
            size=1, location=((8.7 if name != "strainer" else 9.2) * d, 1, 0)
        )
        bpy.context.object.scale = (10, 3, 10.1)
        bpy.context.object.data.materials.append(bpy.data.materials["Iron"])
        bpy.ops.mesh.primitive_cube_add(size=1, location=(0, 1, 10.02 * d))
        bpy.context.object.scale = (45, 3, 9.97)
        bpy.context.object.data.materials.append(bpy.data.materials["Iron"])
    if not shut:
        skyline()
elif name in ("rope", "drum", "vault"):
    if shot == "corner":
        pos, target, lens = (112, 54, -44), (137, 81, -53), 29
        cab((125, 70, -52.04), 0.48)
        light((126, 72, -45), 1927, 3)
    else:
        pos, target, lens = (181, -226, 292), (181, 39, -47), 32
        bg.inputs[0].default_value = (0.055, 0.081, 0.109, 1)
    if shot == "corner":
        bg.inputs[0].default_value = (0.23, 0.38, 0.46, 1)
elif name in ("kettle", "broom", "shade", "sump", "halo", "glassline"):
    pos, target, lens = (-2.12, -15.28, 1.71), (2.81, 3.94, 0.25), 23
    for y in [-20, 20, 40, 60]:
        add(name, (0, y, 0))
    cab((2.11, -1.9, -1.12), 1.48)
    skyline(117, -12)
    if name in ("shade", "sump"):
        bg.inputs[1].default_value = 0.24
    for y in range(0, 55, 18):
        light(
            (5.4, y, 4.1),
            1320,
            3,
            (0.24, 1, 0.46) if name == "shade" else (1, 0.54, 0.23),
        )
        light((-6, y, 2), 973, 2, (0.38, 0.71, 1))
    if name == "kettle" and not clay:
        steam = fogmat("Steam", 0.28, (0.83, 0.91, 0.93), True)
        for y in [-5, 5, 15]:
            bpy.ops.mesh.primitive_uv_sphere_add(
                segments=12, ring_count=8, location=(9.13, y, 3.91)
            )
            puff = bpy.context.object
            puff.scale = (1.32, 1.08, 3.92)
            puff.rotation_euler.y = -0.41
            puff.data.materials.append(steam)
elif name in ("big_pipe", "dead_letter"):
    a = Vector((120, -50, -87.5) if name == "big_pipe" else (-100, 60, -14))
    right = Vector((a.y, -a.x, 0)).normalized()

    def frame(t, x, z):
        return a * t + right * x + Vector((0, 0, z))

    angle = atan2(a.y, a.x)
    slope = atan2(a.z, a.xy.length)
    if shot == "throat":
        pos, target, lens = frame(-0.146, -4, -10.2), frame(0.009, 0, 0.42), 25
        bg.inputs[0].default_value = (0.032, 0.068, 0.087, 1)
    else:
        pos, target, lens = frame(0.097, -3.4, 2.11), frame(0.246, 0.18, -0.77), 26
    cab(
        frame(0.171 if shot != "throat" else 0.042, 0.28, -1.36),
        angle,
        "hackney",
        slope,
    )
    for i in range(13):
        light(
            frame(0.039 + i * 0.077, 1.22, 2.91),
            982,
            2,
            (0.36, 1, 0.66) if i % 2 else (1, 0.59, 0.21),
        )
    light(frame(0.128, -3, 1), 372)
elif name in ("soup", "shareholder", "carriage"):
    if shot == "towers":
        add("shareholder", (-34, 0, 0))
        add("carriage", (34, 0, 0))
        pos, target, lens = (24, -115, 30), (0, 7, 20), 39
        skyline(76)
    elif shot == "inside":
        pos, target, lens = (-8.69, 1.81, 14.08), (2.04, 14.55, 11.67), 23
        for j, model in [(-10, "comet"), (-2, "brick"), (6, "hackney"), (10, "wasp")]:
            cab((j, 15.44, 10.16), -pi / 2, model)
        for i in range(5):
            for x in [-8, 0, 8]:
                light((x, 12, 4 + i * 5), 689, 1.7, (1, 0.676, 0.37))
            light((0, 4, 4 + i * 5), 1420, 3, (0.44, 0.68, 1))
    else:
        pos, target, lens = (38, -67, 25), (0, 6, 19.86), 32
        cab((0.51, -3, 0.82), pi / 2)
        light((0, 5, 3), 945)
        skyline(76)
elif name in ("gantry", "signal_deck", "canopy", "cradle", "letter_o", "laundry_shelf"):
    pos, target, lens = (7.71, -19.2, 6.3), (0, 2.11, 1.65), 37
    if name == "letter_o":
        pos, target, lens = (-6, -24, 4.3), (0, 1, 1.94), 37
    if name == "cradle":
        pos, target, lens = (-8.1, -16.2, 6.45), (0, 2.38, 0.93), 37
    cab((0, 2.83, 0.16), 0, "longboat" if name == "letter_o" else "hackney")
    light((-1, 1.6, 3.41), 181)
    skyline()
elif name in ("burst", "grille"):
    pos, target, lens = (8.4, -17.1, 6.81), (0, 0, -0.427), 35
    if shot == "grille":
        pos, target, lens = (-5.23, -10.81, 8.77), (0, 0, -1.38), 32
    if shot == "burst":
        cab((0.32, 0.12, 1.36), 0.17, "comet")
        if not clay:
            mist = fogmat("Flash steam", 0.72, (0.87, 0.934, 1), True)
            for j in range(5):
                bpy.ops.mesh.primitive_uv_sphere_add(
                    segments=16,
                    ring_count=9,
                    location=(-0.11 * j * j, 0.36 * j, 0.73 + 1.01 * j),
                )
                ob = bpy.context.object
                ob.scale = (1.39 + j * 0.357, 1.35 + 0.228 * j, 1.67 + j * 0.27)
                ob.rotation_euler.y = -0.13 * j
                ob.data.materials.append(mist)
        light((1.27, 1.55, 1.2), 762, 1, (0.37, 0.74, 1))
    light((-2, -2, 2.5), 218)
    skyline()
elif name == "shop_signs":
    for i, o in enumerate(sorted(original, key=lambda ob: -ob.location.z)):
        o.location = ((i % 3 - 1) * 11.2 if i < 12 else 0, 0, 5.24 - (i // 3) * 2.62)
    pos, target, lens = (0, -34.8, 0.05), (0, 0, 0), 35
    bg.inputs[0].default_value = (0.036, 0.054, 0.066, 1)
    light((0, -6, 3), 1155, 4)
elif name == "booth":
    key = {"dreams": "shade_01", "annex": "glassline_03"}.get(shot, "middles_01")
    for o in add("shop_signs", (0, 0, 0)):
        if o.name == "respray_booth_" + key:
            o.location = Vector((0, -0.863, 7.68))
        else:
            o.hide_render = True
    pos, target, lens = (9, -26, 9.84), (0, 1.38, 3.79), 35
    if shot == "sprayer":
        pos, target, lens = (-1.97, 0.33, 2.25), (2.06, 5, 2.197), 23
    if shot == "dreams":
        pos, target, lens = (-6.16, -22, 6.35), (0, 1.18, 3.77), 34
        bg.inputs[1].default_value = 0.218
        for d in [-1, 1]:
            light((d * 4.85, -2.22, 4.91), 489, 1.61, (0.22, 1, 0.21))
    cab((0, 5.54, 0.255), -pi / 2, "brick" if shot == "dreams" else "hackney")
    for y in [1.17, 5.6, 9.91]:
        light((0, y, 5.15), 725, 2, (0.77, 0.9, 1))
    for d in [-1, 1]:
        light((d * 2.53, 4.93, 1.2), 149, 0.75, (0.26, 0.84, 1))
    if shot != "sprayer":
        skyline()
elif name == "clutter":
    views = {
        "workbench": [
            ("Tool chest", -0.41, 0.31, 0, 0.14),
            ("Paint pail", -0.59, 0.29, 0.932, 0),
            ("Air compressor", 0.46, -0.293, 0, -0.12),
            ("Tripod lamp", 0.62, 0.621, 0, -0.356),
            ("Safety cone", -1.119, -0.22, 0, 0.2),
            ("Shop stool", -1.33, 0.55, 0, 0),
        ],
        "bikes": [
            ("Delivery bicycle", 0.39, -0.19, 0, -0.165),
            ("Road bicycle", -0.242, 0.822, 0, 0.12),
            ("Melon crate", -1.08, -0.50, 0, 0.14),
            ("Dustbin", 1.29, 0.643, 0, 0),
        ],
        "garden": [
            ("Marigolds", -0.47, 0.516, 0.537, 0),
            ("Slat crate", -0.47, 0.516, 0, 0),
            ("Fern", 0.23, 0.61, 0, 0),
            ("Bottle crate", -0.687, -0.426, 0, 0.233),
            ("Cafe chair", 0.974, 0.103, 0, -0.41),
            ("Shop stool", 0.211, -0.477, 0, 0.15),
        ],
        "roof": [
            ("Twin extractor", -1.03, -0.252, 0, 0.19),
            ("Wall louvre", -1.67, 1.46, 0, 0.197),
            ("Wheeled skip", 1.19, 0.071, 0, -0.23),
            ("Receiver dish", 0.149, 1.39, 0, -0.04),
            ("Television aerial", 1.63, 1.411, 0, 0),
        ],
    }
    if shot in views:
        for ob in original:
            ob.hide_render = True
        for key, x, y, z, r in views[shot]:
            ob = sc.objects[key]
            ob.hide_render = False
            ob.location = Vector((x, y, z))
            ob.rotation_euler.z = r
        pos, target, lens = (2.286, -5.283, 2.618), (0, 0, 0.685), 56
        if shot == "bikes":
            pos, target, lens = (1.32, -5.61, 2.159), (0, 0, 0.494), 54
        if shot == "garden":
            pos, target, lens = (2.182, -4.029, 2.82), (0, 0, 0.538), 58
        if shot == "roof":
            pos, target, lens = (-2.26, -6.25, 4.08), (0, 0.49, 0.815), 49
    else:
        pos, target, lens = (1.49, -9.41, 11.66), (0, 3.1, 0.25), 33
    bpy.ops.mesh.primitive_cube_add(size=1, location=(0, 0, -0.11))
    stage = bpy.context.object
    stage.scale = (112, 112, 0.22)
    stage.data.materials.append(bpy.data.materials["Iron"])
    light((-2.19, 1.79, 4.48), 368, 2, (0.38, 0.8, 1))
    light((-2, -2, 1.62), 147, 2)
    light((3.11, -1.76, 3.47), 244, 2.9)
    if shot == "clutter":
        light((1.14, 3.74, 6), 1710, 4)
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
    / ("alley_" + shot + ("_clay" if clay else "") + ".jpg")
)
bpy.ops.render.render(write_still=True)
