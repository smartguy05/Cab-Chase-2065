"""The four small hidden things: nodding dog, missing cat, old street sign and pirate booster. Metres, Z up, facing -Y.

blender -b --factory-startup -P tools/finds/build.py
Everything is made here from simple shapes. The origin is where it stands, or where the sign meets its wall.
"""
import math
import os

import bpy
from mathutils import Vector

HERE = os.path.dirname(os.path.abspath(__file__))
bpy.ops.wm.read_factory_settings(use_empty=True)


def paint(name, colour, rough=0.6, metal=0, glow=0):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    p = next(n for n in m.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')
    p.inputs['Base Color'].default_value = (*colour, 1)
    p.inputs['Roughness'].default_value = rough
    p.inputs['Metallic'].default_value = metal
    if glow:
        p.inputs['Emission Color'].default_value = (*colour, 1)
        p.inputs['Emission Strength'].default_value = glow
    return m


FUR, CREAM, DARK, PINK, RED, GOLD = (paint('Fur', (.75, .3, .07)), paint('Cream', (.9, .75, .5)), paint('Dark', (.03, .02, .02), .3), paint('Pink', (.8, .3, .3)),
                                     paint('Collar', (.6, .03, .03)), paint('Brass', (.8, .5, .12), .3, 1))
TABBY, STRIPE, EYE = paint('Tabby', (.28, .25, .25)), paint('Stripe', (.09, .08, .09)), paint('Cat eye', (.7, .9, .1), .2, 0, 1.5)
RUST, ENAMEL, LETTER = paint('Rust', (.25, .09, .03), .9), paint('Enamel', (.02, .16, .12), .35), paint('Letter', (.85, .8, .65), .5)
BOX, STEEL, LAMP = paint('Yellow box', (.75, .45, .04), .5), paint('Steel', (.35, .37, .4), .35, 1), paint('Red lamp', (1, .08, .04), .3, 0, 8)
parts = []


def done(o, m, smooth=True):
    o.data.materials.clear()
    o.data.materials.append(m)
    for f in o.data.polygons:
        f.use_smooth = smooth
    parts.append(o)
    return o


def ball(at, size, m, turn=(0, 0, 0)):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=24, ring_count=14, location=at, rotation=turn)
    bpy.context.object.scale = size
    return done(bpy.context.object, m)


def box(at, size, m, turn=(0, 0, 0), round_=0.02):
    bpy.ops.mesh.primitive_cube_add(size=1, location=at, rotation=turn)
    o = bpy.context.object
    o.scale = size
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    b = o.modifiers.new('b', 'BEVEL')
    b.width, b.segments = round_, 2
    return done(o, m, False)


def rod(a, b, r, m, r2=None):
    a, b = Vector(a), Vector(b)
    bpy.ops.mesh.primitive_cone_add(vertices=16, radius1=r, radius2=r if r2 is None else r2, depth=(b - a).length, location=(a + b) / 2)
    bpy.context.object.rotation_euler = (b - a).to_track_quat('Z', 'Y').to_euler()
    return done(bpy.context.object, m)


def curve(points, r, m):
    c = bpy.data.curves.new('c', 'CURVE')
    c.dimensions, c.bevel_depth, c.bevel_resolution, c.use_fill_caps = '3D', r, 4, True
    s = c.splines.new('BEZIER')
    s.bezier_points.add(len(points) - 1)
    for p, at in zip(s.bezier_points, points):
        p.co, p.handle_left_type, p.handle_right_type = at, 'AUTO', 'AUTO'
    o = bpy.data.objects.new('c', c)
    bpy.context.collection.objects.link(o)
    bpy.ops.object.select_all(action='DESELECT')
    o.select_set(True)
    bpy.context.view_layer.objects.active = o
    bpy.ops.object.convert(target='MESH')
    return done(bpy.context.object, m)


def ear(x, y, z, m, lean, size=0.13):
    bpy.ops.mesh.primitive_cone_add(vertices=4, radius1=size, radius2=.01, depth=size * 1.9, location=(x, y, z), rotation=(0, lean, math.pi / 4))
    return done(bpy.context.object, m, False)


