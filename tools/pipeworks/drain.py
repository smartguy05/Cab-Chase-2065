"""The Dead Letter Drain in the Outfall: a tube along the round way that bends.py has made, full of post that never arrived.
Run from the root of the repository:
    blender -b --factory-startup -P tools/pipeworks/drain.py [-- --picture FILE]
Writes drain.glb: `drain`, which a cab can hit, and `drain_mail`, which gives way. Both begin where the way begins on the map.
Then: game/tools/import_vehicles.sh drain drain_mail"""
import json
import math
import pathlib
import sys

import bmesh
import bpy

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path[:0] = [str(HERE), str(ROOT/'tools/rooms')]
import bends
import build
import stops
from mathutils import Matrix, Vector as V
from sights import blank
from zigzags import rng

build.PAINTS.update({
    'Drain skin': ((.085, .075, .055), .85, 0, 0), 'Drain rib': ((.13, .055, .025), .75, .5, 0), 'Enamel red': ((.34, .018, .012), .35, 0, 0), 'Enamel white': ((.6, .57, .48), .35, 0, 0),
    'Paper': ((.52, .47, .36), .95, 0, 0), 'Paper old': ((.36, .28, .16), .95, 0, 0), 'Paper blue': ((.2, .3, .38), .95, 0, 0), 'Paper pink': ((.5, .22, .2), .95, 0, 0),
    'Kraft': ((.23, .13, .055), .95, 0, 0), 'String': ((.5, .36, .16), .95, 0, 0), 'Stamp': ((.42, .03, .025), .8, 0, 0), 'Dead lamp': ((.05, .045, .035), .4, 0, 0), 'Post lamp': ((1, .55, .18), .5, 0, 2.4)})
line, corners = bends.read(bends.DRAIN)
way, _ = bends.rounded(corners, line['bend_m'], 2)
origin = V(corners[0])
places = [V(p)-origin for p in way]
ends = [0]
for a, b in zip(places, places[1:]):
    ends.append(ends[-1]+(b-a).length)
tubes = json.loads((ROOT/'content/tuning.json').read_text())['tubes']
FIRST, LAST = tubes['mouths'][bends.DRAIN], ends[-1]-tubes['pipes'][bends.DRAIN]     # In front of its mouth is a yard to turn in
W, H, SIDES, RING = line['width_m']/2, line['height_m']/2, 40, 12
PAPERS = ('Paper', 'Paper', 'Paper old', 'Paper old', 'Paper blue', 'Paper pink', 'Kraft')


def frame(s):
    """A place on the middle line as a matrix: x to the right of whoever flies to the end, y ahead, z up."""
    i = min(max(next((k for k, e in enumerate(ends) if e > s), len(ends))-1, 0), len(places)-2)
    t = (s-ends[i])/(ends[i+1]-ends[i])
    d = lambda k: (places[min(k+1, len(places)-1)]-places[max(k-1, 0)]).normalized()
    ahead = d(i).lerp(d(i+1), min(max(t, 0), 1)).normalized()
    side = V((ahead.y, -ahead.x, 0)).normalized()
    m = Matrix((side, ahead, side.cross(ahead))).transposed().to_4x4()
    m.translation = places[i].lerp(places[i+1], t)
    return m


def on(a, off=0):
    """A place on the wall, by its angle from the right, so far out from it. The wall is an ellipse."""
    return V(((W+off)*math.cos(a), 0, (H+off)*math.sin(a)))


def skin(r, rows, paint, n=SIDES, a0=0, a1=math.tau):
    """A surface round the way. rows are how far along, and how far out."""
    closed = a1-a0 > math.tau-.01
    count = n if closed else n+1
    made = []
    for s, off in rows:
        m = frame(s)
        made.append([r.mesh.verts.new(m @ on(a0+(a1-a0)*k/n, off)) for k in range(count)])
    r._paint([r.mesh.faces.new((a[k], a[(k+1) % count], b[(k+1) % count], b[k])) for a, b in zip(made, made[1:]) for k in range(n)], paint)


