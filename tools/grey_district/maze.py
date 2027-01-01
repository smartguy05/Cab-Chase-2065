"""The hedge maze of Crown Terrace: a garden on a deck, with hedges along the three ways through it and more of them around. Used by rooms.py."""
import math
import random

import build
from geometry import Box, legs

WAYS = ('HAL_CT_A06', 'HAL_CT_A07', 'HAL_CT_A08')
WEST, SOUTH, EAST, NORTH = -14, 572, 150, 752       # Further out the ways come up to the garden, or leave it
CELL = 9.
WAY_Z, UNDER = 3157., 4.4                           # Height of the ways, and how far below it the lawn is
DEEP, TALL, THICK, LONG = 3., 7.2, 1.3, 4.5         # Of the deck and of a hedge, whose model is this long
OFF = 4.95                                          # From the middle of the way to the middle of its hedges: 7 m and a little are clear
CONE = 11.                                          # The clipped cone stands this far beyond the dead end


def away(x, y, lines):
    """How far a place is from the nearest way."""
    best = 1e9
    for a, b in lines:
        dx, dy = b[0]-a[0], b[1]-a[1]
        t = max(0, min(1, ((x-a[0])*dx+(y-a[1])*dy)/(dx*dx+dy*dy)))
        best = min(best, math.hypot(x-a[0]-t*dx, y-a[1]-t*dy))
    return best


