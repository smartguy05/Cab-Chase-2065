"""The rings that hang in the Drop, and the figures on them. Run: blender -b -P tools/rooms/drop.py [-- --picture FILE]. Writes drop.glb.
A ring has its middle at 0, 0, 0 and hangs by itself, on lifts like those under a cab. Its boards look inwards. A figure looks at its own -y.
tools/grey_district/drop.py says where they hang."""
import math
import pathlib
import sys

import bpy

HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import build
from sights import blank, rng, write

V, Matrix = build.Vector, build.Matrix
build.PAINTS.update({
    'Ring white': ((.42, .46, .5), .35, 0, 0), 'Ring steel': ((.12, .15, .18), .4, .4, 0), 'Ring cream': ((.42, .33, .2), .5, 0, 0), 'Ring brass': ((.45, .25, .07), .4, .5, 0),
    'Ring green': ((.05, .12, .09), .7, 0, 0), 'Ring rust': ((.16, .055, .02), .85, .2, 0), 'Ring black': ((.012, .014, .018), .5, 0, 0),
    'Sky strip': ((.55, .85, 1), .4, 0, 3.2), 'Amber strip': ((1, .55, .14), .4, 0, 3), 'Violet strip': ((.55, .2, 1), .4, 0, 3), 'Ember strip': ((1, .2, .04), .4, 0, 2.2), 'Dead strip': ((.05, .045, .04), .5, 0, 0),
    'Target white': ((.38, .36, .31), .9, 0, 0), 'Target red': ((.26, .03, .02), .9, 0, 0), 'Piano': ((.015, .012, .01), .25, 0, 0), 'Plush red': ((.3, .03, .05), .95, 0, 0),
    'Plush green': ((.05, .17, .1), .95, 0, 0), 'Plush mustard': ((.4, .22, .04), .95, 0, 0), 'Lift light': ((.1, 1, .85), .4, 0, 2.5), 'Figure': ((1, .97, .88), .5, 0, 2.6), 'Eye red': ((1, .03, .02), .4, 0, 4)})
INNER, DEEP, HIGH, BOARDS = 84, 1.8, 8, 6
STYLES = {'glass': ('Ring white', 'Ring steel', 'Sky strip', 1), 'mid': ('Ring cream', 'Ring brass', 'Amber strip', 1), 'shade': ('Ring green', 'Ring rust', 'Violet strip', .85), 'sump': ('Ring rust', 'Ring green', 'Ember strip', .55)}


def spot(deg, R, z=0):
    """A frame on the ring: x along it, y outwards, z up."""
    a = math.radians(deg)
    m = Matrix((V((math.sin(a), -math.cos(a), 0)), V((math.cos(a), math.sin(a), 0)), V((0, 0, 1)))).transposed().to_4x4()
    m.translation = (R*math.cos(a), R*math.sin(a), z)
    return m


def bar(r, m, x, y, z, sx, sy, sz, paint, turn=None):
    m = m @ Matrix.Translation((x, y, z)) @ (turn or Matrix())
    r._add([m @ V((sx*a/2, sy*b/2, sz*c/2)) for a in (-1, 1) for b in (-1, 1) for c in (-1, 1)], ((0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)), paint)


def band(r, a0, a1, R0, R1, z0, z1, paint, step=3):
    """A piece of a hoop with a square section."""
    n = max(1, round((a1-a0)/step))
    shut = a1-a0 >= 359.9
    rows = []
    for k in range(n if shut else n+1):
        a = math.radians(a0+(a1-a0)*k/n)
        rows.append([r.mesh.verts.new((R*math.cos(a), R*math.sin(a), z)) for R, z in ((R0, z0), (R1, z0), (R1, z1), (R0, z1))])
    faces = [r.mesh.faces.new((p[j], q[j], q[(j+1) % 4], p[(j+1) % 4])) for p, q in zip(rows, rows[1:]+rows[:1] if shut else rows[1:]) for j in range(4)]
    if not shut:
        faces += [r.mesh.faces.new(rows[0]), r.mesh.faces.new(rows[-1][::-1])]
    r._paint(faces, paint)


