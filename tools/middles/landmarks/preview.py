"""Landmark inspection views in a shared Noodle Heights street setting."""

import os
import sys
from math import sin
from pathlib import Path

import bpy
from mathutils import Matrix, Vector

here = Path(__file__).resolve().parent
sys.path.insert(0, str(here))
from mist import fogmat

name = sys.argv[-1]
cross = name in ("star", "stopped_clock", "line_9_memorial")
tangle = name in ("big_scale", "lantern_net", "tuna")
bpy.ops.wm.open_mainfile(filepath=str(here / f"{name}.blend"))
sc = bpy.context.scene
sc.world = bpy.data.worlds.new("Evening")
sc.world.use_nodes = True
bg = next(n for n in sc.world.node_tree.nodes if n.type == "BACKGROUND")
bg.inputs[0].default_value = (0.241, 0.464, 0.573, 1)
bg.inputs[1].default_value = 0.55
sc.render.engine = "CYCLES"
sc.cycles.samples = 10
sc.cycles.max_bounces = 4
sc.cycles.use_denoising = True
sc.render.resolution_x = 1560
sc.render.resolution_y = 960
sc.render.image_settings.file_format = "JPEG"
sc.render.image_settings.quality = 96
sc.view_settings.look = "AgX - Medium High Contrast"
cam = bpy.data.objects.new("Inspection", bpy.data.cameras.new("Inspection"))
sc.collection.objects.link(cam)
sc.camera = cam
pos, target, lens = {
    "stopped_clock": ((-11, -37, 10), (0, 0, 10.45), 34),
    "line_9_memorial": ((6, -32, 6), (0, 0, 2.45), 35),
    "star": ((9, -82, 62), (0, 0, 8), 37),
    "ladle": ((-11, -65, 36), (0, 0, 19.4), 32),
    "last_call": ((6.8, -21, 6.4), (0, 0, 2.1), 47),
    "stacks": ((39, -105, 35), (5, 0, 13), 34),
    "big_scale": ((-13, -53, 17.5), (0, 0, 10.45), 42),
    "lantern_net": ((-30, -48, -16), (4, 0, -9), 26),
    "tuna": ((-8, -29, 1), (0, 0, -1.4), 40),
}[name]
shot = name
if name == "line_9_memorial" and os.getenv("DETAIL"):
    shot = "votive"
    pos, target, lens = (5.96, -8.24, 2.7), (2.43, -0.7, 2.66), 40
if name == "big_scale" and os.getenv("DIAL"):
    shot = "scale_dial"
    pos, target, lens = (-4.2, -13.6, 18.4), (0, 0, 16.9), 41
cam.location = pos
cam.data.lens = lens
cam.rotation_euler = (Vector(target) - cam.location).to_track_quat("-Z", "Y").to_euler()


def light(pos, energy, r, color):
    data = bpy.data.lights.new("Reflected light", "POINT")
    data.energy = energy
    data.color = color
    data.shadow_soft_size = r
    ob = bpy.data.objects.new("Practical", data)
    sc.collection.objects.link(ob)
    ob.location = pos


sun = bpy.data.lights.new("Last light", "SUN")
sun.energy = 2.26
sun.color = (1, 0.632, 0.359)
sun.angle = 0.15
ob = bpy.data.objects.new("Sun", sun)
sc.collection.objects.link(ob)
ob.rotation_euler = Vector((0.716, 0.641, -0.376)).to_track_quat("-Z", "Y").to_euler()

if name == "big_scale":
    sun.energy = 3.0
    bg.inputs[1].default_value = 0.69
    light((3, -5, 19), 520, 3, (1, 0.76, 0.46))
    light((-4, 3, 15), 3500, 3, (0.37, 0.78, 1))
    light((13, -4, 14), 1850, 2, (1, 0.67, 0.35))
    light((-12, -6, 9), 1200, 2, (1, 0.68, 0.48))
if (tangle or cross) and os.getenv("CLAY"):
    sc.view_layers[0].material_override = bpy.data.materials.new("Clay")
    sc.render.resolution_x, sc.render.resolution_y = 960, 600
    sc.cycles.samples = 4
    sc.render.filepath = f"/tmp/{name}_clay.jpg"
    bpy.ops.render.render(write_still=True)
    sys.exit(0)

