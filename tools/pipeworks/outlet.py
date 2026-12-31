"""Bends the corners of the Big Pipe round, as bends.py has them, and cuts its end off, which ran right into the lane that its way joins on
the map. 53 m sooner it ends 35 m below that lane, in open air. That length is `tubes.pipes` in content/tuning.json.
Run from the root of the repository, after landmarks.py junction:
    blender -b --factory-startup -P tools/pipeworks/outlet.py
Then: game/tools/import_vehicles.sh junction"""
import json, math, pathlib, sys
import bpy, bmesh
from mathutils import Vector

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(HERE))
import bends

line, corners = bends.read()
way_m, middles = bends.rounded(corners, line['bend_m'], 2)
start = Vector(corners[0])
places = [Vector(p) - start for p in way_m]
corners = [Vector(p) - start for p in corners]
APPROACH = 11    # As in landmarks.py: the first tube begins here
UPRIGHT = 30     # Over so many metres its rings go from upright, as the inlet has them, to square to the way
STEP = 2.5       # Metres between two rings of a bend
Z = Vector((0, 0, 1))
ends = [0]
for a, b in zip(places, places[1:]): ends.append(ends[-1] + (b - a).length)
built = ends[-1] - json.loads((ROOT / 'content/tuning.json').read_text())['tubes']['pipes'][bends.LINE]

def at(s):
    """The place, the way, the side and the up of the round pipe"""
    i = min(max(next((k for k, e in enumerate(ends) if e > s), len(ends)) - 1, 0), len(places) - 2)
    t = (s - ends[i]) / (ends[i + 1] - ends[i])
    d = lambda k: (places[min(k + 1, len(places) - 1)] - places[max(k - 1, 0)]).normalized()
    way = d(i).lerp(d(i + 1), min(max(t, 0), 1)).normalized()
    side = Vector((-way.y, way.x, 0)).normalized()
    k = min(max((s - APPROACH) / UPRIGHT, 0), 1)
    return places[i].lerp(places[i + 1], t), way, side, Z.lerp(way.cross(side), k * k * (3 - 2 * k)).normalized()

# As hideouts.py made it: a leg between two corners, cut by the middle between both ways
points = [corners[1].normalized() * APPROACH, *corners[1:]]
middles[0] = APPROACH
normals = [Vector((p.y - q.y, q.x - p.x, 0)).normalized() for p, q in zip(points, points[1:])]
joints = [normals[0], *((a + b) / (1 + a.dot(b)) for a, b in zip(normals, normals[1:])), normals[-1]]
flare = [1.0] * len(joints)
for i in range(1, len(joints) - 1):
    grade = lambda d: joints[i].dot(d) * d.z / d.xy.length_squared
    into, out = grade(points[i] - points[i - 1]), grade(points[i + 1] - points[i])
    if abs(out - into) > 0.55:
        joints[i].z = (into + out) / 2
        flare[i] += 0.62 * abs(out - into)

def straight(p, leg):
    """How far along, how far aside and how far up a place of a leg is"""
    a, d, u, v = points[leg], points[leg + 1] - points[leg], joints[leg], joints[leg + 1]
    t = (p - a).dot(d) / d.length_squared
    off = lambda t: (p - a - d * t).xy.cross(u.lerp(v, t).xy)
    for _ in range(20):
        f = off(t)
        t -= f / ((off(t + 1e-4) - f) / 1e-4)
        if abs(f) < 1e-7: break
    n = u.lerp(v, t)
    rest = p - a - d * t
    x = rest.xy.dot(n.xy) / n.xy.length_squared
    return Vector((middles[leg] + (middles[leg + 1] - middles[leg]) * t, x, (rest.z - n.z * x) / (flare[leg] + (flare[leg + 1] - flare[leg]) * t)))

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=str(HERE / 'junction.glb'))
bent = [math.acos(max(-1, min(1, (b - a).normalized().dot((c - b).normalized())))) * line['bend_m'] / 2 for a, b, c in zip(corners, corners[1:], corners[2:])]
for leg in range(len(points) - 1):
    ob = bpy.data.objects[f'Tube {leg + 1}']
    last = ob
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    bm.transform(ob.matrix_world)
    for v in bm.verts: v.co = straight(v.co, leg)
    bmesh.ops.remove_doubles(bm, verts=bm.verts[:], dist=1e-4)
    cuts = [APPROACH + STEP * k for k in range(1, int(UPRIGHT / STEP) + 1)]
    for m, half in zip(middles[1:], bent):
        n = math.ceil(half / STEP)
        cuts += [m + half * k / n for k in range(-n - 1, n + 2)]
    for s in cuts:
        if middles[leg] + .05 < s < middles[leg + 1] - .05:
            bmesh.ops.bisect_plane(bm, geom=bm.verts[:] + bm.edges[:] + bm.faces[:], plane_co=(s, 0, 0), plane_no=(1, 0, 0))
    if leg == len(points) - 2:
        bmesh.ops.bisect_plane(bm, geom=bm.verts[:] + bm.edges[:] + bm.faces[:], plane_co=(built, 0, 0), plane_no=(1, 0, 0), clear_outer=True)
    for v in bm.verts:
        c, _, side, up = at(v.co.x)
        v.co = c + side * v.co.y + up * v.co.z
    bm.normal_update()
    for f in bm.faces: f.smooth = True
    for e in bm.edges: e.smooth = len(e.link_faces) == 2 and e.calc_face_angle(4) < math.radians(35)
    bm.transform(ob.matrix_world.inverted())
    bm.to_mesh(ob.data)
    bm.free()
    if 'custom_normal' in ob.data.attributes: ob.data.attributes.remove(ob.data.attributes['custom_normal'])
cut, way, side, up = at(built)

# A collar over the edge, and a ring of lamps to see the way out by
wide, high = line['width_m'] / 2, line['height_m'] / 2
def ring(name, out, thick, near, far, like):
    n, verts, faces = 64, [], []
    for i in range(n):
        a = 2 * math.pi * i / n
        for r, k in ((out, near), (out + thick, near), (out + thick, far), (out, far)):
            verts.append(cut + way * k + side * (wide + r) * math.cos(a) + up * (high + r) * math.sin(a))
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
