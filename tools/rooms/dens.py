"""The five hidden garages of the factions. Run: blender -b -P tools/rooms/dens.py. Each is a room with one way in, and a door of two leaves that slide behind its front.
Measures as in build.py: x to the right, y inwards from the front, z up. The left leaf is the one at x below 0. Writes dens.glb and dens.json."""
import json
import math
import pathlib
import sys

import bpy

HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import build
from build import Room, rng

SIZE = (15.6, 21, 6.8, 2.8, 3.7)               # Wide, deep, high, the height a cab flies at, and half of the opening
HALF, HIGH, TOP = 3.7, 5.6, 9.4                 # The opening, and how high the front stands
build.PAINTS.update({'Rust': ((.2, .065, .02), .85, .2, 0), 'Olive': ((.07, .085, .045), .8, 0, 0), 'Marble': ((.62, .6, .55), .18, 0, 0),
                     'Oil': ((.012, .012, .014), .15, 0, 0), 'Sea lamp': ((.15, .8, .75), .5, 0, 2.5), 'Night sky': ((.03, .06, .13), .5, 0, 0), 'Dusk': ((.5, .16, .05), .5, 0, 0)})


def den(name, floor, wall, ceiling, outside, frame, low=None):
    r = Room.__new__(Room)
    r.name, r.mesh = name, build.bmesh.new()
    r.w, r.l, r.h, r.mid, r.narrow = SIZE
    r.paints, r.people, r.lights, r.solid = [], [], [], []
    r.shell(floor, wall, ceiling, low)
    r.box(0, r.l, -.28, r.w+.5, .3, r.h+.56, wall)
    if low:
        r.box(0, r.l-.2, 0, r.w-.1, .1, 1.3, low)
    for s in (-1, 1):                          # The front, higher than the room behind it
        r.box(s*(HALF+(r.w/2+.6-HALF)/2), .2, -.28, r.w/2+.6-HALF, .4, TOP+.28, outside)
        r.box(s*(HALF+.12), .1, 0, .24, .6, HIGH, frame)
    r.box(0, .2, HIGH, 2*HALF, .4, TOP-HIGH, outside)
    r.box(0, .1, HIGH, 2*HALF+.5, .6, .25, frame)
    r.box(0, .2, TOP, r.w+1.6, .8, .3, frame)
    r.box(0, 6, r.h+.28, r.w+1, 11.6, .3, 'Concrete')
    r.box(0, -1.2, -.28, 9, 2.4, .28, 'Concrete')   # A step to hover over
    for s in (-1, 1):
        r.ball(s*4.5, -.25, 4.6, .2, 'Warm lamp')
        r.rod((s*4.5, .05, 4.8), (s*4.5, -.25, 4.8), .04, 'Iron', n=8)
    return r


def leaf(name, side):
    r = Room.__new__(Room)
    r.name, r.mesh, r.paints, r.people, r.lights, r.solid = name, build.bmesh.new(), [], [], [], []
    r.side, r.w, r.h = side, 2*HALF+.1, HIGH
    return r


def plank(r, x, z, sx, sz, paint, y=.5, thick=.06):
    """Something on a closed door, where x goes from -HALF to HALF over both leaves. Each leaf takes its part."""
    a, b = max(x-sx/2, 0 if r.side > 0 else -HALF-.05), min(x+sx/2, HALF+.05 if r.side > 0 else 0)
    if b-a > .01:
        r.box((a+b)/2, y, z, b-a, thick, sz, paint)


def doors(name, body, draw):
    out = []
    for side, word in ((-1, 'left'), (1, 'right')):
        r = leaf(f'{name}_{word}', side)
        plank(r, 0, .02, 2*HALF+.1, HIGH+.1, body, .66, .2)
        draw(r)
        out.append(r)
    return out


