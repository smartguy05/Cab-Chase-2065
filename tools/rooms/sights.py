"""First shapes of the landmarks of the Halo, the Glassline and the Slant. Run: blender -b -P tools/rooms/sights.py [-- --picture FILE]. Writes sights.glb.
Every one looks at its own -y, with x to its right and z up, like those in tools/middles/landmarks. What stands on a deck has z = 0 at its floor.
What hangs on a wall has the wall at y = 0. What spans a street has the houses at both ends of its x."""
import math
import pathlib
import sys

import bpy

HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import build
from stops import rng, write
import zigzags
from zigzags import leaves

V = build.Vector
build.PAINTS.update({'Pale gold': ((.95, .62, .2), .35, .6, 0), 'Deep gold': ((.34, .17, .03), .6, .3, 0), 'Gold': ((.75, .43, .08), .4, .5, 0), 'Blank light': ((1, .98, .94), .6, 0, .55), 'Slogan': ((.55, .85, 1), .5, 0, 2.4),
                     'Orange fruit': ((.95, .33, .02), .5, 0, 0), 'Peacock': ((.01, .2, .42), .35, .3, 0), 'Peacock green': ((.02, .4, .2), .35, .3, 0), 'Tower skin': ((.13, .12, .14), .9, 0, 0), 'Violet window': ((.6, .3, 1), .6, 0, .8), 'Amber window': ((1, .55, .18), .6, 0, .9)})


