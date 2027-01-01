"""The fronts of the named stops, each with its own look. Run: blender -b -P tools/rooms/stops.py [-- --picture FILE]. Writes stops.glb.
x to the right, y the way in, z up. The front edge of the deck is at y = 0 and its floor at z = 0, and the wall stands DEEP behind the edge.
A cab hovers before the middle, so the rail is open there, and the first two metres of the deck stay free for whoever waits."""
import math
import os
import pathlib
import sys

import bpy

HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import build
import sump
from zigzags import bicycle, blank, leaves, plant, rng

WIDE, DEEP, LOW, HIGH = 16, 3.8, -1.6, 7.4
FONTS = {k: f'/usr/share/fonts/truetype/dejavu/DejaVu{k}-Bold.ttf' for k in ('Serif', 'Sans')}
build.PAINTS.update({
    'Brick red': ((.24, .07, .035), .9, 0, 0), 'Ochre': ((.5, .27, .07), .85, 0, 0), 'Sky': ((.2, .38, .48), .8, 0, 0), 'Rose': ((.62, .2, .22), .8, 0, 0), 'Night blue': ((.02, .035, .1), .6, 0, 0), 'Pale': ((.7, .69, .64), .4, 0, 0),
    'Calm glow': ((.35, .75, 1), .5, 0, 1.6), 'Cold lamp': ((.75, .9, 1), .5, 0, 2.6), 'Amber glow': ((1, .5, .12), .5, 0, 2.2), 'Curtain glow': ((1, .7, .4), .7, 0, .9), 'Blue curtain glow': ((.35, .5, 1), .7, 0, .8), 'Gold glow': ((1, .68, .25), .4, 0, 1.6),
    'Police blue': ((.02, .06, .22), .5, .1, 0), 'Yellow': ((.85, .5, .03), .5, 0, 0), 'Petal yellow': ((.9, .55, .06), .7, 0, 0), 'Petal white': ((.85, .83, .78), .7, 0, 0), 'Petal blue': ((.16, .2, .62), .7, 0, 0), 'Screen': ((.15, .9, .6), .4, 0, 1.6),
    'Steel dark': ((.09, .1, .11), .4, .8, 0), 'Canvas': ((.3, .24, .14), .95, 0, 0), 'Hull': ((.05, .13, .14), .55, .2, 0), 'Paper lantern': ((1, .17, .06), .8, 0, 1.3)})


def write(r, words, x, y, z, size, paint, font='Sans', wide=None, deep=.05):
    """Letters that stand out of the wall. z is the middle of their height."""
    c = bpy.data.curves.new('words', 'FONT')
    c.body, c.size, c.align_x, c.align_y, c.extrude, c.resolution_u = words, size, 'CENTER', 'CENTER', deep, 2
    c.font = bpy.data.fonts.load(FONTS[font], check_existing=True)
    o = bpy.data.objects.new('words', c)
    bpy.context.scene.collection.objects.link(o)
    bpy.context.view_layer.update()
    data = bpy.data.meshes.new_from_object(o.evaluated_get(bpy.context.evaluated_depsgraph_get()))
    s = min(1, wide/max(.01, o.dimensions.x)) if wide else 1
    data.transform(build.Matrix.Translation((x, y, z)) @ build.Matrix.Rotation(math.pi/2, 4, 'X') @ build.Matrix.Diagonal((s, 1, 1, 1)))
    for face in r.mesh.faces:
        face.tag = True  # New faces do not always come last
    r.mesh.from_mesh(data)
    r._paint([face for face in r.mesh.faces if not face.tag], paint)
    bpy.data.objects.remove(o)


def base(r, wall, deck='Concrete', trim='Iron', rail='Iron', w=WIDE, high=HIGH, light='Warm lamp', braces=True):
    r.box(0, DEEP/2-.05, -.3, w, DEEP+.1, .3, deck)
    r.box(0, -.02, -.34, w+.1, .12, .36, trim)
    for x in range(-int(w/2)+2, int(w/2), 4):
        r.box(x, -.09, -.22, 1.6, .05, .1, light)
        if braces:
            r.rod((x, .5, -.3), (x, DEEP, LOW), .09, trim, n=8)
    r.box(0, DEEP+.35, LOW, w, .7, high-LOW, wall)
    r.box(0, DEEP+.2, high-.35, w+.4, 1.1, .35, trim)
    for s in (-1, 1):
        for h in (.5, 1.05):
            r.rod((s*2.5, .12, h), (s*w/2, .12, h), .035, rail, n=6)
            r.rod((s*(w/2-.05), .12, h), (s*(w/2-.05), DEEP, h), .035, rail, n=6)
        for k in range(5):
            x = s*(2.5+k*(w/2-2.55)/4)
            r.rod((x, .12, 0), (x, .12, 1.08), .04, rail, n=6)


def door(r, x, paint, w=1.3, h=2.5, frame='Dark wood', glass='Curtain glow', y=DEEP):
    r.box(x, y-.06, 0, w+.34, .2, h+.18, frame)
    r.box(x, y-.17, .04, w, .1, h-.04, paint)
    if glass:
        r.box(x, y-.235, h*.55, w*.6, .04, h*.32, glass)
    r.ball(x+w*.36, y-.27, h*.43, .06, 'Brass', n=8)
    r.box(x, y-.7, 0, w, .8, .035, 'Hedge dark')


def window(r, x, z, w, h, light='Curtain glow', frame='Dark wood', nx=2, nz=1, sill=True, y=DEEP):
    r.box(x, y-.05, z-.1, w+.24, .16, h+.2, frame)
    r.box(x, y-.14, z, w, .05, h, light)
    for i in range(1, nx):
        r.box(x-w/2+i*w/nx, y-.17, z, .07, .05, h, frame)
    for i in range(1, nz):
        r.box(x, y-.17, z+i*h/nz-.035, w, .05, .07, frame)
    if sill:
        r.box(x, y-.2, z-.18, w+.4, .4, .1, frame)


def awning(r, x, z, w, one, two, out=1.5, n=None):
    n = n or max(3, round(w/.6))
    for k in range(n):
        r.box(x-w/2+(k+.5)*w/n, DEEP-out/2, z, w/n, out, .05, one if k % 2 else two, 0, 20)
        r.box(x-w/2+(k+.5)*w/n, DEEP-out*.98, z-.5, w/n*.94, .04, .3, one if k % 2 else two)


def board(r, words, z, size, back, paint, wide=9, high=None, font='Sans', x=0, glow=None, y=DEEP):
    high = high or size*1.5
    r.box(x, y-.16, z-high/2, wide, .3, high, back)
    for s in (-1, 1):
        r.box(x, y-.3, z+s*(high/2)-.05, wide+.1, .14, .1, glow or 'Brass')
    write(r, words, x, y-.36, z, size, paint, font, wide-.7)


def lantern(r, x, z, paint='Warm lamp', y=DEEP):
    r.rod((x, y, z+.45), (x, y-.45, z+.45), .03, 'Iron', n=6)
    r.rod((x, y-.45, z-.05), (x, y-.45, z+.35), .15, paint, .19, 10)
    r.rod((x, y-.45, z+.35), (x, y-.45, z+.5), .25, 'Iron', .05, 10)


def crate(r, x, y, z, s, paint='Wood'):
    r.box(x, y, z, s, s*.8, s*.7, paint)
    for k in (-1, 1):
        r.box(x, y+k*s*.41, z+s*.1, s*1.02, .03, s*.1, 'Dark wood')
        r.box(x, y+k*s*.41, z+s*.5, s*1.02, .03, s*.1, 'Dark wood')


def bench(r, x, paint='Wood'):
    for k in range(3):
        r.box(x, DEEP-.75+k*.16, .45, 2, .13, .06, paint)
    r.box(x, DEEP-.25, .6, 2, .06, .5, paint)
    for s in (-.8, .8):
        r.box(x+s, DEEP-.55, 0, .08, .5, .46, 'Iron')