def choir():
    r = den('den_choir', 'Parquet', 'Peach', 'Cream', 'Red', 'Brass', 'Dark wood')
    w = r.w/2
    for k in range(3):                         # Steps for the choir along the back wall
        r.box(0, r.l-.9-k*1.0, 0, 13, 1, 1.5-k*.5, 'Wood')
    for k in range(3):
        for i in range(7):
            if rng.random() < .75:
                r.person(rng.choice(('person_club', 'person_listen', 'person_vendor', 'person_office')), (i-3)*1.7+(k % 2)*.5, r.l-.9-k*1.0, 180, 'looks', 1.5-k*.5)
    for s in (-1, 1):
        for k in range(5):
            y = 3+k*2.6
            x = s*(w-1.2)
            r.rod((x, y, 0), (x, y, 1.15), .03, 'Iron', n=6)         # A music stand
            r.box(x-s*.05, y, 1.1, .05, .6, .42, 'Brass')
            r.chair(x+s*.55, y+.6, 90*s, 'Red')
            # A horn on the wall: a tube, a bend and a bell
            z = 2.6+.5*(k % 2)
            r.rod((s*(w-.3), y-.7, z), (s*(w-.3), y+.5, z), .07, 'Brass', n=10)
            r.rod((s*(w-.3), y-.7, z+.35), (s*(w-.3), y+.3, z+.35), .05, 'Brass', n=10)
            r.rod((s*(w-.3), y-.7, z), (s*(w-.3), y-.7, z+.35), .06, 'Brass', n=10)
            r.rod((s*(w-.3), y+.5, z), (s*(w-.3), y+1.15, z), .09, 'Brass', .42, 20)
    for k in range(3):                         # A tuba, a drum and another tuba in the corner
        x = -w+2.0+k*.1
        r.rod((-w+1.6, 15.6-k*0.9, .3), (-w+1.6, 15.6-k*.9, .9), .3, 'Brass', .5, 20)
    r.rod((w-1.7, 14.2, .5), (w-1.7, 15.2, .5), .7, 'White', n=28)
    r.rod((w-1.7, 14.15, .5), (w-1.7, 14.25, .5), .74, 'Red', n=28)
    for s in (-1, 1):
        for y in (5, 11, 17):
            r.lamp(s*4.6, y, 1, .5, 'Brass')
    for y in (5, 14):
        r.light(0, y, 5.9, (1, .68, .36), 130)
    def draw(d):
        for i in range(6):                     # Panelled, with posters for a concert that was never held
            plank(d, -3.1+i*1.24, .3, 1.05, 2.2, 'Wood')
            plank(d, -3.1+i*1.24, 2.8, 1.05, 2.5, 'Wood')
        for x, c in ((-2.5, 'Mustard'), (2.5, 'Cream')):
            plank(d, x, 1.6, 1.6, 2.2, c, .46)
            plank(d, x, 3.3, 1.2, .25, 'Red', .44)
            for k in range(3):
                plank(d, x, 1.9+k*.35, 1.1-.2*k, .1, 'Iron', .44)
    return r, doors('den_choir', 'Dark wood', draw)


def velvet():
    r = den('den_velvet', 'Marble', 'Velvet', 'Cream', 'Marble', 'Gilt', 'Dark wood')
    w = r.w/2
    for i in range(7):
        for j in range(9):
            if (i+j) % 2:
                r.box((i-3)*2.1, 1.9+j*2.1, 0, 2.08, 2.08, .012, 'Tile dark')
    for s in (-1, 1):
        for k in range(4):
            y = 3.4+k*5
            r.post(s*(w-.9), y, .38, 'Marble')
            for z in (.1, 1.0, 5.9):
                r.rod((s*(w-.9), y, z), (s*(w-.9), y, z+.18), .48, 'Gilt', n=20)
            if k < 3:
                r.picture(s, y+2.5, 2, 2.9, 2.1, ('Night sky', 'Dusk', 'Teal', 'Red', 'Blue', 'Green')[k+(3 if s > 0 else 0)])
                r.rod((s*(w-.3), y+1.6, 4.5), (s*(w-.3), y+3.4, 4.5), .06, 'Gilt', n=8)
                r.box(s*(w-.3), y+2.5, 4.4, .1, 1.6, .05, 'Warm lamp')
    for k in range(13):                        # A curtain along the back
        r.rod((-6.6+k*1.1, r.l-.5, 0), (-6.6+k*1.1, r.l-.5, 6.2), .36, 'Velvet', n=12)
    r.box(0, r.l-.55, 6.1, r.w-.4, .9, .5, 'Gilt')
    r.solid.append([0, r.l-.5, 3.1, 13.9, .8, 6.2])
    r.box(-w+2.3, 18.6, 0, 1.1, 2.6, 1.1, 'Dark wood')    # The desk of the valet, with keys
    r.box(-w+2.3, 18.6, 1.1, 1.2, 2.8, .06, 'Marble')
    for k in range(6):
        r.rod((-w+2.3, 17.7+k*.35, 1.16), (-w+2.3, 17.7+k*.35, 1.3), .05, 'Gilt', n=8)
    r.person('person_office', -w+1.3, 18.6, -90)
    r.person('person_club', 5, 17.6, 150)
    r.person('person_club', 5.9, 16.8, 130)
    r.person('person_office', 4.3, 2.6, 170)
    for y in (7.2, 14.8):                      # Chandeliers, flat under the ceiling
        for rad, n, z in ((1.5, 18, 6.2), (.9, 12, 5.95)):
            pts = [(math.cos(i*2*math.pi/n)*rad, y+math.sin(i*2*math.pi/n)*rad) for i in range(n)]
            for i, p in enumerate(pts):
                q = pts[(i+1) % n]
                r.rod((*p, z), (*q, z), .035, 'Gilt', n=6)
                r.rod((*p, z), (*p, z+.2), .04, 'Crystal', .02, 6)
                r.rod((*p, z-.05), (*p, z-.3), .03, 'Crystal', .005, 6)
        r.light(0, y, 5.8, (1, .78, .5), 140)
    def draw(d):                               # A landscape in a golden frame: dusk over the lower city, and one small cab
        plank(d, 0, .25, 7.3, 5.3, 'Gilt', .5)
        plank(d, 0, .65, 6.5, 4.5, 'Night sky', .46)
        plank(d, 0, 1.5, 6.5, 1.5, 'Dusk', .44)
        d.mesh.verts.ensure_lookup_table()
        for i in range(17):
            tall = .5+1.5*abs(math.sin(i*2.3))
            plank(d, -3+i*.375, .65, .3, tall, 'Oil' if i % 3 else 'Night sky', .42)
            if i % 2:
                plank(d, -3+i*.375, .65+tall*.6, .07, .07, 'Warm lamp', .385, .03)
        for k in range(9):
            plank(d, 1.6, 2.9+k*.15, 1.35*math.sqrt(1-((k-4)/4.5)**2), .16, 'Mustard', .42, .04)
        plank(d, -1.4, 3.3, .62, .16, 'Warm lamp', .42, .04)
        plank(d, -1.4, 3.46, .3, .12, 'Mustard', .42, .04)
    return r, doors('den_velvet', 'Dark wood', draw)


