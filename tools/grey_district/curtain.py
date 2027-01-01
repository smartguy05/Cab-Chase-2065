"""Puts the vault of tools/rooms/curtain.py into the gap in the wall of the alley Behind the Falls, for the hiding place Behind the curtain.

Writes game/Grey/curtain.json. Run it after hides.py, and streets.py after it. It stops if anything is in the way."""
import json
import math

import build
from finds import standing_there
from geometry import Box, Grid
from hides import OUT, turned

ID, INWARDS = 'hiding_sump_11', 56.3             # The wall runs along the alley, and the gap goes straight into it
ASIDE, BACK, UNDER = -1, .8, 1.25                # The middle of the gap is beside the mark. The floor lies so far under it
DEEP, HALF, HIGH = 10.4, 3.9, 6.7                # As in tools/rooms/curtain.py


def main():
    mark = next(p for p in build.read('map/places.json')['places'] if p['id'] == ID)
    at = turned((mark['x'], mark['y'], mark['floor']*build.FLOOR), INWARDS, ASIDE, BACK, -UNDER)
    r = lambda *v: [round(q, 2) for q in v]
    own = Box(turned(at, INWARDS, 0, DEEP/2, HIGH/2), (DEEP/2-.2, HALF-.2, HIGH/2), INWARDS)
    way = Box(turned(at, INWARDS, 0, -5, 3), (4.5, 3, 2.5), INWARDS)
    wrong = [(h.kind, [round(v) for v in h.centre]) for rows in standing_there() for box in (own, way) for h in Grid(rows).hits(box)]
    if wrong:
        raise SystemExit(f'In the way of {mark["name"]}: {wrong}')
    box = lambda a, b, z, along, across, up: r(*turned(at, INWARDS, a, b, z), along, across, up, INWARDS)
    solid = [box(0, DEEP/2-.5, -.3, DEEP/2+.5, 4.6, .3), box(0, DEEP+.15, 4.2, .15, 4.6, 4.2), box(0, DEEP/2, 7.7, DEEP/2, 4.6, .9)]
    solid += [box(s*4.3, DEEP/2, 4.2, DEEP/2, .4, 4.2) for s in (-1, 1)]
    clear = [r(*own.centre, DEEP/2+1, 4.6, HIGH/2+1, INWARDS)]
    line = lambda rows: '[\n'+',\n'.join(json.dumps(v, separators=(',', ':')) for v in rows)+'\n]'
    (OUT/'curtain.json').write_text('{"many":'+line([['curtain', *r(*at), INWARDS]])+',\n"clear":'+line(clear)+',\n"solid":'+line(solid)+'}\n')
    print('The vault stands at', r(*at), 'and its middle is', round(math.dist(turned(at, INWARDS, 0, 4.5, 1.1), (mark['x'], mark['y'], mark['floor']*build.FLOOR)), 1), 'm from the mark')


if __name__ == '__main__':
    main()