# ---- The Middles
def nobody_cafe():
    """A cafe on a corner that nobody remembers afterwards: steamed windows, one empty chair, and a board without a name."""
    r = blank('stop_nobody_cafe')
    base(r, 'Hull', 'Tile', 'Brass', light='Amber glow')
    board(r, 'CAFE', 6.1, 1.0, 'Night blue', 'Gold glow', 6, font='Serif')
    door(r, 0, 'Red', 1.4)
    for x in (-4.5, 4.5):
        window(r, x, 1, 4.6, 2.3, 'Warm lamp', 'Dark wood', 4, 1)
        awning(r, x, 4.1, 5.4, 'Night blue', 'Cream')
        r.box(x, DEEP-.3, .05, 4.6, .3, .75, 'Dark wood')
    for x in (-6, -3.4, 3.4, 6):                 # Small tables with a cup, and a chair each
        r.rod((x, DEEP-1.25, 0), (x, DEEP-1.25, .74), .05, 'Iron', n=8)
        r.rod((x, DEEP-1.25, .74), (x, DEEP-1.25, .79), .42, 'Pale', n=20)
        r.rod((x+.12, DEEP-1.3, .79), (x+.12, DEEP-1.3, .88), .05, 'White', .07, 10)
        s = 1 if x > 0 else -1
        r.box(x+s*.75, DEEP-1.25, .42, .42, .42, .05, 'Wood')
        r.box(x+s*.95, DEEP-1.25, .47, .05, .42, .5, 'Wood')
        for a in (-.17, .17):
            for b in (-.17, .17):
                r.rod((x+s*.75+a, DEEP-1.25+b, 0), (x+s*.75+a, DEEP-1.25+b, .43), .02, 'Iron', n=5)
    for x in (-5.8, -2.9, 2.9, 5.8):
        window(r, x, 4.75, 1.6, .9, rng.choice(('Curtain glow', 'Glass')), 'Dark wood', 2, 1, False)
    lantern(r, -1.25, 2.5, 'Amber glow')
    lantern(r, 1.25, 2.5, 'Amber glow')
    for x in (-7.5, 7.5):
        plant(r, x, DEEP-.5, 0, .55)
    return r


def landing():
    """For a passenger stop that has no house of its own: a door, a bench and a lamp."""
    r = blank('stop_landing')
    base(r, 'Concrete', 'Concrete', 'Teal')
    door(r, 0, 'Teal', 1.5)
    for s in (-1, 1):
        bench(r, s*3.6)
        window(r, s*5.6, 3.4, 1.9, 1.5, 'Curtain glow' if s > 0 else 'Glass', 'Cream', 2, 1)
        window(r, s*2.6, 3.9, 1.3, 1, 'Glass' if s > 0 else 'Curtain glow', 'Cream', 2, 1)
        lantern(r, s*1.35, 2.3)
        plant(r, s*6.9, DEEP-.5, 0, .55)
    r.box(0, DEEP-.75, 3.1, 4, 1.5, .1, 'Teal')
    for x in (-1.8, 1.8):
        r.rod((x, DEEP-1.4, 3.15), (x, DEEP, 4.1), .03, 'Iron', n=6)
    r.rod((-7.6, DEEP-.2, LOW), (-7.6, DEEP-.2, 7), .12, 'Iron', n=10)
    return r


def aviary_dome():
    """The gate of the dome: white iron like a bird cage, with hedges, and birds of brass."""
    r = blank('stop_aviary_dome')
    base(r, 'White', 'Pale', 'Brass', 'Brass', light='Gold glow', braces=False)
    board(r, 'THE AVIARY', 6.3, .8, 'Hull', 'Gold glow', 8, font='Serif')
    door(r, 0, 'White', 1.8, 2.9, 'Brass', 'Gold glow')
    for s in (-1, 1):
        x = s*4.7
        r.box(x, DEEP-.06, .9, 4.2, .1, 2.7, 'Hedge dark')
        for k in range(8):                       # A cage before the leaves
            r.rod((x-2.1+k*.6, DEEP-.35, 0), (x-2.1+k*.6, DEEP-.35, 3.7), .035, 'White', n=6)
        for z in (.1, 1.9, 3.7):
            r.rod((x-2.15, DEEP-.35, z), (x+2.15, DEEP-.35, z), .05, 'Brass', n=8)
        for k in range(12):
            leaves(r, x-1.9+k*.34, DEEP-.16, 1.1+(k*7 % 5)*.5, .24, 'Crown light' if k % 3 else 'Blossom')
        for k, z in ((-1, 2.05), (1.1, 3.85)):
            r.ball(x+k, DEEP-.35, z+.13, .13, 'Brass', 1, 10)
            r.ball(x+k+s*.13, DEEP-.35, z+.28, .075, 'Brass', 1, 8)
            r.rod((x+k, DEEP-.35, z+.13), (x+k-s*.34, DEEP-.35, z+.05), .06, 'Brass', .015, 8)
        lantern(r, s*1.6, 2.7, 'Gold glow')
        plant(r, s*7.3, DEEP-.55, 0, .6)
    return r


def noodle_plaza():
    r = blank('stop_noodle_plaza')
    base(r, 'Peach', 'Tile', 'Red', light='Amber glow')
    board(r, 'NOODLE PLAZA', 6.1, 1.0, 'Red', 'Gold glow', 11)
    for x in (-5.2, 5.2):                       # Two counters that look out, with pots that steam
        r.box(x, DEEP-.02, 1.1, 4.4, .1, 2.6, 'Warm lamp')
        r.box(x, DEEP-.5, 0, 4.8, .8, 1.1, 'Teal')
        r.box(x, DEEP-.6, 1.1, 5, 1.1, .1, 'Wood')
        awning(r, x, 3.9, 5, 'Red', 'Cream')
        for k in range(4):
            r.rod((x-1.7+k*1.1, DEEP-.45, 1.2), (x-1.7+k*1.1, DEEP-.45, 1.55), .3, 'Steel', n=16)
            r.ball(x-1.7+k*1.1, DEEP-.45, 1.55, .27, 'Cream', .3, 12)
        for k in range(4):
            r.rod((x-1.8+k*1.2, DEEP-1.35, 0), (x-1.8+k*1.2, DEEP-1.35, .7), .05, 'Steel', n=6)
            r.rod((x-1.8+k*1.2, DEEP-1.35, .7), (x-1.8+k*1.2, DEEP-1.35, .8), .24, 'Red', n=14)
    door(r, 0, 'Teal', 1.6)
    r.rod((0, DEEP-.7, 4.1), (0, DEEP-.7, 4.6), .75, 'Cream', 1.15, 24)      # A bowl with sticks over the door
    r.rod((0, DEEP-.7, 4.6), (0, DEEP-.7, 4.63), 1.05, 'Amber glow', n=24)
    for s in (-.15, .15):
        r.rod((s, DEEP-.9, 4.6), (s+.9, DEEP-.5, 5.5), .035, 'Red', n=6)
    for k in range(9):
        r.ball(-7+k*1.75, .5, 3.1-.5*math.sin(math.pi*(k % 3)/2), .22, 'Paper lantern', 1.1, 12)
        r.rod((-7+k*1.75, .5, 3.3), (-7+k*1.75, .5, 4.5), .012, 'Iron', n=5)
    r.rod((-8, .5, 4.5), (8, .5, 4.5), .03, 'Iron', n=6)
    for s in (-1, 1):
        r.rod((s*7.9, .5, 0), (s*7.9, .5, 4.6), .07, 'Red', n=8)
    return r


