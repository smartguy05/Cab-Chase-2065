"""What hangs on the walls of the zigzags and of the Sideways Lift. Run: blender -b -P tools/rooms/zigzags.py. Writes zigzags.glb.
Each piece is 10 m wide and 10 m high, with its middle at 0, 0, 0. x to the right, y into the wall: its front is at y = 0 and the wall at DEEP. Two of each kind, a and b."""
import math
import pathlib
import random
import sys

import bpy

HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import build
from build import Room

DEEP = 1.0
build.PAINTS.update({
    'Rust': ((.2, .065, .02), .85, .2, 0), 'Wet stone': ((.05, .052, .045), .25, 0, 0), 'Algae': ((.035, .075, .02), .4, 0, 0), 'Brown water': ((.028, .024, .014), .06, 0, 0),
    'Foam': ((.34, .31, .24), .9, 0, 0), 'Green glow': ((.12, 1, .3), .5, 0, 2.5), 'Frost': ((.72, .84, .9), .45, 0, 0), 'Ice': ((.45, .68, .8), .12, 0, .12), 'Soil': ((.045, .026, .014), .98, 0, 0),
    'Root': ((.16, .095, .05), .9, 0, 0), 'Clay': ((.34, .12, .05), .8, 0, 0), 'Marble': ((.66, .64, .58), .25, 0, 0), 'Clear water': ((.05, .2, .22), .03, 0, .05), 'Bark': ((.085, .055, .035), .95, 0, 0),
    'Crown': ((.05, .16, .03), .85, 0, 0), 'Crown light': ((.12, .26, .05), .85, 0, 0), 'Crown dark': ((.022, .085, .022), .9, 0, 0), 'Blossom': ((.75, .3, .4), .8, 0, 0), 'Back of a board': ((.07, .066, .06), .85, 0, 0),
    'Light leak': ((.55, .8, 1), .5, 0, 5), 'Pink leak': ((1, .2, .5), .5, 0, 5), 'Ply': ((.27, .17, .085), .85, 0, 0), 'Dead lamp': ((.16, .17, .15), .3, 0, 0), 'Blue lamp': ((.12, .4, 1), .5, 0, 3)})
rng = random.Random(7)


def blank(name):
    r = Room.__new__(Room)
    r.name, r.mesh, r.paints, r.people, r.lights, r.solid, r.h = name, build.bmesh.new(), [], [], [], [], 0
    return r


def back(r, paint, y=.9):
    r.box(0, y+(DEEP-y)/2, -5, 10, DEEP-y, 10, paint)


def leaves(r, x, y, z, s, paint):
    """A clump of leaves round a dark middle. Each leaf is seen from both sides."""
    r.ball(x, y, z, s*.62, 'Crown dark', .8, 10)
    for k in range(int(150*s*s)+50):
        up, turn = rng.uniform(-1, 1), rng.uniform(0, math.tau)
        flat = math.sqrt(1-up*up)
        n = build.Vector((flat*math.cos(turn), flat*math.sin(turn), up))
        at = build.Vector((x, y, z))+build.Vector((n.x*s, n.y*s, n.z*s*.8))*rng.uniform(.62, 1)
        n = (n+build.Vector([rng.uniform(-.7, .7) for _ in range(3)])).normalized()
        a = n.cross(build.Vector((rng.uniform(-1, 1), rng.uniform(-1, 1), rng.uniform(-1, 1)))).normalized()
        b, w = n.cross(a), rng.uniform(.07, .13)
        for side in (1, -1):
            shape = [at+a*w*1.5, at+b*w*.6+n*.02, at-a*w*1.5, at-b*w*.6+n*.02]
            face = r.mesh.faces.new([r.mesh.verts.new(q) for q in shape[::side]])
            r._paint([face], paint if rng.random() < .8 else 'Crown')


def lump(r, x, y, z, s, paint):
    """A clod, round and uneven."""
    m = build.Matrix.Translation((x, y, z)) @ build.Matrix.Diagonal((1, .8, rng.uniform(.6, .8), 1))
    made = build.bmesh.ops.create_uvsphere(r.mesh, u_segments=22, v_segments=14, radius=s, matrix=m)
    p = [rng.uniform(0, 9) for _ in range(3)]
    for v in made['verts']:
        q = v.co
        v.co += (q-build.Vector((x, y, z)))*.16*(math.sin(q.x*7+p[0])+math.sin(q.z*9+p[1])+math.sin(q.y*8+q.x*3+p[2]))*.6
    faces = {f for v in made['verts'] for f in v.link_faces}
    r._paint(faces, paint)
    for f in faces:
        f.smooth = True


