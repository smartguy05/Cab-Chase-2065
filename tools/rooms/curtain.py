"""The vault behind the curtain of water in the alley Behind the Falls. Run: blender -b -P tools/rooms/curtain.py [-- --picture FILE]. Writes curtain.glb.
0 is the middle of the front edge of its floor, y goes inwards, z up. tools/grey_district/curtain.py says where it stands."""
import math
import pathlib
import sys

import bpy

HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from drop import V                       # It brings its paints too
import build
from lifts import block
from zigzags import blank

build.PAINTS.update({'Sewer brick': ((.17, .075, .045), .8, 0, 0), 'Sewer brick dark': ((.085, .045, .032), .85, 0, 0), 'Wet stone': ((.1, .11, .1), .28, 0, 0), 'Moss': ((.05, .12, .03), .95, 0, 0)})
HALF, DEEP, SPRING, TOP = 3.9, 10.4, 3.6, 8.4       # Half its width inside, its length, where the arch begins, and the top of the front
OUT = 4.6


def arch(n=14):
    """The inside of the vault in section, from the floor on the left to the floor on the right."""
    return [(-HALF, 0)]+[(-HALF*math.cos(math.pi*k/n), SPRING+HALF*.8*math.sin(math.pi*k/n)) for k in range(n+1)]+[(HALF, 0)]


def face(r, points, paint):
    r._paint([r.mesh.faces.new([r.mesh.verts.new(p) for p in points])], paint)