def bennys_flat():
    r = blank('stop_bennys_flat')
    base(r, 'Brick red', 'Concrete', 'Teal')
    door(r, 0, 'Blue')
    write(r, '480', 0, DEEP-.24, 2.28, .2, 'Brass')
    for x, light in ((-4.3, 'Curtain glow'), (4.3, 'Blue curtain glow')):
        window(r, x, 1.1, 2.6, 1.9, light, 'Cream', 3, 2)
        r.box(x, DEEP-.45, .75, 2.8, .4, .28, 'Clay')
        for k in range(7):
            leaves(r, x-1.2+k*.4, DEEP-.5, 1.1, .22, 'Crown light' if k % 2 else 'Blossom')
    for x in (-5.5, -1.8, 1.8, 5.5):
        window(r, x, 4.5, 1.7, 1.5, rng.choice(('Curtain glow', 'Glass')), 'Cream', 2, 1)
    bicycle(r, -2.3, DEEP-.35, 0)
    lantern(r, 1.25, 2.3)
    r.rod((-7.7, .9, 3.9), (7.7, .9, 3.7), .015, 'Iron', n=5)                # Washing, and a shirt that is too big
    for k, c in enumerate(('White', 'Sky', 'Mustard', 'White', 'Rose', 'Teal')):
        x = (-6.9, -5.9, -4.6, 4.3, 5.6, 6.6)[k]
        r.box(x, .9, 2.9, .8, .03, .9, c)
    for x in (6.6, 7.2):
        plant(r, x, DEEP-.5, 0, .55)
    r.box(-6.6, DEEP-.4, 0, 1.2, .5, .8, 'Wood')
    for k in range(3):
        r.box(-6.6+k*.35-.35, DEEP-.4, .8, .28, .28, .4, ('Mustard', 'Red', 'Blue')[k])
    return r


def marguerites_flat():
    r = blank('stop_marguerites_flat')
    base(r, 'Rose', 'Marble', 'Brass', 'Brass')
    door(r, 0, 'Night blue', 1.5, 2.9, 'Cream')
    r.rod((0, DEEP-.05, 2.95), (0, DEEP-.25, 2.95), .95, 'Cream', n=24)       # A half round light over it
    r.rod((0, DEEP-.2, 2.95), (0, DEEP-.28, 2.95), .78, 'Warm lamp', n=24)
    for x in (-4.6, 4.6):                       # Tall windows. In one somebody has left a piano open
        window(r, x, .4, 3.2, 4.1, 'Curtain glow', 'Cream', 4, 3, False)
        for s in (-1, 1):
            r.box(x+s*1.35, DEEP-.2, .4, .55, .1, 4.1, 'Curtain')
        r.box(x, DEEP-.25, 4.3, 3.5, .2, .5, 'Curtain')
    r.box(-4.6, DEEP-.24, .9, 1.5, .05, .9, 'Dark wood')
    r.box(-4.6, DEEP-.27, 1.3, 1.3, .04, .1, 'White')
    for s in (-1, 1):
        r.rod((s*1.9, DEEP-.9, 0), (s*1.9, DEEP-.9, .7), .28, 'Cream', .42, 16)
        r.rod((s*1.9, DEEP-.9, .7), (s*1.9, DEEP-.9, 1.5), .06, 'Bark', n=8)
        leaves(r, s*1.9, DEEP-.9, 1.9, .55, 'Crown')
        lantern(r, s*1.3, 2.5)
    for k in range(8):
        r.box(-7+k*2, DEEP-.15, 5.3, .9, .25, 1.1, 'Cream')
    r.rod((7, .8, 0), (7, .8, .75), .04, 'Brass', n=8)                       # A small table with one chair
    r.rod((7, .8, .75), (7, .8, .8), .5, 'Marble', n=20)
    r.ball(7, .8, .92, .12, 'Red', n=10)
    return r


def florist():
    r = blank('stop_florist')
    base(r, 'Mint', 'Wood', 'Teal')
    board(r, 'FLORIST', 5.9, 1.05, 'Teal', 'Cream', 8, font='Serif')
    window(r, -4.4, .9, 5, 2.6, 'Warm lamp', 'Cream', 4, 1)
    window(r, 4.4, .9, 5, 2.6, 'Warm lamp', 'Cream', 4, 1)
    door(r, 0, 'Teal', 1.5)
    awning(r, 0, 4.1, 15, 'Mint', 'Cream', 1.3)
    petals = ('Blossom', 'Petal yellow', 'Petal white', 'Petal blue', 'Red', 'Crown light', 'Rose')
    for s in (-1, 1):                           # Steps full of buckets
        for j in range(3):
            r.box(s*4.9, DEEP-.35-j*.42, 0, 5.4, .42, .75-j*.3, 'Wood')
            for k in range(8):
                x, y, z = s*4.9-2.3+k*.66, DEEP-.37-j*.42, .75-j*.3
                r.rod((x, y, z), (x, y, z+.28), .14, 'Steel', .18, 10)
                leaves(r, x, y, z+.5, .24, petals[(k*3+j*2+(s > 0)) % 7])
    for x in (-2.1, 2.1):
        r.rod((x, DEEP-.8, 0), (x, DEEP-.8, .5), .3, 'Clay', .38, 14)
        r.rod((x, DEEP-.8, .5), (x, DEEP-.8, 1.5), .05, 'Bark', n=6)
        leaves(r, x, DEEP-.8, 1.8, .5, 'Blossom')
    for k in range(6):
        x = -6.6+k*2.65
        r.rod((x, DEEP-1.15, 3.55), (x, DEEP-1.15, 3.2), .012, 'Iron', n=5)
        leaves(r, x, DEEP-1.15, 2.95, .3, petals[k])
    return r


def bingo_hall():
    r = blank('stop_bingo_hall')
    base(r, 'Night blue', 'Velvet', 'Brass', 'Brass', light='Pink leak')
    balls = (('B', 'Red'), ('I', 'Blue'), ('N', 'Mustard'), ('G', 'Green'), ('O', 'Rose'))
    for k, (c, p) in enumerate(balls):
        x = -5.4+k*2.7
        r.rod((x, DEEP-.05, 5.6), (x, DEEP-.5, 5.6), 1.15, p, n=28)
        r.rod((x, DEEP-.45, 5.6), (x, DEEP-.56, 5.6), .85, 'White lamp', n=28)
        write(r, c, x, DEEP-.6, 5.6, 1.25, 'Night blue')
        for i in range(12):
            a = i*math.tau/12
            r.ball(x+1.02*math.cos(a), DEEP-.52, 5.6+1.02*math.sin(a), .07, 'Warm lamp', n=6)
    for x in (-1, 1):
        door(r, x, 'Red', 1.6, 2.8, 'Brass', 'Warm lamp')
    for s in (-1, 1):
        r.box(s*5, DEEP-.1, .6, 4.2, .2, 2.9, 'Brass')
        r.box(s*5, DEEP-.22, .75, 3.9, .06, 2.6, 'Cream')
        for i in range(5):                      # A card, and somebody has crossed out a row
            for j in range(4):
                x, z = s*5-1.5+i*.75, 1.05+j*.62
                write(r, str(1+(i*15+j*7+(s > 0)*4) % 75), x, DEEP-.27, z, .36, 'Night blue')
                if j == (1 if s > 0 else 2) and i != 2:
                    r.ball(x, DEEP-.28, z, .26, 'Pink leak' if i < 4 else 'Red', .9, 12)
    r.box(0, DEEP-.9, 3.5, 5.5, 1.8, .35, 'Brass')
    for k in range(11):
        r.ball(-2.5+k*.5, DEEP-1.82, 3.67, .09, 'Warm lamp' if k % 2 else 'Pink leak', n=8)
    return r


