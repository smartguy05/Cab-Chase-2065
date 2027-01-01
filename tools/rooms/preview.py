"""Pictures of the rooms from where the camera of the game would be. Run: blender -b tools/rooms/rooms.blend -P tools/rooms/preview.py"""
import json
import math
from pathlib import Path

import bpy
from mathutils import Vector

HERE = Path(__file__).resolve().parent
rooms = json.loads((HERE/'people.json').read_text())
scene = bpy.context.scene
scene.render.engine = 'BLENDER_EEVEE'
scene.render.resolution_x, scene.render.resolution_y = 960, 540
scene.view_settings.view_transform = 'AgX'
scene.world = bpy.data.worlds.new('World')
scene.world.use_nodes = True
scene.world.node_tree.nodes['Background'].inputs[0].default_value = (.1, .12, .16, 1)
cam = bpy.data.objects.new('Camera', bpy.data.cameras.new('Camera'))
cam.data.lens = 20
scene.collection.objects.link(cam)
scene.camera = cam
lamps = []
for name, room in rooms.items():
    for it in bpy.data.objects:
        if it.type == 'MESH':
            it.hide_render = it.name != name
    for l in lamps:
        bpy.data.objects.remove(l)
    lamps = []
    for x, y, z, r, g, b, power in room['lights']:
        l = bpy.data.objects.new('Lamp', bpy.data.lights.new('Lamp', 'POINT'))
        l.data.energy, l.data.color, l.data.shadow_soft_size = power*6, (r, g, b), .5
        l.location = (x, y, z)
        scene.collection.objects.link(l)
        lamps.append(l)
    w, l, h, mid, narrow = room['size']
    for k, (at, to) in enumerate((((-.8, 1.2, mid+1.2), (0, l*.6, mid-.6)), ((-w*.3, -11, mid+3), (0, 4, mid-.5)))):
        cam.location = at
        cam.rotation_euler = (Vector(to)-Vector(at)).to_track_quat('-Z', 'Y').to_euler()
        scene.render.filepath = str(HERE/f'room_{name}{"_front" if k else ""}.jpg')
        scene.render.image_settings.file_format = 'JPEG'
        bpy.ops.render.render(write_still=True)
