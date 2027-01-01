"""Makes mouth.glb from seven.glb: the mouth of Chute 7 without its number. The other seven chutes share it, and the game writes their
numbers on it. Run it after landmarks.py has made seven:
blender -b --factory-startup -P tools/vehicles/run_build.py -- tools/pipeworks/mouth.py
"""
from math import atan2
from pathlib import Path

import bmesh
import bpy
from mathutils import Matrix

HERE = Path(__file__).resolve().parent
OUT = 3.85          # The number is this far out from the middle of the chute, or more, and between these heights
LOW, HIGH = 8.15, 14

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=str(HERE/'seven.glb'))
# As landmarks.py leans it
back = (Matrix.Translation((-60*7/665,0,0))@Matrix.Rotation(-atan2(60,665),4,'Y')).inverted()
gone = 0
for ob in [o for o in bpy.context.scene.objects if o.type == 'MESH']:
    amber = {i for i,m in enumerate(ob.material_slots) if m.material and m.material.name.startswith('Lane amber')}
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    seen = back@ob.matrix_world
    hits = []
    for face in bm.faces:
        p = seen@face.calc_center_median()
        if face.material_index in amber and max(abs(p.x),abs(p.y)) > OUT and LOW < p.z < HIGH:
            hits.append(face)
    gone += len(hits)
    bmesh.ops.delete(bm,geom=hits,context='FACES')
    bm.to_mesh(ob.data)
    bm.free()
if not gone:
    raise SystemExit('There was no number on the mouth')
print(gone,'triangles of the number taken away')
bpy.ops.export_scene.gltf(filepath=str(HERE/'mouth.glb'),export_format='GLB')