# ---- The Glassline
def ledger_vault():
    r = blank('stop_ledger_vault')
    base(r, 'Steel dark', 'Marble', 'Brass', 'Brass', light='Cold lamp')
    r.box(0, DEEP-.1, 0, 8.4, .3, 6.6, 'Steel')
    r.rod((0, DEEP-.1, 3.2), (0, DEEP-.7, 3.2), 2.9, 'Steel', n=48)           # A round door as tall as two cabs
    r.rod((0, DEEP-.6, 3.2), (0, DEEP-.95, 3.2), 2.35, 'Steel dark', n=48)
    r.rod((0, DEEP-.9, 3.2), (0, DEEP-1.1, 3.2), .55, 'Brass', n=24)
    for k in range(16):
        a = k*math.tau/16
        r.rod((2.62*math.cos(a), DEEP-.65, 3.2+2.62*math.sin(a)), (2.62*math.cos(a), DEEP-.85, 3.2+2.62*math.sin(a)), .14, 'Brass', n=10)
    for k in range(5):
        a = k*math.tau/5+.3
        r.rod((0, DEEP-1.05, 3.2), (1.5*math.cos(a), DEEP-1.05, 3.2+1.5*math.sin(a)), .08, 'Brass', n=8)
        r.ball(1.5*math.cos(a), DEEP-1.05, 3.2+1.5*math.sin(a), .16, 'Brass', n=10)
    for z in (1.6, 4.8):
        r.box(-3.3, DEEP-.5, z-.4, 1, .8, .8, 'Steel dark')
    for s in (-1, 1):
        for j in range(8):                      # Deposit boxes, and one that somebody left open
            for i in range(5):
                x, z = s*(5+i*.58), .35+j*.72
                r.box(x, DEEP-.06, z, .52, .12, .64, 'Brass' if (i+j) % 2 else 'Steel')
                r.ball(x+.14, DEEP-.14, z+.32, .05, 'Dark wood', n=6)
    r.box(6.16, DEEP-.35, 2.51, .5, .5, .55, 'Dark wood')
    write(r, 'LEDGER ROW', 0, DEEP-.25, 6.5, .5, 'Gold glow', 'Serif')
    r.box(3.55, DEEP-.35, 1.2, .4, .2, .6, 'Steel dark')
    r.box(3.55, DEEP-.47, 1.5, .3, .03, .2, 'Screen')
    return r


def ledger_service_door():
    r = blank('stop_ledger_service_door')
    base(r, 'Concrete', 'Concrete', 'Yellow', 'Yellow', light='Cold lamp')
    r.box(-3.6, DEEP-.1, 0, 4.6, .2, 3.5, 'Steel dark')                      # A shutter for goods, and a small door for people
    for k in range(13):
        r.box(-3.6, DEEP-.24, .1+k*.26, 4.2, .1, .22, 'Steel')
    door(r, 1.4, 'Steel dark', 1.2, 2.3, 'Yellow', None)
    write(r, 'STAFF ONLY', 1.4, DEEP-.24, 1.75, .17, 'Yellow')
    write(r, 'SERVICE', -3.6, DEEP-.12, 4.2, .8, 'Steel dark')
    r.box(1.4, DEEP-.35, 2.75, 1.5, .25, .18, 'Cold lamp')
    r.box(-3.6, DEEP-.35, 3.65, 3.6, .25, .14, 'Cold lamp')
    for k in range(3):
        x = 4+k*1.35
        r.box(x, DEEP-.75, .15, 1.1, 1, 1.2, ('Green', 'Blue', 'Steel dark')[k])
        r.box(x, DEEP-.8, 1.35, 1.16, 1.1, .1, 'Iron', 0, -6)
    for k in range(4):                          # Paper from the shredder
        r.ball(5.6+rng.uniform(-1, 1), DEEP-1.5, .15, .25, 'Cream', .6, 8)
    for s in (-7.4, 7.6):
        r.rod((s, DEEP-.2, LOW), (s, DEEP-.2, HIGH-.4), .16, 'Steel', n=10)
    for k in range(8):
        r.box(-6+.55*k-.0, -.1, -.33, .28, .06, .34, 'Iron', 0, 0)
    r.box(6.3, DEEP-.2, 3.4, .9, .4, .7, 'Steel dark')
    r.ball(6.3, DEEP-.42, 3.75, .1, 'Red lamp', n=8)
    return r


def chapel_of_calm():
    r = blank('stop_chapel_of_calm')
    base(r, 'Pale', 'Marble', 'Pale', 'Brass', light='Calm glow', high=8.6)
    for x, h, w in ((-5.6, 4.4, 1.7), (-3, 5.3, 1.7), (0, 6.3, 2.4), (3, 5.3, 1.7), (5.6, 4.4, 1.7)):       # Arches, the middle one the door
        for k, (d, p) in enumerate(((0, 'Brass'), (.14, 'Pale'), (.28, 'Calm glow'))):
            r.box(x, DEEP-.05-k*.07, .02, w-2*d, .1, h-w/2, p)
            r.rod((x, DEEP-k*.07, h-w/2), (x, DEEP-.1-k*.07, h-w/2), w/2-d, p, n=32)
    for s in (-.52, .52):
        r.box(s, DEEP-.3, 0, .98, .1, 3.1, 'Cream')
        r.rod((s*.3, DEEP-.38, 1.2), (s*.3, DEEP-.38, 1.9), .03, 'Brass', n=6)
    write(r, 'CHAPEL OF CALM', 0, DEEP-.1, 7.4, .72, 'Brass', 'Serif')
    write(r, 'breathe in', -5.6, DEEP-.2, 4.9, .34, 'Calm glow', 'Serif')
    write(r, 'breathe out', 5.6, DEEP-.2, 4.9, .34, 'Calm glow', 'Serif')
    for s in (-1, 1):
        r.box(s*4.4, 1.9, 0, 4, 1.1, .35, 'Marble')
        r.box(s*4.4, 1.9, .35, 3.7, .8, .02, 'Clear water')
        for k in range(4):
            r.ball(s*4.4-1.3+k*.9, 1.9, .38, .2, 'Lily', .4, 10)
        for k in range(3):                      # Stones, one on the other
            r.ball(s*7.1, 1.9, .2+k*.27, .32-.07*k, 'Old stone', .55, 14)
    return r


def ascendant_lobby():
    r = blank('stop_ascendant_lobby')
    base(r, 'Night blue', 'Marble', 'Steel', 'Steel', light='Cold lamp', high=9)
    for i in range(8):
        r.box(-7+i*2, DEEP-.08, 0, 1.9, .12, 8.2, 'Glass')
        r.box(-7.95+i*2, DEEP-.2, 0, .08, .25, 8.4, 'Steel')
    for j in range(3):
        r.box(0, DEEP-.2, 3.2+j*2.5, 16, .22, .08, 'Steel')
    r.box(0, DEEP-.2, 0, 5.8, .1, 3.1, 'Cold lamp')
    for s in (-1, 1):
        r.box(s*1.9, DEEP-.3, .05, 1.7, .06, 2.95, 'Glass')
        r.box(s*3.3, DEEP-.9, 0, .5, 1.5, 3.2, 'Marble')
    r.box(0, DEEP-1, 3.2, 7.4, 1.9, .3, 'Marble')
    for s in (-1, 1):                           # The mark: an A without its bar, and a light that goes up
        r.rod((s*1.25, DEEP-.35, 4.1), (0, DEEP-.35, 6.9), .17, 'Steel', n=10)
    r.ball(0, DEEP-.4, 5.2, .22, 'Cold lamp', n=12)
    write(r, 'ASCENDANT', 0, DEEP-.35, 7.7, .8, 'Cold lamp')
    for s in (-1, 1):
        r.box(s*5.7, DEEP-1, 0, 2.6, 1, .7, 'Marble')
        for k in range(5):
            r.rod((s*5.7-1+k*.5, DEEP-1, .7), (s*5.7-1+k*.5, DEEP-1, 1.9), .09, 'Hedge', .02, 8)
        r.ball(s*4, 1.2, .55, .22, 'Steel', n=12)
        r.rod((s*4, 1.2, 0), (s*4, 1.2, .4), .05, 'Steel', n=6)
    return r