def plumbing():
    r = den('den_plumbing', 'Concrete', 'Mint', 'Concrete', 'Teal', 'Copper', 'Tile')
    w = r.w/2
    for s in (-1, 1):
        for k, c in enumerate(('Copper', 'Steel', 'Rust', 'Copper', 'Green')):    # Far more pipes than one firm can need
            r.rod((s*(w-.3-.05*k), 1.2, 3.6+k*.48), (s*(w-.3-.05*k), r.l-.3, 3.6+k*.48), .1+.03*(k % 3), c, n=12)
        for k in range(6):
            y = 2.4+k*3.2
            r.rod((s*(w-.3), y, 0), (s*(w-.3), y, 3.6), .09, 'Copper', n=10)
            r.rod((s*(w-.38), y, 1.8), (s*(w-.62), y, 1.8), .03, 'Steel', n=6)
            r.rod((s*(w-.62), y, 1.8), (s*(w-.66), y, 1.8), .2, 'Red', n=16)
    r.box(-w+1.1, 9, .8, 1.3, 7, .1, 'Wood')    # A bench with everything but a wrench
    for y in (5.8, 9, 12.2):
        r.box(-w+1.1, y, 0, 1.1, .2, .8, 'Iron')
    for k in range(11):
        r.rod((-w+1.1+rng.uniform(-.4, .4), 5.9+k*.6, .9), (-w+1.1+rng.uniform(-.4, .4), 6.2+k*.6, .95), .05, rng.choice(('Steel', 'Copper', 'Red')), n=8)
    for k in range(3):
        r.shelf(-1, 9, 1.7+k*.6, 6.4, ('jar', 'jar', 'box'))
    for k in range(5):                         # Six sinks and a bath, all still in their paper
        r.box(w-1.2, 4+k*1.5, .0, 1, 1.1, .75, 'White')
        r.box(w-1.2, 4+k*1.5, .76, .7, .8, .02, 'Glass')
        r.rod((w-.8, 4+k*1.5, .75), (w-.8, 4+k*1.5, 1.05), .03, 'Steel', n=8)
    r.box(w-1.6, 14, 0, 1.6, 3.4, .8, 'White')
    r.box(w-1.6, 14, .81, 1.3, 3.1, .02, 'Water')
    r.ball(w-1.6, 13.4, .9, .14, 'Mustard')    # With a duck
    r.ball(w-1.6, 13.28, 1.06, .08, 'Mustard')
    r.box(0, r.l-1.2, 0, 5, 1.4, .76, 'Wood')  # The family at dinner
    for k in range(5):
        r.rod((-1.8+k*.9, r.l-1.2, .78), (-1.8+k*.9, r.l-1.2, .81), .22, 'White', n=16)
        r.person(rng.choice(('person_lunch', 'person_fitter', 'person_vendor', 'person_lunch')), -1.8+k*.9, r.l-2.25, 0)
    r.person('person_fitter', -w+2.3, 8, 90)
    r.person('person_fitter', w-2.5, 10.2, -90)
    for y in (4, 10, 16):
        for s in (-1, 1):
            r.box(s*3.6, y, r.h-.12, .5, 2.8, .12, 'White lamp')
    for y in (6, 15):
        r.light(0, y, 6, (.95, 1, .8), 120)
    def draw(d):                               # A shutter with the good advice to come back tomorrow
        for i in range(18):
            plank(d, 0, .1+i*.31, 7.3, .2, 'Steel' if i % 4 else 'Iron', .52)
        plank(d, 0, 2.2, 3, 1.4, 'Cream', .47)
        plank(d, 0, 3.05, 2.2, .18, 'Red', .44)
        plank(d, 0, 2.7, 2.5, .1, 'Iron', .44)
        plank(d, 0, 2.45, 1.7, .1, 'Iron', .44)
    return r, doors('den_plumbing', 'Iron', draw)