def plant(r, x, y, z, s=.35):
    r.rod((x, y, z), (x, y, z+s*.8), s*.35, 'Clay', s*.5, 10)
    for k in range(7):
        a = k*2.4
        r.rod((x, y, z+s*.7), (x+math.cos(a)*s*.8, y+math.sin(a)*s*.35, z+s*(1.7+.5*math.sin(k*4))), .07, 'Green', .01, 5)


def bicycle(r, x, y, z):
    for s in (-.55, .55):
        for k in range(14):
            a, b = k*math.tau/14, (k+1)*math.tau/14
            r.rod((x+s+.34*math.cos(a), y, z+.36+.34*math.sin(a)), (x+s+.34*math.cos(b), y, z+.36+.34*math.sin(b)), .025, 'Iron', n=5)
    for a, b in (((-.55, .36), (-.2, .85)), ((-.2, .85), (.4, .85)), ((.4, .85), (0, .36)), ((0, .36), (-.2, .85)), ((-.55, .36), (0, .36)), ((.4, 1), (.55, .36))):
        r.rod((x+a[0], y, z+a[1]), (x+b[0], y, z+b[1]), .025, 'Red', n=5)
    r.box(x-.22, y, z+.9, .26, .14, .06, 'Dark wood')


def boards(r, v):
    """The dark side of the adverts, where people live."""
    back(r, 'Back of a board')
    for i in range(4):                         # Sheets of ply, with light between them
        for j in range(3):
            r.box(-3.75+i*2.5, .86, -4.95+j*3.33, 2.38, .06, 3.2, 'Ply' if (i*3+j+v) % 4 else 'Iron')
    for i in range(3):
        r.box(-2.5+i*2.5, .87, -5, .05, .05, 10, 'Light leak' if (i+v) % 2 else 'Pink leak')
    for x in (-4.6, -1.6, 1.6, 4.6):           # What holds the advert up
        r.box(x, .62, -5, .16, .3, 10, 'Iron')
    for z in (-3.2, 1.8):
        for x in (-3.1, 3.1):
            r.rod((x-1.45, .5, z), (x+1.45, .5, z+3.1), .05, 'Rust', n=6)
            r.rod((x+1.45, .5, z), (x-1.45, .5, z+3.1), .05, 'Rust', n=6)
    for z in (-4.0, .6) if v else (-1.7, 2.9):  # Walkways with front doors
        r.box(0, .45, z, 10, .9, .12, 'Iron')
        for h in (.55, 1.05):
            r.rod((-5, .06, z+h), (5, .06, z+h), .03, 'Steel', n=6)
        for k in range(6):
            r.rod((-4.9+k*1.96, .06, z), (-4.9+k*1.96, .06, z+1.05), .03, 'Steel', n=6)
        for x, c in ((-3.3, 'Red'), (.1, 'Teal'), (3.3, 'Mustard')):
            c = rng.choice(('Red', 'Teal', 'Mustard', 'Blue', 'Green'))
            r.box(x, .76, z+.12, 1.15, .1, 2.15, 'Dark wood')
            r.box(x, .70, z+.12, .95, .1, 2.02, c)
            r.ball(x+.35, .63, z+1.1, .05, 'Brass', n=8)
            r.box(x, .645, z+1.45, .5, .03, .4, 'Warm lamp' if rng.random() < .6 else 'Glass')
            r.ball(x, .62, z+2.5, .11, 'Warm lamp' if rng.random() < .75 else 'Dead lamp', n=8)
            r.box(x, .5, z+.12, .9, .4, .03, 'Hedge dark')
            plant(r, x+.85, .5, z+.12, rng.uniform(.3, .5))
        bicycle(r, -1.6 if v else 1.7, .3, z+.12)