def ascendant_roof():
    r = blank('stop_ascendant_roof')
    base(r, 'Steel dark', 'Steel dark', 'Yellow', 'Yellow', light='Cold lamp')
    for i in range(6):                          # Servers behind bars, with lamps that never rest
        x = -6.5+i*1.5+(4 if i > 2 else 0)
        r.box(x, DEEP-.35, 0, 1.3, .8, 3.5, 'Iron')
        for j in range(11):
            r.box(x, DEEP-.77, .25+j*.29, 1.1, .03, .2, 'Steel dark')
            for k in range(4):
                if rng.random() < .8:
                    r.box(x-.4+k*.16, DEEP-.8, .32+j*.29, .07, .03, .06, rng.choice(('Screen', 'Cold lamp', 'Calm glow', 'Amber glow')))
    door(r, 0, 'Yellow', 1.3, 2.4, 'Steel', None)
    write(r, 'NO ENTRY', 0, DEEP-.24, 1.7, .18, 'Iron')
    for x in (-5, 5):                           # Fans on top
        for k in (-1.4, 1.4):
            r.rod((x+k, DEEP-.05, 5.3), (x+k, DEEP-.35, 5.3), 1.1, 'Steel', n=28)
            r.rod((x+k, DEEP-.3, 5.3), (x+k, DEEP-.4, 5.3), .95, 'Iron', n=28)
            for b in range(6):
                a = b*math.tau/6
                r.rod((x+k, DEEP-.43, 5.3), (x+k+.85*math.cos(a), DEEP-.43, 5.3+.85*math.sin(a)), .1, 'Steel', .16, 6)
    r.rod((0, DEEP-.6, 5.2), (0, DEEP-1.1, 5.5), .15, 'Pale', 1.35, 28)        # A dish
    r.rod((0, DEEP-1, 5.4), (0, DEEP-1.9, 5.9), .03, 'Steel', n=6)
    r.ball(0, DEEP-1.9, 5.9, .12, 'Red lamp', n=8)
    for k in range(5):
        r.rod((-7.5, DEEP-.2-.0, 3.9+k*.14), (7.5, DEEP-.2, 3.9+k*.14), .05, ('Blue', 'Yellow', 'Red', 'Iron', 'Green')[k], n=6)
    return r


def billboard_ledge():
    r = blank('stop_billboard_ledge')
    base(r, 'Back of a board', 'Iron', 'Rust', 'Rust', light='Light leak', high=8.4)
    for x in (-7.4, -4.4, -1.5, 1.5, 4.4, 7.4):
        r.box(x, DEEP-.2, LOW, .18, .3, 9.6, 'Iron')
    for s in (-1, 1):
        for x in (-5.9, 0, 5.9):
            r.rod((x-s*1.35, DEEP-.25, 3.2), (x+s*1.35, DEEP-.25, 7.9), .06, 'Rust', n=6)
    for x in (-2.95, 2.95):
        r.box(x, DEEP-.08, .2, .06, .06, 7.6, 'Pink leak')
    for x in (-5.9, 5.9):                       # Floodlights that look over the edge, on a switch box
        r.rod((x, .6, 0), (x, .6, 1.3), .07, 'Iron', n=8)
        r.rod((x, .75, 1.3), (x, .2, 1.75), .28, 'Iron', .5, 18)
        r.rod((x, .2, 1.75), (x, .16, 1.78), .47, 'Cold lamp', n=18)
    r.box(-5.9, DEEP-.5, .2, 1.6, .7, 2.1, 'Green')
    write(r, 'DANGER', -5.9, DEEP-.88, 1.6, .26, 'Yellow')
    door(r, 0, 'Teal', 1.2, 2.3, 'Dark wood', 'Curtain glow')
    r.rod((3.6, DEEP-.3, 0), (3.6, DEEP-.3, 8.2), .05, 'Steel', n=6)
    r.rod((4.2, DEEP-.3, 0), (4.2, DEEP-.3, 8.2), .05, 'Steel', n=6)
    for k in range(20):
        r.rod((3.6, DEEP-.3, .4+k*.4), (4.2, DEEP-.3, .4+k*.4), .035, 'Steel', n=6)
    crate(r, 6.5, DEEP-.8, 0, .9)
    for k in range(3):
        r.rod((5.3+k*.4, DEEP-.7, 0), (5.3+k*.4, DEEP-.7, .45), .17, ('Red', 'Mustard', 'Blue')[k], n=12)
    return r


# ---- The Halo
def council_hall():
    r = blank('stop_council_hall')
    base(r, 'Marble', 'Marble', 'Gilt', 'Gilt', high=9, braces=False)
    for x in (-7, -4.6, -2.2, 2.2, 4.6, 7):
        r.rod((x, DEEP-.9, .35), (x, DEEP-.9, 5.9), .42, 'Marble', .36, 24)
        r.box(x, DEEP-.9, 0, 1.1, 1.1, .35, 'Marble')
        r.box(x, DEEP-.9, 5.9, 1, 1, .3, 'Gilt')
    r.box(0, DEEP-.7, 6.2, 16.2, 1.6, .9, 'Marble')
    write(r, 'COUNCIL HALL', 0, DEEP-1.53, 6.65, .55, 'Gilt', 'Serif')
    for k in range(9):                          # A gable in steps
        r.box(0, DEEP-.6, 7.1+k*.2, 15-k*1.65, 1.3, .21, 'Marble')
    r.ball(0, DEEP-1.3, 7.75, .42, 'Gilt', n=16)
    for s in (-.85, .85):
        r.box(s, DEEP-.12, 0, 1.6, .2, 4.4, 'Gilt')
        r.box(s, DEEP-.25, .1, 1.4, .1, 4.2, 'Dark wood')
        for j in range(3):
            r.box(s, DEEP-.32, .35+j*1.35, 1, .06, 1.1, 'Wood')
    for x in (-5.8, -3.4, 3.4, 5.8):
        window(r, x, 1.2, 1.3, 3.4, 'Warm lamp', 'Gilt', 2, 4, False)
    return r


def pell_residence():
    r = blank('stop_pell_residence')
    base(r, 'Pale', 'Marble', 'Gilt', 'Gilt', high=8)
    door(r, 0, 'Hedge', 1.8, 3.2, 'Gilt', None)
    write(r, 'PELL', 0, DEEP-.25, 2.5, .3, 'Gilt', 'Serif')
    for x in (-5, 5):
        window(r, x, .3, 3.6, 3.4, 'Warm lamp', 'Gilt', 3, 1, False)
    r.box(0, DEEP-.9, 3.9, 5, 1.8, .22, 'Pale')
    for s in (-1, 1):
        r.rod((s*2.2, DEEP-1.6, 0), (s*2.2, DEEP-1.6, 3.9), .14, 'Gilt', n=12)
        for j, size in enumerate((.62, .46, .3)):   # Box trees cut to balls
            leaves(r, s*3.05, DEEP-1, .95+j*.75, size, 'Crown dark')
        r.box(s*3.05, DEEP-1, 0, .8, .8, .5, 'Marble')
        r.box(s*6.5, 1.4, 0, 2.6, .8, .7, 'Hedge')
        r.box(s*6.5, 1.4, .7, 2.4, .6, .06, 'Hedge light')
    for x in (-6, -3, 0, 3, 6):
        window(r, x, 5, 1.7, 1.9, 'Curtain glow' if x else 'Warm lamp', 'Gilt', 2, 1, False)
    return r