def block(r, m, x, y, z, sx, sy, sz, paint, turn=None):
    """A box with its middle there, in the frame m."""
    m = m @ Matrix.Translation((x, y, z)) @ (turn or Matrix())
    r._add([m @ V((sx*a/2, sy*b/2, sz*c/2)) for a in (-1, 1) for b in (-1, 1) for c in (-1, 1)], ((0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)), paint)


def words(r, m, text, size, paint, wide, font='Sans'):
    """Letters in the frame m: x the way they read, z up, seen from -y."""
    old = len(r.mesh.verts)
    r.mesh.verts.ensure_lookup_table()
    for v in r.mesh.verts:
        v.tag = True
    stops.write(r, text, 0, 0, 0, size, paint, font, wide, .04)
    for v in r.mesh.verts:
        if not v.tag:
            v.co = m @ v.co
    assert len(r.mesh.verts) > old


def shell():
    r = blank('drain')
    steps = math.ceil((LAST-FIRST)/3)
    along = [FIRST+(LAST-FIRST)*k/steps for k in range(steps+1)]
    skin(r, [(FIRST, .55), (FIRST, .15), *((s, .15) for s in along[1:-1]), (LAST, .15), (LAST, .55)], 'Drain skin')
    skin(r, [(s, .55) for s in along[::-1]], 'Drain skin')
    count = round((LAST-FIRST)/RING)
    for k in range(1, count):
        s = FIRST+(LAST-FIRST)*k/count
        skin(r, [(s-.5, .15), (s-.42, -.14), (s+.42, -.14), (s+.5, .15)], 'Drain rib')
        for j in range(20):
            a = math.tau*(j+.5)/20
            m = frame(s)
            block(r, m, *on(a, -.16), .16, .16, .1, 'Steel dark', Matrix.Rotation(-math.atan2(math.sin(a)*W, math.cos(a)*H)+math.pi/2, 4, 'Y'))
        if k % 3:       # From outside it hangs in iron
            skin(r, [(s+.3, .55), (s+.3, .8), (s-.3, .8), (s-.3, .55)], 'Drain rib', 24)
    # Each mouth is a post box: a red plate with a white rim, and a hood over the opening
    for s, out in ((FIRST, -1), (LAST, 1)):
        m = frame(s)
        n, rings, old = 48, [], set(r.mesh.faces)
        for w, h, square, d in ((W+.1, H+.1, 0, .3), (W+.1, H+.1, 0, .45), (W+.5, H+.5, 0, .45), (W+.5, H+.5, 0, .3), (W+2.2, H+2.6, 1, .3), (W+2.2, H+2.6, 1, -.4), (W+.3, H+.3, 0, -.4)):
            row = []
            for k in range(n):
                c, q = math.cos(math.tau*k/n), math.sin(math.tau*k/n)
                f = 1/max(abs(c), abs(q)) if square else 1
                row.append(r.mesh.verts.new(m @ V((w*c*f, out*d, h*q*f+(.35*square)))))
            rings.append(row)
        for i, paint in enumerate(('Enamel white', 'Enamel white', 'Enamel white', 'Enamel red', 'Enamel red', 'Enamel red')):
            r._paint([r.mesh.faces.new((rings[i][k], rings[i][(k+1) % n], rings[i+1][(k+1) % n], rings[i+1][k])) for k in range(n)], paint)
        hood = []
        for d, grow in ((.3, .35), (2.1, .75), (2.1, .95), (.3, .55)):
            hood.append([r.mesh.verts.new(m @ (on(math.radians(12+156*k/24), grow)+V((0, out*d, .1)))) for k in range(25)])
        r._paint([r.mesh.faces.new((a[k], a[k+1], b[k+1], b[k])) for a, b in zip(hood, hood[1:]+hood[:1]) for k in range(24)], 'Enamel red')
        bmesh.ops.recalc_face_normals(r.mesh, faces=[f for f in r.mesh.faces if f not in old])
        for x in (-W-1.3, W+1.3):
            for z in (-H-1.2, H+1.9):
                block(r, m, x, out*.34, z, .42, .12, .42, 'Brass')
    return r


SAYS = ('RETURN TO SENDER', 'NOT KNOWN AT THIS FLOOR', 'POSTAGE DUE', 'MOVED UP', 'TRY NEXT DOOR', 'OPENED BY MISTAKE', 'LAST POST')


