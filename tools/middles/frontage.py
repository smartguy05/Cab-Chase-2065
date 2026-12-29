"""Shared Middles mesh tools, scene and weathered finishes."""

import random
import sys
from math import cos, sin, tau
from pathlib import Path

import bpy
from mathutils import Matrix, Vector

OUT = Path(__file__).resolve().parent
VEH = OUT.parent / "vehicles"
sys.path[:0] = [str(VEH), str(VEH / "civic")]
import itertools

from finish import surface
from workshop_finish import road_film

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version = 0
sc = bpy.context.scene
rng = random.Random(455)
film = road_film(True)
mats = []


def mat(name, color, rough=0.82, light=0, metal=0):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    s = surface(m)
    s["Base Color"].default_value = (*color, 1)
    s["Roughness"].default_value = rough
    s["Metallic"].default_value = metal
    if light:
        s["Emission Color"].default_value = (*color, 1)
        s["Emission Strength"].default_value = light
    else:
        tree = m.node_tree
        tex = tree.nodes.new("ShaderNodeTexImage")
        tex.image = film
        mix = tree.nodes.new("ShaderNodeMix")
        mix.data_type = "RGBA"
        mix.blend_type = "MULTIPLY"
        mix.inputs[0].default_value = 1
        mix.inputs[7].default_value = (*color, 1)
        tree.links.new(tex.outputs["Color"], mix.inputs[6])
        tree.links.new(mix.outputs[2], s["Base Color"])
    mats.append(m)
    return m


clay = mat("Iron oxide", (0.389, 0.107, 0.05))
jade = mat("Flaking jade", (0.068, 0.226, 0.194))
lime = mat("Old render", (0.453, 0.359, 0.231))
brick = mat("Glazed terra cotta", (0.33, 0.103, 0.059), 0.31)
tile = mat("Celadon", (0.183, 0.354, 0.316), 0.28)
con = mat("Spalled concrete", (0.182, 0.163, 0.132))
iron = mat("Iron", (0.042, 0.054, 0.052), 0.57, 0, 0.37)
steel = mat("Galvanised", (0.252, 0.262, 0.242), 0.47, 0, 0.57)
rust = mat("Oxide streak", (0.207, 0.062, 0.019))
wood = mat("Stained oak", (0.242, 0.099, 0.035))
ink = mat("Midnight", (0.011, 0.021, 0.026))
glass = mat("Blue glass", (0.028, 0.073, 0.084), 0.24, 0, 0.22)
leaf = mat("Basil", (0.126, 0.233, 0.044))
sage = mat("Sage", (0.295, 0.358, 0.072))
cotton = mat("Linen", (0.742, 0.63, 0.424))
red = mat("Madder", (0.41, 0.032, 0.013))
gold = mat("Saffron", (0.748, 0.35, 0.045))
warm = mat("Apartment", (0.944, 0.385, 0.099), 0.45, 1.55)
cool = mat("Fluorescent", (0.34, 0.603, 0.548), 0.42, 0.73)
lamp = mat("Lantern", (1, 0.226, 0.024), 0.48, 6)
neon = mat("Coil", (1, 0.084, 0.014), 0.48, 9)
cream = mat("Tube", (1, 0.667, 0.274), 0.48, 4)
wet = mat("Rain tile", (0.103, 0.176, 0.161), 0.215, 0, 0.21)
assets = {}
pts = []
faces = []
ids = []


def mesh(v, f, m):
    k = len(pts)
    pts.extend(v)
    faces.extend([tuple(i + k for i in face) for face in f])
    ids.extend([m] * len(f))


def box(x, y, z, w, d, h, m, angle=0, axis="X"):
    rot = Matrix.Rotation(angle, 3, axis)
    mesh(
        [
            Vector((x, y, z)) + rot @ Vector((i * w / 2, j * d / 2, k * h / 2))
            for k in (-1, 1)
            for i, j in [(-1, -1), (1, -1), (1, 1), (-1, 1)]
        ],
        [
            (3, 2, 1, 0),
            (4, 5, 6, 7),
            (0, 1, 5, 4),
            (1, 2, 6, 5),
            (2, 3, 7, 6),
            (3, 0, 4, 7),
        ],
        m,
    )


def pipe(a, b, r, m, n=10, tip=None):
    v = Vector(b) - Vector(a)
    u = v.orthogonal().normalized()
    w = v.normalized().cross(u)
    mesh(
        [
            Vector(c) + radius * (cos(i * tau / n) * u + sin(i * tau / n) * w)
            for c, radius in [(a, r), (b, tip or r)]
            for i in range(n)
        ],
        [tuple(reversed(range(n))), tuple(range(n, 2 * n))]
        + [(i, (i + 1) % n, (i + 1) % n + n, i + n) for i in range(n)],
        m,
    )


def wire(path, r, m, n=8):
    for a, b in itertools.pairwise(path):
        pipe(a, b, r, m, n)


def save(name):
    data = bpy.data.meshes.new(name)
    data.from_pydata(pts, [], faces)
    data.update()
    used = list(dict.fromkeys(ids))
    for m in used:
        data.materials.append(m)
    uv = data.uv_layers.new(name="Runoff")
    for p, m in zip(data.polygons, ids):
        p.material_index = used.index(m)
        axis = max(range(3), key=lambda i: abs(p.normal[i]))
        for i in p.loop_indices:
            x, y, z = pts[data.loops[i].vertex_index]
            uv.data[i].uv = (
                (y if axis == 0 else x) / 2.4,
                (y if axis == 2 else z) / 2.4,
            )
    assets[name] = data
    pts.clear()
    faces.clear()
    ids.clear()


def place(name, x=0, y=0, z=0, angle=0):
    o = bpy.data.objects.new(name, assets[name])
    sc.collection.objects.link(o)
    o.location = (x, y, z)
    o.rotation_euler.z = angle
    return o


def export(name, objs, directory=OUT):
    bpy.ops.object.select_all(action="DESELECT")
    for o in objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]
    bpy.ops.export_scene.gltf(
        filepath=str(directory / (name + ".glb")), use_selection=True
    )
