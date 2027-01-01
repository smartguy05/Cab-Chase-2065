"""Puts a frame round each lane that goes straight up or down, from the pieces of tools/rooms/shafts.py.

Writes game/Grey/shafts.json. Run it after city.py, and streets.py after it. It stops if anything is in the way."""
import json
import math

import build
from city import column_room
from finds import standing_there
from geometry import Box, Grid, legs
from hides import OUT, turned

HALF, TALL, OVER = 13, 20, 16                     # As in tools/rooms/shafts.py
EVERY = 40                                        # From ring to ring. The game draws its strips of light as far apart (ColumnM in CabTrafficActors.cpp)


def main():
    flown = Grid()
    for leg in legs(e for e in build.DATA[1] if 'column' not in e):
        # Not the room that towers leave it, only what it flies through
        flown.add(Box(leg.point(.5), (leg.length/2+3, leg.width/2+3, leg.height/2+3+abs(leg.b[2]-leg.a[2])/2), leg.yaw, 'way', leg.route['id'] if isinstance(leg.route, dict) else str(leg.route)))
    blocks, taken = standing_there()
    grids = flown, Grid(blocks), Grid(taken)
    many, clear, solid, wrong = [], [], [], []
    r = lambda *v: [round(q, 2) for q in v]
    for line in build.DATA[1]:
        if 'column' not in line or ':' in line['id']:    # Those are the air beside a lane
            continue
        (x, y, middle), half = (lambda box: (box.centre, box.half))(column_room(line)[1])
        low, high = middle-half[2]+30, middle+half[2]-30    # It keeps 30 m more at each end
        heading, turn = line['column']['towards_deg'], line['column']['turn_m']
        at = lambda a, b, z: turned((x, y, 0), heading, a, b, z)
        put = lambda name, z: many.append(['shaft_'+name, *r(x, y, z), heading])
        box = lambda a, b, z, along, across, up: solid.append(r(*at(a, b, z), along, across, up, heading))
        up = line['path'][-1][2] > line['path'][0][2]
        foot, head = low-OVER, high+OVER
        z = foot
        while z < head-TALL:
            put('posts', z)
            z += TALL
        put('posts', head-TALL)
        for a in (-HALF, HALF):
            for b in (-HALF, HALF):
                n = math.ceil((head-foot)/700)    # Nothing longer than 800 m
                for k in range(n):
                    box(a, b, foot+(head-foot)*(k+.5)/n, .6, .6, (head-foot)/2/n)

        def beams(z, high):
            for s in (-1, 1):
                box(0, s*HALF, z, .4, HALF, high)
                box(s*HALF, 0, z, HALF, .4, high)
        rings = range(int((high-low-2*turn)//EVERY)+1)
        for k in rings:
            z = low+turn+k*EVERY if up else high-turn-k*EVERY
            put('ring', z)
            beams(z, .6)
        put('foot', foot)
        beams(foot+1, .7)
        put('top', head)
        beams(head-1, .7)
        put('gate', low if up else high)
        box(0, -HALF, (low if up else high)+13.2, .5, 12.5, 2.8)
        clear.append(r(x, y, (foot+head)/2, HALF+2, HALF+2, (head-foot)/2+3, heading))
        own = Box(tuple(clear[-1][:3]), tuple(clear[-1][3:6]), heading)
        wrong += [(line['id'], h.kind, [round(v) for v in h.centre]) for g in grids for h in g.hits(own)]
    if wrong:
        raise SystemExit(f'In the way of a lane up or down: {wrong}')
    line = lambda rows: '[\n'+',\n'.join(json.dumps(v, separators=(',', ':')) for v in rows)+'\n]'
    (OUT/'shafts.json').write_text('{"many":'+line(many)+',\n"clear":'+line(clear)+',\n"solid":'+line(solid)+'}\n')
    print(len(many), 'pieces,', len(solid), 'boxes')


if __name__ == '__main__':
    main()