def condenser(r, v):
    """Cold pipes of the Pumphouse, white with frost."""
    back(r, 'Iron')
    for k in range(9):
        z = -4.5+k*1.12
        cold = k >= (3 if v else 5)
        r.rod((-5, .45, z), (5, .45, z), .33, 'Frost' if cold else 'Copper', n=14)
        for x in (-3.3, 0, 3.3):
            r.rod((x-.08, .45, z), (x+.08, .45, z), .4, 'Steel', n=14)
        if cold:
            for i in range(9):
                x = rng.uniform(-4.8, 4.8)
                r.rod((x, .35, z-.28), (x, .35, z-.28-rng.uniform(.25, .8)), .05, 'Ice', .005, 6)
    for x in (-4.2, 4.2) if v else (-1.6, 1.6):  # Headers
        r.rod((x, .36, -5), (x, .36, 5), .36, 'Teal', n=16)
        for z in (-3, 0, 3):
            r.rod((x, .36, z-.1), (x, .36, z+.1), .43, 'Brass', n=16)
    x = 0 if v else 3.3                        # The window of the rehearsal hall, and a wheel
    r.box(x, .5, -3.6, 2.3, .8, 1.9, 'Dark wood')
    r.box(x, .09, -3.45, 2, .03, 1.6, 'Warm lamp')
    for s in (-.5, 0, .5):
        r.box(x+s*1.33, .06, -3.45, .06, .05, 1.6, 'Dark wood')
    for i in range(4):
        r.ball(x-.66+i*.45, .07, -2.75-.08*(i % 2), .15, 'Dark wood', n=8)
        r.box(x-.66+i*.45, .07, -3.45, .34, .03, .55, 'Dark wood')
    for k in range(10):
        a, b = k*math.tau/10, (k+1)*math.tau/10
        r.rod((-3+.55*math.cos(a), .05, 1.3+.55*math.sin(a)), (-3+.55*math.cos(b), .05, 1.3+.55*math.sin(b)), .05, 'Red', n=6)
        if k % 2:
            r.rod((-3, .05, 1.3), (-3+.55*math.cos(a), .05, 1.3+.55*math.sin(a)), .03, 'Red', n=5)
    r.box(3.2, .12, 3.9, 1.6, .08, .5, 'Blue lamp' if v else 'Dead lamp')


def ramps(r, v):
    """Floors of the old car park."""
    back(r, 'Glass')
    for j in range(3):
        z = -5+j*3.4
        r.box(0, .5, z, 10, 1, .5, 'Concrete')
        r.box(0, .1, z+.5, 10, .2, .85, 'Concrete')
        for i in range(10):
            r.box(-4.5+i, -.0, z+.62, .5, .03, .5, 'Mustard' if (i+j) % 2 else 'Iron', 0)
        for x in (-3.6, 0, 3.6):
            r.box(x, .55, z+.5, .6, .6, 2.9, 'Concrete')
        r.box(1.8, .55, z+3.25, 1.8, .18, .1, 'White lamp' if (j+v) % 3 == 0 else 'Dead lamp')
        r.box(-1.8, .55, z+3.25, 1.8, .18, .1, 'Dead lamp')
    z = -1.0 if v else 2.3                     # An arrow up, or down
    for s in (-1, 1):
        r.rod((-1.8+s*.9, -.0, z+(-.1 if v else 1.1)), (-1.8, -.0, z+(.9 if v else .1)), .1, 'Mustard', n=6)
    r.rod((-1.8, -.0, z-.6), (-1.8, -.0, z+1.6), .1, 'Mustard', n=6)
    for k in range(3):
        x = rng.uniform(-4.5, 4.5)
        r.box(x, .09, -5+rng.randint(0, 2)*3.4+1.4, rng.uniform(.5, 1.2), .03, rng.uniform(.3, .7), 'Algae')


def weir(r, v):
    """Steps with the water coming down."""
    back(r, 'Wet stone')
    for j in range(4):
        z, deep = -5+j*2.5, .9-.16*j
        r.box(0, 1-deep/2, z, 10, deep, 2.0, 'Wet stone')
        r.box(0, 1-deep/2-.02, z+2.0, 10, deep+.1, .22, 'Algae')
        for k in range(6):                      # Water over the lip
            if (k*3+j+v) % 4 == 0:
                continue
            x = -4.2+k*1.68
            r.box(x, 1-deep-.06, z, 1.45, .05, 2.2, 'Brown water')
            for i in range(3):
                r.box(x-.45+i*.42+rng.uniform(-.1, .1), 1-deep-.09, z+rng.uniform(0, .4), rng.uniform(.06, .2), .03, rng.uniform(1, 1.8), 'Foam')
            r.ball(x, 1-deep-.05, z+.05, .42, 'Foam', .35, 8)
    for x in (-3.2, 3.2) if v else (0,):
        r.rod((x, .05, 3.3), (x, .95, 3.3), .6, 'Rust', n=16)
        r.rod((x, .03, 3.3), (x, .1, 3.3), .48, 'Iron', n=16)
        r.ball(x, .15, 4.35, .16, 'Green glow', n=8)