def keep(name):
    """Joins what was made since the last one, and writes it down."""
    bpy.ops.object.select_all(action='DESELECT')
    for o in parts:
        bpy.context.view_layer.objects.active = o
        for mod in list(o.modifiers):
            bpy.ops.object.modifier_apply(modifier=mod.name)
        o.select_set(True)
    bpy.ops.object.join()
    o = bpy.context.object
    o.name = o.data.name = name
    bpy.context.scene.cursor.location = (0, 0, 0)
    bpy.ops.object.origin_set(type='ORIGIN_CURSOR')
    bpy.ops.object.transform_apply(location=False, rotation=True, scale=True)
    print(name, 'triangles', sum(len(p.vertices) - 2 for p in o.data.polygons), 'size', tuple(round(v, 2) for v in o.dimensions))
    bpy.ops.object.select_all(action='DESELECT')
    o.select_set(True)
    bpy.ops.export_scene.gltf(filepath=os.path.join(HERE, name + '.glb'), use_selection=True, export_apply=True)
    parts.clear()
    return o


# ---- A toy dog on its foot. Larger than on a dashboard, or nobody would see it from a cab
rod((0, 0, 0), (0, 0, .07), .42, DARK)
ball((0, .1, .42), (.3, .42, .28), FUR)
ball((0, -.12, .36), (.2, .24, .22), CREAM)
for x in (-.17, .17):
    rod((x, -.27, .06), (x, -.2, .4), .075, FUR)
    ball((x, -.31, .1), (.09, .13, .06), CREAM)
    ball((x * 1.4, .3, .2), (.12, .2, .16), FUR)
rod((0, -.16, .56), (0, -.22, .72), .16, RED, .15)
ball((0, -.36, .6), (.05, .03, .06), GOLD)
ball((0, -.28, .9), (.25, .26, .22), FUR)
ball((0, -.5, .83), (.13, .15, .1), CREAM)
ball((0, -.65, .87), (.05, .04, .04), DARK)
for x in (-1, 1):
    ball((x * .25, -.22, .84), (.06, .13, .2), DARK, (0, x * .25, 0))
    ball((x * .1, -.5, .97), (.04, .03, .045), DARK)
curve([(0, .48, .45), (0, .62, .6), (0, .6, .78)], .05, FUR)
keep('find_dog')

# ---- A cat that sits with its tail round its feet
ball((0, .1, .3), (.24, .3, .3), TABBY)
ball((0, -.02, .5), (.17, .19, .28), TABBY)
ball((0, -.13, .46), (.1, .1, .2), CREAM)
for x in (-.09, .09):
    rod((x, -.17, .03), (x, -.12, .42), .05, TABBY)
    ball((x, -.21, .045), (.06, .09, .045), CREAM)
    ball((x * 2.1, .06, .13), (.1, .2, .13), TABBY)
ball((0, -.13, .84), (.17, .16, .145), TABBY)
ball((0, -.26, .79), (.075, .06, .05), CREAM)
ball((0, -.315, .815), (.018, .012, .012), PINK)
for x in (-1, 1):
    ear(x * .1, -.1, 1.0, TABBY, x * .2)
    ball((x * .068, -.262, .87), (.034, .02, .036), EYE)
    ball((x * .068, -.281, .87), (.009, .006, .03), DARK)
    for k in range(3):
        rod((x * .05, -.3, .785 - k * .012), (x * .24, -.32, .81 - k * .035), .004, CREAM)
for z, w, d in ((.62, .16, .185), (.5, .19, .24), (.38, .225, .29)):
    ball((0, .09, z), (w * 1.03, d * .98, .025), STRIPE)
curve([(.08, .36, .1), (.3, .28, .06), (.33, -.02, .06), (.2, -.26, .07), (.05, -.33, .08)], .05, TABBY)
ball((.05, -.33, .08), (.055, .07, .055), STRIPE)
keep('find_cat')

# ---- A street sign from before lift, on what is left of its bracket. Its back is on the wall
box((0, -.05, 0), (.25, .1, .9), RUST)
rod((0, -.05, .25), (0, -.45, .25), .035, RUST)
rod((0, -.05, -.25), (0, -.45, -.25), .035, RUST)
box((0, -.48, 0), (2.3, .06, .62), RUST, (0, .06, 0))
box((0, -.52, 0), (2.18, .04, .5), ENAMEL, (0, .06, 0))
for z in (-.2, .2):
    box((0, -.545, z), (2.04, .02, .025), LETTER, (0, .06, 0), .004)