def cousin():
    r = den('den_cousin', 'Concrete', 'Olive', 'Dark wood', 'Dark wood', 'Red', 'Wood')
    w = r.w/2
    for s in (-1, 1):
        for k in range(7):
            y = 2.6+k*2.7
            r.rod((s*4.4, y, r.h), (s*4.4, y, r.h-.5), .015, 'Iron', n=5)
            r.ball(s*4.4, y, r.h-.9, .38, 'Red lamp', .8, 16)
            r.rod((s*4.4, y, r.h-1.3), (s*4.4, y, r.h-1.18), .15, 'Gilt')
        y = 2.2
        while y < 18:                          # Crates, and nobody asks what is in them
            a, b = rng.uniform(.9, 1.5), rng.uniform(.8, 1.3)
            if s > 0 and 8 < y < 13:
                y += 1
                continue
            z = 0
            for k in range(rng.randint(1, 3)):
                r.box(s*(w-.95), y+a/2, z, 1.3, a*.94, b, rng.choice(('Wood', 'Mustard', 'Wood', 'Teal')))
                r.box(s*(w-1.61), y+a/2, z+b*.35, .03, a*.5, b*.3, rng.choice(('Red', 'Cream', 'Iron')))
                z += b+.02
            y += a+rng.uniform(.1, .5)
    r.rod((w-2.2, 10.4, 0), (w-2.2, 10.4, .74), .09, 'Iron')    # A game of cards
    r.rod((w-2.2, 10.4, .74), (w-2.2, 10.4, .8), 1, 'Green', n=28)
    for k in range(4):
        a = k*math.pi/2+.5
        x, y = w-2.2+math.cos(a)*1.45, 10.4+math.sin(a)*1.45
        r.chair(x, y, math.degrees(a)+90, 'Red')
        r.person(rng.choice(('person_rest', 'person_lunch', 'person_listen')), x, y, math.degrees(a)+90)
        r.box(w-2.2+math.cos(a)*.6, 10.4+math.sin(a)*.6, .8, .1, .16, .01, 'White', math.degrees(a))
    r.lamp(w-2.2, 10.4, 3.2, .6, 'Green')
    for x in (-1.6, 1.6):                      # A cab without its insides, on a hoist at the back
        r.rod((x, r.l-1, 0), (x, r.l-1, r.h), .12, 'Mustard')
    r.rod((-1.6, r.l-1, 5.6), (1.6, r.l-1, 5.6), .12, 'Mustard')
    r.rod((0, r.l-1, 5.6), (0, r.l-1, 3.6), .03, 'Steel', n=6)
    r.box(0, r.l-1, 2.6, 1.4, .9, 1, 'Steel')
    for k in range(5):
        r.rod((-.55+k*.27, r.l-1.1, 3.6), (-.55+k*.27, r.l-1.1, 3.85), .07, 'Copper', n=8)
    r.person('person_fitter', 2.6, r.l-1.4, 120)
    r.person('person_vendor', -4.2, 17.5, 200)
    for y in (6, 15):
        r.light(0, y, 5.9, (1, .46, .24), 120)
    def draw(d):                               # A tea house that is always just closed
        for i in range(5):
            plank(d, -2.96+i*1.48, .3, 1.36, 5, 'Wood', .53)
            for k in range(6):
                plank(d, -2.96+i*1.48, .5+k*.8, 1.12, .66, 'Cream' if (i+k) % 5 else 'Warm lamp', .49)
        plank(d, 0, 2.6, .9, .9, 'Red', .45)
        plank(d, 0, 2.8, .5, .5, 'Gilt', .42)
    return r, doors('den_cousin', 'Dark wood', draw)


