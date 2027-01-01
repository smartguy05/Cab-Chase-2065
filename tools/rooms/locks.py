"""The steel of the freight locks. Run: blender -b -P tools/rooms/locks.py [-- --picture FILE]. Writes locks.glb.
y is the way the ship comes in, x to its right, z up, and the middle of the shaft is at 0. LONG by WIDE stays free inside."""
import math
import pathlib
import sys

import bpy

HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from stops import write
from zigzags import blank

LONG, WIDE, MAST, TALL = 68, 28, 4, 25          # The free inside, how thick a mast is, and how tall a piece of one
X, Y = WIDE/2+.5+MAST/2, LONG/2+.5+MAST/2       # Where the masts stand


def mast():
    r, h = blank('lock_mast'), MAST/2-.3
    for x in (-h, h):
        for y in (-h, h):
            r.rod((x, y, 0), (x, y, TALL), .28, 'Steel dark', n=8)
    for k in range(5):
        z = k*TALL/5
        for s in (-h, h):
            r.rod((-h, s, z), (h, s, z), .13, 'Steel', n=6)
            r.rod((s, -h, z), (s, h, z), .13, 'Steel', n=6)
            a, b = (-h, h) if k % 2 else (h, -h)
            r.rod((a, s, z), (b, s, z+TALL/5), .09, 'Steel', n=6)
            r.rod((s, a, z), (s, b, z+TALL/5), .09, 'Steel', n=6)
    for x in (-.5, .5):                          # Cables, and a ladder beside them
        r.rod((x, 0, 0), (x, 0, TALL), .1, 'Iron', n=6)
    for x in (-.25, .25):
        r.rod((x, h+.2, 0), (x, h+.2, TALL), .04, 'Yellow', n=5)
    for k in range(25):
        r.rod((-.25, h+.2, k+.5), (.25, h+.2, k+.5), .03, 'Yellow', n=5)
    r.box(0, 0, TALL*.5, MAST+.1, MAST+.1, .5, 'Rust')
    return r


def girder(r, a, b, high, paint, lamp=None):
    """A lattice beam from a to b, level, high from its lower to its upper tube."""
    (x0, y0), (x1, y1) = a, b
    n = max(2, round(math.hypot(x1-x0, y1-y0)/3.5))
    ux, uy = (y1-y0)/math.hypot(x1-x0, y1-y0)*.6, -(x1-x0)/math.hypot(x1-x0, y1-y0)*.6
    at = lambda k, s, z: (x0+(x1-x0)*k/n+ux*s, y0+(y1-y0)*k/n+uy*s, z)
    for s in (-1, 1):
        for z in (-high/2, high/2):
            r.rod(at(0, s, z), at(n, s, z), .17, paint, n=8)
        for k in range(n):
            up = high/2 if k % 2 else -high/2
            r.rod(at(k, s, up), at(k+1, s, -up), .08, paint, n=6)
    for k in range(n+1):
        r.rod(at(k, -1, high/2), at(k, 1, high/2), .07, paint, n=6)
        if lamp and k % 2:
            x, y, _ = at(k, 0, 0)
            r.ball(x, y, -high/2-.25, .22, lamp, n=8)


def ring(r, high, paint, lamp=None):
    for s in (-1, 1):
        girder(r, (s*(WIDE/2+1.2), -Y+MAST/2), (s*(WIDE/2+1.2), Y-MAST/2), high, paint, lamp)
        girder(r, (-X+MAST/2, s*(LONG/2+1.2)), (X-MAST/2, s*(LONG/2+1.2)), high, paint, lamp)


def level():
    r = blank('lock_ring')
    ring(r, 1.5, 'Steel', 'Dead lamp')
    return r


