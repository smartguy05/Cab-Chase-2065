"""The houses that the lit signs of the Sump hang on. Run: blender -b -P tools/rooms/sump.py. Writes sump.glb.
x to the right, y towards the wall, which is at y = 0, so whatever stands out has a y below 0. z = 0 is the middle of the front.
The game hangs the sign itself 2.6 to 3.3 m before the wall, or further where tools/grey_district/glows.py says so."""
import math
import pathlib
import sys

import bpy

HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import build
import zigzags
from zigzags import blank, rng

build.PAINTS.update({
    'Old stone': ((.13, .12, .1), .9, 0, 0), 'Tide mark': ((.045, .055, .03), .55, 0, 0), 'Violet': ((.12, .035, .2), .8, 0, 0), 'Violet lamp': ((.5, .12, 1), .5, 0, 3), 'Pink lamp': ((1, .12, .5), .5, 0, 3),
    'Turquoise lamp': ((.05, .95, .75), .5, 0, 3), 'Green tube': ((.12, 1, .16), .5, 0, 3), 'Blue glow': ((.1, .3, 1), .5, 0, 3), 'Skin': ((.42, .36, .3), .5, 0, 0), 'Parcel': ((.24, .15, .075), .9, 0, 0), 'String': ((.5, .45, .34), .9, 0, 0),
    'Car red': ((.17, .03, .02), .6, .2, 0), 'Car blue': ((.03, .07, .13), .6, .2, 0), 'Car cream': ((.3, .27, .19), .65, .1, 0), 'Car green': ((.035, .1, .06), .6, .2, 0), 'Tyre': ((.012, .012, .012), .95, 0, 0), 'Dull chrome': ((.35, .36, .35), .4, 1, 0),
    'Ticket': ((.5, .36, .12), .8, 0, 0), 'Curtain': ((.16, .012, .02), .95, 0, 0)})


def drips(r, x0, x1, top, y, n, paint='Tide mark'):
    for _ in range(n):
        r.box(rng.uniform(x0, x1), y, top-(h := rng.uniform(.5, 2.4)), rng.uniform(.06, .25), .02, h, paint)