def roe_terrace():
    """It hangs in the air by itself: two chairs, two glasses, and a view of nothing below."""
    r = blank('stop_roe_terrace')
    def disc(y, z, rx, ry, h, paint, n=40, taper=1):
        for i in range(n):
            a, b = (2*math.pi*k/n for k in (i, i+1))
            p = [(rx*math.cos(t), y+ry*math.sin(t)) for t in (a, b)]
            mid = [(u+v)/2 for u, v in zip(*p)]
            long = math.dist(*p)
            deep = math.hypot(mid[0], mid[1]-y)
            t = math.degrees(math.atan2(p[1][1]-p[0][1], p[1][0]-p[0][0]))
            r.box(mid[0]/2, y+(mid[1]-y)/2, z, long*1.02, deep, h, paint, t)
    # The deck is flat in front, where the cabs stop, and round behind
    r.box(0, 2.5, -.3, 16, 5, .3, 'Marble')
    disc(5, -.32, 8, 5.2, .31, 'Marble')
    r.box(0, 2.5, -.55, 15.4, 4.8, .25, 'Gilt')
    disc(5, -.56, 7.7, 4.9, .25, 'Gilt')
    for k, (rx, ry, z) in enumerate(((6.6, 4.4, -1.15), (4.8, 3.3, -1.85), (2.6, 2, -2.6))):
        disc(4.6, z, rx, ry, .7, 'Pale' if k % 2 == 0 else 'Steel dark', 28)
    for x, y in ((-5.2, 2), (5.2, 2), (-4.4, 7.4), (4.4, 7.4)):   # What holds it up
        r.rod((x, y, -.55), (x, y, -1.5), .7, 'Steel dark', n=18)
        r.rod((x, y, -1.5), (x, y, -1.62), .58, 'Calm glow', n=18)
        r.rod((x, y, -1.15), (x, y, -1.25), .78, 'Gilt', n=18)
    # The rail: open in front of the cab, and low where the two chairs are, so that nothing stands before the view
    for s in (-1, 1):
        for a, b in (((s*2.4, .15), (s*7.9, .15)), ((s*7.9, .15), (s*7.9, 5))):
            r.rod((*a, .95), (*b, .95), .05, 'Gilt', n=8)
            for k in range(8):
                x, y = (a[i]+(b[i]-a[i])*k/7 for i in (0, 1))
                r.rod((x, y, 0), (x, y, .95), .035, 'Gilt', n=6)
    ring = [(7.9*math.cos(t), 5+5.1*math.sin(t)) for t in [math.pi*k/24 for k in range(25)]]
    for p, q in zip(ring, ring[1:]):
        r.rod((*p, .95), (*q, .95), .05, 'Gilt', n=8)
        r.rod((*p, 0), (*p, .95), .035, 'Gilt', n=6)
    # A glass house for the lift, small and bright, with the only door
    r.box(0, 8.1, 0, 3.4, 2.4, .12, 'Gilt')
    for x in (-1.6, 1.6):
        for y in (7, 9.2):
            r.box(x, y, 0, .14, .14, 3, 'Gilt')
    for x in (-1.6, 1.6):
        r.box(x, 8.1, .1, .05, 2.1, 2.8, 'Blue curtain glow')
    r.box(0, 9.2, .1, 3.1, .05, 2.8, 'Curtain glow')
    r.box(0, 8.1, 3, 3.9, 2.9, .16, 'Gilt')
    for k, w in enumerate((3, 2, 1)):
        r.box(0, 8.1, 3.16+k*.22, w, w*.75, .22, 'Pale' if k % 2 == 0 else 'Gilt')
    door(r, 0, 'Hedge', 1.4, 2.5, 'Gilt', 'Curtain glow', 7.05)
    # Two chairs side by side with their backs to the door, and the table between them
    for x in (-5.9, -3.7):
        r.box(x, 2.3, .42, .72, .7, .1, 'Rose')
        r.box(x, 2.66, .5, .72, .1, .95, 'Rose')
        for s in (-1, 1):
            r.box(x+s*.4, 2.3, .66, .08, .74, .06, 'Gilt')
            for y in (1.98, 2.64):
                r.rod((x+s*.36, y, 0), (x+s*.36, y, .68), .03, 'Gilt', n=6)
    r.rod((-4.8, 2.2, 0), (-4.8, 2.2, .68), .05, 'Gilt', n=10)
    r.rod((-4.8, 2.2, 0), (-4.8, 2.2, .05), .26, 'Gilt', n=18)
    r.rod((-4.8, 2.2, .68), (-4.8, 2.2, .73), .44, 'Marble', n=24)
    for x in (-5, -4.6):
        r.rod((x, 2.05, .73), (x, 2.05, .82), .012, 'Pale', n=6)
        r.ball(x, 2.05, .89, .065, 'Blue curtain glow')
    r.rod((-4.8, 2.4, .73), (-4.8, 2.4, .98), .05, 'Hedge', n=10)
    r.rod((-4.8, 2.4, .98), (-4.8, 2.4, 1.1), .02, 'Gilt', n=8)
    # Box trees cut to balls, a rose bed, and lamps in the floor
    for x, y in ((5.9, 1.6), (6.6, 6.2), (-6.6, 6.2), (3.2, 8.8), (-3.2, 8.8)):
        r.box(x, y, 0, .8, .8, .55, 'Marble')
        for j, size in enumerate((.6, .44, .28)):
            leaves(r, x, y, .98+j*.72, size, 'Crown dark')
    r.box(4.1, 1, 0, 2.2, .7, .5, 'Marble')
    for k in range(9):
        r.ball(3.2+k*.22, 1+rng.uniform(-.2, .2), .62+rng.uniform(-.05, .08), .12, ('Rose', 'Petal white', 'Hedge light')[k % 3])
    for x in (-7, -2.4, 2.4, 7):
        r.box(x, .5, .005, .3, .3, .02, 'Warm lamp')
    for k in range(7):
        r.box(-6+k*2, -.02, -.24, 1.3, .06, .1, 'Warm lamp')
    return r


def staff_bay():
    r = blank('stop_staff_bay')
    base(r, 'Tile', 'Concrete', 'Teal', 'Steel', light='Cold lamp')
    board(r, 'STAFF', 5.9, .8, 'Teal', 'Cold lamp', 5)
    r.box(-3.8, DEEP-.1, 0, 5, .2, 3.7, 'Steel dark')
    r.box(-3.8, DEEP-.16, .1, 4.6, .15, 3.4, 'Cold lamp')
    for k in range(5):
        r.box(-3.8, DEEP-.3, 2.5+k*.22, 4.6, .08, .19, 'Steel')
    door(r, 1.2, 'Teal', 1.3, 2.4, 'Steel')
    for k in range(3):                          # Baskets with other people's linen
        x = 3.6+k*1.55
        r.box(x, DEEP-1, .3, 1.3, .9, .9, 'Canvas')
        r.ball(x, DEEP-1, 1.2, .5, 'White', .5, 10)
        for a in (-.5, .5):
            r.ball(x+a, DEEP-1.3, .15, .14, 'Iron', n=8)
    for k in range(6):                          # Coats and caps on hooks
        x = 3+k*.75
        r.ball(x, DEEP-.12, 3.5, .06, 'Brass', n=6)
        r.box(x, DEEP-.16, 2.2, .5, .12, 1.2, 'Night blue' if k % 2 else 'White')
    r.rod((-6.9, DEEP-.15, 4.6), (-6.9, DEEP-.3, 4.6), .55, 'White', n=24)     # A clock that is five minutes fast
    r.rod((-6.9, DEEP-.33, 4.6), (-6.9, DEEP-.33, 5), .03, 'Iron', n=5)
    r.rod((-6.9, DEEP-.33, 4.6), (-6.65, DEEP-.33, 4.7), .03, 'Red', n=5)
    return r


# ---- The Shade
def lantern_row_club():
    r = blank('stop_lantern_row_club')
    base(r, 'Night blue', 'Velvet', 'Red', 'Brass', light='Paper lantern', high=8.4)
    board(r, 'THE PAPER TIGER', 6.6, .95, 'Velvet', 'Amber glow', 12, glow='Paper lantern', font='Serif')
    r.rod((0, DEEP, 2.1), (0, DEEP-.25, 2.1), 2.3, 'Brass', n=40)              # A round door, as an eye
    r.rod((0, DEEP-.2, 2.1), (0, DEEP-.3, 2.1), 2.1, 'Red', n=40)
    r.box(0, DEEP-.33, .05, .9, .08, 4, 'Iron')
    for s in (-.1, .1):
        r.ball(s*4, DEEP-.38, 2, .1, 'Brass', n=8)
    for s in (-1, 1):
        for k in range(3):
            x = s*(3.4+k*1.9)
            for j in range(3-k % 2):
                z = 4.6-j*1.15
                r.ball(x, DEEP-.7, z, .42, 'Paper lantern', 1.05, 16)
                r.rod((x, DEEP-.7, z+.42), (x, DEEP-.7, z+.5), .16, 'Iron', n=10)
                r.rod((x, DEEP-.7, z-.5), (x, DEEP-.7, z-.42), .16, 'Iron', n=10)
            r.rod((x, DEEP-.7, 5.6), (x, DEEP-.7, 2), .015, 'Iron', n=5)
        for k in range(6):                      # Stripes
            r.box(s*(3+k*.85), DEEP-.05, .2, .3, .1, 1.5+.25*(k % 3), 'Amber glow' if k % 2 else 'Iron', 0, 0)
        r.rod((s*2.7, DEEP-1.5, 0), (s*2.7, DEEP-1.5, 1), .05, 'Brass', n=8)
        r.ball(s*2.7, DEEP-1.5, 1.05, .1, 'Brass', n=8)
    return r