def letter(r, m, size, paint):
    """A letter flat in the frame m, a little bent, with a stamp on most."""
    w, h, b = size, size*rng.uniform(.55, .7), rng.uniform(0, .05)
    v = [r.mesh.verts.new(m @ V(p)) for p in ((-w/2, -h/2, b), (0, -h/2, 0), (w/2, -h/2, b*.6), (w/2, h/2, b), (0, h/2, 0), (-w/2, h/2, b*.4))]
    r._paint([r.mesh.faces.new((v[0], v[1], v[4], v[5])), r.mesh.faces.new((v[1], v[2], v[3], v[4]))], paint)
    if rng.random() < .6:
        q = [r.mesh.verts.new(m @ V((w*x, h*y, b+.012))) for x, y in ((.28, .15), (.42, .15), (.42, .4), (.28, .4))]
        r._paint([r.mesh.faces.new(q)], 'Stamp')


def parcel(r, m, x, y, z, w, d, h, turn, paint='Kraft'):
    t = Matrix.Rotation(turn, 4, 'Z')
    block(r, m, x, y, z+h/2, w, d, h, paint, t)
    block(r, m, x, y, z+h/2, w+.03, .06, h+.03, 'String', t)
    block(r, m, x, y, z+h/2, .06, d+.03, h+.03, 'String', t)