def store():
    """EVERYTHING MUST GO. It went. 42 x 26 m, the sign 4 m above the middle."""
    r = blank('sump_store')
    W, H = 42, 26
    r.box(0, -1.1, -H/2, W, 2.2, H, 'Old stone')
    for i in range(8):                         # Tall pillars between the windows
        x = -W/2+.6+i*(W-1.2)/7
        r.box(x, -2.3, -H/2, 1.1, .4, H-2.2, 'Old stone')
        r.box(x, -2.4, H/2-3.4, 1.5, .6, .6, 'Brass')
    r.box(0, -1.5, H/2-1.9, W+.4, 3, .5, 'Old stone')
    r.box(0, -1.35, H/2-1.4, W, 2.7, 1.4, 'Violet')
    for i in range(21):
        r.ball(-W/2+1+i*2, -2.75, H/2-.7, .16, 'Violet lamp' if rng.random() < .6 else 'Dead lamp', n=8)
    # The windows at the bottom, with what is left in them. Two of them still have light
    for i in (0, 1, 2, 4, 5, 6):
        x = -W/2+.6+(i+.5)*(W-1.2)/7
        lit = i in (1, 5)
        r.box(x, -2.21, -11.6, 4.6, .03, 6.2, 'Dark wood')
        r.box(x, -2.24, -11.3, 4.3, .03, 5.6, 'Violet' if lit else 'Glass')
        if lit:
            r.box(x, -2.35, -6.0, 3.8, .2, .12, 'Violet lamp')
        for k in range(3 if lit else rng.randint(1, 2)):       # Dummies
            px = x-1.3+k*1.3+rng.uniform(-.2, .2)
            z = -11.2
            r.rod((px, -2.55, z), (px, -2.55, z+.1), .35, 'Iron', n=12)
            r.rod((px, -2.55, z+.1), (px, -2.55, z+.9), .04, 'Iron', n=6)
            r.rod((px, -2.55, z+.8), (px, -2.55, z+1.75), .2, 'Skin', .28, 10)
            r.rod((px, -2.55, z+1.75), (px, -2.55, z+1.95), .06, 'Skin', n=8)
            if k != 1:                          # One has lost its head
                r.ball(px, -2.55, z+2.1, .17, 'Skin', 1.2, 10)
            for s in (-1, 1):
                r.rod((px+s*.3, -2.55, z+1.65), (px+s*(.5+.2*k), -2.7, z+1.1+.5*(k == 2)), .05, 'Skin', n=6)
            if k == 2:
                r.rod((px, -2.55, z+2.2), (px, -2.55, z+2.45), .25, 'Red', .18, 12)
        for k in range(7):                      # An awning in stripes, and some of it is gone
            if rng.random() < .8:
                r.box(x-2+k*.67, -3.3, -5.4, .66, 2.2, .06, 'Violet' if k % 2 else 'Cream', 0, 24)
        r.rod((x-2.3, -4.3, -5.9), (x+2.3, -4.3, -5.9), .05, 'Iron', n=6)
        if i % 2 == 0:                          # A board nailed over it
            r.box(x+.4, -2.3, -9.6, 4.9, .08, .5, 'Ply', 0, 0)
            r.box(x-.3, -2.3, -8.3, 4.9, .08, .5, 'Ply', 0, 0)
    # The revolving door, stuck
    r.rod((0, -2.4, -12.9), (0, -2.4, -8.4), 2.1, 'Brass', n=28)
    for k in range(5):
        a = math.radians(200+k*35)
        r.box(2.13*math.cos(a), -2.4+2.13*math.sin(a), -12.5, 1.05, .06, 3.7, 'Glass', math.degrees(a)+90)
    r.box(0, -3.4, -8.3, 5.2, 2.6, .35, 'Brass')
    r.box(0, -4.75, -8.2, 3.4, .06, .16, 'Violet lamp')
    for i in range(7):                          # Dark windows beside the sign
        for z in (-2.7, 1.2, 5.1):
            x = -W/2+.6+(i+.5)*(W-1.2)/7
            r.box(x, -2.23, z, 3.6, .05, 2.9, 'Glass')
    drips(r, -20, 20, -4.9, -2.24, 40)
    r.box(0, -2.24, -13, W, .03, 1.5, 'Tide mark')
    # A banner that came down on one side
    r.box(-15.5, -2.9, -3.9, 9, .04, 1.1, 'Cream', 0, 0)
    r.box(-15.5, -2.93, -3.6, 7.5, .03, .45, 'Red', 0, 0)
    return r


