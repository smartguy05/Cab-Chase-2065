"""The frame round a lane straight up or down. Run: blender -b -P tools/rooms/shafts.py [-- --picture FILE]. Writes shafts.glb.
0 is the middle of the lane, y is the way in from the road, z up. The game puts the strips of light on the rings, in the colour of the lane, and the words on the board.
tools/grey_district/shafts.py says where the pieces stand."""
import pathlib
import sys

import bpy

HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from drop import V                       # It brings its paints too
from lifts import block
from zigzags import blank

HALF, TALL = 13, 20                      # From the middle to a post, and how much of the posts is one piece
OVER = 16                                # So far the posts go on beyond the level at each end
CORNERS = [(x, y) for x in (-HALF, HALF) for y in (-HALF, HALF)]


def posts():
    """Four posts, each an upright of two channels with plates between them."""
    r = blank('shaft_posts')
    for x, y in CORNERS:
        sx, sy = (1 if x > 0 else -1), (1 if y > 0 else -1)
        block(r, x, y, TALL/2, .55, .55, TALL, 'Ring steel')
        for a, b in ((.38, .1), (.1, .38)):
            for s in (-1, 1):
                block(r, x+s*(a if a > b else 0), y+s*(b if b > a else 0), TALL/2, .16 if a > b else .95, .95 if a > b else .16, TALL, 'Ring cream')
        for z in (2.5, 12.5):
            block(r, x, y, z, 1.25, 1.25, .5, 'Ring brass')
        r.rod((x+sx*.72, y+sy*.1, 0), (x+sx*.72, y+sy*.1, TALL), .09, 'Ring black', n=6)           # The cable of its lamps
    return r


def beam(r, z, high, sides=(0, 1, 2, 3), paint='Ring cream'):
    for k in sides:
        s = -1 if k % 2 == 0 else 1
        for dz, h, d in ((0, high*.6, .35), (high*.4, high*.2, .8), (-high*.4, high*.2, .8)):    # As an I, lying
            if k < 2:
                block(r, 0, s*HALF, z+dz, 2*HALF-.9, d, h, paint if d > .5 else 'Ring steel')
            else:
                block(r, s*HALF, 0, z+dz, d, 2*HALF-.9, h, paint if d > .5 else 'Ring steel')


def ring():
    r = blank('shaft_ring')
    beam(r, 0, 1.1)
    for x, y in CORNERS:
        block(r, x, y, 0, 1.7, 1.7, 1.5, 'Ring brass')
    for s in (-1, 1):
        for k in range(-3, 4):                                 # Ribs
            block(r, k*3.4, s*HALF, 0, .14, .7, .9, 'Ring steel')
            block(r, s*HALF, k*3.4, 0, .7, .14, .9, 'Ring steel')
    return r


def gate():
    """Over the way in: z is the level of the road."""
    r = blank('shaft_gate')
    beam(r, 11, 1.1, (0,))
    beam(r, 15.4, .8, (0,))
    block(r, 0, -HALF-.05, 13.2, 20, .5, 3.6, 'Ring black')
    for s in (-1, 1):
        block(r, s*10.2, -HALF-.05, 13.2, .4, .7, 3.9, 'Ring brass')
        for z in (12, 14.4):
            r.ball(s*11.2, -HALF-.2, z, .28, 'Amber strip', n=8)
    for k in range(6):
        x = -8.5+k*3.4
        r.rod((x, -HALF, 15.8), (x, -HALF-1.2, 16.2), .06, 'Iron', n=5)
        block(r, x, -HALF-1.25, 16.05, 1, .4, .2, 'Sky strip')
    return r


def foot():
    """Nothing stands under it: it hangs on lifts of its own, like a cab."""
    r = blank('shaft_foot')
    beam(r, 1, 1.4)
    for x, y in CORNERS:
        block(r, x, y, .2, 2.6, 2.6, 1.6, 'Ring brass')
        r.rod((x, y, -.6), (x, y, -1.5), 1.1, 'Ring steel', 1.5, n=16)
        r.rod((x, y, -1.5), (x, y, -1.65), 1.3, 'Lift light', n=16)
    return r


def top():
    r = blank('shaft_top')
    beam(r, -1, 1.4)
    for x, y in CORNERS:
        block(r, x, y, 0, 1.8, 1.8, .8, 'Ring brass')
        r.rod((x, y, .4), (x, y, 3.4), .22, 'Ring steel', .1, n=8)
        r.ball(x, y, 3.7, .45, 'Ember strip', n=10)
    return r


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    made = [part.finish() for part in (posts(), ring(), gate(), foot(), top())]
    for o in made:
        print(o.name, sum(len(f.vertices)-2 for f in o.data.polygons), 'triangles')
    bpy.ops.export_scene.gltf(filepath=str(HERE/'shafts.glb'), export_apply=True, export_yup=True)
    if '--picture' in sys.argv:
        scene = bpy.context.scene
        for o, z in zip(made, (-16, 25, 0, -16, 24)):
            o.location.z = z
        more = made[0].copy()
        more.location.z = 4
        scene.collection.objects.link(more)
        scene.world = bpy.data.worlds.new('w')
        scene.world.use_nodes = True
        next(n for n in scene.world.node_tree.nodes if n.type == 'BACKGROUND').inputs[0].default_value = (.5, .55, .65, 1)
        cam = bpy.data.objects.new('c', bpy.data.cameras.new('c'))
        cam.location, cam.data.lens, scene.camera = (-25, -62, 10), 24, cam
        cam.rotation_euler = (V((0, 0, 5))-cam.location).to_track_quat('-Z', 'Y').to_euler()
        scene.collection.objects.link(cam)
        scene.render.resolution_x, scene.render.resolution_y = 1000, 900
        scene.view_settings.view_transform = 'Standard'
        scene.render.filepath = sys.argv[-1]
        bpy.ops.render.render(write_still=True)
