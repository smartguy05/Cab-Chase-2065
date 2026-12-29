"""Three inspection views in a shared Noodle Heights street setting."""

import sys
from math import sin
from pathlib import Path

import bpy
from mathutils import Vector

here = Path(__file__).resolve().parent
sys.path.insert(0, str(here))
from mist import fogmat

name = sys.argv[-1]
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
    "ladle": ((-11, -65, 36), (0, 0, 19.4), 32),
    "last_call": ((6.8, -21, 6.4), (0, 0, 2.1), 47),
    "stacks": ((39, -105, 35), (5, 0, 13), 34),
}[name]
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

# Put the two roof signs on tile roofs. The manifold carries its own platform.
if name != "stacks":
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
    else:
        for xyz in [(-9, -1, 3), (-6, -1, 13), (3, -1, 20), (12, -1, 32)]:
            light(xyz, 631, 2.45, (1, 0.19, 0.037))


# A small amount of fog separates the background blocks from the hardware.
bpy.ops.mesh.primitive_cube_add(size=1, location=(0, 66, 8))
fog = bpy.context.object
fog.scale = (365, 121, 272)
fog.data.materials.append(fogmat("Smog", 0.038, (0.454, 0.671, 0.693)))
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
        sc.collection.objects.link(b)
        if obj.name.startswith("rise_") and abs(obj.location.z - 10.5) < 0.01:
            extra = b.copy()
            extra.location.z -= 28
            sc.collection.objects.link(extra)
if name != "last_call":
    bpy.ops.import_scene.gltf(
        filepath=str(here.parents[1] / "vehicles/cabs/hackney/cab_hackney_body_v01.glb")
    )
    for ob in bpy.context.selected_objects:
        if ob.parent is None:
            ob.location += Vector((9, -7, 9.5) if name == "ladle" else (0, -5, 8.311))
            ob.rotation_euler.z -= 0.542
sc.render.filepath = str(here / f"{name}.jpg")
bpy.ops.render.render(write_still=True)
