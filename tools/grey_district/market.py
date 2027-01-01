"""Hangs Tangle Market: tiers of eight stalls from tools/middles/market, one over the other, at the two stops of the market.

A tier is the one that market.glb shows. At each stop one stall makes room for a landing from tools/rooms/market.py, and the stop moves there on the map.
Blocks of house on both sides hold the cables. Writes game/Grey/market.json and its rows of ledges.json. Run it after scenes.py, and streets.py after it.
Once found, the two sites are kept. Delete market.json to look again."""
import json
import math
import re
import struct

import build
from finds import grey, standing_there
from geometry import Box, Grid
from hides import OUT, take_away, turned, write_city
from landmarks import all_ways
from scenes import BELOW, GAP, PLACES

TARGET = OUT/'market.json'
SHOW = build.HERE.parents[1]/'tools'/'middles'/'market'/'market.glb'
FILES = {'BLUE FIN': 'fish', 'KILN NINE': 'pots', 'MELON CLUB': 'fruit', 'NIGHT LIGHT': 'lamps', 'SECOND HAND': 'watches', 'SEVEN SPICES': 'spices', 'SHORT WAVE': 'radios', 'STEM & LEAF': 'flowers'}
APART, HALF, SIDE, LONG = 18, 18, 6.6, 11.4       # From tier to tier, from the middle to the house, and to the edge of the landing, and how deep that is
LANDING = 'SEVEN SPICES'                          # Its stall makes room
# The stop, its landing, whether the gate stands before its tier, which way people fly in, how many tiers at most under and over it
SITES = (('tangle_stalls', 'market_upper', False, range(0, 360, 15), 2, 2), ('tangle_market_gate', 'market_north', True, range(240, 315, 15), 1, 1))
FAR, WALL = 36, 36
KEEPERS = ('person_vendor', 'person_fitter', 'person_rest', 'person_lunch')
SHOPPERS = ('person_shopper', 'person_tourist', 'person_stroll', 'person_student', 'person_office', 'person_courier', 'person_rain')


def stalls():
    """Where market.glb has each stall: its file, and x, y, z and the turn, in the way of the builders."""
    with SHOW.open('rb') as f:
        f.read(12)
        size, _ = struct.unpack('<II', f.read(8))
        nodes = json.loads(f.read(size))['nodes']
    for n in nodes:
        if n['name'].startswith('Deck '):
            x, z, y = n['translation']
            yield n['name'][5:], x, -y, z, math.degrees(2*math.atan2(n['rotation'][1], n['rotation'][3]))