def underside(r, v):
    """Below the Croquet Lawn: soil, roots, pipes and lost balls."""
    back(r, 'Soil', .75)
    for k in range(26):
        lump(r, rng.uniform(-4.5, 4.5), .85, rng.uniform(-4.5, 4.5), rng.uniform(.4, .85), 'Soil')
    for z in (-2.8, 2.2) if v else (-.4, 3.6):
        r.rod((-5, .45, z), (5, .45, z), .28, 'Clay', n=12)
        for x in (-4, -2, 0, 2, 4):
            r.rod((x-.12, .45, z), (x+.12, .45, z), .35, 'Clay', n=12)
    def root(x, y, z, a, w, n):
        for i in range(n):
            a += rng.uniform(-.5, .5)
            q = (max(-5, min(5, x+math.sin(a)*.9)), min(.85, max(.2, y+rng.uniform(-.2, .2))), max(-5, z-math.cos(a)*.9))
            r.rod((x, y, z), q, w, 'Root', w*.82, 7)
            x, y, z = q
            w *= .82
            if rng.random() < .4 and n > 3:
                root(x, y, z, a+rng.choice((-.8, .8)), w*.7, n-3)
    for k in range(6):
        root(-4.2+k*1.7+rng.uniform(-.4, .4), .55, 5, rng.uniform(-.3, .3), rng.uniform(.13, .26), 9)
    for k, c in enumerate(('Red', 'Blue', 'Mustard', 'White', 'Red', 'Green')):
        r.ball(rng.uniform(-4.5, 4.5), .22, rng.uniform(-4.5, 4.5), .17, c, n=12)
    x = 3 if v else -3                          # Where the gardener keeps a lamp, and a mallet somebody lost
    r.rod((x, .3, 1.6), (x, .3, 1.1), .02, 'Iron', n=5)
    r.ball(x, .3, .95, .2, 'Warm lamp', n=10)
    r.rod((x-2, .25, -3.6), (x-1.4, .25, -1.9), .04, 'Wood', n=6)
    r.rod((x-2.3, .25, -3.5), (x-1.7, .25, -3.7), .13, 'Wood', n=10)


def cascade(r, v):
    """Stepped fountains."""
    back(r, 'Marble')
    for x in (-4.8, 4.8):
        r.box(x, .45, -5, .4, .9, 10, 'Marble')
        r.box(x, -.0, -5, .12, .04, 10, 'Gilt')
    for j in range(4):
        x, z = (-1.9 if (j+v) % 2 else 1.9), -4.6+j*2.45
        r.rod((x, .62, z-.1), (x, .62, z+.5), .35, 'Marble', 1.0, 20)       # A bowl, half of it in the wall
        r.box(x, .5, z+.5, 3.4, .96, .18, 'Marble')
        r.box(x, .5, z+.68, 3.2, .9, .03, 'Clear water')
        r.box(x-(1.2 if (j+v) % 2 else -1.2)*-1, .06, z-1.75, .9, .03, 2.25, 'Ice')          # And over into the next
        r.ball(x, .8, z+1.5, .24, 'Gilt', n=12)
        r.rod((x, .75, z+1.5), (x, .35, z+1.42), .07, 'Gilt', n=8)
        r.rod((x, .33, z+1.42), (x, .25, z+.72), .05, 'Ice', .09, 8)
        r.ball(x+1.1, .35, z+.72, .17, 'Lily', .5, 8)
        r.ball(x-1.3, .5, z+.6, .1, 'Blue lamp' if j % 2 else 'White lamp', n=8)
    for k in range(3):
        plant(r, (3.4 if v else -3.4), .5, -4+k*3.1, .55)


def canopy(r, v):
    """Among the treetops."""
    for x in (-3.4, .3, 3.5) if v else (-2, 2.1):
        w = rng.uniform(.2, .32)
        q = (x+rng.uniform(-.5, .5), .65, 5)
        r.rod((x, .65, -5), q, w, 'Bark', w*.7, 10)
        for k in range(5):
            t = rng.uniform(.1, .9)
            a = (x+(q[0]-x)*t, .65, -5+10*t)
            b = (max(-4.8, min(4.8, a[0]+rng.choice((-1, 1))*rng.uniform(1, 2.2))), rng.uniform(.4, .8), min(4.8, a[2]+rng.uniform(.4, 1.4)))
            r.rod(a, b, w*.4, 'Bark', .04, 7)
            for i in range(4):
                s = rng.uniform(.4, .62)
                leaves(r, max(-4.4, min(4.4, b[0]+rng.uniform(-.7, .7))), max(s*.95, rng.uniform(.4, .7)), max(-4.4, min(4.4, b[2]+rng.uniform(-.5, .6))), s, rng.choice(('Crown', 'Crown', 'Crown light', 'Crown dark', 'Blossom' if v else 'Crown')))
    for k in range(22):
        s = rng.uniform(.4, .75)
        leaves(r, rng.uniform(-4.3, 4.3), 1.0, rng.uniform(-4.3, 4.3), s, rng.choice(('Crown dark', 'Crown', 'Crown dark')))
    x = -.8 if v else .2                        # A nest box
    r.box(x, .35, 1.2, .5, .45, .6, 'Wood')
    r.box(x, .33, 1.8, .66, .62, .07, 'Red')
    r.rod((x, .11, 1.55), (x, .14, 1.55), .09, 'Iron', n=10)
    r.ball(x+1.2, .25, -2.6, .13, 'Warm lamp', n=8)
    r.rod((x+1.2, .25, -2.5), (x+1.2, .5, -1.9), .015, 'Iron', n=5)


