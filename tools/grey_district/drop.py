"""Hangs the rings of tools/rooms/drop.py in the Drop: one every 50 floors with its number on it, and the one with the name over the lanes of the Glassline.

Writes game/Grey/drop.json. Run streets.py after it, which hands it to the game with the fronts. It stops if anything flies or stands where a ring would hang."""
import json
import math

import build
from finds import grey, standing_there
from geometry import Box, Grid, legs
from hides import OUT, turned

INNER, DEEP, HIGH, BOARDS = 84, 1.8, 8, 6         # As in tools/rooms/drop.py
EVERY, CROWN, PITCH = 50, 711, 7.6                # Floors from ring to ring, the floor of the name, metres from figure to figure
# The piano, the heap of sofas, the bath and the vending machine on the landing: where, how far out, and half of their size
PILES = ((52, 26, (1.6, 2.2, 1.5)), (128, 31, (3, 4.2, 1.5)), (205, 24, (1.1, 1.9, .9)), (290, 33, (1, 1.3, 1.9)))
GONE = {50: 64}                                   # Degrees that have fallen off, round 180


def style(floor):
    return 'broken' if floor in GONE else 'sump' if floor <= 120 else 'shade' if floor <= 350 else 'mid' if floor <= 600 else 'glass'


def main():
    ends = [p for p in build.read('map/routes.json')['lines'] if p.get('name') == 'The Drop']
    points = {p['id']: p for p in build.read('map/routes.json')['points']+build.read('map/places.json')['places']}
    x, y = points[ends[0]['from']]['x'], points[ends[0]['from']]['y']
    top = max(points[e['from']]['floor'] for e in ends)
    flown = Grid()
    for leg in legs(e for e in build.DATA[1] if e.get('name') != 'The Drop'):
        leg.reserve(flown)
    blocks, taken = standing_there()
    grids = flown, Grid(blocks), Grid(taken)
    many, clear, solid, wrong = [], [], [], []
    r = lambda *v: [round(q, 2) for q in v]

    def hang(name, z, R, deep, high, gone=0, boards=0):
        many.append([name, *r(x, y, z), 90])
        for k in range(24):
            a = 15*k+7.5
            if abs(a-180) < gone/2-5:
                continue
            box = [*r(*turned((x, y, z), a, 0, R+deep/2, 0)), *r(deep/2, (R+deep)*math.tan(math.radians(7.5)), high/2), a]
            solid.append(box)
            clear.append([*box[:3], box[3]+2, box[4], box[5]+3, a])
            if any(True for g in grids for _ in g.hits(Box(tuple(clear[-1][:3]), tuple(clear[-1][3:6]), a))):
                wrong.append((name, round(z/build.FLOOR), a))
        for k in range(boards):
            if gone and abs(60*k-180) < gone/2:
                continue
            solid.append([*r(*turned((x, y, z), 60*k, 0, R-.5, 1)), .4, 13.4, 6.9, 60*k])
    for floor in range(EVERY, top, EVERY):
        z = floor*build.FLOOR
        hang('drop_'+style(floor), z, INNER, DEEP, HIGH, GONE.get(floor, 0), BOARDS)
        words = str(floor)
        for k in range(BOARDS):
            if floor in GONE and abs(60*k-180) < GONE[floor]/2:
                continue
            for i, c in enumerate(words):
                # Whoever reads it is in the middle, and looks the way the figure looks away from
                many.append([f'drop_figure_{c}', *r(*turned((x, y, z), 60*k, (i-(len(words)-1)/2)*PITCH, INNER-.95, .7)), 60*k])
    hang('drop_crown', CROWN*build.FLOOR, INNER+1, 2.4, 13)
    # Where everything ends up that falls out of a city. Its board says how long ago that was
    many.append(['drop_landing', *r(x, y, .7), 90])      # Over the ridges of the mud
    clear.append([*r(x, y, 4), 46, 46, 4, 0])
    for a, far, half in ((0, 44, (1, 7.5, 6.5)),):
        solid.append([*r(*turned((x, y, 0), a, 0, far, 6)), *half, a])
    for a, far, half in PILES:
        solid.append([*r(*turned((x, y, 0), a, 0, far, half[2])), *half, a])
    if wrong:
        raise SystemExit(f'In the way of a ring: {wrong}')
    line = lambda rows: '[\n'+',\n'.join(json.dumps(v, separators=(',', ':')) for v in rows)+'\n]'
    (OUT/'drop.json').write_text('{"many":'+line(many)+',\n"clear":'+line(clear)+',\n"solid":'+line(solid)+'}\n')
    print(len(many), 'pieces,', len(solid), 'boxes')


if __name__ == '__main__':
    main()