def ring(name, style, gone=0):
    """gone: so many degrees of it have fallen off, round 180."""
    r = blank('drop_'+name)
    body, trim, light, works = STYLES[style]
    full = not gone
    a0, a1 = (0, 360) if full else (180+gone/2, 540-gone/2)
    there = lambda a: full or a0+1 < (a if a > a0 else a+360) < a1-1
    R1, h = INNER+DEEP, HIGH/2
    band(r, a0, a1, INNER, R1, -h, h, body)
    for z0, z1 in ((h, h+.35), (-h-.35, -h), (-.25, .25)):
        band(r, a0, a1, INNER-.18, R1+.18, z0, z1, trim)
    # The strips along both edges, and under it, in pieces, as some of them fail further down
    for k in range(72):
        a = 5*k
        if not there(a+2.5):
            continue
        for R, z0, z1 in ((INNER-.3, h-.95, h-.45), (INNER-.3, -h+.45, -h+.95), (R1+.12, -.9, -.5)):
            band(r, a+.35, a+4.65, R, R+.2, z0, z1, light if rng.random() < works else 'Dead strip')
    for k in range(24):
        a = 15*k+7.5
        if not there(a):
            continue
        m = spot(a, INNER+DEEP/2)
        bar(r, m, 0, 0, 0, .5, DEEP+.7, HIGH+1, trim)
        for x in (-5.5, 5.5):
            r.rod(m @ V((x, 0, -h-.3)), m @ V((x, 0, -h-1.1)), 1.25, trim, 1.5, 14)
            r.rod(m @ V((x, 0, -h-1.1)), m @ V((x, 0, -h-1.16)), 1.15, 'Lift light' if rng.random() < works+.2 else 'Dead strip', n=14)
    for k in range(BOARDS):
        a = 60*k
        if not there(a):
            continue
        m = spot(a, INNER-.5)
        bar(r, m, 0, 0, 1, 26, .6, 13, 'Ring black')
        for z in (-5.6, 7.6):
            bar(r, m, 0, -.1, z, 26.8, .9, .6, trim)
        for x in (-13.2, 13.2):
            bar(r, m, x, -.1, 1, .6, .9, 13.8, trim)
        # Arrows on both sides of it, all of them down
        for s in (-1, 1):
            m2 = spot(a+s*15, INNER-.35)
            for z in (2, -1.6):
                for t in (-1, 1):
                    bar(r, m2, t*1.7, 0, z, 4.6, .2, .9, light if rng.random() < works+.1 else 'Dead strip', Matrix.Rotation(math.radians(-38*t), 4, 'Y'))
    if gone:                                     # Torn ends, with what held them
        for a in (a0, a1):
            m = spot(a % 360, INNER+DEEP/2)
            for _ in range(14):
                p = m @ V((rng.uniform(-.5, .5), rng.uniform(-.8, .8), rng.uniform(-h, h)))
                r.rod(p, p+m.to_3x3() @ V((rng.uniform(-3, 3), rng.uniform(-1, 1), rng.uniform(-4, 1))), rng.uniform(.05, .14), 'Ring rust', n=5)
    return r


def crown():
    """Over the lanes of the Glassline, for whoever passes. The name looks outwards, the advice inwards, and four eyes look at everybody."""
    r = blank('drop_crown')
    R0, R1, h = INNER+1, INNER+3.4, 6.5
    band(r, 0, 360, R0, R1, -h, h, 'Ring steel')
    for z in (-h-.5, h):
        band(r, 0, 360, R0-.4, R1+.4, z, z+.5, 'Ring white')
    for R, z in ((R1+.1, h-.9), (R1+.1, -h+.4), (R0-.35, h-.9), (R0-.35, -h+.4)):
        for k in range(72):
            band(r, 5*k+.35, 5*k+4.65, R, R+.25, z, z+.5, 'Sky strip')
    old = lambda: {v for v in r.mesh.verts}
    def round_it(text, middle, R, size, pitch, out, paint):
        for i, c in enumerate(text):
            if c == ' ':
                continue
            off = math.degrees((i-(len(text)-1)/2)*pitch/R)
            a = middle+(off if out else -off)
            was = old()
            write(r, c, 0, 0, 0, size, paint, deep=.12)
            m = spot(a, R) @ (Matrix.Rotation(math.pi, 4, 'Z') if out else Matrix())
            for v in r.mesh.verts:
                if v not in was:
                    v.co = m @ v.co
    for a in (0, 90, 180, 270):
        round_it('THE DROP', a+45, R1+.35, 20, 11, True, 'Figure')
    for a, text in ((45, 'NO STOPPING. NO REFUNDS.'), (135, 'KEEP YOUR LUNCH IN THE CAB'), (225, 'NO STOPPING. NO REFUNDS.'), (315, 'IF YOU CAN READ THIS, BRAKE')):
        round_it(text, a, R0-.35, 8, 4.7, False, 'Figure')
    for k in range(24):
        m = spot(15*k, (R0+R1)/2)
        r.rod(m @ V((0, 0, -h-.5)), m @ V((0, 0, -h-1.6)), 1.6, 'Ring steel', 2, 16)
        r.rod(m @ V((0, 0, -h-1.6)), m @ V((0, 0, -h-1.68)), 1.8, 'Lift light', n=16)
    for a in (0, 90, 180, 270):
        m = spot(a, INNER-1.5)
        r.rod(m @ V((0, 2.4, -h+1)), m @ V((0, -1, -h-1)), .3, 'Ring white')
        r.ball(*(m @ V((0, -1.4, -h-1.6))), 1.5, 'Ring black', n=18)
        r.ball(*(m @ V((0, -2.6, -h-2))), .5, 'Eye red')
    return r


