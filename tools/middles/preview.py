"""Three lighting tests from the same cab-height viewpoint."""

import sys
from pathlib import Path

import bpy
from mathutils import Vector

here = Path(__file__).resolve().parent
bpy.ops.wm.open_mainfile(filepath=str(here / "middles.blend"))
sc = bpy.context.scene
sc.world = bpy.data.worlds.new("Haze")
sc.world.use_nodes = True
bg = next(n for n in sc.world.node_tree.nodes if n.type == "BACKGROUND")
sc.render.engine = "CYCLES"
sc.cycles.samples = 12
sc.cycles.max_bounces = 4
sc.cycles.use_denoising = True
sc.render.resolution_x = 1440
sc.render.resolution_y = 900
sc.render.image_settings.file_format = "JPEG"
sc.render.image_settings.quality = 96
sc.view_settings.look = "AgX - Medium High Contrast"
sc.render.use_persistent_data = True
cam = bpy.data.objects.new("Taxi lane", bpy.data.cameras.new("Review"))
sc.collection.objects.link(cam)
sc.camera = cam
cam.location = (4.2, -19.6, 4.15)
cam.data.lens = 34
cam.rotation_euler = (
    (Vector((-1.89, -1.57, 1.56)) - cam.location).to_track_quat("-Z", "Y").to_euler()
)

# Distant neighbours reuse the tower's exterior bands.
for x, y in [(-43, -11), (-32, 20), (10, 53), (31, 19), (38, -17), (-55, 26)]:
    for ob in list(sc.objects):
        if (
            ob.name.startswith(("rise_", "core"))
            and abs(ob.location.x) < 25
            and abs(ob.location.y) < 25
            and not ob.name.startswith("Neighbour")
        ):
            far = ob.copy()
            far.name = "Neighbour"
            far.location += Vector((x, y, 0))
            sc.collection.objects.link(far)

bpy.ops.import_scene.gltf(
    filepath=str(here.parent / "vehicles/cabs/hackney/cab_hackney_body_v01.glb")
)
for ob in bpy.context.selected_objects:
    if ob.parent is None:
        ob.location += Vector((-3.86, -7.37, 0.011))
        ob.rotation_euler.z -= 0.186


def light(pos, power, col, r=0.45, kind="POINT"):
    l = bpy.data.lights.new("Practical", kind)
    l.energy = power
    l.color = col
    if kind == "POINT":
        l.shadow_soft_size = r
    o = bpy.data.objects.new("Light", l)
    sc.collection.objects.link(o)
    o.location = pos
    return o


for ob in list(sc.objects):
    if ob.name.startswith("lantern"):
        light(ob.location + Vector((0, -0.071, -0.664)), 64, (1, 0.233, 0.051), 0.371)
    if ob.name.startswith("streetlamp"):
        light(ob.location + Vector((0, -1.503, 3.233)), 160, (1, 0.388, 0.126), 0.56)
    if ob.name.startswith("cookshop"):
        light(ob.location + Vector((0, 0, 2.135)), 96, (1, 0.591, 0.241))
light((1.46, -0.59, 2.49), 61, (1, 0.056, 0.018))
light((-3, -8, 6), 419, (0.326, 0.617, 1), 2.5)
sun = light((0, 0, 0), 2, (1, 0.77, 0.516), kind="SUN")
sun.rotation_euler = Vector((-0.51, 0.374, -0.71)).to_track_quat("-Z", "Y").to_euler()
sun.data.angle = 0.26

# Finite fog bank behind the cab. Light falloff comes from distance in the volume.
bpy.ops.mesh.primitive_cube_add(size=1, location=(-15, 12, 0))
fog = bpy.context.object
fog.scale = (108, 102, 100)
m = bpy.data.materials.new("Suspended mist")
m.use_nodes = True
tree = m.node_tree
tree.nodes.clear()
volume = tree.nodes.new("ShaderNodeVolumeScatter")
out = tree.nodes.new("ShaderNodeOutputMaterial")
tree.links.new(volume.outputs[0], out.inputs["Volume"])
fog.data.materials.append(m)

# Steam from the two open kitchen bays, broken up by a turbulent density field.
steam = bpy.data.materials.new("Steam")
steam.use_nodes = True
tree = steam.node_tree
tree.nodes.clear()
vol = tree.nodes.new("ShaderNodeVolumeScatter")
vol.inputs["Color"].default_value = (0.94, 0.91, 0.87, 1)
tex = tree.nodes.new("ShaderNodeTexNoise")
tex.inputs["Scale"].default_value = 3.8
tex.inputs["Detail"].default_value = 5
ramp = tree.nodes.new("ShaderNodeValToRGB")
ramp.color_ramp.elements[0].position = 0.465
ramp.color_ramp.elements[1].position = 0.69
tree.links.new(tex.outputs["Fac"], ramp.inputs[0])
tree.links.new(ramp.outputs[0], vol.inputs["Density"])
tree.links.new(
    vol.outputs[0], tree.nodes.new("ShaderNodeOutputMaterial").inputs["Volume"]
)
for x in (-7.31, -5.71, -2.58, -0.78):
    bpy.ops.mesh.primitive_uv_sphere_add(
        segments=12, ring_count=8, location=(x, -0.014, 2.108)
    )
    plume = bpy.context.object
    plume.scale = (0.339, 0.494, 0.673)
    plume.rotation_euler.x = 0.47
    plume.data.materials.append(steam)

modes = {
    "day": ((0.46, 0.686, 0.917), 0.78, 3.25, 0.006, (0.388, 0.689, 0.776)),
    "night": ((0.089, 0.18, 0.355), 0.62, 0.267, 0.013, (0.121, 0.454, 0.537)),
    "smog": ((0.387, 0.519, 0.479), 0.722, 1.37, 0.034, (0.492, 0.664, 0.573)),
}
for name in sys.argv[sys.argv.index("--") + 1 :] or modes:
    sky, strength, key, density, color = modes[name]
    bg.inputs[0].default_value = (*sky, 1)
    bg.inputs[1].default_value = strength
    sun.data.energy = key
    volume.inputs["Density"].default_value = density
    volume.inputs["Color"].default_value = (*color, 1)
    sc.render.filepath = str(here / f"{name}.jpg")
    bpy.ops.render.render(write_still=True)