bpy.ops.object.text_add(location=(0, -.545, -.02), rotation=(math.pi / 2, 0, 0))
t = bpy.context.object
t.data.body, t.data.size, t.data.extrude, t.data.align_x, t.data.align_y = 'OLD ST', .32, .008, 'CENTER', 'CENTER'
t.rotation_euler = (math.pi / 2, .06, 0)
bpy.ops.object.convert(target='MESH')
done(bpy.context.object, LETTER, False)
for x, z, s in ((-.85, -.12, .13), (.7, .15, .1), (.98, -.1, .15), (-.3, .2, .07)):
    ball((x, -.535, z), (s, .015, s * .7), RUST)
keep('find_sign')

# ---- A home-made booster on its mast, with a lamp that is seen from far away
box((0, 0, .1), (1.4, 1.4, .2), STEEL)
rod((0, 0, .1), (0, 0, 6), .07, STEEL, .04)
for a in range(3):
    c, s = math.cos(a * 2.094), math.sin(a * 2.094)
    rod((c * 1.6, s * 1.6, .05), (0, 0, 4), .015, STEEL)
    box((c * 1.6, s * 1.6, .05), (.25, .25, .1), RUST)
box((0, -.3, 1.6), (.9, .5, 1.1), BOX)
box((0, -.57, 1.75), (.7, .05, .5), DARK)
for x in (-.22, 0, .22):
    rod((x, -.55, 1.27), (x, -.62, 1.27), .07, STEEL)
box((0, -.3, 2.2), (1.0, .62, .06), RUST)
curve([(.4, -.3, 1.1), (.6, -.1, .7), (.3, .1, .3), (.1, .1, .2)], .03, DARK)
for z, w in ((3.2, 1.5), (3.9, 1.25), (4.6, 1.0), (5.3, .8)):
    rod((-w, 0, z), (w, 0, z), .025, STEEL)
rod((0, -.5, 4.25), (0, .5, 4.25), .03, STEEL)
bpy.ops.mesh.primitive_uv_sphere_add(segments=24, ring_count=12, radius=.55, location=(0, -.6, 2.9))
d = bpy.context.object
d.scale = (1, .3, 1)
done(d, LETTER)
rod((0, -.6, 2.9), (0, -1.0, 2.9), .02, STEEL)
ball((0, 0, 6.08), (.16, .16, .2), LAMP)
keep('find_booster')

# ---- One picture to look at
for i, o in enumerate(o for o in bpy.data.objects if o.name.startswith('find_')):
    o.location = {'find_dog': (-1.3, 0, 0), 'find_cat': (0, 0, 0), 'find_sign': (.2, 1.2, 1.7), 'find_booster': (3.3, 2, 0)}[o.name]
bpy.ops.mesh.primitive_plane_add(size=40)
bpy.context.object.data.materials.append(paint('Floor', (.2, .22, .25)))
bpy.ops.object.light_add(type='SUN', rotation=(.8, .3, .4))
bpy.context.object.data.energy = 4
w = bpy.data.worlds.new('w')
bpy.context.scene.world = w
w.use_nodes = True
next(n for n in w.node_tree.nodes if n.type == 'BACKGROUND').inputs[0].default_value = (.3, .35, .45, 1)
bpy.ops.object.camera_add(location=(.9, -7.5, 2.6))
cam = bpy.context.object
cam.rotation_euler = (Vector((.9, 0, 1.6)) - cam.location).to_track_quat('-Z', 'Y').to_euler()
cam.data.lens = 38
s = bpy.context.scene
s.camera, s.render.resolution_x, s.render.resolution_y, s.render.filepath = cam, 1280, 960, os.path.join(HERE, 'finds.jpg')
s.render.image_settings.file_format = 'JPEG'
s.cycles.samples = 24
s.render.engine = 'CYCLES'
bpy.ops.render.render(write_still=True)
