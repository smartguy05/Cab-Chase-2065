"""Parks that hang between buildings. Each is a deck that several towers hold up, out of the way of everything that flies.

The sizes, how many there are and how many towers hold one are in content/tuning.json, under greenery.parks.
"""
import math
import random

import build
from geometry import Box, Grid

STEP = 2.       # Metres that a side grows at a time
INTO = 1.5      # and how far it goes into the tower that holds it


def grow(x, y, z, yaw, towers, clear, room, most):
    """From a point outwards, each side until a tower holds it or something flies there."""
    thick,above = room
    t = math.radians(yaw)
    c,s = math.cos(t),math.sin(t)
    reach = [4.,4.,4.,4.]                    # Right, left, ahead, back
    done = [False]*4
    held = [None]*4
    def box(r, low, high):
        u,v = (r[0]-r[1])/2,(r[2]-r[3])/2
        return Box((x+u*c-v*s,y+u*s+v*c,z+(low+high)/2),((r[0]+r[1])/2,(r[2]+r[3])/2,(high-low)/2),yaw,'park','park')
    if any(clear.hits(box(reach,-thick,above))) or any(towers.hits(box(reach,-thick,above))):
        return None
    while not all(done):
        for i in range(4):
            if done[i]:
                continue
            wide = i//2*2
            if reach[i]+STEP > most*.7 or reach[wide]+reach[wide+1]+STEP > most:
                done[i] = True
                continue
            more = list(reach)
            more[i] += STEP
            # Only the new strip, or towers that hold another side would count again
            strip = list(more)
            strip[i^1] = -reach[i]
            if any(clear.hits(box(strip,-thick,above))):
                done[i] = True
                continue
            hits = list({id(h):h for h in towers.hits(box(strip,-thick,0))}.values())
            reach = more
            if hits:
                done[i] = True
                held[i] = {(round(h.centre[0]),round(h.centre[1])) for h in hits}
                reach[i] += INTO
                if any(clear.hits(box(reach,-thick,above))):
                    return None
    holders = set().union(*(h for h in held if h))
    return box(reach,-thick,0),sum(h is not None for h in held),holders


def lanes_by_layer(routes):
    """Points along every lane, so that parks are where somebody sees them."""
    out = {}
    for e in routes:
        if e['kind'] not in ('lane','street') or 'column' in e:
            continue
        for a,b in zip(e['path'],e['path'][1:]):
            n = max(1,int(math.dist(a,b)/40))
            out.setdefault(e['layer'],[]).extend(tuple(p+(q-p)*k/n for p,q in zip(a,b)) for k in range(n))
    return out


def parks(blocks, clear):
    """The decks, as boxes of the kind park."""
    want = build.read('tuning.json')['greenery']['parks']
    points = {p['id']:p for p in build.read('map/routes.json')['points']}
    layer_of = lambda e: e.get('layer') or points.get(e.get('from'),{}).get('layer')
    routes = [dict(e,layer=layer_of(e)) for e in build.DATA[1]]
    near = lanes_by_layer(routes)
    towers = Grid(b for b in blocks if b.kind == 'tower')
    # Alley walls, sheds and the rest must not stand in the middle of one
    small = Grid(b for b in blocks if b.kind not in ('tower','ground'))
    made = []
    for layer,count in want['count'].items():
        spots = near.get(layer,[])
        found = 0
        rng = random.Random('parks '+layer)     # So that a change to one layer leaves the others
        for _ in range(want['tries']):
            if found >= count or not spots:
                break
            px,py,pz = rng.choice(spots)
            away,turn = rng.uniform(*want['from_lane_m']),rng.uniform(0,2*math.pi)
            x,y = px+away*math.cos(turn),py+away*math.sin(turn)
            z = round((pz+rng.uniform(*want['over_lane_m']))/build.FLOOR)*build.FLOOR
            if any(math.dist((x,y),m.centre[:2]) < want['apart_m'] for m in made if abs(m.centre[2]-z) < 200):
                continue
            best = None
            for yaw in (0,15,-15):
                deck = grow(x,y,z,yaw,towers,clear,(want['thick_m'],want['room_m']),want['most_m'])
                if not deck:
                    continue
                box,sides,holders = deck
                area = 4*box.half[0]*box.half[1]
                if min(sides,len(holders)) < want['held_by'][layer] or min(box.half[:2])*2 < want['least_m'] or any(small.hits(Box((*box.centre[:2],z+6),(box.half[0],box.half[1],8),yaw))):
                    continue
                if not best or area > best[0]:
                    best = area,box
            if best:
                made.append(best[1])
                found += 1
        print(f'{layer}: {found} of {count} parks')
    return made
