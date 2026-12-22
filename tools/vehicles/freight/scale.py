"""Orthographic fleet comparison. Keep every model at its authored scale."""

import math
from pathlib import Path

import bpy
from mathutils import Vector

root = Path(__file__).resolve().parent
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.world = bpy.data.worlds.new("Hangar")
scene.world.color = (0.023, 0.036, 0.052)


def add(data, location):
    obj = bpy.data.objects.new(data.name, data)
    scene.collection.objects.link(obj)
    obj.location = location
    return obj


def label(text, x, z, size, color):
    font = bpy.data.curves.new(text, "FONT")
    font.body = text
    font.size = size
    font.align_y = "CENTER"
    obj = add(font, (x, -13, z))
    obj.rotation_euler[0] = math.pi / 2
    mat = bpy.data.materials.new(text)
    mat.use_nodes = True
    nodes = mat.node_tree.nodes
    light = nodes.new("ShaderNodeEmission")
    light.inputs[0].default_value = (*color, 1)
    mat.node_tree.links.new(light.outputs[0], nodes.get("Material Output").inputs[0])
    font.materials.append(mat)


gold = (1.6, 0.74, 0.23)
white = (1.45, 1.61, 1.83)
label("HEAVY FREIGHT", -16, 86.1, 2.45, white)
label("SIDE ELEVATIONS    /    SAME SCALE", 23, 86, 1.09, gold)
for name, z in [
    ("quay", 68),
    ("apiary", 51),
    ("cistern", 37),
    ("ballast", 22),
    ("porter", 10),
    ("loop", 4),
]:
    base = root if name != "loop" else root.parent / "civic"
    with bpy.data.libraries.load(str(base / "vehicles" / name / (name + ".blend"))) as (
        src,
        dst,
    ):
        dst.objects = src.objects
    coords = [v.co.copy() for obj in dst.objects for v in obj.data.vertices]
    left = min(v.x for v in coords)
    width = max(v.x for v in coords) - left
    height = max(v.z for v in coords)
    for obj in dst.objects:
        scene.collection.objects.link(obj)
        obj.location = (-left, 0, z)
    label(
        name.upper() if name != "loop" else "LOOP BUS",
        -16,
        z + height * 0.44 + 1.2,
        1.77,
        gold,
    )
    label(f"{width:.2f} m", -16, z + height * 0.44 - 1.12, 1.52, white)
for direction, energy in [
    ((0.42, -0.84, 0.72), 4.1),
    ((-0.7, -0.4, 0.22), 1.4),
    ((0.35, 0.5, 0.9), 2.9),
]:
    sun = bpy.data.lights.new("Rim", "SUN")
    sun.energy = energy
    sun.angle = 0.12
    lamp = add(sun, (0, 0, 0))
    lamp.rotation_euler = (-Vector(direction)).to_track_quat("-Z", "Y").to_euler()
cam = add(bpy.data.cameras.new("Elevation"), (16.5, -130, 45))
cam.rotation_euler[0] = math.pi / 2
cam.data.type = "ORTHO"
cam.data.clip_end = 300
cam.data.ortho_scale = 90
scene.camera = cam
scene.render.engine = "CYCLES"
scene.cycles.samples = 5
scene.cycles.use_denoising = True
scene.render.resolution_x = 1440
scene.render.resolution_y = 1800
scene.render.filepath = str(root / "scale.png")
bpy.ops.render.render(write_still=True)
