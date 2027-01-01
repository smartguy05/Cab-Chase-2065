"""The two landings of Tangle Market, between the stalls of tools/middles/market. Run: blender -b -P tools/rooms/market.py [-- --picture FILE]. Writes market.glb.
x to the right, y the way in, z up. The front edge is at y = 0. A gangway leads back to a door in the house that the market hangs from, LONG behind the edge."""
import math
import pathlib
import sys

import bpy

HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from stops import crate, rng, write
from zigzags import blank

LONG = 11.4


def landing(name, title, under):
    r = blank(name)
    r.box(0, 2, -.3, 5.2, 4, .3, 'Wood')
    r.box(0, -.02, -.34, 5.3, .12, .36, 'Teal')
    for k in range(9):
        r.box(-2.3+k*.575, 2, 0, .5, 3.96, .03, 'Dark wood' if k % 3 == 1 else 'Wood')
    for x in (-2.5, 2.5):
        for y in (.15, 3.85):
            r.rod((x, y, -.3), (x, y, 8), .05, 'Iron', n=6)
            r.rod((x, y, 0), (x, y, 1.15), .08, 'Brass', n=8)
        for h in (.55, 1.1):                    # Rope rails that hang a little
            for k in range(6):
                sag = lambda q: h-.12*math.sin(math.pi*q)
                r.rod((x, .15+3.7*k/6, sag(k/6)), (x, .15+3.7*(k+1)/6, sag((k+1)/6)), .03, 'String', n=5)
    r.box(0, .2, 3.1, 4.9, .14, .95, 'Teal')
    for z in (3.05, 4.05):
        r.box(0, .17, z, 5, .22, .07, 'Brass')
    write(r, title, 0, .1, 3.68, .46, 'Warm lamp', 'Serif', 4.5)
    write(r, under, 0, .1, 3.28, .2, 'Cream', 'Sans', 4.5)
    for k in range(5):
        x = -2.2+k*1.1
        r.rod((x, .2, 3.05), (x, .2, 2.85), .012, 'Iron', n=5)
        r.ball(x, .2, 2.65, .2, 'Paper lantern' if k % 2 else 'Warm lamp', 1.15, 12)
    # The gangway, on ropes, and the door in the house
    for k in range(18):
        r.box(0, 4.2+k*.4, -.12-.16*math.sin(math.pi*(k+.5)/18), 1.7, .34, .07, 'Wood' if k % 4 else 'Dark wood')
    for x in (-.9, .9):
        for h in (0, .55, 1.05):
            for k in range(8):
                sag = lambda q: h-.1-.2*math.sin(math.pi*q)
                r.rod((x, 4+7.3*k/8, sag(k/8)), (x, 4+7.3*(k+1)/8, sag((k+1)/8)), .035, 'String', n=5)
        for k in range(1, 8):
            r.rod((x, 4+7.3*k/8, -.25), (x, 4+7.3*k/8, .9), .02, 'String', n=5)
    r.box(0, LONG-.25, -.3, 3, .5, 3.9, 'Dark wood')
    r.box(0, LONG-.53, 0, 1.7, .1, 2.6, 'Teal')
    r.box(0, LONG-.6, 1.5, 1, .05, .8, 'Curtain glow')
    r.ball(.6, LONG-.62, 1.15, .07, 'Brass', n=8)
    r.ball(0, LONG-.75, 3.1, .17, 'Warm lamp', n=10)
    crate(r, 1.9, 2.9, .03, .8)
    crate(r, 1.85, 2.95, .6, .65)
    crate(r, 1.9, 1.9, .03, .6)
    for k in range(7):                          # Melons
        a = k*math.tau/6
        r.ball(1.85+(.17*math.cos(a) if k < 6 else 0), 2.95+(.14*math.sin(a) if k < 6 else 0), 1.1+(.1 if k == 6 else 0), .13, 'Green' if k % 2 else 'Mustard', n=10)
    r.rod((-2.1, 3.2, .03), (-2.1, 3.2, .75), .3, 'Ply', .34, 14)
    for k in range(5):
        r.rod((-2.1+.1*k-.2, 3.2, .5), (-2.25+.14*k-.1, 3.3, 1.7+.1*(k % 2)), .05, ('Red', 'Blue', 'Cream', 'Mustard', 'Teal')[k], n=8)
    return r


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    made = []
    for name, title, under in (('market_upper', 'UPPER STALLS', 'mind the gap. it moves'), ('market_north', 'NORTH GATE', 'no melons beyond this point')):
        rng.seed(name)
        made.append(landing(name, title, under).finish())
        print(name, len(made[-1].data.polygons), 'faces')
    bpy.ops.export_scene.gltf(filepath=str(HERE/'market.glb'), export_apply=True, export_yup=True)
    if '--picture' in sys.argv:
        made[1].location.x = 9
        scene = bpy.context.scene
        scene.world = bpy.data.worlds.new('w')
        scene.world.use_nodes = True
        next(n for n in scene.world.node_tree.nodes if n.type == 'BACKGROUND').inputs[0].default_value = (.5, .55, .65, 1)
        sun = bpy.data.objects.new('s', bpy.data.lights.new('s', 'SUN'))
        sun.data.energy, sun.rotation_euler = 2.5, (.8, .25, .4)
        cam = bpy.data.objects.new('c', bpy.data.cameras.new('c'))
        cam.location, cam.rotation_euler = (-1, -12, 6), (math.radians(72), 0, math.radians(-22))
        for o in (sun, cam):
            scene.collection.objects.link(o)
        scene.camera = cam
        scene.render.resolution_x, scene.render.resolution_y = 1400, 800
        scene.render.filepath = sys.argv[-1]
        bpy.ops.render.render(write_still=True)
