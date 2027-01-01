"""Puts a place of its own where the named stops had a pier: three finished models and the 22 fronts of tools/rooms/stops.py.

Each looks for room near its stop, with a wing of the house behind it that reaches to its back. The stop moves with it, in content/map/places.json.
A stop that has its place already keeps it. To look again, take its row out of the piers in ledges.json and run dropoffs.py first.
Writes game/Grey/scenes.json and its rows of ledges.json. Run it after hides.py, and glows.py and streets.py after it.
"""
import json
import math
import re

import build
from finds import grey, standing_there
from geometry import Box, Grid
from hides import OUT, take_away, turned, write_city
from landmarks import all_ways

PLACES = build.HERE.parents[1]/'content'/'map'/'places.json'
TARGET = OUT/'scenes.json'
# Its models, how wide it is, from how far below its floor to how far above, how deep, and how far behind its front edge the models have their middle.
# Then the way of somebody who gets out, from where they stand beside the cab: to the left as the front looks, back, and up
SCENES = {
    'party_terrace': (('scene_terrace', 'scene_guests'), 26.8, -10.2, 7.2, 13.9, 0, ((-1.6, .9, .03), (-.8, 1.6, .03), (0, 2.6, .03), (0, 7, .03), (0, 8.1, .5), (0, 8.8, .66))),
    'bank_middles': (('scene_bank',), 16.4, -3.2, 7.1, 9.3, 0, ((-1.6, .9, .03), (-.8, 1.5, .03), (0, 2.3, .03), (0, 3.4, .38), (0, 4, .4))),
    'posys_door': (('scene_posy',), 17.8, -4.2, 6.9, 3.5, 3.1, ((-1.3, .9, .03), (-.5, 1.4, .03), (-.3, 2, .03), (-.3, 2.6, .03))),
}
# The fronts are all alike: where the door is, and how high the wall goes
DOORS = {'noodle_plaza': (0, 7.5), 'bennys_flat': (0, 7.5), 'marguerites_flat': (0, 7.5), 'florist': (0, 7.5), 'bingo_hall': (1, 7.5), 'ledger_vault': (0, 7.5), 'ledger_service_door': (1.4, 7.5), 'chapel_of_calm': (-.5, 8.7),
         'ascendant_lobby': (0, 9.1), 'ascendant_roof': (0, 7.5), 'billboard_ledge': (0, 8.5), 'council_hall': (-.8, 9.1), 'pell_residence': (0, 8.1), 'staff_bay': (1.2, 7.5), 'lantern_row_club': (0, 8.5), 'choir_hall': (1.5, 7.5),
         'sorrel_clinic': (0, 7.5), 'slant_refuge': (.4, 7.5), 'shade_shelter': (0, 5.7), 'police_yard': (-5.6, 7.5), 'sump_clinic': (0, 7.5), 'hask_hideout': (0, 6.7), 'nobody_cafe': (0, 7.5), 'aviary_dome': (0, 7.5)}
SCENES.update({id: ((f'stop_{id}',), 16.5, -1.7, high, 4.6, 0, ((-1.6, .9, .03), (-.8, 1.5, .03), (x, 2.3, .03), (x, 3.2, .03))) for id, (x, high) in DOORS.items()})
# dropoffs.py found no house for these, so people waited in the air. They may move further
LANDINGS = ('passenger_stop_middles_06', 'passenger_stop_middles_10', 'passenger_stop_shade_09', 'passenger_stop_sump_03', 'passenger_stop_halo_01')
SCENES.update({id: (('stop_landing',), *SCENES['florist'][1:]) for id in LANDINGS})
LOST, LOST_FAR = ('nobody_cafe', 'aviary_dome', *LANDINGS), 75
# These have their floor already: the west platform by the tram, the deck of the memorial, and Roe's terrace, which hangs in the air.
# The front edge comes from fixed(), then the models, how deep it is, and the way in
FIXED = {
    'tram_platform_west': ((), 7, ((-1.6, .9, .03), (-.8, 1.3, .03), (-1.2, 2.7, .03), (-3.2, 3.4, .03), (-3.4, 6.5, .03))),
    'memorial': ((), 13.5, ((-1.6, .9, .03), (-.8, 1.6, .03), (-1, 4, .03), (-15.9, 6, .03), (-15.9, 12.9, .03))),
    'roe_terrace': (('stop_roe_terrace',), 10.3, ((-1.6, .9, .03), (-.8, 1.5, .03), (0, 2.4, .03), (0, 6.8, .03))),
}
GAP, BELOW, FAR, LONGEST = 3.2, 1, 24, 36         # As in dropoffs.py: a stop is where the cab hovers