def choir_hall():
    r = blank('stop_choir_hall')
    base(r, 'Rust', 'Iron', 'Brass', 'Brass', light='Amber glow')
    board(r, 'BRASS CHOIR', 6.2, .85, 'Iron', 'Gold glow', 9, font='Serif')
    r.box(-2.9, DEEP-.1, 0, 5.8, .2, 4.4, 'Iron')     # The loading door stands open, and the lamps are on in the hall
    r.box(-2.9, DEEP-.2, .05, 5.4, .06, 4.1, 'Amber glow')
    for k in range(4):
        x = -5+k*1.35
        r.rod((x, DEEP-.28, .05), (x, DEEP-.28, 1.3), .03, 'Iron', n=6)        # Music stands
        r.box(x, DEEP-.3, 1.25, .55, .04, .4, 'Iron', 0, 0)
        r.box(x+.45, DEEP-.27, .5, .45, .06, .06, 'Dark wood')
        r.box(x+.45, DEEP-.25, .5, .45, .05, .9, 'Dark wood')
    r.rod((4.6, DEEP-.9, .2), (4.6, DEEP-.9, 3.3), 1.15, 'Brass', n=28)        # One very large machine
    r.ball(4.6, DEEP-.9, 3.3, 1.15, 'Brass', .5, 20)
    for z in (.5, 1.6, 2.8):
        r.rod((4.6, DEEP-.9, z), (4.6, DEEP-.9, z+.14), 1.24, 'Iron', n=28)
    r.rod((4.6, DEEP-2.0, 2.2), (4.6, DEEP-2.12, 2.2), .4, 'White', n=20)
    r.rod((4.6, DEEP-2.14, 2.2), (4.8, DEEP-2.14, 2.42), .03, 'Red', n=5)
    for k in range(4):                          # Horns out of its top
        x = 3.2+k*1.0
        r.rod((x, DEEP-.5, 3.5), (x, DEEP-.5, 4.5), .11, 'Copper', n=10)
        r.rod((x, DEEP-.5, 4.5), (x, DEEP-1.3, 5), .12, 'Copper', .42, 18)
    door(r, 1.5, 'Teal', 1.2, 2.3, 'Iron')
    for s in (6.6, 7.3):
        r.rod((s, DEEP-.3, LOW), (s, DEEP-.3, HIGH-.5), .2, 'Copper', n=12)
    return r


def sorrel_clinic():
    r = blank('stop_sorrel_clinic')
    base(r, 'Tile', 'Tile dark', 'Steel', 'Steel', light='Green tube')
    for a, b in ((.55, 1.9), (1.9, .55)):        # A green cross
        r.box(-5.6, DEEP-.35, 5.7-b/2, a, .3, b, 'Green tube')
    write(r, 'DR. SORREL', .8, DEEP-.1, 5.9, .85, 'Teal', 'Serif')
    write(r, 'come in. do not shake', .8, DEEP-.1, 5.05, .36, 'Teal', 'Serif')
    door(r, 0, 'White', 1.4, 2.5, 'Steel', 'Frosted')
    for x in (-4.4, 4.4):
        window(r, x, 1, 3.6, 2.2, 'Frosted', 'Steel', 3, 1)
    r.box(-4.9, DEEP-.2, 1.1, .5, .04, 1.4, 'Steel dark')                     # Somebody's shadow behind the glass
    r.ball(-4.9, DEEP-.2, 2.65, .22, 'Steel dark', n=10)
    bench(r, 3.2, 'Steel')
    r.rod((6.6, DEEP-.9, 0), (6.6, DEEP-.9, 1.9), .03, 'Steel', n=6)           # A drip stand, outside for a smoke
    r.box(6.6, DEEP-.9, 1.55, .25, .1, .35, 'Clear water')
    for k in range(3):
        plant(r, -7.2+k*.7, DEEP-.5, 0, .4)
    lantern(r, 1.2, 2.5, 'Green tube')
    return r


def slant_refuge():
    r = blank('stop_slant_refuge')
    base(r, 'Ply', 'Wood', 'Rust', 'Rust', light='Amber glow')
    for k in range(9):                          # All of it has slid a little to one side
        r.box(-7.2+k*1.8, DEEP-.08, -1, 1.5, .12, 7.6, rng.choice(('Ply', 'Wood', 'Iron', 'Canvas', 'Rust')), 0, 0)
    r.box(0, DEEP-.25, 5.3, 9, .15, 1.2, 'Dark wood')
    write(r, 'REFUGE', -.2, DEEP-.36, 5.95, .95, 'Amber glow')
    write(r, 'mind the floor', 3, DEEP-.36, 5.5, .26, 'Cream', 'Serif')
    r.box(-4.2, DEEP-.15, .1, 4.4, .1, 3.1, 'Amber glow')
    for j in range(3):                          # Bunks seen from outside, with somebody's boots
        r.box(-4.2, DEEP-.3, .5+j*1.0, 4.3, .3, .1, 'Dark wood')
        r.box(-4.5, DEEP-.35, .6+j*1.0, 3.2, .25, .2, ('Sky', 'Rose', 'Mustard')[j])
        r.ball(-2.6, DEEP-.35, .75+j*1.0, .18, 'White', .7, 10)
    for x in (-5.9, -2.3):
        r.rod((x, DEEP-.35, .1), (x, DEEP-.35, 3.2), .06, 'Dark wood', n=6)
    door(r, .4, 'Mustard', 1.3, 2.4)
    r.rod((4.6, DEEP-1, .5), (4.6, DEEP-1, 1.25), .5, 'Iron', .58, 20)         # Soup for whoever comes
    r.rod((4.6, DEEP-1, 1.25), (4.6, DEEP-1, 1.27), .5, 'Amber glow', n=20)
    for k in range(3):
        a = k*2.1
        r.rod((4.6+.4*math.cos(a), DEEP-1+.4*math.sin(a), 0), (4.6, DEEP-1, .6), .04, 'Iron', n=6)
    r.ball(4.6, DEEP-1, .2, .3, 'Flame', .6, 10)
    bench(r, 6.6)
    for k in range(7):
        r.ball(-7+k*2.3, DEEP-.6, 4.3-.25*math.sin(k*1.5), .12, 'Warm lamp' if k % 3 else 'Dead lamp', n=8)
    return r


def shade_shelter():
    r = blank('stop_shade_shelter')
    base(r, 'Iron', 'Ply', 'Rust', 'Rust', light='Pink leak', high=5.6)
    for k in range(10):                         # A roof that hangs in the middle
        x = -7.2+k*1.6
        sag = .9*math.cos((x/8)*math.pi/2)
        r.box(x, 2.2, 4.6-sag, 1.62, 3.6, .07, 'Rust' if k % 3 else 'Canvas', 0, 5)
    for x in (-7.6, -2.8, 2.8, 7.6):
        r.rod((x, .7, 0), (x, .7, 4.5-.9*math.cos((x/8)*math.pi/2)), .09, 'Rust', n=8)
    r.rod((3.2, .8, 0), (2.5, .8, 3.7), .11, 'Wood', n=8)                     # A beam that somebody put under it
    for x in (-5.3, 5.3):
        bench(r, x)
    door(r, 0, 'Green', 1.2, 2.2, 'Rust')
    for k in range(4):
        umbrella = (-6.5+k*4.2, DEEP-.4, 3.1)
        r.rod((umbrella[0], umbrella[1], 2), umbrella, .02, 'Iron', n=5)
        r.rod(umbrella, (umbrella[0], umbrella[1], 3.4), .6, ('Teal', 'Red', 'Mustard', 'Blue')[k], .03, 8)
    r.box(6.9, DEEP-.6, 0, .9, .6, .8, 'Iron')
    r.ball(6.9, DEEP-.6, .95, .2, 'Amber glow', n=10)
    write(r, 'SHELTER', 0, DEEP-.05, 2.75, .45, 'Pink leak')
    return r


