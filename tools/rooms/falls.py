"""The broken sewer main that the Falls pour out of, and the basin that they land in, for the alley Behind the Falls.
Run: blender -b -P tools/rooms/falls.py. Writes falls.glb. Metres: x to the right, y along the alley, z up.
falls_main: the middle of the pipe is at 0, 0, 0, and its broken end at y = 0. falls_basin: the top of what it stands on is at z = 0, its middle at 0, 0."""
import math
import pathlib
import random
import sys

import bpy

HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import build
from build import Room

build.PAINTS.update({'Old pipe': ((.13, .075, .045), .8, .3, 0), 'Rust': ((.2, .065, .02), .85, .2, 0), 'Wet stone': ((.05, .052, .045), .25, 0, 0), 'Algae': ((.035, .075, .02), .4, 0, 0),
                     'Brown water': ((.028, .024, .014), .06, 0, 0), 'Green glow': ((.12, 1, .3), .5, 0, 2.5)})
rng = random.Random(60)
R, LONG = 4.5, 66                       # The pipe: how wide from its middle, and how long
WIDE, DEEP = 15, 54                     # The basin


def blank(name):
    r = Room.__new__(Room)
    r.name, r.mesh, r.paints, r.people, r.lights, r.solid, r.h = name, build.bmesh.new(), [], [], [], [], 0
    return r


def main_pipe():
    r = blank('falls_main')
    n = 20                                 # Staves round it. The lowest five are gone where the water comes out
    for k in range(n):
        a = math.radians(-90+(k+.5)*360/n)
        low = min(k, n-1-k) < 2
        torn = rng.uniform(0, 2.6)
        y0, y1 = (52, LONG) if low else (torn, LONG)
        r.box(R*math.cos(a), (y0+y1)/2, R*math.sin(a)-.5*2*math.pi*R/n-.02, .35, y1-y0, 2*math.pi*R/n+.04, 'Old pipe' if k % 4 else 'Rust')
        # Each stave is turned to face the middle
        m = build.Matrix.Translation((R*math.cos(a), 0, R*math.sin(a))) @ build.Matrix.Rotation(-a, 4, 'Y') @ build.Matrix.Translation((-R*math.cos(a), 0, -R*math.sin(a)))
        r.mesh.verts.ensure_lookup_table()
        build.bmesh.ops.transform(r.mesh, matrix=m, verts=r.mesh.verts[-8:])
    for y in range(6, LONG, 8):            # Hoops, open at the bottom, with a bar across the gap
        for k in range(2, n-2):
            a, b = (math.radians(-90+q*360/n) for q in (k, k+1))
            r.rod(((R+.3)*math.cos(a), y, (R+.3)*math.sin(a)), ((R+.3)*math.cos(b), y, (R+.3)*math.sin(b)), .28, 'Rust', n=6)
        a = math.radians(-90+2*360/n)
        r.rod(((R+.3)*math.cos(a), y, (R+.3)*math.sin(a)), (-(R+.3)*math.cos(a), y, (R+.3)*math.sin(a)), .16, 'Rust', n=6)
    for y in (14, 30, 46):                 # Cables up to the tower that it comes out of
        for s in (-1, 1):
            r.rod((s*3.2, y, 3.6), (s*2.4, LONG, 3.6+(LONG-y)*.55), .12, 'Iron', n=6)
    return r


def basin():
    r = blank('falls_basin')
    for s in (-1, 1):
        r.box(s*(WIDE/2-.6), 0, 0, 1.2, DEEP, 2.2, 'Wet stone')
        r.box(s*(WIDE/2-.6), 0, 2.2, 1.5, DEEP, .25, 'Algae')
        r.box(0, s*(DEEP/2-.6), 0, WIDE-2.4, 1.2, 2.2, 'Wet stone')
        r.box(0, s*(DEEP/2-.6), 2.2, WIDE-2.1, 1.5, .25, 'Algae')
    r.box(0, 0, 0, WIDE-2.4, DEEP-2.4, 1.4, 'Brown water')
    for k in range(26):                    # What came down with it
        x, y, a = rng.uniform(-5, 5), rng.uniform(-24, 24), rng.uniform(.4, 1.5)
        r.box(x, y, 1.1, a, a*rng.uniform(.6, 1.6), rng.uniform(.4, 1.1), rng.choice(('Wet stone', 'Rust', 'Algae', 'Old pipe')), rng.uniform(0, 90), rng.uniform(-20, 20))
    for y in range(-24, 25, 8):            # Lamps along the edge next to the alley, as far as they still work
        r.rod((WIDE/2-.6, y, 2.4), (WIDE/2-.6, y, 4.6), .07, 'Iron', n=8)
        r.ball(WIDE/2-.6, y, 4.8, .28, 'Green glow' if y % 3 else 'Iron')
    return r


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    for make in (main_pipe, basin):
        it = make().finish()
        print(it.name, len(it.data.polygons), 'faces')
    bpy.ops.export_scene.gltf(filepath=str(HERE/'falls.glb'), export_apply=True, export_yup=True)