def landing():
    """A target on the ground, and what has hit it. What is solid stands in tools/grey_district/drop.py."""
    r = blank('drop_landing')
    for k, (R, paint) in enumerate(((44, 'Ring black'), (40, 'Target white'), (32, 'Target red'), (24, 'Target white'), (16, 'Target red'), (8, 'Target white'), (3, 'Target red'))):
        z, n = .12+.03*k, 72
        # Worn edges
        rim = [r.mesh.verts.new((R*q*math.cos(math.tau*j/n), R*q*math.sin(math.tau*j/n), z)) for j in range(n) for q in (1+rng.uniform(-.012, .012)*(k > 0),)]
        r._paint([r.mesh.faces.new(rim)], paint)
    band(r, 0, 360, 44, 45.2, -1.2, .5, 'Ring rust')
    for _ in range(46):                          # Dents and cracks, more of them the nearer to the middle it gets
        a, R = rng.uniform(0, math.tau), abs(rng.gauss(0, 17))
        x, y, s = R*math.cos(a), R*math.sin(a), rng.uniform(.4, 1.8)
        star = [r.mesh.verts.new((x+s*q*math.cos(math.tau*j/14), y+s*q*math.sin(math.tau*j/14), .34)) for j in range(14) for q in (rng.uniform(.3, 1),)]
        r._paint([r.mesh.faces.new(star)], 'Ring black')
    for k in range(16):                          # Lamps round it, and only some of them still shine
        m = spot(22.5*k+11, 42.2)
        r.rod(m @ V((0, 0, 0)), m @ V((0, 0, 1.3)), .16, 'Ring rust', n=8)
        r.ball(*(m @ V((0, 0, 1.5))), .36, 'Ember strip' if k % 3 else 'Dead strip')
    m = spot(0, 44)
    for x in (-5.5, 5.5):
        bar(r, m, x, .3, 5.5, .6, .6, 11, 'Ring rust')
    bar(r, m, 0, 0, 7.4, 14.6, .5, 9.6, 'Ring black')
    was = set(r.mesh.verts)
    for text, z, size, paint in (('YOU ARE HERE', 10.6, 2.6, 'Figure'), ('DAYS SINCE THE LAST ARRIVAL', 7.9, 1.25, 'Target white'), ('0', 5, 5, 'Ember strip')):
        write(r, text, 0, -.3, z, size, paint, wide=13.4)
    for v in r.mesh.verts:
        if v not in was:
            v.co = m @ v.co
    # A piano, on its side
    m = spot(52, 26)
    bar(r, m, 0, 0, 1.4, 3, 1.5, 2, 'Piano', Matrix.Rotation(math.radians(24), 4, 'Y'))
    bar(r, m, -.7, -1, .9, 2.6, .7, .2, 'Piano', Matrix.Rotation(math.radians(24), 4, 'Y'))
    for j in range(15):
        bar(r, m, rng.uniform(-3, 3), rng.uniform(-3, 2), .36, .14, .8, .08, 'Target white' if j % 3 else 'Piano', Matrix.Rotation(rng.uniform(0, 3), 4, 'Z'))
    # Sofas, in a heap
    m = spot(128, 31)
    for x, y, z, yaw, tilt, paint in ((0, 0, .2, 10, 4, 'Plush red'), (-2.6, 1.2, .2, 70, -8, 'Plush green'), (2.4, -1, .2, -40, 6, 'Plush mustard'), (.4, .5, 1.5, 120, 24, 'Plush green')):
        t = Matrix.Translation((x, y, z)) @ Matrix.Rotation(math.radians(yaw), 4, 'Z') @ Matrix.Rotation(math.radians(tilt), 4, 'X')
        for q in ((0, 0, .45, 3, 1.3, .6), (0, .55, 1, 3, .35, 1.1), (-1.4, 0, .75, .35, 1.3, .7), (1.4, 0, .75, .35, 1.3, .7)):
            bar(r, m @ t, *q, paint)
    # A bath that came down with its taps running
    m = spot(205, 24)
    bar(r, m, 0, 0, .75, 3.2, 1.5, .9, 'Target white', Matrix.Rotation(math.radians(9), 4, 'X'))
    bar(r, m, 0, 0, 1.18, 2.8, 1.1, .1, 'Ring black', Matrix.Rotation(math.radians(9), 4, 'X'))
    r.rod(m @ V((-1.4, .5, 1.2)), m @ V((-1.4, .5, 1.8)), .07, 'Ring brass', n=8)
    # A vending machine, and it still works
    m = spot(290, 33)
    bar(r, m, 0, 0, 1.9, 1.9, 1.3, 3.5, 'Target red', Matrix.Rotation(math.radians(8), 4, 'Y'))
    bar(r, m, 0, -.68, 2.3, 1.5, .06, 1.9, 'Sky strip', Matrix.Rotation(math.radians(8), 4, 'Y'))
    # And the small things: hats, umbrellas, shoes, cups, papers
    for _ in range(420):
        a, R = rng.uniform(0, math.tau), 6+abs(rng.gauss(0, 15))
        if R > 42:
            continue
        m = Matrix.Translation((R*math.cos(a), R*math.sin(a), .36)) @ Matrix.Rotation(rng.uniform(0, math.tau), 4, 'Z')
        kind, paint = rng.random(), rng.choice(('Plush red', 'Plush green', 'Plush mustard', 'Target white', 'Ring black', 'Ring brass'))
        if kind < .45:
            bar(r, m, 0, 0, .02, rng.uniform(.3, .8), rng.uniform(.2, .6), .03, 'Target white' if kind < .3 else paint, Matrix.Rotation(rng.uniform(-.15, .15), 4, 'X'))
        elif kind < .6:                          # A hat
            r.rod(m @ V((0, 0, 0)), m @ V((0, 0, .05)), .36, paint, n=12)
            r.rod(m @ V((0, 0, .05)), m @ V((0, 0, .3)), .22, paint, .19, 12)
        elif kind < .7:                          # An umbrella, open, upside down
            r.rod(m @ V((0, 0, .05)), m @ V((0, 0, .55)), .06, paint, .95, 10)
            r.rod(m @ V((0, 0, .1)), m @ V((0, 0, 1.3)), .03, 'Ring black', n=6)
        elif kind < .85:                         # A suitcase, and what was in it
            bar(r, m, 0, 0, .25, 1.1, .7, .45, paint)
            bar(r, m, 0, .6, .1, 1.1, .7, .2, paint)
        else:
            r.rod(m @ V((0, 0, .1)), m @ V((rng.uniform(.5, 1.6), 0, .15)), rng.uniform(.04, .12), paint, n=7)
    return r