def vault():
    r = blank('sight_curtain')
    line = arch()
    for (x0, z0), (x1, z1) in zip(line, line[1:]):
        for k in range(8):                                    # In courses, a darker one between
            y0, y1 = DEEP*k/8, DEEP*(k+1)/8
            face(r, [(x0, y0, z0), (x0, y1, z0), (x1, y1, z1), (x1, y0, z1)], 'Sewer brick' if k % 2 == 0 else 'Sewer brick dark')
        # The front, from the arch straight up or out to its edge
        if z0 == 0 or z1 == 0:
            s = -1 if x0 < 0 else 1
            low, high = (z0, z1) if s < 0 else (z1, z0)
            p = [(s*HALF, 0, low), (s*HALF, 0, high), (s*OUT, 0, high), (s*OUT, 0, low)]
            face(r, p if s > 0 else p[::-1], 'Sewer brick dark')
        else:
            face(r, [(x0, 0, z0), (x1, 0, z1), (x1, 0, TOP), (x0, 0, TOP)], 'Sewer brick dark')
    for s in (-1, 1):
        block(r, s*(HALF+OUT)/2, .1, (SPRING+TOP)/2, OUT-HALF, .2, TOP-SPRING, 'Sewer brick dark')
        block(r, s*(HALF+.1), -.08, SPRING/2, .8, .34, SPRING, 'Wet stone')
        block(r, s*(HALF+.1), -.12, SPRING, 1.1, .5, .35, 'Wet stone')
    for k in range(15):                                       # The stones of the arch
        a = math.pi*(k+.5)/15
        x, z = -math.cos(a)*(HALF+.3), SPRING+math.sin(a)*(HALF*.8+.3)
        r.box(x, -.1, z-.35, .62, .4, .7, 'Wet stone' if k % 2 else 'Ring cream')
    block(r, 0, .1, TOP+.2, 2*OUT+.5, .7, .4, 'Wet stone')
    for k in range(6):                                        # A strip of light under the edge, of which half has failed
        block(r, -3.5+k*1.4, -.12, TOP-.35, 1.2, .2, .25, 'Green lamp' if k in (0, 1, 4) else 'Dead strip')
    # Floor: a slab that reaches out a little, with a gutter and moss along both walls
    block(r, 0, DEEP/2-.5, -.3, 2*OUT, DEEP+1, .6, 'Wet stone')
    block(r, 0, -1.02, -.28, 2*OUT, .1, .3, 'Target red')
    for s in (-1, 1):
        block(r, s*(HALF-.25), DEEP/2, .03, .5, DEEP, .08, 'Moss')
        for y in (1.3, 5.2, 9.1):
            r.rod((s*3.2, y, -.5), (s*3.2, y+1.2, -3.2), .16, 'Ring rust', n=6)
            block(r, s*3.2, y+.6, -.75, .35, 2.4, .35, 'Ring rust')
    # The end: a wall with the mouth of a drain behind bars
    block(r, 0, DEEP+.15, TOP/2, 2*OUT, .3, TOP, 'Sewer brick')
    r.rod((0, DEEP+.02, 3.9), (0, DEEP-.35, 3.9), 1.5, 'Ring rust', n=24)
    r.rod((0, DEEP-.34, 3.9), (0, DEEP-.38, 3.9), 1.25, 'Ring black', n=24)
    for k in range(-3, 4):
        half = math.sqrt(1.25**2-(k*.35)**2)
        r.rod((k*.35, DEEP-.45, 3.9-half), (k*.35, DEEP-.45, 3.9+half), .05, 'Ring steel', n=6)
    block(r, 0, DEEP-.1, 1.5, .5, .1, 2.2, 'Moss')
    # Lamps, of which two still work
    for s, y, paint in ((-1, 3.2, 'Green lamp'), (1, 3.2, 'Dead strip'), (-1, 7.6, 'Dead strip'), (1, 7.6, 'Green lamp')):
        block(r, s*(HALF-.12), y, 3.3, .2, .9, .5, 'Ring rust')
        block(r, s*(HALF-.26), y, 3.3, .1, .7, .3, paint)
    r.rod((-3.55, .2, 4.3), (-3.55, DEEP, 4.3), .12, 'Ring steel', n=8)
    # Somebody comes here for the quiet: two chairs, a crate with a kettle, an umbrella, boots and a fishing rod
    r.chair(-2.9, 8.9, 0, 'Wood')
    r.chair(2.9, 8.9, 0, 'Plush mustard')
    block(r, -1.5, 9.3, .35, .8, .7, .7, 'Wood')
    r.ball(-1.5, 9.3, .88, .2, 'Ring steel', .9, 12)
    r.rod((-1.34, 9.3, .9), (-1.08, 9.3, 1.05), .04, 'Ring steel', n=6)
    r.rod((3.45, 7, .9), (3.45, 7, 1.0), .75, 'Plush red', .02, 10)
    r.rod((3.45, 7, .1), (3.45, 7, 1.1), .03, 'Ring black', n=6)
    for y in (6, 6.35):
        block(r, 3.4, y, .3, .22, .22, .5, 'Plush green')
        block(r, 3.28, y, .12, .46, .22, .2, 'Plush green')
    r.rod((-3.5, 1.2, .1), (-3.0, -2.6, 2.6), .035, 'Wood', n=6)
    return r


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    made = vault().finish()
    print(made.name, sum(len(f.vertices)-2 for f in made.data.polygons), 'triangles')
    bpy.ops.export_scene.gltf(filepath=str(HERE/'curtain.glb'), export_apply=True, export_yup=True)
    if '--picture' in sys.argv:
        scene = bpy.context.scene
        scene.world = bpy.data.worlds.new('w')
        scene.world.use_nodes = True
        next(n for n in scene.world.node_tree.nodes if n.type == 'BACKGROUND').inputs[0].default_value = (.6, .65, .7, 1)
        cam = bpy.data.objects.new('c', bpy.data.cameras.new('c'))
        cam.location, cam.data.lens, scene.camera = (-4, -13, 5), 26, cam
        cam.rotation_euler = (V((0, 3, 3))-cam.location).to_track_quat('-Z', 'Y').to_euler()
        scene.collection.objects.link(cam)
        scene.render.resolution_x, scene.render.resolution_y = 1000, 750
        scene.view_settings.view_transform = 'Standard'
        scene.render.filepath = sys.argv[-1]
        bpy.ops.render.render(write_still=True)