def police_yard():
    r = blank('stop_police_yard')
    base(r, 'Police blue', 'Concrete', 'White', 'White', light='Cold lamp')
    board(r, 'POLICE POUND', 6, .95, 'White', 'Police blue', 11, glow='Blue lamp')
    door(r, -5.6, 'Police blue', 1.3, 2.4, 'White', 'Cold lamp')
    r.box(-2.9, DEEP-.1, 1.1, 2.4, .2, 1.3, 'Cold lamp')                     # The window where you pay
    for k in range(7):
        r.rod((-4+k*.37, DEEP-.25, 1.1), (-4+k*.37, DEEP-.25, 2.4), .025, 'Steel', n=5)
    r.box(-2.9, DEEP-.4, .95, 2.7, .7, .1, 'Steel')
    write(r, 'PAY HERE', -2.9, DEEP-.15, 2.75, .32, 'White')
    r.box(3.4, DEEP-.1, 0, 8, .15, 3.7, 'Iron')                              # A cage, and the cabs of other people in it
    for x, c in ((1.2, 'Yellow'), (3.5, 'Car green'), (5.8, 'Yellow')):
        r.box(x, DEEP-.5, .55, 1.9, .9, .6, c)
        r.ball(x, DEEP-.45, 1.15, .75, c, .7, 16)
        r.box(x, DEEP-.97, 1.2, 1, .06, .35, 'Glass')
        r.box(x, DEEP-.5, 1.65, .5, .3, .16, 'Dead lamp')
        for s in (-.65, .65):
            r.ball(x+s, DEEP-.95, .85, .14, 'Dead lamp', n=8)
    for k in range(34):
        r.rod((-.5+k*.235, DEEP-1.2, 0), (-.5+k*.235, DEEP-1.2, 3.5), .016, 'Steel', n=5)
    for z in (.05, 1.7, 3.5):
        r.rod((-.5, DEEP-1.2, z), (7.3, DEEP-1.2, z), .035, 'Steel', n=6)
    for x in (-7.3, 7.6):
        r.ball(x, DEEP-.4, 4.4, .3, 'Blue lamp', n=14)
    return r


# ---- The Sump
def sump_clinic():
    r = blank('stop_sump_clinic')
    base(r, 'Hull', 'Wood', 'Rust', 'Rust', light='Turquoise lamp')
    for k in range(6):                          # The side of an old boat, plate by plate
        r.box(0, DEEP-.08, -1.4+k*1.35, 15.8, .1, 1.28, 'Hull' if k % 2 else 'Rust')
    for i in range(16):
        for k in range(6):
            r.ball(-7.5+i, DEEP-.15, -1.25+k*1.35, .05, 'Rust', n=5)
    for x in (-5.6, -3.2, 3.2, 5.6):            # Portholes
        r.rod((x, DEEP-.05, 2), (x, DEEP-.22, 2), .75, 'Brass', n=24)
        r.rod((x, DEEP-.15, 2), (x, DEEP-.26, 2), .6, 'Turquoise lamp' if x != 3.2 else 'Glass', n=24)
    door(r, 0, 'Hull', 1.3, 2.4, 'Brass', 'Turquoise lamp')
    write(r, 'LOWTIDE CLINIC', 0, DEEP-.2, 5.6, .85, 'Turquoise lamp')
    write(r, 'PAY IN FISH', 0, DEEP-.2, 4.6, .36, 'Cream')
    for a, b in ((.3, 1.1), (1.1, .3)):
        r.box(-6.8, DEEP-.3, 4.5-b/2, a, .15, b, 'Green tube')
    for s in (-1, 1):                           # Nets, floats and a boat hook
        for k in range(6):
            r.ball(s*(4.2+k*.6), DEEP-.5, 3.5-.3*math.sin(k*.6), .16, ('Red', 'Cream', 'Teal')[k % 3], n=10)
            r.rod((s*(4.2+k*.6), DEEP-.5, 3.5-.3*math.sin(k*.6)), (s*(4.8+k*.6), DEEP-.5, 3.5-.3*math.sin((k+1)*.6)), .025, 'String', n=5)
    crate(r, 5.9, DEEP-.8, 0, .9, 'Tide mark')
    crate(r, 6.9, DEEP-.8, 0, .8, 'Tide mark')
    bench(r, -4.6, 'Tide mark')
    return r


def hask_hideout():
    r = blank('stop_hask_hideout')
    base(r, 'Old stone', 'Ply', 'Rust', 'Rust', light='Dead lamp', high=6.6)
    for k in range(6):                          # Boards over everything but one window
        r.box(-4.6, DEEP-.1, .3+k*.55, 4.6, .1, .42, 'Ply' if k % 2 else 'Wood', 0, 0)
    r.rod((-6.4, DEEP-.2, .4), (-2.8, DEEP-.2, 3.4), .1, 'Wood', n=6)
    door(r, 0, 'Tide mark', 1.2, 2.3, 'Dark wood', None)
    for z in (.7, 1.5, 2):                      # Three locks
        r.box(-.5, DEEP-.27, z, .22, .1, .16, 'Brass')
    window(r, 4.2, 1.2, 2, 1.6, 'Curtain glow', 'Dark wood', 2, 2)
    r.rod((3.7, DEEP-.35, 1.1), (3.7, DEEP-.35, 1.3), .14, 'Clay', .19, 12)    # A plant pot on the sill. Mind the ring beside it
    leaves(r, 3.7, DEEP-.35, 1.55, .22, 'Crown')
    r.rod((4.5, DEEP-.36, 1.1), (4.5, DEEP-.36, 1.105), .17, 'Clay', n=16)
    drip = sump.drips
    drip(r, -7.5, 7.5, 6.2, DEEP-.02, 26)
    r.box(0, DEEP-.02, LOW, 15.9, .06, 1.5, 'Tide mark')
    for s in (-7, 6.9):
        r.rod((s, DEEP-.25, LOW), (s, DEEP-.25, 6.2), .15, 'Rust', n=10)
    r.rod((6.9, DEEP-.25, 3.6), (6.1, DEEP-.25, 3.6), .15, 'Rust', n=10)
    for k in range(4):
        r.box(-6.9+k*.5, DEEP-1.0, 0, .42, .6, .5+.3*(k % 2), 'Parcel')
    return r


STOPS = (nobody_cafe, landing, aviary_dome, noodle_plaza, bennys_flat, marguerites_flat, florist, bingo_hall, ledger_vault, ledger_service_door, chapel_of_calm, ascendant_lobby, ascendant_roof, billboard_ledge, council_hall, pell_residence, staff_bay,
         lantern_row_club, choir_hall, sorrel_clinic, slant_refuge, shade_shelter, police_yard, sump_clinic, hask_hideout, roe_terrace)

if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    made = []
    for make in STOPS:
        rng.seed(make.__name__)
        it = make().finish()
        made.append(it)
        n = it.data.vertices
        print(it.name, len(it.data.polygons), 'faces', [round(f(v.co[i] for v in n), 2) for f in (min, max) for i in range(3)])
    bpy.ops.export_scene.gltf(filepath=str(HERE/'stops.glb'), export_apply=True, export_yup=True)
    if '--picture' in sys.argv:
        made = [o for o in made if not os.environ.get('ONLY') or o.name == os.environ['ONLY'] or o.hide_set(True) or o.__setattr__('hide_render', True)]
        for i, o in enumerate(made):
            o.location = (i % 4*18, 0, -(i//4)*12)
        scene = bpy.context.scene
        world = bpy.data.worlds.new('w')
        scene.world, world.use_nodes = world, True
        back = next(n for n in world.node_tree.nodes if n.type == 'BACKGROUND')
        back.inputs[0].default_value, back.inputs[1].default_value = (.45, .5, .6, 1), .7
        sun = bpy.data.objects.new('s', bpy.data.lights.new('s', 'SUN'))
        sun.data.energy, sun.rotation_euler = 2.5, (.8, .25, .4)
        cam = bpy.data.objects.new('c', bpy.data.cameras.new('c'))
        cam.data.type, cam.data.ortho_scale = 'ORTHO', 72
        cam.location, cam.rotation_euler = (27, -80, -18), (math.radians(84), 0, 0)
        for o in (sun, cam):
            scene.collection.objects.link(o)
        scene.camera = cam
        scene.render.resolution_x, scene.render.resolution_y = 2000, 2000
        scene.render.filepath = sys.argv[-1]
        bpy.ops.render.render(write_still=True)