def mail():
    r = blank('drain_mail')
    for s, out in ((FIRST, -1), (LAST, 1)):
        m = frame(s) @ Matrix.Translation((0, out*.34, H+2.05)) @ (Matrix() if out < 0 else Matrix.Rotation(math.pi, 4, 'Z'))
        words(r, m, 'DEAD LETTER DRAIN', 1.0, 'Post lamp', 2*W)
        for k in range(-3, 4):
            block(r, frame(s), k*2, out*1.9, H*math.sqrt(max(0, 1-(k*2/W)**2))+.55, .7, .16, .14, 'Post lamp')
    # Lamps in the ribs. One in three is dead, as everything down here
    count = round((LAST-FIRST)/RING)
    for k in range(1, count):
        m = frame(FIRST+(LAST-FIRST)*k/count)
        for a in (38, 142):
            p = on(math.radians(a), -.3)
            block(r, m, p.x, 0, p.z, .2, 1.5, .2, 'Post lamp' if (k*2+(a > 90)) % 3 else 'Dead lamp')
    # Letters stick to the wall everywhere, most of them low down
    many = int((LAST-FIRST)*30)
    for _ in range(many):
        a = math.radians(-90+rng.gauss(0, 62))
        m = frame(rng.uniform(FIRST+1, LAST-1)) @ Matrix.Translation(on(a, .1))
        inwards = V((-math.cos(a)/W, 0, -math.sin(a)/H)).normalized()
        m = m @ inwards.to_track_quat('Z', 'Y').to_matrix().to_4x4() @ Matrix.Rotation(rng.uniform(0, math.tau), 4, 'Z') @ Matrix.Rotation(rng.uniform(-.22, .22), 4, 'X')
        letter(r, m, rng.uniform(.38, .75), rng.choice(PAPERS))
    # Drifts of it lie along the bottom, with parcels in them
    s = FIRST+14
    while s < LAST-12:
        long, side, high = rng.uniform(5, 10), rng.uniform(-2.6, 2.6), rng.uniform(.5, 1.25)
        for _ in range(int(long*45)):
            u, v = rng.gauss(0, .34), rng.gauss(0, .34)
            x = side+v*3.2
            if abs(x) > W-1.2 or abs(u) > 1:
                continue
            ground = -H*math.sqrt(1-(x/W)**2)
            z = ground+.05+high*max(0, 1-(u*u+v*v)*1.6)
            m = frame(s+u*long/2) @ Matrix.Translation((x, 0, z)) @ Matrix.Rotation(rng.uniform(0, math.tau), 4, 'Z') @ Matrix.Rotation(rng.gauss(0, .4), 4, 'X')
            letter(r, m, rng.uniform(.4, .8), rng.choice(PAPERS))
        for _ in range(rng.randint(2, 6)):
            x = side+rng.uniform(-2.2, 2.2)
            if abs(x) < W-2:
                w = rng.uniform(.5, 1.3)
                parcel(r, frame(s+rng.uniform(-long/2, long/2)), x, 0, -H*math.sqrt(1-(x/W)**2)+rng.uniform(-.1, .35), w, w*rng.uniform(.6, 1), w*rng.uniform(.4, .8), rng.uniform(0, 3), rng.choice(('Kraft', 'Kraft', 'Paper old', 'Paper blue')))
        s += rng.uniform(13, 24)
    # Pigeonholes along the walls, still half full, and what the post office had to say about it, over the way
    for k, s in enumerate(FIRST+34+58*i for i in range(7)):
        if s > LAST-18:
            break
        side = 1 if k % 2 else -1
        for j in range(9):
            m = frame(s+j*1.25)
            x = side*(W*math.sqrt(1-(1.9/H)**2)-.28)
            for z in (-1.9, -1.1, -.3, .5, 1.3):
                block(r, m, x, 0, z, .55, 1.25, .06, 'Dark wood')
                if z < 1.2 and rng.random() < .72:
                    n = rng.randint(1, 3)
                    for q in range(n):
                        block(r, m, x-side*rng.uniform(0, .12), rng.uniform(-.25, .25), z+.1+q*.13, .5, .72, .1, rng.choice(PAPERS))
            for y in (-.62, .62) if j == 8 else (-.62,):
                block(r, m, x, y, -.3, .55, .06, 3.3, 'Dark wood')
        m = frame(s-9)
        for y, turn in ((-.09, 0), (.09, math.pi)):
            words(r, m @ Matrix.Translation((0, y, 3.62)) @ Matrix.Rotation(turn, 4, 'Z'), SAYS[k % len(SAYS)], .62, 'Enamel white', 6.2)
        block(r, m, 0, 0, 3.62, 6.9, .12, .95, 'Enamel red')
        for x in (-2.6, 2.6):
            block(r, m, x, 0, 4.3, .07, .07, .5, 'Steel dark')
    return r


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    rng.seed('dead letters')
    made = []
    for part in (shell(), mail()):
        it = part.finish()
        made.append(it)
        n = it.data.vertices
        print(it.name, len(it.data.polygons), 'faces', [round(f(v.co[i] for v in n), 1) for f in (min, max) for i in range(3)])
    bpy.ops.export_scene.gltf(filepath=str(HERE/'drain.glb'), export_apply=True, export_yup=True)
    print('DRAIN from', [round(v, 1) for v in frame(FIRST).translation+origin], 'to', round(LAST, 1), 'ends at', [round(v, 1) for v in frame(LAST).translation+origin])
    if '--picture' in sys.argv:
        scene = bpy.context.scene
        for s in range(20, int(LAST), 45):
            lamp = bpy.data.objects.new('l', bpy.data.lights.new('l', 'POINT'))
            lamp.data.energy, lamp.location = 2500, frame(s).translation
            scene.collection.objects.link(lamp)
        scene.world = bpy.data.worlds.new('w')
        scene.world.use_nodes = True
        next(n for n in scene.world.node_tree.nodes if n.type == 'BACKGROUND').inputs[0].default_value = (.3, .35, .4, 1)
        cam = bpy.data.objects.new('c', bpy.data.cameras.new('c'))
        scene.collection.objects.link(cam)
        scene.camera, cam.data.lens = cam, 20
        scene.render.resolution_x, scene.render.resolution_y = 960, 540
        scene.view_settings.view_transform = 'Standard'
        for name, s, ahead in (('a', -16, 1), ('b', 26, 1), ('c', 120, 1), ('d', LAST+16, -1)):
            m = frame(max(0, min(ends[-1]-.1, s)))
            m.translation += m.to_3x3() @ V((0, min(0, s), 1.2))
            cam.matrix_world = m @ Matrix.Rotation(math.pi/2, 4, 'X') if ahead > 0 else m @ Matrix.Rotation(math.pi, 4, 'Z') @ Matrix.Rotation(math.pi/2, 4, 'X')
            scene.render.filepath = sys.argv[-1].replace('.png', f'_{name}.png')
            bpy.ops.render.render(write_still=True)