# Put the two roof signs on tile roofs. The manifold carries its own platform.
if name in ("big_scale", "ladle", "last_call"):
    w = 24 if name == "last_call" else 40
    bpy.ops.mesh.primitive_cube_add(size=1, location=(0, 5, -2.507))
    deck = bpy.context.object
    deck.scale = (w, 21, 5)
    floor = bpy.data.materials.new("Roof")
    floor.use_nodes = True
    tree = floor.node_tree
    tiles = tree.nodes.new("ShaderNodeTexBrick")
    tiles.inputs["Color1"].default_value = (0.071, 0.115, 0.091, 1)
    tiles.inputs["Color2"].default_value = (0.093, 0.061, 0.047, 1)
    tiles.inputs["Mortar Size"].default_value = 0.004
    tiles.inputs["Scale"].default_value = 0.62
    tilepos = tree.nodes.new("ShaderNodeTexCoord")
    tilepos.object = cam
    tree.links.new(tilepos.outputs["Object"], tiles.inputs["Vector"])
    shader = tree.nodes.get("Principled BSDF")
    shader.inputs["Roughness"].default_value = 0.43
    tree.links.new(tiles.outputs["Color"], shader.inputs["Base Color"])
    deck.data.materials.append(floor)
    if name == "last_call":
        for x in (-4, -1, 3.2):
            light((x, -1.27, 1.874), 97, 0.74, (1, 0.064, 0.017))
    elif name == "ladle":
        for xyz in [(-9, -1, 3), (-6, -1, 13), (3, -1, 20), (12, -1, 32)]:
            light(xyz, 631, 2.45, (1, 0.19, 0.037))


if name == "big_scale":
    # Preview gantry, lighting and a fascia for the market tier.
    def girder(x, y, z, w, d, h, material):
        bpy.ops.mesh.primitive_cube_add(size=1, location=(x, y, z))
        part = bpy.context.object
        part.scale = (w, d, h)
        part.data.materials.append(bpy.data.materials[material])

    girder(0, 12, 8, 32, 3.6, 0.29, "Iron")
    for x in (-15, 15):
        girder(x, 12, 4, 0.45, 1.6, 8, "foundry")
    for x in range(-14, 15, 4):
        girder(x, 10.16, 8, 3.4, 0.12, 0.091, "Apartment")
        girder(x, 12, 18, 0.077, 0.077, 20, "Iron")
    for z in (-0.14, -1.2):
        girder(0, -5.52, z, 40, 0.29, 0.21, "Iron")
    for x in range(-19, 20, 2):
        girder(x, -5.6, -0.66, 1.93, 0.17, 0.83, "foundry")
        girder(x, -5.73, -0.62, 1.64, 0.16, 0.32, "Iron")
        girder(x, -5.84, -0.62, 1.34, 0.1, 0.105, "Apartment")
    for side in (-1, 1):
        girder(side * 19.93, 5, -0.44, 0.3, 21, 0.84, "Iron")
        for y in range(-5, 16, 2):
            girder(side * 20.12, y, -0.45, 0.1, 1.6, 0.08, "Apartment")

# A small amount of fog separates the background blocks from the hardware.
bpy.ops.mesh.primitive_cube_add(size=1, location=(0, 66, 8))
fog = bpy.context.object
fog.scale = (365, 121, 272)
fog.data.materials.append(
    fogmat("Smog", 0.071 if name == "big_scale" else 0.038, (0.454, 0.671, 0.693))
)
if name == "stacks":
    for vent in [o for o in sc.objects if o.name.startswith("Steam outlet")]:
        light(vent.location + Vector((0, 0, 0.548)), 238, 1.651, (1, 0.343, 0.064))
        light(vent.location + Vector((0, -3, -13)), 375, 1.42, (1, 0.316, 0.058))
with bpy.data.libraries.load(str(here.parent / "middles.blend")) as (src, dst):
    dst.objects = [n for n in src.objects if n.startswith(("rise_", "core"))]
for i in range(10):
    for obj in dst.objects:
        b = obj.copy()
        b.location += Vector((i * 33 - 160, 44 + 19 * sin(6 + i * 2.165), 12 * sin(i)))
        if name == "star":
            b.location.y += 37
            b.location.z -= 87
        sc.collection.objects.link(b)
        if obj.name.startswith("rise_") and abs(obj.location.z - 10.5) < 0.01:
            extra = b.copy()
            extra.location.z -= 28
            sc.collection.objects.link(extra)
if tangle or cross:
    sc.render.resolution_x, sc.render.resolution_y = (3200, 2000)
    if os.getenv("DRAFT"):
        sc.render.resolution_percentage = 25
        sc.cycles.samples = 3