def tidemark():
    r = den('den_tidemark', 'Concrete', 'Rust', 'Iron', 'Rust', 'Steel', 'Olive')
    w = r.w/2
    for s in (-1, 1):                          # The lines that give it its name, one for each flood
        for z, c in ((1.9, 'Olive'), (2.5, 'White'), (3.6, 'Olive')):
            r.box(s*(w-.02), r.l/2, z, .05, r.l-.4, .08, c)
        for k in range(4):
            y = 3+k*4.6
            r.box(s*(w-.15), y, 0, .3, .3, r.h, 'Steel')
            r.rod((s*(w-.2), y, 5.8), (s*3.9, y, 6.5), .1, 'Steel', n=8)
    for k in range(4):                         # Engines that came out of the water
        y = 4.4+k*3.3
        r.box(-w+1.3, y, 0, 1.5, 2, .5, 'Wood')
        r.box(-w+1.3, y, .5, 1, 1.5, .8, rng.choice(('Steel', 'Rust', 'Teal')))
        for i in range(4):
            r.rod((-w+1.3+(.3 if i % 2 else -.3), y-.5+i*.33, 1.3), (-w+1.3+(.3 if i % 2 else -.3), y-.5+i*.33, 1.6), .1, 'Copper', n=10)
    r.box(w-1.3, 8, 0, 2, 8, .7, 'Steel')      # A tank to look for bubbles in
    r.box(w-1.3, 8, .7, 1.8, 7.8, .03, 'Water')
    for y in (4.6, 11.4):
        r.ball(w-1.3, y, .6, .16, 'Sea lamp')
    for k in range(4):                         # Diving suits on their hooks
        y = 14+k*1.2
        x = w-.6
        r.rod((x, y, 1), (x, y, 2.1), .28, 'Mustard', .34, 14)
        r.ball(x, y, 2.45, .28, 'Copper')
        r.rod((x-.2, y, 2.45), (x-.32, y, 2.45), .15, 'Glass', n=14)
        for d in (-.14, .14):
            r.rod((x, y+d, .25), (x, y+d, 1.05), .12, 'Mustard', n=10)
        for d in (-.42, .42):
            r.rod((x, y+d*.8, 2), (x, y+d, 1.2), .09, 'Mustard', n=10)
    r.rod((0, r.l-.35, r.h), (0, r.l-.35, 4.3), .04, 'Steel', n=6)         # A propeller, flat against the wall
    for k in range(4):
        a = k*math.pi/2+.4
        r.rod((0, r.l-.3, 3.9), (math.cos(a)*1.2, r.l-.3, 3.9+math.sin(a)*1.2), .14, 'Brass', .2, 10)
    r.rod((0, r.l-.55, 3.9), (0, r.l-.15, 3.9), .3, 'Brass', n=18)
    r.person('person_fitter', -w+2.9, 7.6, 90)
    r.person('person_fitter', w-3, 9.4, -90)
    r.person('person_rain', 3.4, r.l-2, 160)
    for y in (4, 10.5, 17):
        for s in (-1, 1):
            r.lamp(s*4.2, y, .9, .45, 'Iron', 'Sea lamp')
    for y in (6, 15):
        r.light(0, y, 5.9, (.45, .95, .85), 110)
    def draw(d):                               # Plates from ships, with rivets
        for i in range(4):
            for k in range(3):
                plank(d, -2.78+i*1.85, .15+k*1.82, 1.8, 1.76, ('Rust', 'Iron', 'Olive')[(i*2+k) % 3], .52)
                for a in (-.75, 0, .75):
                    for b in (.14, 1.52):
                        plank(d, -2.78+i*1.85+a, .15+k*1.82+b, .1, .1, 'Steel', .48, .04)
        plank(d, 0, 1.9, 7.3, .1, 'White', .47)
    return r, doors('den_tidemark', 'Iron', draw)


def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    about = {}
    for make in (choir, velvet, plumbing, cousin, tidemark):
        rng.seed(make.__name__)
        room, leaves = make()
        about[room.name] = {'size': SIZE, 'people': room.people, 'lights': room.lights, 'solid': room.solid}
        for one in (room, *leaves):
            it = one.finish()
            print(it.name, len(it.data.polygons), 'faces')
    (HERE/'dens.json').write_text('{\n'+',\n'.join(f'"{k}":{json.dumps(v, separators=(",", ":"))}' for k, v in about.items())+'\n}\n')
    bpy.ops.export_scene.gltf(filepath=str(HERE/'dens.glb'), export_apply=True, export_yup=True)


if __name__ == '__main__':
    main()
