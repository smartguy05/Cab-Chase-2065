"""Check cab envelopes against the assembled deck and render the longest cab."""

import sys
from pathlib import Path

import bpy
from mathutils import Vector

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
sys.path[:0] = [str(ROOT), str(ROOT / "civic")]
from check_vehicle import read_glb
from workshop_finish import yard

bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
with bpy.data.libraries.load(str(HERE / "vehicles/span_coils/span_coils.blend")) as (
    source,
    dest,
):
    dest.objects = source.objects
for obj in dest.objects:
    scene.collection.objects.link(obj)

inner = min(
    abs(p.x)
    for obj in scene.objects
    for points in [[obj.matrix_world @ Vector(v) for v in obj.bound_box]]
    if min(v.z for v in points) <= 0.4
    for p in points
)
print("Centred opening", 2 * inner)

# Centre the cab between the lift pods with its roof 0.30 m below the pod bases.
# Also test the tighter position where the roof extends up between the pods.
for path in sorted((ROOT / "cabs").glob("*/*body*.glb")):
    _, bounds = read_glb(path)
    low = [min(box[0][i] for box in bounds.values()) for i in range(3)]
    high = [max(box[1][i] for box in bounds.values()) for i in range(3)]
    for obj in scene.objects:
        points = [obj.matrix_world @ Vector(p) for p in obj.bound_box]
        if min(p.z for p in points) > 0.4:
            continue
        if min(p.x for p in points) < high[0] and max(p.x for p in points) > low[0]:
            raise ValueError(f"{path.name} hits {obj.name}")
    if min(low[1], -high[1]) < -1.645:
        raise ValueError(f"{path.name} wider than deck")
    print(path.parent.name, "fits")
    if path.parent.name == "longboat":
        longest = path

bpy.ops.import_scene.gltf(filepath=str(longest))
cab = set(bpy.context.selected_objects)
for obj in scene.objects:
    if obj.parent is None:
        obj.location.z += 0 if obj in cab else 2.30
scene.world = bpy.data.worlds.new("Daylight")
yard(scene)
cam = bpy.data.objects.new("Camera", bpy.data.cameras.new("Camera"))
scene.collection.objects.link(cam)
scene.camera = cam
cam.location = (-7.4, 21, 4.01)
cam.rotation_euler = (
    (Vector((0, 0, 3.07)) - cam.location).to_track_quat("-Z", "Y").to_euler()
)
scene.render.engine = "CYCLES"
scene.render.resolution_x = 1680
scene.render.resolution_y = 830
scene.render.image_settings.file_format = "JPEG"
scene.render.image_settings.quality = 96
scene.render.filepath = str(HERE / "clearance.jpg")
bpy.ops.render.render(write_still=True)