def fixed(id, places):
    """The middle of the front edge, and the way in."""
    if id == 'tram_platform_west':
        _, x, y, z, yaw = next(v for v in grey('platforms')['pieces'] if v[0] == 'stop_west')
        return (x, y, z), (yaw+90) % 360
    if id == 'memorial':
        _, x, y, z, yaw, _ = next(v for v in grey('landmarks')['models'] if v[0] == 'line_9_memorial')
        return turned((x, y, z), yaw+90, 0, -11, 0), (yaw+90) % 360
    yaw = next(v for v in grey('ledges')['piers'] if v[5] == id)[3]
    x, y, z = build.position(places[id])
    return turned((x, y, z-BELOW), yaw+180, 0, GAP, 0), (yaw+180) % 360


def main():
    path = OUT/'city.json'
    city = json.loads(path.read_text())
    if TARGET.exists():
        take_away(path, city, json.loads(TARGET.read_text()))
    solid = Grid(standing_there()[0])
    flown, busy = all_ways(), Grid([])
    for name in ('hides', 'rooms', 'alleys')+(('market',) if (OUT/'market.json').exists() else ()):
        for row in grey(name)['clear']:
            busy.add(Box(tuple(row[:3]), tuple(row[3:6]), row[6]))
    for row in grey('finds')['finds']:
        busy.add(Box(tuple(row[1:4]), (3, 3, 3)))
    ledges = grey('ledges')
    for kind in ('ledges', 'piers'):
        for row in ledges[kind]:
            if len(row) < 6 or row[5] not in SCENES:
                busy.add(Box((row[0], row[1], row[2]+2), (6, 6, 4), row[3]))
    places = {p['id']: p for p in build.read('map/places.json')['places']}
    words = PLACES.read_text()
    hit = lambda grid, box: any(True for _ in grid.hits(box))
    r = lambda *v: [round(q, 2) for q in v]
    models, clear, houses = [], [], []
    for id, (names, wide, low, high, deep, origin, way) in SCENES.items():
        aim = build.position(places[id])
        tall, mid, best = (high-low)/2, (high+low)/2, None
        steps = sorted(((i*3, j*3) for i in range(-25, 26) for j in range(-25, 26) if math.hypot(i, j)*3 <= (LOST_FAR if id in LOST else FAR)), key=lambda o: math.hypot(*o))
        kept = next((v for v in ledges['piers'] if v[5] == id and len(v) > 7), None)
        if kept:
            dx, dy, _ = turned((0, 0, 0), kept[3]+180, 0, -GAP, 0)
            steps = [(kept[0]+dx-aim[0], kept[1]+dy-aim[1])]
        for dx, dy in steps:
            far = math.hypot(dx, dy)
            if best and far >= best[0]:
                break
            for yaw in [kept[3]] if kept else range(0, 360, 10):
                inwards = yaw+180
                edge = turned((aim[0]+dx, aim[1]+dy, aim[2]-BELOW), inwards, 0, GAP, 0)
                part = lambda a, b, half=wide/2: Box(turned(edge, inwards, 0, (a+b)/2, mid), ((b-a)/2, half, tall), inwards)
                body = part(0, deep)
                if any(hit(g, body) for g in (solid, flown, busy)) or hit(solid, Box(turned(edge, inwards, 0, -10, 2), (10, 6, 3), inwards)):
                    continue
                back = next((n for n in range(1, LONGEST) if hit(solid, part(deep, deep+n, wide/2*.8))), None)
                if not back or hit(flown, part(deep, deep+back)) or hit(busy, part(deep, deep+back)):
                    continue
                behind = sum(hit(solid, Box(turned(edge, inwards, k*wide/2, deep+back, mid), (2, .3, .3), inwards)) for k in (-.8, -.4, 0, .4, .8))
                score = far+back*1.5-behind*2+10
                if best is None or score < best[0]:
                    best = score, far, yaw, edge, back, behind
        if not best:
            print(f"{places[id]['name']}: no room, it keeps its pier")
            continue
        _, far, yaw, edge, back, behind = best
        inwards = (yaw+180) % 360
        print(f"{places[id]['name']}: {far:.0f} m from where it was, the house {back} m behind it")
        for name in names:
            models.append([name, *r(*turned(edge, inwards, 0, origin, 0), inwards), 0, ''])
        clear.append(r(*turned(edge, inwards, 0, deep/2-1, mid), deep/2+1, wide/2, tall, inwards))
        wing = Box(turned(edge, inwards, 0, deep+(back+1)/2+.05, mid-.3), ((back+1)/2, wide/2-.3, tall-.3), inwards)
        houses.append([*r(*wing.centre, *wing.half, inwards), city['kinds'].index('tower')])
        solid.add(wing)
        if id in LOST and not kept:
            ledges['piers'].append([0, 0, 0, 0, 0, id])
        for row in [v for v in ledges['piers'] if v[5] == id]:
            row[:] = [*r(*edge, yaw, deep), id, 0, way]
        stop = turned(edge, inwards, 0, -GAP, 0)
        words, n = re.subn(r'("id": "'+id+r'",.*?"x": )-?[\d.]+(,\s*"y": )-?[\d.]+', lambda k: f'{k[1]}{round(stop[0])}{k[2]}{round(stop[1])}', words, count=1, flags=re.S)
        assert n == 1, id
    for id, (names, deep, way) in FIXED.items():
        edge, inwards = fixed(id, places)
        for name in names:
            models.append([name, *r(*edge, inwards), 0, ''])
            clear.append(r(*turned(edge, inwards, 0, deep/2-1, 1.5), deep/2+1, 8.3, 5, inwards))
        for row in [v for v in ledges['piers'] if v[5] == id]:
            row[:] = [*r(*edge, (inwards+180) % 360, deep), id, 0, way]
        x, y, z = turned(edge, inwards, 0, -GAP, BELOW)
        words, n = re.subn(r'("id": "'+id+r'",.*?"x": )-?[\d.]+(,\s*"y": )-?[\d.]+(,\s*"floor": )-?[\d.]+', lambda k: f'{k[1]}{round(x, 2):g}{k[2]}{round(y, 2):g}{k[3]}{round(z/build.FLOOR, 3):g}', words, count=1, flags=re.S)
        assert n == 1, id
        print(f"{places[id]['name']}: {math.dist((x, y, z), build.position(places[id])):.0f} m from where it was")
    write_city(path, city, city['blocks']+houses)
    json.loads(words)
    PLACES.write_text(words)
    line = lambda rows: '[\n'+',\n'.join(json.dumps(v, separators=(',', ':')) for v in rows)+'\n]'
    (OUT/'ledges.json').write_text('{'+',\n'.join(f'"{k}":[\n'+',\n'.join(map(json.dumps, v))+'\n]' for k, v in ledges.items())+'}\n')
    TARGET.write_text('{"models":'+line(models)+',\n"clear":'+line(clear)+',\n"houses":'+line(houses)+',\n"cleared":[]}\n')


if __name__ == '__main__':
    main()