def figure(k):
    r = blank(f'drop_figure_{k}')
    write(r, str(k), 0, 0, 0, 19, 'Figure', deep=.12)
    return r


def made():
    yield crown()
    yield ring('glass', 'glass')
    yield ring('mid', 'mid')
    yield ring('shade', 'shade')
    yield ring('sump', 'sump')
    yield ring('broken', 'sump', 64)
    yield landing()
    for k in range(10):
        yield figure(k)


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    rng.seed('drop')
    for part in made():
        it = part.finish()
        n = it.data.vertices
        print(it.name, len(it.data.polygons), 'faces', [round(f(v.co[i] for v in n), 1) for i in range(3) for f in (min, max)])
    bpy.ops.export_scene.gltf(filepath=str(HERE/'drop.glb'), export_apply=True, export_yup=True)
    if '--picture' in sys.argv:
        scene = bpy.context.scene
        scene.world = bpy.data.worlds.new('w')
        scene.world.use_nodes = True
        next(n for n in scene.world.node_tree.nodes if n.type == 'BACKGROUND').inputs[0].default_value = (.5, .55, .6, 1)
        cam = bpy.data.objects.new('c', bpy.data.cameras.new('c'))
        scene.collection.objects.link(cam)
        scene.camera, cam.data.lens, cam.data.clip_end = cam, 20, 2000
        scene.render.resolution_x, scene.render.resolution_y = 960, 540
        scene.view_settings.view_transform = 'Standard'
        for name, show, place, to in (('a', 'drop_crown', (150, -60, 5), (60, 0, 0)), ('b', 'drop_crown', (-40, -40, 2), (60, 60, 0)), ('c', 'drop_mid', (-30, 0, 20), (84, 0, 0)), ('d', 'drop_landing', (-38, -8, 14), (20, 4, 2))):
            for o in scene.objects:
                o.hide_render = o.type == 'MESH' and o.name != show
            cam.location = place
            cam.rotation_euler = (V(to)-V(place)).to_track_quat('-Z', 'Y').to_euler()
            scene.render.filepath = sys.argv[-1].replace('.png', f'_{name}.png')
            bpy.ops.render.render(write_still=True)