def pictures():
    """A picture house that still has its light. 28 x 16 m, the sign in the upper half."""
    r = blank('sump_pictures')
    W, H = 30, 20
    r.box(0, -1.1, -H/2, W, 2.2, H, 'Teal')
    for s in (-1, 1):                           # Fins that step back, as picture houses had
        for k in range(4):
            r.box(s*(W/2-.5-k*.55), -1.5-.25*(3-k), -H/2+6, .4, 3-.5*k, H-6.2-k*1.1, 'Cream' if k % 2 else 'Teal')
            r.box(s*(W/2-.5-k*.55), -3.02-.0*k if k == 0 else -2.9+k*.38, -H/2+6.5, .1, .06, H-7.5-k*1.1, 'Turquoise lamp' if k in (0, 2) else 'Dead lamp')
    r.box(0, -3.1, -4.4, W-2, 4.4, .9, 'Cream')       # The roof over the steps, with bulbs under it
    r.box(0, -5.35, -4.3, W-2.4, .08, .7, 'Iron')
    for i in range(27):
        r.ball(-13+i, -5.42, -3.95, .15, 'Turquoise lamp' if rng.random() < .65 else 'Dead lamp', n=8)
        if i % 3 == 0:
            for y in (-2.8, -4.2):
                r.ball(-13+i, y, -4.45, .17, 'Turquoise lamp' if rng.random() < .5 else 'Dead lamp', n=8)
    for x in (-10.5, -3.7, 3.7, 10.5):
        r.rod((x, -4.6, -H/2), (x, -4.6, -4.4), .38, 'Cream', n=20)
        r.rod((x, -4.6, -H/2), (x, -4.6, -H/2+.8), .55, 'Tide mark', n=20)
    for k in range(3):                          # Steps
        r.box(0, -2.2-(2-k)*.45, -H/2+k*.3, W-3, 3.6-k*.9, .3, 'Old stone')
    for x in (-7, 0, 7):                        # Doors with round windows, and a ticket box
        for s in (-.95, .95):
            r.box(x+s, -2.3, -H/2+.9, 1.8, .16, 3.6, 'Curtain')
            r.rod((x+s, -2.36, -H/2+3.2), (x+s, -2.42, -H/2+3.2), .42, 'Brass', n=18)
            r.rod((x+s, -2.38, -H/2+3.2), (x+s, -2.45, -H/2+3.2), .34, 'Glass', n=18)
            r.box(x+s*.35, -2.45, -H/2+1.9, .08, .12, 1.3, 'Brass')
    r.rod((3.55, -3.1, -H/2+.9), (3.55, -3.1, -H/2+3.6), .95, 'Cream', n=12)
    r.rod((3.55, -3.1, -H/2+2.2), (3.55, -3.1, -H/2+3.1), .98, 'Warm lamp', n=12)
    r.rod((3.55, -3.1, -H/2+3.6), (3.55, -3.1, -H/2+3.9), 1.15, 'Brass', .5, 12)
    for x in (-10.5, -3.6, 10.5):               # Frames for pictures of what was on, and one still hangs
        r.box(x, -2.28, -H/2+1.5, 1.9, .1, 2.8, 'Brass')
        r.box(x, -2.35, -H/2+1.65, 1.6, .05, 2.5, 'Ticket' if x == 10.5 else 'Glass')
    r.ball(10.5, -2.38, -H/2+3.1, .5, 'Car red', .9, 12)
    r.box(10.5, -2.4, -H/2+1.9, 1.2, .04, .3, 'Cream')
    r.box(0, -1.4, H/2-.9, W-4, 2.9, .9, 'Cream')
    drips(r, -14, 14, -4.4, -5.4, 20)
    return r


def car(r, x, z, paint, flat):
    """The nose of a car from when they had wheels. It looks out over the edge."""
    y = -4.55
    r.box(x, y+2.0, z+.45, 1.85, 4.0, .62, paint)
    r.box(x, y+2.7, z+1.07, 1.6, 2.2, .55, 'Glass')
    r.box(x, y+2.8, z+1.6, 1.5, 1.8, .08, paint)
    for s in (-1, 1):
        r.ball(x+s*.62, y+.02, z+.82, .17, 'Dull chrome', n=10)
        r.ball(x+s*.62, y-.07, z+.82, .12, 'Dead lamp', n=8)
        r.ball(x+s*.78, y+.9, z+.85, .42, paint, .8, 10)
        r.rod((x+s*.72, y+.9, z+.34), (x+s*.95, y+.9, z+.34), .34 if not flat else .27, 'Tyre', n=14)
    r.box(x, y-.06, z+.42, 1.75, .12, .16, 'Dull chrome')
    r.box(x, y-.02, z+.62, .8, .06, .28, 'Dull chrome')


