"""Review the exported shapes with district lighting and a cab for scale."""

import os
import sys
from pathlib import Path
from random import Random

import bpy
from mathutils import Matrix, Vector

here = Path(__file__).resolve().parent
shot = sys.argv[-1]
name = {"stroke": "heart", "gap": "organ", "outfall": "seven"}.get(shot, shot)
clay = os.getenv("CLAY")
small = clay or os.getenv("DRAFT")
bpy.ops.wm.open_mainfile(filepath=str(here / f"{name}.blend"))
sc = bpy.context.scene
sc.render.engine = "CYCLES"
sc.cycles.samples = 3 if small else 8
sc.cycles.max_bounces = 4
sc.cycles.use_denoising = True
sc.render.resolution_x, sc.render.resolution_y = 3200, 2000
sc.render.resolution_percentage = 25 if small else 100
sc.render.image_settings.file_format = "JPEG"
sc.render.image_settings.quality = 96
sc.view_settings.look = "AgX - Medium High Contrast"
sc.world = bpy.data.worlds.new("Industrial haze")
sc.world.use_nodes = True
bg = next(n for n in sc.world.node_tree.nodes if n.type == "BACKGROUND")
bg.inputs[0].default_value = (0.128, 0.225, 0.324, 1)
bg.inputs[1].default_value = 0.52
rng = Random(112)


def lamp(pos, power, color, size):
    bpy.ops.object.light_add(type="POINT", location=pos)
    bulb = bpy.context.object.data
    bulb.energy = power
    bulb.color = color
    bulb.shadow_soft_size = size


def cab(p, a=0):
    if clay:
        return
    bpy.ops.import_scene.gltf(
        filepath=str(here.parent / "vehicles/cabs/hackney/cab_hackney_body_v01.glb")
    )
    for o in bpy.context.selected_objects:
        if not o.parent:
            o.matrix_world = (
                Matrix.Translation(p) @ Matrix.Rotation(a, 4, "Z") @ o.matrix_world
            )


if not clay:
    with bpy.data.libraries.load(str(here.parent / "city_kit/skyline.blend")) as (
        src,
        dst,
    ):
        dst.objects = src.objects
    for j in range(4):
        for i in range(-7, 8):
            ob = rng.choice(dst.objects).copy()
            ob.location = (
                i * 75 + rng.uniform(-12, 12),
                158 + j * 99,
                rng.uniform(-187, -80),
            )
            sc.collection.objects.link(ob)
            lower = ob.copy()
            lower.location.z -= ob.dimensions.z - 15
            sc.collection.objects.link(lower)
    sc.world.mist_settings.start = 134 if shot in ("heart", "organ") else 45
    sc.world.mist_settings.depth = 220
    sc.world.mist_settings.falloff = "LINEAR"
    sc.view_layers[0].use_pass_mist = True
    tree = bpy.data.node_groups.new("Smog", "CompositorNodeTree")
    sc.compositing_node_group = tree
    tree.interface.new_socket(
        name="Image", in_out="OUTPUT", socket_type="NodeSocketColor"
    )
    render = tree.nodes.new("CompositorNodeRLayers")
    out = tree.nodes.new("NodeGroupOutput")
    mix = tree.nodes.new("ShaderNodeMix")
    mix.data_type = "RGBA"
    mix.inputs[7].default_value = (0.049, 0.099, 0.123, 1)
    tree.links.new(render.outputs["Mist"], mix.inputs[0])
    tree.links.new(render.outputs["Image"], mix.inputs[6])
    tree.links.new(mix.outputs[2], out.inputs[0])

green = (0.32, 1, 0.088)
warm = (1, 0.48, 0.17)
if name == "heart":
    sc.frame_set(14)
    pos, target, lens = (45, -116, 23), (0, 0, -1), 31
    if shot == "stroke":
        pos, target, lens = (-23, -40, -6), (-3, -9, 0.8), 32
    cab((-13, -16, -5), -0.28)
    for s in [-1, 1]:
        for z in [-18, 0, 19]:
            lamp((s * 16, -7, z), 4800, green, 2.9)
    lamp((2, -16, 2), 3600, (1, 0.09, 0.018), 3.1)
    lamp((-9, -21, 2), 6400, warm, 4)
elif name == "organ":
    pos, target, lens = (38, -113, 52), (0, 1, 0), 32
    if shot == "gap":
        pos, target, lens = (4, -25, -12), (0, 1, -10), 25
    cab((-0.1, -9, -14), 1.76)
    for s in [-1, 1]:
        for z in [-17, 2, 16]:
            lamp((s * 7, -12, z), 5300, green, 3)
            lamp((s * 19, -14, z + 6), 4400, warm, 3)
    lamp((0, -10, -10), 1900, warm, 2)
else:
    pos, target, lens = (17, -29, -9), (0, 0, 6), 33
    if shot == "outfall":
        pos, target, lens = (-6, -12, -4), (0, 0, 2), 24
    cab((1, -3, -2), -0.46)
    for s in [-1, 1]:
        lamp((s * 4, -6, 2), 620, green, 1.2)
    lamp((1, -7, -1), 780, warm, 2)
    lamp((0, 0, 6), 600, (1, 0.19, 0.018), 1.6)
bpy.ops.object.camera_add(location=pos)
cam = sc.camera = bpy.context.object
cam.data.lens = lens
cam.data.clip_end = 2500
cam.rotation_euler = (Vector(target) - cam.location).to_track_quat("-Z", "Y").to_euler()
bpy.ops.object.light_add(type="SUN")
sun = bpy.context.object
sun.data.energy = 2.36
sun.data.color = (1, 0.76, 0.51)
sun.data.angle = 0.24
sun.rotation_euler = Vector((0.77, 0.58, -0.56)).to_track_quat("-Z", "Y").to_euler()
if clay:
    sc.view_layers[0].material_override = bpy.data.materials.new("Clay")
sc.render.filepath = str(
    (Path("/tmp") if small else here)
    / ("pw_" + shot + ("_clay" if clay else "") + ".jpg")
)
bpy.ops.render.render(write_still=True)