class Quick(build.Room):
    """Makes the same parts without going over the whole mesh for each, because these have thousands."""
    def _add(self, points, faces, paint):
        v = [self.mesh.verts.new(p) for p in points]
        self._paint([self.mesh.faces.new([v[i] for i in f]) for f in faces], paint)

    def box(self, x, y, z, sx, sy, sz, paint, yaw=0, tilt=0):
        m = build.Matrix.Translation((x, y, z+sz/2)) @ build.Matrix.Rotation(math.radians(yaw), 4, 'Z') @ build.Matrix.Rotation(math.radians(tilt), 4, 'X')
        self._add([m @ V((sx*a/2, sy*b/2, sz*c/2)) for a in (-1, 1) for b in (-1, 1) for c in (-1, 1)],
                  ((0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)), paint)

    def rod(self, a, b, r, paint, r2=None, n=12):
        a, b, r2 = V(a), V(b), r if r2 is None else r2
        turn = (b-a).to_track_quat('Z', 'Y')
        x, y = turn @ V((1, 0, 0)), turn @ V((0, 1, 0))
        ring = lambda at, w: [at+x*w*math.cos(k*math.tau/n)+y*w*math.sin(k*math.tau/n) for k in range(n)]
        self._add(ring(a, r)+ring(b, max(r2, .001)), [(k, (k+1) % n, n+(k+1) % n, n+k) for k in range(n)]+[tuple(range(n))[::-1], tuple(range(n, 2*n))], paint)

    def ball(self, x, y, z, r, paint, flat=1, n=12):
        rows = max(4, n//2)
        pts = [(x, y, z-r*flat), (x, y, z+r*flat)]
        for j in range(1, rows):
            t = -math.pi/2+math.pi*j/rows
            pts += [(x+r*math.cos(t)*math.cos(k*math.tau/n), y+r*math.cos(t)*math.sin(k*math.tau/n), z+r*flat*math.sin(t)) for k in range(n)]
        at = lambda j, k: 2+(j-1)*n+k % n
        self._add(pts, [(0, at(1, k+1), at(1, k)) for k in range(n)]+[(1, at(rows-1, k), at(rows-1, k+1)) for k in range(n)]
                  + [(at(j, k), at(j, k+1), at(j+1, k+1), at(j+1, k)) for j in range(1, rows-1) for k in range(n)], paint)

    def finish(self):
        it = super().finish()
        it.modifiers.clear()                    # Too large for fine edges to be seen
        return it


def blank(name):
    r = zigzags.blank(name)
    r.__class__ = Quick
    return r


def loft(r, rings, paint, n=18):
    """A skin over rings: each has its middle, its half width and half height, and lies across the line to the next."""
    rows = []
    for i, (m, w, h) in enumerate(rings):
        a, b = V(rings[max(0, i-1)][0]), V(rings[min(len(rings)-1, i+1)][0])
        along = (b-a).normalized()
        side = along.cross(V((0, 0, 1))).normalized() if abs(along.z) < .95 else V((0, 1, 0))
        up = side.cross(along)
        rows.append([r.mesh.verts.new(V(m)+side*w*math.cos(k*math.tau/n)+up*h*math.sin(k*math.tau/n)) for k in range(n)])
    faces = [r.mesh.faces.new((a[k], a[(k+1) % n], b[(k+1) % n], b[k])) for a, b in zip(rows, rows[1:]) for k in range(n)]
    faces += [r.mesh.faces.new(rows[0][::-1]), r.mesh.faces.new(rows[-1])]
    r._paint(faces, paint)
    middle = sum((V(x[0]) for x in rings), V())/len(rings)
    for f in faces:
        f.normal_update()
    if sum(f.normal.dot(f.calc_center_median()-middle) for f in faces) < 0:
        for f in faces:
            f.normal_flip()
    return faces


def shingle(r, faces, each, paints, size=(.16, .3)):
    """Leaves all over a skin."""
    spots = []
    for f in faces:
        c, n = f.calc_center_median(), f.normal.copy()
        vs = [v.co.copy() for v in f.verts]
        for _ in range(max(1, int(f.calc_area()*each))):
            w = [rng.random() for _ in vs]
            spots.append((sum((v*a for v, a in zip(vs, w)), V())/sum(w) if len(vs) == 4 else c, n))
    for p, n in spots:
        n = (n+V([rng.uniform(-.6, .6) for _ in range(3)])).normalized()
        a = n.cross(V((rng.uniform(-1, 1), rng.uniform(-1, 1), rng.uniform(-1, 1)))).normalized()
        b, s = n.cross(a), rng.uniform(*size)
        p = p+n*.06
        r._paint([r.mesh.faces.new([r.mesh.verts.new(q) for q in (p+a*s, p+b*s*.45+n*.04, p-a*s, p-b*s*.45+n*.04)])], rng.choice(paints))


def arc(r, pts, radius, paint, n=8):
    for a, b in zip(pts, pts[1:]):
        r.rod(a, b, radius, paint, n=n)


def disc(r, x, y, z, radius, high, paint, n=48, top=None):
    r.rod((x, y, z), (x, y, z+high), radius, paint, top, n)


# ---- The Halo
def whale():
    r = blank('sight_whale')
    r.box(0, 0, 0, 40, 15, .12, 'Lawn')
    r.box(0, -6.9, .12, 40, .5, .5, 'Marble')
    hedge = ('Hedge', 'Hedge', 'Hedge light', 'Hedge dark', 'Crown')
    # Its belly lies in a low hedge. The tail goes up behind, high enough to fly under
    body = [((-15.5, 0, 3.6), .5, .4), ((-15, 0, 3.7), 2.4, 1.9), ((-13, 0, 3.9), 3.6, 3), ((-9.5, 0, 4.1), 4.3, 3.7), ((-5, 0, 4.1), 4.5, 3.8), ((-1, 0, 3.8), 4.1, 3.5), ((3, 0, 3.5), 3.2, 2.8), ((6.5, 0, 4.2), 2.2, 2), ((9.5, 0, 6), 1.5, 1.3), ((12, 0, 8.3), 1.1, .9), ((14, 0, 9.9), .9, .6)]
    skin = loft(r, body, 'Hedge dark', 22)
    for s in (-1, 1):
        skin += loft(r, [((13.4, 0, 9.7), .5, .8), ((14.6, s*1.8, 10.5), .5, 1.3), ((15.8, s*3.7, 11.1), .4, 1.2), ((17, s*5.4, 11.3), .25, .5)], 'Hedge dark', 10)
        skin += loft(r, [((-7, s*3.9, 2.4), .7, 1.2), ((-5.6, s*5.6, 1.6), .5, 1.1), ((-4, s*6.9, 1.2), .3, .5)], 'Hedge dark', 10)
    shingle(r, skin, 22, hedge)
    low = loft(r, [((-16.5, 0, .55), 4.8, .9), ((-10, 0, .55), 5.4, .95), ((0, 0, .55), 5.2, .9), ((6.5, 0, .5), 4, .7)], 'Hedge dark', 14)
    shingle(r, low, 12, ('Hedge', 'Hedge dark', 'Blossom'))
    for s in (-1, 1):                           # An eye, a smile of pale leaves, and a fountain of white blossom
        r.ball(-12.8, s*3.35, 4.9, .42, 'White', n=14)
        r.ball(-13, s*3.62, 4.95, .22, 'Night blue' if 'Night blue' in build.PAINTS else 'Iron', n=10)
        for k in range(10):
            x = -15+k*.42
            leaves(r, x, s*(2.2+1.55*math.sin(min(1, k/7)*1.5)), 2.9-.35*math.sin(k/9*math.pi), .2, 'Blossom')
    for k in range(16):
        a = k*2.4
        arc(r, [(-7+math.cos(a)*t*1.7, math.sin(a)*t*1.7, 7.6+3.6*t-3.1*t*t) for t in (0, .25, .5, .75, 1)], .05, 'Petal white', 5)
        leaves(r, -7+math.cos(a)*1.7, math.sin(a)*1.7, 8.1, .16, 'Petal white')
    r.rod((18.6, -5.8, .1), (18.6, -5.8, 1.2), .05, 'Gilt', n=8)
    r.box(18.6, -5.9, 1.2, 1.5, .08, .7, 'Gilt')
    write(r, 'WHALE', 18.6, -5.97, 1.65, .3, 'Dark wood', 'Serif')
    write(r, '(we believe)', 18.6, -5.97, 1.36, .15, 'Dark wood', 'Serif')
    return r


def sundial():
    r = blank('sight_sundial')
    disc(r, 0, 0, 0, 14, .35, 'Marble', 64)
    disc(r, 0, 0, .35, 13, .2, 'Gilt', 64)
    disc(r, 0, 0, .55, 12.7, .05, 'Marble', 64)
    for k in range(48):
        a = math.radians(-180+k*360/48)
        big = k % 4 == 0
        x, y = math.cos(a), math.sin(a)
        r.rod((x*(10.6 if big else 11.6), y*(10.6 if big else 11.6), .63), (x*12.3, y*12.3, .63), .09 if big else .05, 'Gilt', n=6)
    for k, word in enumerate(('III', 'II', 'I', 'XII', 'XI', 'X', 'IX', 'VIII', 'VII', 'VI', 'V', 'IV')):
        a = math.radians(k*30)
        for f in r.mesh.faces:
            f.tag = True
        write(r, word, 0, 0, 0, 1.3, 'Iron', 'Serif')
        m = build.Matrix.Translation((9.3*math.cos(a), 9.3*math.sin(a), .6)) @ build.Matrix.Rotation(a-math.pi/2, 4, 'Z') @ build.Matrix.Rotation(-math.pi/2, 4, 'X')
        for v in {v for f in r.mesh.faces if not f.tag for v in f.verts}:
            v.co = m @ v.co
    # The blade that throws the shadow
    for s in (-1, 1):
        arc(r, [(s*.2, -6.5, .6), (s*.2, 6.5, 9.2)], .22, 'Gilt', 10)
        r.rod((s*.2, 6.5, .6), (s*.2, 6.5, 9.2), .22, 'Gilt', n=10)
        arc(r, [(s*.2, 6.5-5*math.sin(t), .7+5.2*math.cos(t)*.9) for t in [q*math.pi/16 for q in range(9)]], .12, 'Gilt')
    face = [V((0, -6.3, .6)), V((0, 6.4, .6)), V((0, 6.4, 9))]
    for way in (1, -1):
        r._paint([r.mesh.faces.new([r.mesh.verts.new(p+V((.06*way, 0, 0))) for p in face[::way]])], 'Pale gold')
    r.ball(0, 6.5, 9.4, .55, 'Gilt', n=16)
    for k in range(8):
        a = k*math.tau/8+.39
        r.rod((12.2*math.cos(a), 12.2*math.sin(a), .5), (12.2*math.cos(a), 12.2*math.sin(a), .9), .8, 'Marble', .7, 14)
        leaves(r, 12.2*math.cos(a), 12.2*math.sin(a), 1.3, .6, 'Hedge light' if k % 2 else 'Blossom')
    return r


def council():
    r = blank('sight_council')
    for k in range(5):
        disc(r, 0, 0, k*.32, 21-k*.7, .32, 'Marble', 72)
    R, top = 16.5, 9.4
    for k in range(28):
        a = k*math.tau/28
        x, y = math.cos(a), math.sin(a)
        r.rod((x*R, y*R, 1.6), (x*R, y*R, top), .48, 'Marble', .4, 18)
        r.rod((x*R, y*R, 1.6), (x*R, y*R, 1.95), .68, 'Marble', n=18)
        r.rod((x*R, y*R, top-.35), (x*R, y*R, top), .66, 'Gilt', n=18)
        if k % 7 > 1:                           # Tall glass between them, warm from inside
            b = a+math.tau/56
            r.box(14.2*math.cos(b), 14.2*math.sin(b), 1.6, .12, 3.1, 6.6, 'Curtain glow', math.degrees(b))
            for s in (-1, 1):
                r.box(14.25*math.cos(b)-s*1.55*math.sin(b), 14.25*math.sin(b)+s*1.55*math.cos(b), 1.6, .25, .14, 7.6, 'Gilt', math.degrees(b))
    disc(r, 0, 0, top, 18, .9, 'Marble', 72)
    disc(r, 0, 0, top+.9, 18.5, .35, 'Gilt', 72)
    rings = 9
    for k in range(rings):                      # The roof is a low dome in rings
        a, b = k/rings*math.pi/2, (k+1)/rings*math.pi/2
        r.rod((0, 0, top+1.25+5.4*math.sin(a)), (0, 0, top+1.25+5.4*math.sin(b)), 15.8*math.cos(a), 'Marble', max(.3, 15.8*math.cos(b)), 72)
    for k in range(16):
        a = k*math.tau/16
        arc(r, [(15.9*math.cos(t)*math.cos(a), 15.9*math.cos(t)*math.sin(a), top+1.3+5.45*math.sin(t)) for t in [q*math.pi/18 for q in range(9)]], .13, 'Gilt', 6)
    disc(r, 0, 0, top+6.5, 1.6, 1.8, 'Curtain glow', 20)
    disc(r, 0, 0, top+8.3, 1.9, .3, 'Gilt', 20, 1.6)
    r.rod((0, 0, top+8.6), (0, 0, top+12.5), .12, 'Gilt', .03, 8)
    for k in range(20):                         # Chairs with high backs, all looking at each other
        a = k*math.tau/20
        x, y = 9*math.cos(a), 9*math.sin(a)
        r.box(x, y, 1.6, 1, 1, .6, 'Velvet', math.degrees(a))
        r.box(x+.5*math.cos(a), y+.5*math.sin(a), 1.6, .16, 1.1, 2.1, 'Dark wood', math.degrees(a))
    disc(r, 0, 0, 1.6, 6.2, .9, 'Dark wood', 40)
    disc(r, 0, 0, 2.5, 6.4, .1, 'Gilt', 40)
    return r


def dome():
    r = blank('sight_dome')
    R, H = 30, 38
    disc(r, 0, 0, 0, R+2, .5, 'Marble', 72)
    disc(r, 0, 0, .5, R-1.5, .1, 'Lawn', 72)
    ribs, rows = 24, 9
    at = lambda a, t, more=0: V(((R+more)*math.cos(t)*math.cos(a), (R+more)*math.cos(t)*math.sin(a), .5+4+(H-4.5)*math.sin(t)))
    for k in range(ribs):
        a = k*math.tau/ribs
        gate = k % 6 in (0,)                    # Four doors, as wide as two of its bays
        if not gate:
            r.rod((R*math.cos(a), R*math.sin(a), .5), tuple(at(a, 0)), .42, 'Gilt', .32, 12)
            r.ball(R*math.cos(a), R*math.sin(a), .8, .75, 'Gilt', .7, 12)
        arc(r, [tuple(at(a, t*math.pi/2*.93/12)) for t in range(3 if gate else 0, 13)], .26, 'Gilt', 8)
    for j in range(rows+1):
        t = j/rows*math.pi/2*.93
        for k in range(ribs*2):
            a, b = k*math.tau/ribs/2, (k+1)*math.tau/ribs/2
            if j < 2 and (k % 12 in (0, 1, 10, 11)):
                continue
            r.rod(tuple(at(a, t)), tuple(at(b, t)), .15 if j else .32, 'Gilt', n=6)
    for s in range(4):                          # Arches over the doors, with a lamp on top of each
        a = s*math.pi/2
        side = V((-math.sin(a), math.cos(a), 0))
        out = V((math.cos(a), math.sin(a), 0))*(R+.4)
        arc(r, [tuple(out+side*7.9*math.cos(q*math.pi/14)+V((0, 0, .5+2+9.6*math.sin(q*math.pi/14)))) for q in range(15)], .45, 'Gilt', 10)
        for q in (-1, 1):
            r.rod(tuple(out+side*7.9*q+V((0, 0, .5))), tuple(out+side*7.9*q+V((0, 0, 2.5))), .45, 'Gilt', n=10)
        r.ball(*(out+V((0, 0, 13))), .7, 'Warm lamp', n=14)
    top = .5+4+(H-4.5)*math.sin(math.pi/2*.93)
    arc(r, [(R*math.cos(math.pi/2*.93)*math.cos(k*math.tau/24), R*math.cos(math.pi/2*.93)*math.sin(k*math.tau/24), top) for k in range(25)], .4, 'Gilt', 10)
    # A garden: a pond with a fountain, trees, and perches with birds on them
    disc(r, 0, 0, .55, 7, .5, 'Marble', 48)
    disc(r, 0, 0, 1.05, 6.4, .05, 'Clear water', 48)
    for h, w in ((1.1, 2.2), (2.8, 1.5), (4.2, .9)):
        r.rod((0, 0, h-.1), (0, 0, h+1.5), .28, 'Marble', .2, 14)
        r.rod((0, 0, h+1.2), (0, 0, h+1.6), .3, 'Marble', w, 28)
        r.rod((0, 0, h+1.6), (0, 0, h+1.63), w*.93, 'Clear water', n=28)
    for k in range(12):
        a = k*math.tau/12+.26
        d = 17+4*(k % 2)
        x, y = d*math.cos(a), d*math.sin(a)
        tall = rng.uniform(4, 9)
        r.rod((x, y, .5), (x+.3, y, tall), .35, 'Bark', .2, 10)
        for q in range(7):
            leaves(r, x+rng.uniform(-1.8, 1.8), y+rng.uniform(-1.8, 1.8), tall+rng.uniform(-.8, 1.9), rng.uniform(.9, 1.4), ('Crown', 'Crown light', 'Blossom')[k % 3])
    for k in range(26):
        a, d, z = rng.uniform(0, math.tau), rng.uniform(9, 25), rng.uniform(10, 24)
        x, y = d*math.cos(a), d*math.sin(a)
        if d > .8*R*math.cos(math.asin(min(1, (z-4.5)/(H-4.5)))):
            continue
        r.rod((x, y, z+.4), (x, y, .5+4+(H-4.5)*math.sqrt(max(.02, 1-(d/R)**2))), .025, 'Iron', n=5)
        r.rod((x-.9, y, z), (x+.9, y, z), .05, 'Gilt', n=6)
        for s in (-.9, .9):
            r.rod((x+s, y, z), (x, y, z+.5), .02, 'Iron', n=5)
        for q in range(rng.choice((1, 2, 3))):
            c = rng.choice(('Red', 'Peacock', 'Petal yellow', 'Peacock green', 'Petal white', 'Rose'))
            bx = x-.5+q*.5
            r.ball(bx, y, z+.3, .2, c, 1.3, 10)
            r.ball(bx, y-.12, z+.62, .13, c, n=8)
            r.rod((bx, y-.22, z+.6), (bx, y-.38, z+.56), .05, 'Mustard', .01, 5)
            r.rod((bx, y+.1, z+.2), (bx, y+.35, z-.5), .08, c, .03, 5)
    return r


def stairs():
    r = blank('sight_stairs')
    n, deep, high = 100, .3, .17
    for k in range(n):
        x = -15+k*deep
        r.box(x+deep/2, 0, max(0, k*high-1.1), deep, 4.4, high*(k+1)-max(0, k*high-1.1), 'Marble')
    for s in (-1, 1):
        arc(r, [(-15, s*2.3, 1.1), (15, s*2.3, n*high+1.1)], .1, 'Gilt')
        for k in range(0, 101, 5):
            x = -15+k*deep
            r.rod((x, s*2.3, k*high-.4), (x, s*2.3, k*high+1.1), .06, 'Gilt', n=8)
    for x, h in ((-4, 5.2), (3, 9.1), (10, 13)):  # Arches carry it
        for s in (-1.7, 1.7):
            r.rod((x, s, 0), (x, s, h), .4, 'Marble', .34, 16)
            r.rod((x, s, h-.5), (x, s, h), .6, 'Gilt', n=16)
    r.box(16.2, 0, n*high-.5, 2.6, 4.6, .5, 'Marble')
    for s in (-1, 1):
        r.rod((17.4, s*2.3, 0), (17.4, s*2.3, n*high-.5), .4, 'Marble', .34, 16)
    # The peacock did come, once. It is made of bronze and enamel
    z = n*high
    r.rod((16.2, 0, z), (16.2, 0, z+.5), .5, 'Gilt', .4, 16)
    for s in (-.14, .14):
        r.rod((16.2, s, z+.5), (16.2, s, z+1.1), .04, 'Gilt', n=6)
    r.ball(16.2, 0, z+1.4, .45, 'Peacock', .8, 16)
    arc(r, [(15.9, 0, z+1.6), (15.65, 0, z+2.1), (15.7, 0, z+2.6)], .13, 'Peacock', 10)
    r.ball(15.62, 0, z+2.72, .18, 'Peacock', n=12)
    r.rod((15.5, 0, z+2.72), (15.2, 0, z+2.66), .06, 'Gilt', .01, 6)
    for k in range(21):                         # Its tail, wide open
        a = math.radians(-95+k*9.5)
        y, h = math.sin(a), math.cos(a)
        tip = (16.9, 2.6*y, z+1.3+2.7*h)
        r.rod((16.5, .2*y, z+1.3+.2*h), tip, .035, 'Peacock green', n=5)
        r.rod((16.86, tip[1], tip[2]), (16.94, tip[1], tip[2]), .24, 'Peacock green', n=14)
        r.rod((16.83, tip[1], tip[2]), (16.86, tip[1], tip[2]), .13, 'Pale gold', n=12)
        r.rod((16.8, tip[1], tip[2]), (16.83, tip[1], tip[2]), .08, 'Peacock', n=10)
    for s in (-1, 1):
        r.rod((-15.8, s*3.3, 0), (-15.8, s*3.3, .9), .55, 'Marble', .7, 16)
        leaves(r, -15.8, s*3.3, 1.5, .7, 'Hedge')
    return r


def orangery():
    r = blank('sight_orangery')
    L, W, H = 17, 6, 6.5
    r.box(0, 0, 0, 2*L+1, 2*W+1, .4, 'Marble')
    roof = lambda y: H+5*math.sqrt(max(0, 1-(y/W)**2))
    bays = 12
    for k in range(bays+1):
        x = -L+2*L*k/bays
        pts = [(x, -W, .4), (x, -W, H)]+[(x, -W*math.cos(q*math.pi/12), H+5*math.sin(q*math.pi/12)) for q in range(1, 12)]+[(x, W, H), (x, W, .4)]
        arc(r, pts, .14, 'Gilt', 8)
        r.ball(x, 0, H+5.25, .22, 'Gilt', n=10)
    for q in range(0, 13, 2):
        y, z = -W*math.cos(q*math.pi/12), H+5*math.sin(q*math.pi/12)
        r.rod((-L, y, z), (L, y, z), .11, 'Gilt', n=8)
    for s in (-1, 1):
        for z in (2.4, 4.4):
            r.rod((-L, s*W, z), (L, s*W, z), .07, 'Gilt', n=6)
        r.box(0, s*W, .4, 2*L, .3, .7, 'Marble')
        for k in range(bays):                   # Gold glass, every other one
            if k % 2 == (s > 0):
                r.box(-L+2*L*(k+.5)/bays, s*W, 1.1, 2*L/bays-.3, .05, H-1.3, 'Amber window')
        for y in (-3.6, 3.6):
            r.box(s*L, y, .4, .12, 4.2, H-.6, 'Amber window')
        arc(r, [(s*L, -1.5, .4), (s*L, -1.5, 3.4), (s*L, 0, 4.9), (s*L, 1.5, 3.4), (s*L, 1.5, .4)], .2, 'Gilt', 8)
    for k in range(20):                         # Forty orange trees in two rows, each in its tub
        for s in (-1, 1):
            x, y = -L+1.3+k*(2*L-2.6)/19, s*(2.6+.9*(k % 2))
            r.box(x, y, .4, .8, .8, .75, 'White')
            r.rod((x, y, 1.1), (x, y, 2.5), .07, 'Bark', n=6)
            leaves(r, x, y, 3, .68, 'Crown')
            for q in range(9):
                a, b = rng.uniform(0, math.tau), rng.uniform(-.7, 1)
                f = math.sqrt(1-b*b)
                r.ball(x+.66*f*math.cos(a), y+.66*f*math.sin(a), 3+.56*b, .1, 'Orange fruit', n=6)
    write(r, 'PLEASE ONLY LOOK', 0, -W-.2, .75, .4, 'Gilt', 'Serif')
    return r


# ---- The Glassline
def needle():
    r = blank('sight_needle')
    H = 74
    for k in range(3):
        r.rod((0, 0, -3+k*1.6), (0, 0, -1.4+k*1.6), 9.5-k*1.4, 'Steel', n=8)
    for k in range(14):
        a, b = k/14, (k+1)/14
        w = lambda t: 6.3*(1-t)**1.25+.5
        r.rod((0, 0, 1.8+(H-1.8)*a), (0, 0, 1.8+(H-1.8)*b), w(a), 'Night blue' if k % 2 else 'Glass', w(b), 8)
        r.rod((0, 0, 1.8+(H-1.8)*a-.15), (0, 0, 1.8+(H-1.8)*a+.15), w(a)+.35, 'Cold lamp' if k % 3 == 0 else 'Steel', n=24)
    for k in range(4):                          # Fins
        t = k*math.pi/2+math.pi/8
        c, s = math.cos(t), math.sin(t)
        pts = [V((c*9, s*9, -1)), V((c*3.2, s*3.2, 34)), V((c*1.2, s*1.2, 34)), V((c*5, s*5, -1))]
        side = V((-s, c, 0))*.18
        for way in (1, -1):
            r._paint([r.mesh.faces.new([r.mesh.verts.new(p+side*way) for p in (pts if way > 0 else pts[::-1])])], 'Steel')
        r.rod(tuple(pts[0]), tuple(pts[1]), .22, 'Cold lamp', .12, 8)
    for z, w in ((46, 3.6), (58, 2.5)):
        for k in range(16):
            a, b = k*math.tau/16, (k+1)*math.tau/16
            r.rod((w*math.cos(a), w*math.sin(a), z), (w*math.cos(b), w*math.sin(b), z), .16, 'Steel', n=6)
        for k in range(4):
            a = k*math.pi/2
            r.rod((0, 0, z), (w*math.cos(a), w*math.sin(a), z), .1, 'Steel', n=6)
    r.rod((0, 0, H), (0, 0, H+9), .28, 'Steel', .1, 8)
    return r


def needle_tip():
    """Its light, which the game makes brighter and darker."""
    r = blank('sight_needle_tip')
    r.ball(0, 0, 83.6, 1.5, 'Slogan', 1.5, 20)
    for z in (76, 78.5, 81):
        r.rod((0, 0, z), (0, 0, z+.5), .9, 'Slogan', n=16)
    return r


def golden_door():
    r = blank('sight_golden_door')
    W, H = 11, 40                               # Half its width, and its height. All of it is paint, a few centimetres thick
    flat = lambda x, z, w, h, paint, d: r.box(x, -d/2, z, w, d, h, paint)
    flat(0, 0, 2*W, H-W, 'Gold', .06)
    r.rod((0, 0, H-W), (0, -.06, H-W), W, 'Gold', n=64)
    for s in (-1, 1):                           # Columns that are not there: light on the left, dark on the right
        for k in range(5):
            flat(s*(W-1.3)-1+k*.5, 1.5, .5, H-W-3, ('Pale gold', 'Gold', 'Gold', 'Deep gold', 'Deep gold')[k], .08+.005*k)
        flat(s*(W-1.3), 0, 3, 1.5, 'Pale gold', .1)
        flat(s*(W-1.3), H-W-1.5, 3, 1.5, 'Pale gold', .1)
        flat(s*(W-1.3)+1.3, .2, .4, 1.1, 'Deep gold', .12)
    for k in range(21):                         # The arch
        a = k*math.pi/20
        x, z = (W-1.2)*math.cos(a), H-W+(W-1.2)*math.sin(a)
        r.rod((x, 0, z), (x, -.11, z), .85, 'Pale gold' if x < 2 else 'Deep gold', n=18)
        r.rod((x+.12, 0, z-.12), (x+.12, -.13, z-.12), .62, 'Gold', n=18)
    for s in (-1, 1):                           # Two leaves with eight panels, their edges painted as if the sun stood on the left
        flat(s*3.9, 0, 7.5, 27.2, 'Gold', .09)
        for j in range(4):
            z, h = 1.2+j*6.6, 5.6
            flat(s*3.9, z, 6.2, h, 'Deep gold', .1)
            flat(s*3.9+.12, z, 5.96, h-.24, 'Pale gold', .11)
            flat(s*3.9+.05, z+.3, 5.5, h-.75, 'Gold', .12)
            x, zz = s*3.9, z+h/2
            if j % 2:
                r.rod((x, 0, zz), (x, -.14, zz), 1.7, 'Deep gold', n=32)
                r.rod((x-.12, 0, zz+.12), (x-.12, -.15, zz+.12), 1.5, 'Pale gold', n=32)
                write(r, 'L' if s < 0 else 'R', x-.05, -.16, zz, 2, 'Deep gold', 'Serif', deep=.02)
            else:
                for q in range(8):
                    a = q*math.tau/8
                    r.rod((x+1.2*math.cos(a), 0, zz+1.2*math.sin(a)), (x+1.2*math.cos(a), -.14, zz+1.2*math.sin(a)), .55, 'Pale gold' if math.cos(a) < .3 else 'Deep gold', n=14)
    flat(0, 0, .18, 27.2, 'Deep gold', .15)
    for s in (-1, 1):
        r.rod((s*.9, 0, 13), (s*.9, -.17, 13), .75, 'Deep gold', n=24)
        r.rod((s*.9-.06, 0, 13.06), (s*.9-.06, -.18, 13.06), .6, 'Pale gold', n=24)
        r.rod((s*.9, 0, 13), (s*.9, -.19, 13), .38, 'Deep gold', n=24)
    for k in range(7):
        x = -3.3+k*1.1
        r.box(x, -.05, H-W+1.6, .22, .1, 6.5-abs(k-3)*1.1, 'Pale gold' if k % 2 else 'Deep gold')
    for k in range(26):                         # It was wet once
        x = rng.uniform(-W, W)
        r.box(x, -.02, -rng.uniform(.3, 2.6), .14, .05, 2.7, 'Gold' if k % 3 else 'Deep gold')
    # And the painter never took down their cradle
    for x in (-10, -5.4):
        r.rod((x, -1.4, 7.4), (x, -1.4, 41), .035, 'String', n=5)
        r.box(x, -.7, 40.8, .2, 1.8, .3, 'Iron')
    r.box(-7.7, -1.4, 6.3, 5.4, 1.1, .15, 'Wood')
    for z in (6.9, 7.4):
        r.rod((-10.3, -1.9, z), (-5.1, -1.9, z), .04, 'Iron', n=6)
    for x, c in ((-9.4, 'Gold'), (-8.7, 'Deep gold'), (-6.1, 'Pale gold')):
        r.rod((x, -1.4, 6.45), (x, -1.4, 6.95), .25, 'Steel', .28, 14)
        r.rod((x, -1.4, 6.93), (x, -1.4, 6.96), .25, c, n=14)
    r.rod((-7.6, -1.6, 6.5), (-7.2, -1.2, 8.4), .05, 'Wood', n=6)
    return r


def blank_board():
    r = blank('sight_blank')
    W, H = 17, 20
    r.box(0, -1.15, 0, 2*W, .5, H, 'Steel dark')
    r.box(0, -1.42, .6, 2*W-1.2, .06, H-1.2, 'Blank light')
    for s in (-1, 1):
        r.box(s*(W-.3), -1.45, 0, .6, .2, H, 'Steel')
        r.box(0, -1.45, 0 if s < 0 else H-.6, 2*W, .2, .6, 'Steel')
        for z in (3, H-3):
            r.rod((s*(W-5), 0, z), (s*(W-5), -1, z), .25, 'Iron', n=8)
    r.box(0, -2.4, -.8, 2*W, 1.8, .2, 'Iron')
    for k in range(18):
        x = -W+k*2*W/17
        r.rod((x, -3.2, -.7), (x, -3.2, .5), .04, 'Iron', n=5)
    for z in (0, .5):
        r.rod((-W, -3.2, z), (W, -3.2, z), .04, 'Iron', n=5)
    for k in range(6):                          # Lamps that look at nothing
        x = -W+3+k*(2*W-6)/5
        r.rod((x, -1.2, H-.2), (x, -4.2, H+1.4), .07, 'Iron', n=6)
        r.rod((x, -4.2, H+1.5), (x, -3.5, H+.7), .25, 'Steel dark', .55, 14)
        r.rod((x, -3.5, H+.7), (x, -3.47, H+.66), .5, 'White lamp', n=14)
    r.box(W-2, -1.5, -.55, 1.6, .06, .5, 'Cream')
    write(r, 'PAID', W-2, -1.55, -.3, .36, 'Red', 'Serif')
    return r


def promise():
    """Letters as high as ten floors, one over the other, down the side of a tower."""
    r = blank('sight_promise')
    size, each, space, words = 45, 38, 16, 'WE HOLD YOU UP'
    total = sum(space if c == ' ' else each for c in words)
    for s in (-1, 1):
        r.box(s*9, -.7, -2, .9, .9, total+4, 'Steel dark')
    for k in range(int(total/9.5)+1):
        r.box(0, -.5, -1+k*9.5, 30, .5, .5, 'Steel dark')
    z = total
    for i, c in enumerate(words):
        h = space if c == ' ' else each
        z -= h
        if c == ' ':
            continue
        last = i == len(words)-1
        for f in r.mesh.faces:
            f.tag = True
        write(r, c, 0, -1.9, z+h/2, size, 'Slogan', 'Sans', 29, .6)
        if last:                                # The last one has come loose. Nobody has told them
            m = build.Matrix.Translation((11, 0, z+h-3)) @ build.Matrix.Rotation(math.radians(15), 4, 'Y') @ build.Matrix.Translation((-11, 0, -z-h+3))
            for v in {v for f in r.mesh.faces if not f.tag for v in f.verts}:
                v.co = m @ v.co
            for x in (8, 12):
                r.rod((x, -1.6, z+h-5), (x-1, -.7, z+h+4), .15, 'String', n=5)
    return r


def wheel():
    """The part that turns: a ring of the lift grid, 30 m high, with three pairs of spokes. Its middle is the axle, which lies along y."""
    r = blank('sight_wheel')
    R, n = 14, 72
    at = lambda a, w, y: (w*math.cos(a), y, w*math.sin(a))
    for k in range(n):
        a, b = k*math.tau/n, (k+1)*math.tau/n
        for y in (-.9, .9):
            r.rod(at(a, R, y), at(b, R, y), .38, 'Steel', n=10)
        r.rod(at(a, R-.55, 0), at(b, R-.55, 0), .2, 'Slogan', n=8)
        if k % 3 == 0:
            r.rod(at(a, R, -.9), at(a, R, .9), .3, 'Steel dark', n=8)
            r.rod(at(a, R+.1, 0), at(a, R+.9, 0), .55, 'Steel dark', .35, 10)
    for k in range(6):
        a = k*math.tau/6
        for y in (-.5, .5):
            r.rod(at(a, 1.2, y), at(a, R-.3, y*1.7), .16, 'Steel', n=8)
        for w in (4, 7.5, 11):
            r.rod(at(a, w, -.7), at(a, w, .7), .12, 'Slogan' if k % 2 else 'Steel dark', n=8)
    r.rod((0, -1.7, 0), (0, 1.7, 0), 1.3, 'Steel dark', n=28)
    for s in (-1, 1):
        r.rod((0, s*1.7, 0), (0, s*1.8, 0), .8, 'Slogan', n=24)
    return r


def wheel_stand():
    """Two legs on each side. The ring's middle is 17 m over the floor."""
    r = blank('sight_wheel_stand')
    for k in range(3):
        r.box(0, 0, k*.35, 20-k*1.6, 11-k*1.6, .35, 'Steel' if k % 2 else 'Concrete')
    for y in (-2.6, 2.6):
        for s in (-1, 1):
            r.rod((s*7, y*1.35, 1), (0, y, 17), .55, 'Steel dark', .4, 14)
        r.rod((-3.5, y*1.17, 9), (3.5, y*1.17, 9), .2, 'Steel dark', n=8)
    r.rod((0, -3.1, 17), (0, 3.1, 17), .6, 'Brass', n=20)
    r.box(0, -5.6, .6, 7, .2, 1.3, 'Night blue')
    write(r, 'EVERY LIFT IS A PROMISE', 0, -5.72, 1.4, .46, 'Cold lamp', 'Sans', 6.6)
    write(r, 'do not oil', 0, -5.72, .85, .32, 'Pink leak', 'Serif')
    return r


def soap_arm():
    """What the turning advert hangs on, 17 m out from its wall."""
    r = blank('sight_soap_arm')
    out = -17
    for z, s in ((-12.4, 1), (12.4, -1)):
        for x in (-4, 4):
            r.rod((x, 0, z), (0, out, z), .35, 'Steel dark', n=10)
            r.rod((x, 0, z+6*s), (x*.45, out*.55, z), .22, 'Steel dark', n=8)
        for k in range(1, 5):
            r.rod((-4*(1-k/5), out*k/5, z), (4*(1-k/5), out*k/5, z), .14, 'Steel dark', n=6)
        r.rod((0, out, z-.7), (0, out, z+.7), .9, 'Brass', n=20)
    return r


def balance():
    """A bridge of glass, 40 m from house to house. They argue about who is taller."""
    r = blank('sight_balance')
    L, W, H = 20, 3.4, 5.2
    r.box(0, 0, -.5, 2*L, 2*W, .5, 'Steel')
    r.box(0, 0, H, 2*L, 2*W, .3, 'Steel')
    for k in range(21):
        x = -L+k*2
        for s in (-1, 1):
            r.box(x, s*W, 0, .22, .25, H, 'Steel')
        r.box(x, 0, H+.3, .3, 2*W+.4, .2, 'Cold lamp' if k % 2 else 'Steel')
    for s in (-1, 1):
        r.box(0, s*(W-.1), .1, 2*L, .04, 1.1, 'Glass')
        for z in (1.25, 3.4):
            r.rod((-L, s*W, z), (L, s*W, z), .07, 'Steel', n=6)
        for k in range(10):                     # A deep truss under it
            a, b = -L+k*4, -L+(k+1)*4
            deep = lambda x: -1.2-2.6*(1-(x/L)**2)
            r.rod((a, s*(W-.6), deep(a)), (b, s*(W-.6), deep(b)), .2, 'Steel dark', n=8)
            r.rod((a, s*(W-.6), -.5), (b, s*(W-.6), deep(b)), .1, 'Steel dark', n=6)
            r.rod((b, s*(W-.6), -.5), (b, s*(W-.6), deep(b)), .1, 'Steel dark', n=6)
    r.box(0, 0, .02, 2*L, 2.2, .03, 'Velvet')
    # A pair of scales in the middle, as large as a cab, and it leans
    r.rod((0, 0, H+.5), (0, 0, H+6), .28, 'Brass', .2, 14)
    a = (-5.2, 0, H+6.5)
    b = (5.2, 0, H+5.3)
    r.rod(a, b, .17, 'Brass', n=12)
    r.ball(0, 0, H+6, .5, 'Brass', n=14)
    for p in (a, b):
        for k in range(3):
            t = k*math.tau/3
            r.rod(p, (p[0]+1.7*math.cos(t), 1.7*math.sin(t), p[2]-3), .03, 'Brass', n=5)
        r.rod((p[0], 0, p[2]-3.3), (p[0], 0, p[2]-2.95), .9, 'Brass', 1.9, 28)
    for s, title in ((-1, 'THE TALLER ONE'), (1, 'THE TALLER ONE')):
        r.box(s*(L-4.6), -W-.25, H-1.7, 8.6, .2, 1.3, 'Night blue')
        write(r, title, s*(L-4.6), -W-.37, H-1.05, .72, 'Gold glow', 'Serif', 8)
        r.box(s*(L-.3), 0, -5, .6, 2*W+2, H+9, 'Steel dark')
    write(r, 'apparently', L-4.6, -W-.15, H-2, .4, 'Pink leak', 'Serif')
    return r


# ---- The Slant
def kiss():
    """A tower that fell until the one beside it caught it, 38 m from wall to wall. Under the place where they touch is just room for a cab."""
    r = blank('sight_kiss')
    a, b, half = V((-19, 0, -27)), V((19, 0, 27)), 5
    d = (b-a).normalized()
    turn = math.degrees(math.atan2(d.x, d.z))
    m = build.Matrix.Translation((a+b)/2) @ build.Matrix.Rotation(math.radians(turn), 4, 'Y')
    n = len(r.mesh.verts)
    for v in r.mesh.verts:
        v.tag = True
    long = (b-a).length-1.5
    r.box(0, 0, -long/2, 2*half, 11, long, 'Tower skin')
    floors = int(long/3.4)
    for k in range(floors):
        z = -long/2+k*long/floors
        r.box(0, 0, z, 2*half+.5, 11.5, .3, 'Rust' if k % 3 else 'Iron')
        for s in (-1, 1):
            for x in (-3.3, -1.1, 1.1, 3.3):
                p = rng.random()
                r.box(x, s*5.53, z+1, 1.5, .08, 1.5, 'Amber window' if p < .3 else 'Violet window' if p < .42 else 'Green tube' if p < .47 else 'Glass')
            for y in (-3.6, 0, 3.6):
                p = rng.random()
                r.box(s*(half+.03), y, z+1, .08, 2, 1.5, 'Amber window' if p < .3 else 'Violet window' if p < .4 else 'Glass')
    for v in r.mesh.verts:
        if not v.tag:
            v.co = m @ v.co
    # What held, and what people put there since: props, ropes, a doorstep from window to window
    for s in (-3.5, 3.5):
        r.rod((-19, s, 6), (-4.5, s, 1.5), .35, 'Iron', n=8)
        r.rod((-19, s, 22), (4.5, s, 15), .07, 'String', n=5)
        r.rod((-19, s, 26), (10, s, 23), .07, 'String', n=5)
    for k in range(40):                         # Broken brick round the place where they touch
        r.box(18.2+rng.uniform(-1, .6), rng.uniform(-6, 6), 22+rng.uniform(-3.5, 5), rng.uniform(.4, 1.1), rng.uniform(.4, 1), rng.uniform(.3, .7), rng.choice(('Brick red', 'Concrete', 'Tower skin')), rng.uniform(0, 90))
    for k in range(9):
        r.ball(18.3, -6+k*1.5, 17.6+.5*math.sin(k*1.9), .22, 'Paper lantern' if k % 2 else 'Warm lamp', n=10)
    r.rod((18.4, -6.3, 18), (18.4, 6.3, 18), .03, 'Iron', n=5)
    # A heart that somebody hung there
    pts = [(.105*(16*math.sin(t)**3), .105*(13*math.cos(t)-5*math.cos(2*t)-2*math.cos(3*t)-math.cos(4*t))) for t in [q*math.tau/28 for q in range(29)]]
    arc(r, [(13.2+x, -7.3, 24.4+z) for x, z in pts], .16, 'Pink leak', 8)
    for x in (12.4, 14):
        r.rod((x, -7.3, 25.2), (x, -5, 27), .03, 'Iron', n=5)
    r.box(19.4, 0, -28, .8, 14, 58, 'Tower skin')
    for k in range(16):
        for y in (-5.2, -2.6, 0, 2.6, 5.2):
            p = rng.random()
            r.box(18.97, y, -26+k*3.5, .08, 1.5, 1.7, 'Amber window' if p < .3 else 'Violet window' if p < .4 else 'Glass')
    return r


def plumb():
    r = blank('sight_plumb')
    out = -9                                    # How far from its wall it hangs
    for s in (-1, 1):
        r.rod((s*1.5, 0, 66), (0, out, 70), .25, 'Rust', n=8)
        r.rod((s*1.5, 0, 74), (0, out, 70.4), .18, 'Rust', n=8)
    r.rod((-.5, out, 70), (.5, out, 70), .8, 'Iron', n=20)
    r.rod((0, out, 70), (0, out, 6), .06, 'Steel', n=6)
    r.rod((0, out, 6.6), (0, out, 5.6), .25, 'Brass', .9, 20)
    r.rod((0, out, 5.6), (0, out, 3.2), .9, 'Brass', 1.35, 28)
    r.rod((0, out, 3.2), (0, out, 2.9), 1.5, 'Brass', n=28)
    r.rod((0, out, 2.9), (0, out, -.2), 1.35, 'Brass', .03, 28)
    # The ring under it, with a mark for each year, and where it pointed
    R = 4.2
    for k in range(36):
        a, b = k*math.tau/36, (k+1)*math.tau/36
        r.rod((R*math.cos(a), out+R*math.sin(a), -1), (R*math.cos(b), out+R*math.sin(b), -1), .2, 'Wood', n=8)
        r.box((R-.55)*math.cos(a), out+(R-.55)*math.sin(a), -1, .8, .07, .06, 'Cream', math.degrees(a))
    for s in (-1, 1):
        r.rod((s*3, 0, -3), (s*2.9, out+3, -1), .2, 'Rust', n=8)
        r.rod((s*3, 0, -.5), (s*3.6, out+2, -1), .14, 'Rust', n=8)
    for k in range(7):
        x, y = -2.6+k*.55, out+.3*math.sin(k*2)-.2
        r.rod((x, y, -1), (x, y, -.2), .03, 'Iron', n=5)
        r.box(x+.18, y, -.45, .4, .03, .25, ('Red', 'Mustard', 'Teal', 'Cream')[k % 4])
    r.rod((-4, out, -1.05), (4, out, -1.05), .07, 'Iron', n=6)
    r.box(0, -.15, 1.4, 6.2, .2, 2.5, 'Cream')
    write(r, 'THIS YEAR: 41 cm', 0, -.28, 3.2, .62, 'Iron', 'Serif', 5.8)
    write(r, 'still standing', 0, -.28, 2.3, .5, 'Red', 'Serif', 5.8)
    for x in (-2.5, 2.5):
        r.ball(x, -.6, 4.2, .22, 'Amber glow', n=10)
    return r


SIGHTS = (whale, sundial, council, dome, stairs, orangery, needle, needle_tip, golden_door, blank_board, promise, wheel, wheel_stand, soap_arm, balance, kiss, plumb)

if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    made = []
    for make in SIGHTS:
        rng.seed(make.__name__)
        it = make().finish()
        made.append(it)
        n = it.data.vertices
        print(it.name, len(it.data.polygons), 'faces', [round(f(v.co[i] for v in n), 1) for i in range(3) for f in (min, max)])
    bpy.ops.export_scene.gltf(filepath=str(HERE/'sights.glb'), export_apply=True, export_yup=True)
    if '--picture' in sys.argv:
        x = 0
        for i, o in enumerate(made):
            o.hide_render = False
            w = o.dimensions.x/2+4
            o.location = (x+w, 0, 0 if i < 7 else -70)
            if i == 7:
                o.location = made[6].location
                x = 0
                continue
            x += 2*w
        scene = bpy.context.scene
        scene.world = bpy.data.worlds.new('w')
        scene.world.use_nodes = True
        next(n for n in scene.world.node_tree.nodes if n.type == 'BACKGROUND').inputs[0].default_value = (.5, .55, .65, 1)
        sun = bpy.data.objects.new('s', bpy.data.lights.new('s', 'SUN'))
        sun.data.energy, sun.rotation_euler = 2.5, (.8, .25, .4)
        scene.collection.objects.link(sun)
        cam = bpy.data.objects.new('c', bpy.data.cameras.new('c'))
        cam.data.type = 'ORTHO'
        scene.collection.objects.link(cam)
        scene.camera = cam
        scene.render.engine = 'BLENDER_WORKBENCH'
        scene.display.shading.color_type, scene.display.shading.light = 'MATERIAL', 'STUDIO'
        for m in bpy.data.materials:
            m.diffuse_color = (*build.PAINTS[m.name][0], 1)
        cam.data.clip_end = 2000
        for name, at, wide, size in (('a', (175, 24), 350, (1800, 570)), ('b', (120, -20), 260, (1500, 1275))):
            cam.data.ortho_scale = wide
            tilt = math.radians(78)
            cam.location = (at[0], -400*math.sin(tilt), at[1]+400*math.cos(tilt))
            cam.rotation_euler = (tilt, 0, 0)
            scene.render.resolution_x, scene.render.resolution_y = size
            scene.render.filepath = sys.argv[-1].replace('.png', f'_{name}.png')
            bpy.ops.render.render(write_still=True)
