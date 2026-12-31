"""Cuts the end off the Big Pipe, which ran right into the lane that its way joins on the map. 53 m sooner it ends 35 m below that lane, in
open air. The length must be the same as `tubes.pipes` in content/tuning.json, so it is read from there.
Run from the root of the repository, after landmarks.py junction:
    blender -b --factory-startup -P tools/pipeworks/outlet.py
Then: game/tools/import_vehicles.sh junction"""
import json, math, pathlib
import bpy, bmesh
from mathutils import Vector

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parents[1]
FLOOR = 3.5
routes = json.loads((ROOT / 'content/map/routes.json').read_text())
line = next(l for l in routes['lines'] if l['id'] == 'SHA_PW_A01')
points = {p['id']: p for p in routes['points']}
at = lambda p: Vector((p['x'], p['y'], p['floor'] * FLOOR))
start, end, before = at(points[line['from']]), at(points[line['to']]), at(line['via'][-1])
way = (end - before).normalized()
cut = end - way * json.loads((ROOT / 'content/tuning.json').read_text())['tubes']['pipes']['SHA_PW_A01'] - start

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=str(HERE / 'junction.glb'))
last = bpy.data.objects['Tube 4']
mesh = bmesh.new()
mesh.from_mesh(last.data)
turn = last.matrix_world.inverted()
# The pipe is cut upright, like its other joints
flat = Vector((way.x, way.y, 0)).normalized()
bmesh.ops.bisect_plane(mesh, geom=mesh.verts[:] + mesh.edges[:] + mesh.faces[:], plane_co=turn @ cut, plane_no=turn.to_3x3() @ flat, clear_outer=True)
mesh.to_mesh(last.data)
mesh.free()

# A collar over the edge, and a ring of lamps to see the way out by
side = Vector((-flat.y, flat.x, 0))
wide, high = line['width_m'] / 2, line['height_m'] / 2
def ring(name, out, thick, near, far, like):
    n, verts, faces = 64, [], []
    for i in range(n):
        a = 2 * math.pi * i / n
        for r, k in ((out, near), (out + thick, near), (out + thick, far), (out, far)):
            verts.append(cut + way * k + side * (wide + r) * math.cos(a) + Vector((0, 0, high + r)) * math.sin(a))
    for i in range(n):
        for j in range(4):
            a, b = i * 4 + j, i * 4 + (j + 1) % 4
            c, d = ((i + 1) % n) * 4 + (j + 1) % 4, ((i + 1) % n) * 4 + j
            faces.append((a, b, c, d))
    data = bpy.data.meshes.new(name)
    data.from_pydata(verts, [], faces)
    data.materials.append(like)
    made = bpy.data.objects.new(name, data)
    bpy.context.scene.collection.objects.link(made)
    bm = bmesh.new()
    bm.from_mesh(data)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(data)
    bm.free()
looks = {m.name.split('.')[0]: m for m in last.data.materials}
ring('Outlet collar', 0.1, 0.9, -1.2, 0.3, looks['Iron'])
ring('Outlet lamps', 0.3, 0.3, 0.3, 0.5, looks['Acid'])
bpy.ops.export_scene.gltf(filepath=str(HERE / 'junction_cut.glb'), export_yup=True)
print('OUTLET at', [round(v, 1) for v in cut + start])
