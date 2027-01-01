"""What the freight lifts run on: masts at both sides, and a frame at each stop. Run: blender -b -P tools/rooms/lifts.py [-- --picture FILE].
Writes lifts.glb. The carriage is tools/middles/routes/freight_lift.glb. Here 0 is the middle of its deck, y is inwards from its doors, x to the right, z up.
The game writes the name and the floor on the board."""
import pathlib
import sys

import bpy

HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from drop import V                       # It brings its paints too
from locks import girder
from zigzags import blank

TALL = 35                    # Of one piece of mast
SIDE, BACK, FRONT = 12.05, 11.2, -9.2   # The masts and the back beam, and the frame before the doors


def block(r, x, y, z, sx, sy, sz, paint):
    r.box(x, y, z-sz/2, sx, sy, sz, paint)                     # A box of Room stands on its z


def rail():
    r = blank('lift_rail')
    for s in (-1, 1):
        x = s*SIDE
        for y in (-.9, .9):
            r.rod((x, y, 0), (x, y, TALL), .3, 'Steel dark', n=8)
        for k in range(14):
            z = k*TALL/14
            r.rod((x, -.9, z), (x, .9, z+TALL/14 if k % 2 else z), .1, 'Steel', n=6)
            r.rod((x, -.9 if k % 2 else .9, z), (x, .9 if k % 2 else -.9, z+TALL/14), .1, 'Steel', n=6)
        block(r, x-s*.55, 0, TALL/2, .3, .7, TALL, 'Iron')          # What the shoes of the carriage run on
        r.rod((x, -.9, 1), (x, BACK, 1), .22, 'Steel dark', n=8)
        r.rod((x, .9, 8), (x, BACK, 1), .12, 'Steel', n=6)
        r.rod((x, BACK, 0), (x, BACK, TALL), .24, 'Steel dark', n=8)
        block(r, x, 0, TALL*.5, 1, 2.2, .5, 'Yellow')
    girder(r, (-SIDE, BACK), (SIDE, BACK), 1.6, 'Steel', 'Ember strip')
    for x in (-3, -1, 1, 3):                                   # Cables
        r.rod((x, BACK-.9, 0), (x, BACK-.9, TALL), .07, 'Iron', n=5)
    return r


def stop():
    """A frame before the doors, with a board over it. z is where a cab comes in, as on the map."""
    r = blank('lift_stop')
    for s in (-1, 1):
        x = s*SIDE
        r.rod((x, FRONT, -6.5), (x, FRONT, 16.5), .42, 'Steel dark', n=10)
        for z in (-6, 11.6, 16):
            r.rod((x, FRONT, z), (x, 0, z), .26, 'Steel dark', n=8)
        r.rod((x, FRONT, 11.6), (x, 0, 16), .16, 'Steel', n=6)
        for k in range(5):
            block(r, x, FRONT, -4.5+3.4*k, 1.05, 1.05, .9, 'Yellow' if k % 2 == 0 else 'Ring black')
        r.ball(x, FRONT-.1, 17, .55, 'Ember strip')
    was = set(r.mesh.verts)                                    # The girder is made round 0, and is the sill
    girder(r, (-SIDE, FRONT), (SIDE, FRONT), 1, 'Steel dark')
    for v in r.mesh.verts:
        if v not in was:
            v.co.z -= 6.3
    block(r, 0, FRONT, 14.3, 23.4, .5, 4.8, 'Ring black')
    for z in (11.8, 16.8):
        block(r, 0, FRONT-.05, z, 23.8, .7, .3, 'Yellow')
    for s in (-1, 1):
        block(r, s*11.75, FRONT-.05, 14.3, .3, .7, 5.3, 'Yellow')
    for k in range(7):                                         # Lamps that light the board
        r.rod((-9+3*k, FRONT, 16.9), (-9+3*k, FRONT-1.3, 17.4), .06, 'Iron', n=5)
        block(r, -9+3*k, FRONT-1.35, 17.25, .9, .4, .2, 'Sky strip')
    return r


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    made = [part.finish() for part in (rail(), stop())]
    for o in made:
        print(o.name, len(o.data.polygons), 'faces', [round(f(v.co[i] for v in o.data.vertices), 1) for i in range(3) for f in (min, max)])
    bpy.ops.export_scene.gltf(filepath=str(HERE/'lifts.glb'), export_apply=True, export_yup=True)
    if '--picture' in sys.argv:
        scene = bpy.context.scene
        made[0].location.z = -12
        scene.world = bpy.data.worlds.new('w')
        scene.world.use_nodes = True
        next(n for n in scene.world.node_tree.nodes if n.type == 'BACKGROUND').inputs[0].default_value = (.5, .55, .65, 1)
        cam = bpy.data.objects.new('c', bpy.data.cameras.new('c'))
        cam.location, cam.data.lens, scene.camera = (-20, -45, 8), 24, cam
        cam.rotation_euler = (V((0, 0, 5))-cam.location).to_track_quat('-Z', 'Y').to_euler()
        scene.collection.objects.link(cam)
        scene.render.resolution_x, scene.render.resolution_y = 1100, 800
        scene.view_settings.view_transform = 'Standard'
        scene.render.filepath = sys.argv[-1]
        bpy.ops.render.render(write_still=True)