def maze(towers, flown, narrow):
    rng = random.Random(1900)
    own = list(legs(e for e in build.DATA[1] if e['id'] in WAYS))
    lines = [(l.a, l.b) for l in own]
    top = WAY_Z-UNDER
    nx, ny = int((EAST-WEST)//CELL), int((NORTH-SOUTH)//CELL)
    middle = lambda i, j: (WEST+(i+.5)*CELL, SOUTH+(j+.5)*CELL)
    strange = lambda b: any(h.source not in WAYS for h in flown.hits(b))

    def has_room(i, j):
        x, y = middle(i, j)
        b = Box((x, y, top+(TALL-DEEP)/2), (CELL/2-.05, CELL/2-.05, (TALL+DEEP)/2), 0)
        return away(x, y, lines) < 62 and not strange(b) and not any(True for _ in towers.hits(b))
    cells = {(i, j) for i in range(nx) for j in range(ny) if has_room(i, j)}
    # Only what hangs together with the ways
    todo = [c for c in cells if away(*middle(*c), lines) < CELL/2]
    garden = set(todo)
    while todo:
        i, j = todo.pop()
        for c in ((i+1, j), (i-1, j), (i, j+1), (i, j-1)):
            if c in cells and c not in garden:
                garden.add(c)
                todo.append(c)
    # The deck in rows, each with the house below it
    decks, legs_down = [], 0
    for j in range(ny):
        i = 0
        while i < nx:
            if (i, j) not in garden:
                i += 1
                continue
            e = i
            while (e+1, j) in garden:
                e += 1
            x0, x1, y = WEST+i*CELL, WEST+(e+1)*CELL, SOUTH+(j+.5)*CELL
            decks.append(Box(((x0+x1)/2, y, top-DEEP/2), ((x1-x0)/2, CELL/2, DEEP/2), 0))
            i = e+1
    for i in range(0, nx-2, 3):                      # Towers of three by three cells carry it, where nothing flies below
        for j in range(0, ny-2, 3):
            if not all((i+a, j+b) in garden for a in range(3) for b in range(3)):
                continue
            x, y = middle(i+1, j+1)
            down = 0
            while top-DEEP-(down+1)*3.5 > 0:
                b = Box((x, y, top-DEEP-(down+.5)*3.5), (CELL*1.5-1, CELL*1.5-1, 1.74), 0)
                if any(True for _ in flown.hits(b)) or any(True for _ in towers.hits(b)):
                    break
                down += 1
            if down > 2:
                decks.append(Box((x, y, top-DEEP-down*1.75-.3), (CELL*1.5-1, CELL*1.5-1, down*1.75+.29), 0))
                legs_down += 1
    models = [['lawn', round(middle(i, j)[0], 2), round(middle(i, j)[1], 2), top, 90*((i+j) % 2), 0, ''] for i, j in sorted(garden)]
    on_deck = lambda x, y: (math.floor((x-WEST)/CELL), math.floor((y-SOUTH)/CELL)) in garden
    hedges = []

    def hedge(x, y, yaw):
        d = math.radians(yaw)
        ends = [(x+s*math.cos(d)*LONG/2, y+s*math.sin(d)*LONG/2) for s in (-1, 0, 1)]
        if all(on_deck(*p) for p in ends) and min(away(*p, lines) for p in ends) > OFF-.35:
            hedges.append((x, y, yaw))
    for leg in own:
        d = math.radians(leg.yaw)
        for side in (-1, 1):
            n = int((leg.run+2*OFF)//(LONG-.1))
            for k in range(n+1):
                s = -OFF+k*(leg.run+2*OFF)/n
                hedge(leg.a[0]+s*math.cos(d)-side*OFF*math.sin(d), leg.a[1]+s*math.sin(d)+side*OFF*math.cos(d), leg.yaw)
    # Where a way is narrower, a second row of hedges stands before the first, with its face where the grey block had it
    for b in narrow:
        if not on_deck(b.centre[0], b.centre[1]) or away(b.centre[0], b.centre[1], lines) > OFF+b.half[1]:
            continue
        leg = min(own, key=lambda l: abs((l.yaw-b.yaw+90) % 180-90)*100+away(b.centre[0], b.centre[1], [(l.a, l.b)]))
        d = math.radians(leg.yaw)
        nx_, ny_ = -math.sin(d), math.cos(d)
        side = 1 if (b.centre[0]-leg.a[0])*nx_+(b.centre[1]-leg.a[1])*ny_ > 0 else -1
        for s in (-LONG/2+.05, LONG/2-.05):
            far = side*(b.half[1]-THICK/2)
            hedges.append((b.centre[0]-far*nx_+s*math.cos(d), b.centre[1]-far*ny_+s*math.sin(d), leg.yaw))
    # The end of the blind way: a hedge across it, and the cone beyond
    blind = next(l for l in own if l.id == WAYS[2])
    d = math.radians(blind.yaw)
    for side in (-1, 0, 1):
        x, y = (blind.b[q]+(OFF+.6)*f+side*(LONG-.2)*g for q, f, g in ((0, math.cos(d), -math.sin(d)), (1, math.sin(d), math.cos(d))))
        if on_deck(x, y):
            hedges.append((x, y, blind.yaw+90))
    cone = (blind.b[0]+CONE*math.cos(d), blind.b[1]+CONE*math.sin(d))
    if on_deck(*cone):
        models.append(['maze', *(round(v, 2) for v in cone), top, round(blind.yaw, 2), 0, ''])
    # A maze on the rest of the lawn: every corner can be reached from every other
    calm = {c for c in garden if away(*middle(*c), lines) > OFF+CELL/2}
    joined, seen = set(), set()
    for start in sorted(calm):
        if start in seen:
            continue
        seen.add(start)
        path = [start]
        while path:
            i, j = path[-1]
            near = [c for c in ((i+1, j), (i-1, j), (i, j+1), (i, j-1)) if c in calm and c not in seen]
            if not near:
                path.pop()
                continue
            c = rng.choice(near)
            joined.add(frozenset(((i, j), c)))
            seen.add(c)
            path.append(c)
    for i, j in sorted(calm):
        x, y = middle(i, j)
        for c, ex, ey, yaw in (((i+1, j), CELL/2, 0, 90), ((i, j+1), 0, CELL/2, 0), ((i-1, j), -CELL/2, 0, 90), ((i, j-1), 0, -CELL/2, 0)):
            if frozenset(((i, j), c)) in joined or (c in calm and c < (i, j)):
                continue
            inward = .7 if c not in garden else 0       # On the edge of the deck it stands on it, not half over it
            for s in (-LONG/2, LONG/2):
                q, w = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))
                hedge(x+ex*(1-inward*2/CELL)+s*q*.98, y+ey*(1-inward*2/CELL)+s*w*.98, yaw)
    models += [['hedge', round(x, 2), round(y, 2), top, round(yaw+90, 2), 0, ''] for x, y, yaw in hedges]
    print(f'The Maze: {len(garden)} pieces of lawn, {len(hedges)} hedges, {legs_down} towers below')
    air = [Box((*middle(i, j), top+(TALL-DEEP)/2), (CELL/2, CELL/2, (TALL+DEEP)/2), 0) for i, j in garden]
    box = ((WEST+EAST)/2, (SOUTH+NORTH)/2, top+TALL/2+.5, (EAST-WEST)/2, (NORTH-SOUTH)/2, TALL/2+.6, 0)
    return models, decks, air, box