def carpark():
    """Six of its nine floors of ground cars. 16 x 20 m and 5 m deep. The game hangs the lamps, 3.5 m apart."""
    r = blank('sump_carpark')
    W, H = 16, 20
    r.box(0, -.1, -H/2, W, .2, H, 'Iron')
    colours = ['Car red', 'Car blue', 'Car cream', 'Car green']
    for j in range(10):
        z = -H/2+j*3.5-.55
        if z+.5 > H/2:
            break
        r.box(0, -2.5, max(-H/2, z), W, 5, .4, 'Concrete')
        if z+3.5 > H/2:
            continue
        r.box(0, -4.95, z+.4, W, .1, .32, 'Rust')
        for k in range(5):
            r.rod((-7.5+k*3.75, -4.95, z+.4), (-7.5+k*3.75, -4.95, z+1.2), .05, 'Rust', n=6)
        r.rod((-7.6, -4.95, z+1.15), (7.6, -4.95, z+1.15), .05, 'Rust', n=6)
        for i, x in enumerate((-5.9, -3.2, -.9 if False else -.5, 2.2, 4.9)):
            if rng.random() < .86:
                car(r, x+rng.uniform(-.1, .1), z+.4, rng.choice(colours), rng.random() < .5)
        if j in (2, 6):
            drips(r, -7.5, 7.5, z+.1, -5.02, 8, 'Algae')
    for x in (-7.7, 7.7):
        for y in (-4.6, -.5):
            r.box(x, y, -H/2, .55, .6, H, 'Concrete')
    r.box(0, -5.04, -H/2+.15, 5, .06, .9, 'Mustard')     # A bar that says how high a car may be
    for k in range(5):
        r.box(-2+k, -5.08, -H/2+.15, .45, .03, .9, 'Iron')
    return r


def onair():
    """ON AIR over a locked door. 20 x 14 m, and what makes the music above it."""
    r = blank('sump_onair')
    W, H = 20, 14
    r.box(0, -1.1, -H/2, W, 2.2, H, 'Iron')
    for i in range(20):                         # Iron sheets with seams
        r.box(-9.5+i, -2.24, -H/2, .07, .08, H, 'Steel' if i % 4 == 0 else 'Rust')
    for z in (-6.6, -1.3, 6.3):
        r.box(0, -2.3, z, W, .2, .3, 'Rust')
    r.box(0, -2.5, -H/2, 4.4, .6, 5, 'Rust')    # The door, with three locks and a chain
    r.box(0, -2.84, -H/2+.2, 3.6, .1, 4.5, 'Teal')
    for s in (-1, 1):
        for z in (-6, -4.6, -3.2):
            r.ball(s*1.55, -2.92, z, .11, 'Brass', n=8)
        for k in range(12):
            t, u = k/12, (k+1)/12
            r.rod((s*(1.5-3*t), -2.98, -5.9+2.7*t), (s*(1.5-3*u), -2.98, -5.9+2.7*u), .07, 'Steel', n=6)
    for z in (-5.4, -4.5, -3.6):
        r.box(.25, -3.05, z, .5, .2, .6, 'Brass')
    r.rod((0, -2.9, -2.9), (0, -3.0, -2.9), .3, 'Glass', n=16)       # A spyhole with light behind it
    r.rod((0, -2.95, -2.9), (0, -3.04, -2.9), .2, 'Pink lamp', n=16)
    for s in (-1, 1):                           # Loudspeakers
        for z, size in ((-6.3, 1.2), (-3.4, .8)):
            r.box(s*5.2, -2.7, z, 3, .9, 2.7, 'Dark wood')
            r.rod((s*5.2, -3.1, z+1.35), (s*5.2, -3.2, z+1.35), size, 'Steel', n=24)
            r.rod((s*5.2, -3.15, z+1.35), (s*5.2, -3.24, z+1.35), size*.88, 'Iron', n=24)
            r.ball(s*5.2, -3.15, z+1.35, size*.35, 'Steel', .9, 12)
        r.rod((s*8.3, -2.6, -H/2), (s*8.3, -2.6, H/2), .16, 'Copper', n=10)
        r.rod((s*8.8, -2.5, -H/2), (s*8.8, -2.5, H/2), .1, 'Rust', n=10)
    r.ball(3.2, -2.9, -2.0, .2, 'Pink lamp', n=10)
    r.box(-3.1, -2.45, -4.6, .8, .3, 1.2, 'Brass')  # A letter box for requests
    r.box(-3.1, -2.63, -3.9, .5, .04, .1, 'Iron')
    return r