def gate(name, title, floors):
    """Where ships come in and go out: two heavy rings, a name over both ends, and the house of the lock keeper."""
    r = blank(name)
    for z in (-15.3, 15.3):
        n = len(r.mesh.faces)
        for face in r.mesh.faces:
            face.tag = True
        ring(r, 2.2, 'Yellow', 'Amber glow')
        from mathutils import Matrix
        new = {v for f in r.mesh.faces if not f.tag for v in f.verts}
        for v in new:
            v.co.z += z
    for s in (-1, 1):
        y = s*(LONG/2+2)
        r.box(0, y, 16.8, 24, .5, 4.2, 'Steel dark')
        for z in (16.7, 20.9):
            r.box(0, y, z, 24.4, .8, .25, 'Yellow')
        for k in range(12):
            r.box(-11+k*2, y+s*.1, 14, 1, .5, .7, 'Yellow' if k % 2 else 'Iron')
        front(r, title, y+s*.35, 19.3, 2.3, 'Amber glow', s)
        front(r, floors, y+s*.35, 17.5, .85, 'Cream', s)
        for x in (-10.6, 10.6):
            r.rod((x, y+s*.3, 19), (x, y+s*.55, 19), .8, 'Iron', n=20)
            r.rod((x, y+s*.5, 19), (x, y+s*.65, 19), .62, 'Amber glow', n=20)
    # The keeper sits on the right, halfway along, and looks in
    x = WIDE/2+4.6
    r.box(x, 0, -4, 5, 13, .5, 'Steel dark')
    r.box(x, 0, -3.5, 4.4, 12, 1.3, 'Ochre')
    r.box(x, 0, -2.2, 4.3, 11.9, 2, 'Curtain glow')
    for k in range(7):
        r.box(x, -6+k*2, -2.2, 4.5, .18, 2, 'Steel dark')
    r.box(x, 0, -.2, 5, 13, .5, 'Ochre')
    r.box(x, 0, .3, 3, 5, .9, 'Steel')
    r.rod((x+1, 4, .3), (x+1, 4, 4.5), .08, 'Iron', n=6)
    r.ball(x+1, 4, 4.6, .25, 'Red lamp', n=8)
    for y in (-5, 5):
        for z in (-13.9, 13.9):
            r.rod((WIDE/2+1.8, y, z), (x, y, -4 if z < 0 else .3), .18, 'Yellow', n=8)
    for y in (-5.2, -2.6, 2.6, 5.2):             # Chairs are for those who wait, and plants too
        r.rod((x-2.6, y, -3.5), (x-2.6, y, -3), .3, 'Clay', .36, 10)
        r.ball(x-2.6, y, -2.7, .42, 'Crown', .9, 8)
    return r


def front(r, words, y, z, size, paint, s):
    """Letters for whoever comes from outside, at this end of the shaft."""
    for face in r.mesh.faces:
        face.tag = True
    write(r, words, 0, 0, z, size, paint, 'Sans', 19)
    for f in r.mesh.faces:
        f.select = False
    return turn_last(r, y, s)


def turn_last(r, y, s):
    """write() marks what stood before it, so the rest are its letters. They go to the end at y, and face away from the middle."""
    for v in {v for f in r.mesh.faces if not f.tag for v in f.verts}:
        v.co = (v.co.x, y+v.co.y, v.co.z) if s < 0 else (-v.co.x, y-v.co.y, v.co.z)


def crown():
    """On top of each shaft, the wheels that the cables run over."""
    r = blank('lock_crown')
    for sx in (-1, 1):
        for sy in (-1, 1):
            x, y = sx*X, sy*Y
            r.box(x, y, 0, MAST+1, MAST+1, .6, 'Yellow')
            for k in (-.9, .9):
                r.box(x+k, y, .6, .35, 1.2, 3.2, 'Steel dark')
            r.rod((x-.35, y, 3.4), (x+.35, y, 3.4), 2.3, 'Rust', n=28)
            r.rod((x-.45, y, 3.4), (x+.45, y, 3.4), 1.9, 'Steel dark', n=28)
            r.rod((x-1.2, y, 3.4), (x+1.2, y, 3.4), .3, 'Brass', n=12)
            r.ball(x, y, 6, .35, 'Red lamp', n=10)
    ring(r, 2, 'Steel')
    return r


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    made = [it.finish() for it in (mast(), level(), gate('lock_gate_low', 'LOW LOCK', 'floors 252 to 485. giants first. always'), gate('lock_gate_high', 'HIGH LOCK', 'floors 485 to 712. giants first. always'), crown())]
    for o in made:
        print(o.name, len(o.data.polygons), 'faces', [round(x, 1) for x in o.dimensions])
    bpy.ops.export_scene.gltf(filepath=str(HERE/'locks.glb'), export_apply=True, export_yup=True)
    if '--picture' in sys.argv:
        scene = bpy.context.scene
        made[3].location.x = 400
        made[1].location.z = 50
        made[4].location.z = 77
        for sx in (-1, 1):
            for sy in (-1, 1):
                for k in range(-1, 3):
                    o = bpy.data.objects.new('m', made[0].data)
                    o.location = (sx*X, sy*Y, k*TALL+2)
                    scene.collection.objects.link(o)
        scene.world = bpy.data.worlds.new('w')
        scene.world.use_nodes = True
        next(n for n in scene.world.node_tree.nodes if n.type == 'BACKGROUND').inputs[0].default_value = (.5, .55, .65, 1)
        sun = bpy.data.objects.new('s', bpy.data.lights.new('s', 'SUN'))
        sun.data.energy, sun.rotation_euler = 2.5, (.8, .25, .4)
        cam = bpy.data.objects.new('c', bpy.data.cameras.new('c'))
        cam.location, cam.rotation_euler = (55, -105, 30), (math.radians(90), 0, math.radians(27))
        cam.data.lens = 28
        for o in (sun, cam):
            scene.collection.objects.link(o)
        scene.camera = cam
        scene.render.resolution_x, scene.render.resolution_y = 1400, 1000
        scene.render.filepath = sys.argv[-1]
        bpy.ops.render.render(write_still=True)
