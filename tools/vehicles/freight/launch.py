"""A separate animated demonstration. The game spawns its own couriers."""

import math
import sys
from pathlib import Path

import bpy
from mathutils import Vector

ROOT = Path(__file__).resolve().parent
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.frame_start = 1
scene.frame_end = 145
scene.render.fps = 24
bpy.context.preferences.filepaths.save_version = 0


def load(name):
    bpy.ops.object.select_all(action="DESELECT")
    with bpy.data.libraries.load(str(ROOT / "vehicles" / name / (name + ".blend"))) as (
        src,
        dest,
    ):
        dest.objects = src.objects
    for obj in dest.objects:
        scene.collection.objects.link(obj)
        obj.select_set(True)
    bpy.context.view_layer.objects.active = dest.objects[0]
    bpy.ops.object.join()
    result = bpy.context.object
    result.name = name
    return result


carrier = load("apiary")
courier = load("skiff")
# Depart in opposing pairs, rising clear of the pad before pitching forward.
for index, x in enumerate((-16.45, -10, -3.55, 2.9, 9.35, 15.8)):
    for side in (-1, 1):
        drone = courier if index == 0 and side == -1 else courier.copy()
        if drone != courier:
            scene.collection.objects.link(drone)
            drone.animation_data_clear()
        drone.name = f"Courier_{index}_{side}"
        start = 1 + index * 13 + (5 if side == 1 else 0)
        for frame, travel, rise, pitch in [
            (0, 0, 0, 0),
            (12, 0, 1.05, 0),
            (22, 0.32, 2.02, 0.29),
            (41, 3.7, 3.1, 0.39),
            (65, 11.78, 4.18, 0.22),
            (94, 25.4, 6.2, 0.09),
            (145, 53, 11, 0),
        ]:
            spread = (index - 2.5) * 0.071
            drone.location = (
                x + travel * spread,
                side * (5.58 * 0.81 + travel),
                6.58 + rise,
            )
            drone.rotation_euler = (0, pitch, side * (math.pi / 2 - math.atan(spread)))
            drone.keyframe_insert("location", frame=start + frame)
            drone.keyframe_insert("rotation_euler", frame=start + frame)
scene.frame_set(1)
bpy.ops.wm.save_as_mainfile(filepath=str(ROOT / "launch.blend"))
bpy.ops.export_scene.gltf(
    filepath=str(ROOT / "launch.glb"),
    export_animation_mode="SCENE",
    export_anim_scene_split_object=False,
    export_frame_range=True,
)

# Only the inspection camera and lights are added after export.
scene.frame_set(77)
scene.render.engine = "CYCLES"
scene.cycles.samples = 8
scene.cycles.use_denoising = True
scene.world = bpy.data.worlds.new("Air")
scene.world.color = (0.24, 0.3, 0.39)
target = Vector((0, -4, 7.66))
for pos, energy in [((6, -12, 25), 5200), ((-15, 8, 20), 3400), ((-16, -18, 8), 1600)]:
    light = bpy.data.lights.new("Softbox", "AREA")
    light.size = 12
    light.energy = energy
    obj = bpy.data.objects.new("Softbox", light)
    scene.collection.objects.link(obj)
    obj.location = pos
    obj.rotation_euler = (target - obj.location).to_track_quat("-Z", "Y").to_euler()
cam = bpy.data.objects.new("Launch", bpy.data.cameras.new("Launch"))
scene.collection.objects.link(cam)
scene.camera = cam
cam.location = (27, -31, 18.5)
cam.data.lens = 32
cam.rotation_euler = (target - cam.location).to_track_quat("-Z", "Y").to_euler()
scene.render.resolution_x = 1440
scene.render.resolution_y = 810
scene.render.filepath = str(ROOT / "launch.png")
bpy.ops.render.render(write_still=True)

if "--frames" in sys.argv:
    out = Path(sys.argv[sys.argv.index("--frames") + 1])
    out.mkdir(parents=True, exist_ok=True)
    scene.render.resolution_x = 960
    scene.render.resolution_y = 540
    scene.cycles.samples = 3
    scene.cycles.max_bounces = 2
    scene.render.use_persistent_data = True
    for frame in range(1, 145, 2):
        scene.frame_set(frame)
        phase = (frame - 1) / 144
        cam.location = Vector((23 + 5 * phase, -23 - 14 * phase, 14 + 7 * phase))
        focus = Vector((-5 + 12 * phase, -3 - 4 * phase, 7.7 + 1.4 * phase))
        cam.rotation_euler = (focus - cam.location).to_track_quat("-Z", "Y").to_euler()
        scene.render.filepath = str(out / f"{frame // 2:03}.png")
        bpy.ops.render.render(write_still=True)