if cross:
    if name == "star":
        from math import cos, pi

        bpy.ops.import_scene.gltf(
            filepath=str(
                here.parents[1] / "vehicles/transit/vehicles/meridian/meridian.glb"
            )
        )
        originals = list(bpy.context.selected_objects)
        # Show how the six lines join the rest of the city.
        for i in range(6):
            rail = sc.objects[f"Running line {i + 1}"]
            for side in [-1, 1]:
                extension = rail.copy()
                extension.location += rail.matrix_world.to_3x3() @ Vector(
                    (84 * side, 0, 0)
                )
                sc.collection.objects.link(extension)
                for x in [23, 36]:
                    pos = rail.matrix_world @ Vector(
                        (x * side, 1.39 * (1 if i % 2 else -1), 39)
                    )
                    bpy.ops.mesh.primitive_cylinder_add(
                        vertices=8, radius=0.103, depth=50, location=pos
                    )
                    bpy.context.object.data.materials.append(bpy.data.materials["Iron"])
        for j in range(3):
            a = j * pi / 3
            for d in [-1, 1]:
                x = (-23, 22, 24)[j] * d
                y = 3.55 * d
                for source in originals:
                    ob = source.copy()
                    sc.collection.objects.link(ob)
                    ob.matrix_world = (
                        Matrix.Translation(
                            (
                                x * cos(a) - y * sin(a),
                                x * sin(a) + y * cos(a),
                                j * 8 - 3.907,
                            )
                        )
                        @ Matrix.Rotation(a + (pi if d > 0 else 0), 4, "Z")
                        @ source.matrix_world
                    )
        for source in originals:
            bpy.data.objects.remove(source, do_unlink=True)
        fog.location = (0, 0, -72)
        fog.scale = (365, 365, 128)
        bg.inputs[1].default_value = 1.03
        sun.energy = 4.42
        sc.objects["Sun"].rotation_euler = (
            Vector((-0.32, 0.59, -0.72)).to_track_quat("-Z", "Y").to_euler()
        )
        for j in range(3):
            for d in [-1, 1]:
                a = j * pi / 3
                x = (-23, 22, 24)[j] * d
                y = 3.55 * d
                light(
                    (
                        x * cos(a) - y * sin(a) + 3,
                        x * sin(a) + y * cos(a) - 5,
                        j * 8 + 2,
                    ),
                    2380,
                    4,
                    (1, 0.68, 0.41),
                )
        light((0, 0, 27), 2650, 5, (1, 0.45, 0.22))
    if name != "star":
        bpy.ops.mesh.primitive_cube_add(size=1, location=(0, 1, -1.51))
        bpy.context.object.scale = (39, 20, 3)
        bpy.context.object.data.materials.append(
            bpy.data.materials["Polished basalt"]
            if name == "line_9_memorial"
            else bpy.data.materials["Iron"]
        )
    if name == "stopped_clock":
        light((-6, -5, 16), 530, 3, (1, 0.67, 0.29))
        light((3, -2, 4.75), 325, 2, (1, 0.39, 0.17))
    if name == "line_9_memorial":
        sun.energy = 0.56
        light((1, -4, 4.8), 196, 2.4, (1, 0.71, 0.53))
        bg.inputs[1].default_value = 0.27
        for x in range(-10, 11, 2):
            light((x, -1.74, 2.55), 63, 1, (1, 0.48, 0.23))
if tangle:
    if name == "lantern_net":
        sun.energy = 0.27
        bg.inputs[1].default_value = 0.14
    with bpy.data.libraries.load(str(here.parent / "market/market.blend")) as (
        src,
        dst,
    ):
        dst.objects = [
            n
            for n in src.objects
            if n.partition(" ")[2]
            in ("BLUE FIN", "KILN NINE", "SECOND HAND", "MELON CLUB")
        ]
    for obj in dst.objects:
        idx = ["BLUE FIN", "KILN NINE", "SECOND HAND", "MELON CLUB"].index(
            obj.name.partition(" ")[2]
        )
        obj.rotation_euler.z = 0
        obj.location = (
            (idx - 1.5) * 5.8,
            2 if name == "tuna" else 12,
            {"tuna": -9, "big_scale": 0, "lantern_net": -22}[name],
        )
        sc.collection.objects.link(obj)
        if obj.name.startswith("Deck"):
            if name != "big_scale":
                for side in [-1, 1]:
                    bpy.ops.mesh.primitive_cylinder_add(
                        vertices=8,
                        radius=0.056,
                        depth=17,
                        location=obj.location + Vector((side * 2.53, 0.2, 11.4)),
                    )
                    bpy.context.object.data.materials.append(bpy.data.materials["Iron"])
                bpy.ops.mesh.primitive_cube_add(
                    size=1, location=obj.location + Vector((0, 0.2, 7.95))
                )
                bpy.context.object.scale = (5.8, 3.6, 0.22)
                bpy.context.object.data.materials.append(bpy.data.materials["Iron"])
            light(obj.location + Vector((0, 0, 2.3)), 170, 0.7, (1, 0.45, 0.19))
if not cross and name not in ("last_call", "tuna"):
    bpy.ops.import_scene.gltf(
        filepath=str(here.parents[1] / "vehicles/cabs/hackney/cab_hackney_body_v01.glb")
    )
    for ob in bpy.context.selected_objects:
        if ob.parent is None:
            ob.location += Vector(
                {
                    "big_scale": (0, 0, 0),
                    "lantern_net": (-13, -25, -15.5),
                    "ladle": (9, -7, 9.5),
                }.get(name, (0, -5, 8.311))
            )
            if name == "big_scale":
                ob.matrix_world = (
                    Matrix.Translation((-14, 0, 7.85))
                    @ Matrix.Rotation(1.57, 4, "Z")
                    @ ob.matrix_world
                )
            else:
                ob.rotation_euler.z -= 0.542
sc.render.filepath = str(
    (Path("/tmp") if (cross or tangle) and os.getenv("DRAFT") else here) / f"{shot}.jpg"
)
bpy.ops.render.render(write_still=True)