def post():
    """The Sorting Office: one lamp upstairs, and letters nobody fetched. 16 x 14 m, the window 3 m above the middle."""
    r = blank('sump_post')
    W, H = 16, 14
    r.box(0, -1.1, -H/2, W, 2.2, H, 'Brick' if 'Brick' in build.PAINTS else 'Car red')
    for x in (-7.5, -2.6, 2.6, 7.5):
        r.box(x, -2.3, -H/2, .9, .4, H-1, 'Old stone')
    r.box(0, -1.4, H/2-1, W+.3, 2.9, 1, 'Old stone')
    r.box(0, -2.35, -1.2, W, .5, .4, 'Old stone')
    for x in (-5, 5):                           # Dark windows upstairs
        r.box(x, -2.24, 1.2, 3, .06, 3.4, 'Old stone')
        r.box(x, -2.28, 1.4, 2.6, .05, 3, 'Glass')
        r.box(x, -2.32, 1.4, .08, .05, 3, 'Old stone')
        r.box(x, -2.32, 2.8, 2.6, .05, .08, 'Old stone')
    for i in range(9):                          # Pigeonholes, and what is still in them
        for j in range(6):
            x, z = -6.9+i*.44, -5.6+j*.62
            r.box(x+.22, -2.3, z, .42, .1, .6, 'Dark wood')
            r.box(x+.22, -2.37, z+.06, .34, .05, .48, 'Glass')
            if rng.random() < .6:
                r.box(x+.22, -2.42, z+.07, .28, .1, rng.uniform(.1, .36), 'String')
    r.box(0, -2.35, -H/2+.2, 3.6, .3, 4.9, 'Dark wood')      # The gate, with a shutter half down
    r.box(0, -2.52, -H/2+.2, 3.2, .06, 4.6, 'Glass')
    for k in range(7):
        r.box(0, -2.6, -2.5-k*.3, 3.2, .08, .26, 'Steel')
    r.box(0, -3.4, -H/2, 15, 2.6, .5, 'Concrete')            # A ledge for loading, with parcels
    for k in range(26):
        s = rng.uniform(.45, 1.1)
        x, y, z = rng.uniform(2.6, 6.9), rng.uniform(-4.1, -2.9), -H/2+.5+(k//11)*.75
        r.box(x, y, z, s, s*.8, s*.7, 'Parcel', rng.uniform(-25, 25))
        r.box(x, y, z+.01, s*1.01, .05, s*.7, 'String')
    r.rod((-3.9, -3.7, -H/2+.5), (-3.9, -3.7, -H/2+2.1), .42, 'Car red', n=20)   # The post box
    r.ball(-3.9, -3.7, -H/2+2.1, .46, 'Car red', .45, 16)
    r.box(-3.9, -4.1, -H/2+1.7, .5, .08, .09, 'Iron')
    r.box(5, -2.4, -1.9, 3.8, .12, .6, 'Blue glow')          # A strip of light over the counter
    return r


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    made = []
    for make in (store, pictures, carpark, onair, post):
        rng.seed(make.__name__)
        it = make().finish()
        made.append(it)
        n = it.data.vertices
        print(it.name, len(it.data.polygons), 'faces', [round(f(v.co[i] for v in n), 2) for f in (min, max) for i in range(3)])
    bpy.ops.export_scene.gltf(filepath=str(HERE/'sump.glb'), export_apply=True, export_yup=True)
    if '--picture' in sys.argv:
        for o, x in zip(made, (-38, 2, 29, 51, 72)):
            o.location.x = x
        scene = bpy.context.scene
        world = bpy.data.worlds.new('w')
        scene.world, world.use_nodes = world, True
        next(n for n in world.node_tree.nodes if n.type == 'BACKGROUND').inputs[0].default_value = (.5, .55, .6, 1)
        sun = bpy.data.objects.new('s', bpy.data.lights.new('s', 'SUN'))
        sun.data.energy, sun.rotation_euler = 4, (.9, .3, .5)
        cam = bpy.data.objects.new('c', bpy.data.cameras.new('c'))
        cam.data.type, cam.data.ortho_scale = 'ORTHO', 144
        cam.location, cam.rotation_euler = (11, -80, 11), (math.radians(82), 0, 0)
        for o in (sun, cam):
            scene.collection.objects.link(o)
        scene.camera = cam
        scene.render.resolution_x, scene.render.resolution_y = 2400, 620
        scene.render.filepath = sys.argv[-1]
        bpy.ops.render.render(write_still=True)