def lift(r, v):
    """A lift shaft that lies on its side: rails, cables, and the doors of floors that nobody can stand on."""
    back(r, 'Iron', .8)
    for z in (-3.9, 3.9):                       # Guide rails along the way
        r.box(0, .5, z-.14, 10, .5, .28, 'Steel')
        r.box(0, .2, z-.05, 10, .14, .1, 'Steel')
        for k in range(5):
            r.box(-4+k*2, .55, z-.35, .3, .5, .7, 'Rust')
    for k in range(4):
        r.rod((-5, .3, 1.9+k*.28), (5, .3, 1.9+k*.28), .05, 'Iron', n=6)
    # A lift door that has fallen over with its shaft: two leaves, a frame and its lamp
    x = 1.2 if v else -1.2
    r.box(x, .55, -1.75, 4.6, .5, 3.1, 'Brass')
    for s in (-1, 1):
        r.box(x, .28, -.2+s*.67-.6, 4.0, .08, 1.24, 'Teal')
        r.box(x, .24, -.2+s*.67-.1, 3.2, .04, .2, 'Brass')
    r.box(x+2.9, .6, -.7, .55, .3, 1, 'Dark wood')
    r.ball(x+2.9, .42, -.2, .16, 'Green lamp' if v else 'Red lamp', n=10)
    for k in range(4):                          # The floor in lights, also on its side
        r.box(x-3, .6, -1.5+k*.7, .5, .16, .5, 'Warm lamp' if k == (2 if v else 0) else 'Dead lamp')
    for k in range(3):
        r.box(-4+k*4, .7, -5, .22, .3, 10, 'Rust')


KINDS = (boards, condenser, ramps, weir, underside, cascade, canopy, lift)

if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    for make in KINDS:
        for v, word in enumerate('ab'):
            rng.seed(make.__name__+word)
            r = blank(f'zig_{make.__name__}_{word}')
            make(r, v)
            it = r.finish()
            low = [min(c.co[i] for c in it.data.vertices) for i in range(3)]
            high = [max(c.co[i] for c in it.data.vertices) for i in range(3)]
            print(it.name, len(it.data.polygons), 'faces', [round(q, 2) for q in low+high])
    bpy.ops.export_scene.gltf(filepath=str(HERE/'zigzags.glb'), export_apply=True, export_yup=True)
    if '--picture' in sys.argv:
        objs = [o for o in bpy.data.objects if o.type == 'MESH']
        for i, o in enumerate(objs):
            o.location = ((i % 8)*11, 0, -(i//8)*11)
        scene = bpy.context.scene
        world = bpy.data.worlds.new('w')
        scene.world = world
        world.use_nodes = True
        next(n for n in world.node_tree.nodes if n.type == 'BACKGROUND').inputs[1].default_value = .6
        next(n for n in world.node_tree.nodes if n.type == 'BACKGROUND').inputs[0].default_value = (.5, .55, .6, 1)
        sun = bpy.data.objects.new('s', bpy.data.lights.new('s', 'SUN'))
        sun.data.energy = 3
        sun.rotation_euler = (.9, .3, .5)
        cam = bpy.data.objects.new('c', bpy.data.cameras.new('c'))
        cam.data.type, cam.data.ortho_scale = 'ORTHO', 90
        cam.location, cam.rotation_euler = (38.5, -60, -2), (math.radians(87), 0, 0)
        for o in (sun, cam):
            scene.collection.objects.link(o)
        scene.camera = cam
        scene.render.resolution_x, scene.render.resolution_y = 2000, 560
        scene.render.filepath = sys.argv[-1]
        bpy.ops.render.render(write_still=True)