def main():
    path = OUT/'city.json'
    city = json.loads(path.read_text())
    before = json.loads(TARGET.read_text()) if TARGET.exists() else None
    if before:
        take_away(path, city, before)
    solid, flown, busy = Grid(standing_there()[0]), all_ways(), Grid([])
    for name in ('hides', 'rooms', 'alleys', 'scenes', 'glows'):
        for row in grey(name)['clear']:
            busy.add(Box(tuple(row[:3]), tuple(row[3:6]), row[6]))
    for row in grey('finds')['finds']:
        busy.add(Box(tuple(row[1:4]), (3, 3, 3)))
    ledges = grey('ledges')
    for kind in ('ledges', 'piers'):
        for row in ledges[kind]:
            if len(row) < 6 or row[5] not in [s[0] for s in SITES]:
                busy.add(Box((row[0], row[1], row[2]+2), (6, 6, 4), row[3]))
    places = {p['id']: p for p in build.read('map/places.json')['places']}
    words = PLACES.read_text()
    hit = lambda grid, box: any(True for _ in grid.hits(box))
    taken = lambda box: any(hit(g, box) for g in (solid, flown, busy))
    r = lambda *v: [round(q, 2) for q in v]
    rows = list(stalls())
    lx, ly = next((x, y) for n, x, y, *_ in rows if n == LANDING)
    models, clear, houses, rooms, kept = [], [], [], [], {}
    for id, landing, gate, yaws, under, over in SITES:
        aim = build.position(places[id])
        best = None
        if before:
            x, y, z, yaw, tiers, walls = before['sites'][id]
            best = 0, 0, (x, y, z), yaw, tiers, walls
        for dx, dy in [] if best else [(i*4, j*4) for i in range(-9, 10) for j in range(-9, 10) if math.hypot(i, j)*4 <= FAR]:
            for yaw in yaws:
                # The cab waits beside the landing, and that is the stop
                at = turned((aim[0]+dx, aim[1]+dy, aim[2]-BELOW), yaw, GAP-SIDE, -ly, 0)
                body = lambda k: Box(turned(at, yaw, 0, 11.5, k*APART+5.5), (13, HALF-.5, 8.2), yaw)
                if taken(body(0)) or gate and taken(Box(turned(at, yaw, 0, 0, 6.5), (2.5, 9, 9), yaw)) or hit(solid, Box(turned(at, yaw, 0, -16, 3), (14, 5, 4), yaw)) or hit(solid, Box(turned(at, yaw, 0, 38, 3), (12, 5, 4), yaw)):
                    continue
                tiers = [0]
                for way, most in ((-1, under), (1, over)):
                    for k in range(1, most+1):
                        if taken(body(k*way)) or gate and way > 0 and k == 1 and taken(Box(turned(at, yaw, 0, 0, 20), (2.5, 9, 9), yaw)):
                            break
                        tiers.append(k*way)
                low, high = min(tiers)*APART-3, max(tiers)*APART+13.5
                walls = []
                for s in (-1, 1):
                    side = lambda a, b: Box(turned(at, yaw, s*(a+b)/2, 12, (low+high)/2), (12.5, (b-a)/2, (high-low)/2), yaw)
                    d = next((d for d in range(1, WALL) if sum(hit(solid, Box(turned(at, yaw, s*(HALF+d), y, (low+high)/2), (.5, .5, (high-low)/2-1), yaw)) for y in (2, 7, 12, 17, 22)) >= 3), None)
                    if d is None or hit(flown, side(HALF, HALF+d)) or hit(busy, side(HALF, HALF+d)):
                        break
                    walls.append(d)
                if len(walls) < 2:
                    continue
                score = math.hypot(dx, dy)+sum(walls)/3-10*len(tiers)
                if best is None or score < best[0]:
                    best = score, math.hypot(dx, dy), at, yaw, tiers, walls
        if not best:
            raise SystemExit(f'There is no room for {id}')
        _, far, at, yaw, tiers, walls = best
        kept[id] = [*at, yaw, tiers, walls]
        print(f"{places[id]['name']}: {far:.0f} m from where it was, looking to {yaw}, {len(tiers)} tiers, the houses {walls} m beside them")
        people, n = [], 0
        low, high = min(tiers)*APART-3, max(tiers)*APART+13.5
        for k in sorted(tiers):
            up = k*APART
            models.append(['market_cables', *r(*turned(at, yaw, 0, 0, up), yaw), 0, ''])
            for name, x, y, z, turn in rows:
                if k == 0 and name == LANDING:
                    continue
                models.append([f'market_{FILES[name]}', *r(*turned(at, yaw, x, y, up+z), yaw+turn), 0, ''])
                a, n = math.radians(turn), n+1
                stand = lambda u, v: r(x+u*math.cos(a)-v*math.sin(a), y+u*math.sin(a)+v*math.cos(a), up+z)
                people.append([KEEPERS[n*3 % 4], *stand((-.8, .5, 0, .9)[n % 4], 1.05), round(turn+180, 1), 'looks'])
                for i in range((1, 2, 0, 1, 2)[n % 5]):
                    people.append([SHOPPERS[(n*5+i*3) % 7], *stand((-1.3, 1.1)[i]+.2*(n % 3), -.58), round(turn+(-12, 15)[i], 1), 'looks'])
        if gate:
            models.append(['market_gate', *r(*at, yaw), 0, ''])
        edge, inwards = turned(at, yaw, SIDE, ly, 0), (yaw-90) % 360
        models.append([landing, *r(*edge, inwards), 0, ''])
        rooms.append({'model': '', 'name': '', 'route': '', 'at': [*r(*at, yaw), 0], 'size': [36, 24, 12, 3, 0], 'people': people, 'lights': [], 'solid': [], 'sign': False, 'sign_z': 0})
        for k in tiers:
            clear.append(r(*turned(at, yaw, 0, 11.5, k*APART+5.5), 14, HALF, 8.5, yaw))
        for s, d in zip((-1, 1), walls):
            wing = Box(turned(at, yaw, s*(HALF+(d+1)/2), 12, (low+high)/2), (12.5, (d+1)/2, (high-low)/2), yaw)
            houses.append([*r(*wing.centre, *wing.half, yaw), city['kinds'].index('tower')])
            solid.add(wing)
        # From beside the cab over the gangway to the door
        way = ((-1.6, .9, .03), (-.9, 1.9, .03), (0, 3.4, .03), (0, 5, -.05), (0, 7.5, -.09), (0, LONG-.9, 0))
        for row in [v for v in ledges['piers'] if v[5] == id]:
            row[:] = [*r(*edge), (inwards+180) % 360, LONG, id, 0, way]
        stop = turned(edge, inwards, 0, -GAP, 0)
        words, changed = re.subn(r'("id": "'+id+r'",.*?"x": )-?[\d.]+(,\s*"y": )-?[\d.]+', lambda m: f'{m[1]}{round(stop[0])}{m[2]}{round(stop[1])}', words, count=1, flags=re.S)
        assert changed == 1, id
    write_city(path, city, city['blocks']+houses)
    json.loads(words)
    PLACES.write_text(words)
    line = lambda rows: '[\n'+',\n'.join(json.dumps(v, separators=(',', ':')) for v in rows)+'\n]'
    (OUT/'ledges.json').write_text('{'+',\n'.join(f'"{k}":[\n'+',\n'.join(map(json.dumps, v))+'\n]' for k, v in ledges.items())+'}\n')
    TARGET.write_text('{"sites":'+json.dumps(kept)+',\n"models":'+line(models)+',\n"rooms":'+line(rooms)+',\n"clear":'+line(clear)+',\n"houses":'+line(houses)+',\n"cleared":[]}\n')


if __name__ == '__main__':
    main()
