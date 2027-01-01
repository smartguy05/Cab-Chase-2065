"""Puts up what the freight lifts run on: masts from the Shade to the Glassline, and a frame at each stop, from tools/rooms/lifts.py.

Writes game/Grey/lifts.json. Run it after city.py, and streets.py after it. It stops if
anything is in the way: then another side for the doors in `freight_lift.faces` of content/tuning.json, or another place on the map, helps."""
import json
import math

import build
from geometry import Box, Grid, legs
from finds import standing_there
from hides import OUT, turned

TALL, UNDER, OVER = 35, 12, 20                     # Of one piece of mast, and how far they go on beyond the stops
SIDE, BACK, FRONT = 12.05, 11.2, -9.2              # As in tools/rooms/lifts.py


def main():
    points = build.read('map/routes.json')['points']
    flown = Grid()
    for leg in legs(e for e in build.DATA[1] if e['kind'] != 'lift' and not any('freight_0' in e.get(k, '') for k in ('from', 'to'))):
        leg.reserve(flown)
    blocks, taken = standing_there()
    grids = flown, Grid(blocks), Grid(taken)
    many, clear, solid, lifts, wrong = [], [], [], [], []
    r = lambda *v: [round(q, 2) for q in v]
    for name, face in build.read('tuning.json')['freight_lift']['faces'].items():
        stops = sorted((p for p in points if p['id'].startswith(name+'_')), key=lambda p: p['floor'])
        x, y = stops[0]['x'], stops[0]['y']
        heading = face+180                         # Inwards
        at = lambda a, b, z: turned((x, y, 0), heading, a, b, z)
        box = lambda a, b, z, along, across, up: solid.append(r(*at(a, b, z), along, across, up, heading))
        lifts.append({'id': name, 'name': stops[0]['name'], 'at': [x, y], 'heading': heading, 'floors': [p['floor'] for p in stops]})
        low, high = (stops[k]['floor']*build.FLOOR for k in (0, -1))
        foot = low-UNDER
        pieces = math.ceil((high+OVER-foot)/TALL)
        top = foot+pieces*TALL
        for k in range(pieces):
            many.append(['lift_rail', *r(*at(0, 0, foot+k*TALL)), heading])
            box(0, BACK, foot+k*TALL, .7, SIDE, .9)
        for s in (-1, 1):
            # Nothing longer than 800 m
            for k in range(3):
                box(s*SIDE, 0, foot+(top-foot)*(k+.5)/3, 1.2, .7, (top-foot)/6)
        for p in stops:
            z = p['floor']*build.FLOOR
            many.append(['lift_stop', *r(*at(0, 0, z)), heading])
            box(0, FRONT, z+14.3, .4, 12, 2.6)
            box(0, FRONT, z-6.3, .6, 12, .7)
            for s in (-1, 1):
                box(s*SIDE, FRONT, z+5, .5, .5, 11.5)
        clear.append(r(*at(0, 1, (foot+top)/2), 12, 13, (top-foot)/2, heading))
        wrong += [name for g in grids for _ in g.hits(Box(tuple(clear[-1][:3]), tuple(clear[-1][3:6]), heading))]
    if wrong:
        raise SystemExit(f'In the way of a freight lift: {wrong}')
    line = lambda rows: '[\n'+',\n'.join(json.dumps(v, separators=(',', ':')) for v in rows)+'\n]'
    (OUT/'lifts.json').write_text('{"many":'+line(many)+',\n"clear":'+line(clear)+',\n"solid":'+line(solid)+',\n"lifts":'+line(lifts)+'}\n')
    print(len(many), 'pieces,', len(solid), 'boxes')


if __name__ == '__main__':
    main()
