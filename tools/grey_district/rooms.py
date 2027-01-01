"""Puts the rooms of tools/rooms into the city, where an alley goes straight through one. Run after alleys.py, before harbor.py.

Each gets a house of its own: walls beside it, floors above it, and below it down to the next roof or the ground. Thin
walls that stood there go. Writes game/Grey/rooms.json and changes game/Grey/city.json. A second run changes nothing.
"""
import json
import math

import build
from geometry import Box, Grid, legs
from landmarks import all_ways, fittings, standing_there, write_city
from maze import maze
from falls import falls

OUT = build.HERE.parents[1]/'game'/'Grey'
MODELS = build.HERE.parent/'rooms'/'people.json'
# Which leg of which alley, how far along it the middle of the room is, and how much it leans with it
PLACES = {'kitchen': ('MID_NH_A02', 1, 104, False), 'tickets': ('MID_TC_A02', 2, 118, False), 'canteen': ('GLA_AP_A03', 2, 62, False),
          'tiger': ('SHA_LN_A01', 1, 97, False), 'ballroom': ('SHA_SL_A01', 1, 24, True),
          'arcade': ('SUM_OS_A02', 1, 54, False), 'lilies': ('HAL_AV_A02', 1, 146, False)}
GLASS = ('lilies',)                     # These have walls and a roof of their own, and stand on a house
SIGNS = {'tickets': 8.2, 'canteen': 6.75, 'tiger': 6.35, 'ballroom': 9.2, 'arcade': 6.8, 'lilies': 7.1}        # How high the name stands above the floor. Nobody has a sign at home
SIDE, OVER, UNDER = 1.2, 10.5, 3.5      # Thickness of the walls, height of the floors above, and of one floor below
ASIDE = {'ballroom': -1.5}               # How far to the right of the middle of the room the cab flies


def turned(origin, yaw, pitch, x, y, z):
    """A place in the room, in the city."""
    a, s = math.radians(yaw), math.radians(pitch)
    along, up = y*math.cos(s)-z*math.sin(s), y*math.sin(s)+z*math.cos(s)
    return (origin[0]+along*math.cos(a)+x*math.sin(a), origin[1]+along*math.sin(a)-x*math.cos(a), origin[2]+up)


def take_away(path, city, before):
    """The city as it was before the rooms."""
    made = {tuple(r) for r in before['houses']}
    rest = [r for r in city['blocks'] if tuple(r) not in made]
    if len(rest) < len(city['blocks']):       # Else the city is new, and its walls stand
        city['blocks'] = rest+before['cleared']
        write_city(path, city, city['blocks'])


def main():
    path = OUT/'city.json'
    city = json.loads(path.read_text())
    target = OUT/'rooms.json'
    if (OUT/'hides.json').exists():
        take_away(path, city, json.loads((OUT/'hides.json').read_text()))      # hides.py puts them back, and has to run next
    before = json.loads(target.read_text()) if target.exists() else {'houses': [], 'cleared': []}
    take_away(path, city, before)
    kinds = city['kinds']
    solid = [b for b in standing_there()[0]]
    towers = Grid([b for b in solid if b.kind not in ('wall', 'cover')])
    flown = fittings(all_ways(), 1)
    hung = fittings()                         # For what goes down below a room, which may not even come near
    ways = {}
    for leg in legs(e for e in build.DATA[1] if e['id'] in {p[0] for p in PLACES.values()}):
        ways.setdefault(leg.id, []).append(leg)
    rooms, houses, taken, clear = [], [], [], []
    for name, data in json.loads(MODELS.read_text()).items():
        id, which, middle, leans = PLACES[name]
        wide, long, high, mid, narrow = data['size']
        leg = ways[id][which]
        pitch = math.degrees(math.atan2(leg.rise, leg.run)) if leans else 0
        x, y, z = leg.point(middle/leg.run)
        zero = turned((0, 0, 0), leg.yaw, pitch, ASIDE.get(name, 0), long/2, mid)
        origin = (x-zero[0], y-zero[1], z-zero[2])
        c, s = math.cos(math.radians(pitch)), math.sin(math.radians(pitch))
        # The room as it stands: how far it reaches along the way, and up
        corners = [(u*c-v*s, u*s+v*c) for u in (0, long) for v in (-.3, high+.3)]
        y0, y1 = min(p[0] for p in corners), max(p[0] for p in corners)
        z0, z1 = min(p[1] for p in corners), max(p[1] for p in corners)
        half = wide/2+.3
        mine = []

        def block(x0, x1, a, b, low, top):
            m = turned(origin, leg.yaw, 0, (x0+x1)/2, (a+b)/2, 0)
            return Box((m[0], m[1], origin[2]+(low+top)/2), ((b-a)/2, (x1-x0)/2, (top-low)/2), leg.yaw)

        def fits(b):
            return not any(True for _ in towers.hits(b)) and not any(h.source != id for h in flown.hits(b))
        room = []
        for i in range(0, long, 4):             # In slices, as a leaning room fills only a part of its house
            q = turned(origin, leg.yaw, pitch, 0, i+2, high/2)
            room.append(Box(q, (2*c+high/2*abs(s), half, (high/2+.3)*c+2*abs(s)), leg.yaw))
        if not all(map(fits, room)):
            print(f'{name}: NO ROOM')
            continue
        for side in () if name in GLASS else (-1, 1):
            wall = sorted((side*(half+.02), side*(half+SIDE)))
            whole = block(*wall, y0+.15, y1-.15, z0, z1)
            if fits(whole):
                mine.append(whole)
                continue
            # In pieces, so that only those are left out that something is in the way of
            n, m = 8, 3
            for i in range(n):
                for j in range(m):
                    a, b, low, top = y0+.15, y1-.15, z0, z1
                    piece = block(*wall, a+(b-a)*i/n, a+(b-a)*(i+1)/n, low+(top-low)*j/m, low+(top-low)*(j+1)/m)
                    if fits(piece):
                        mine.append(piece)
        if leans:
            # Upright walls close the gaps between the leaning room and its house
            low_top, high_bottom = corners[1], corners[2]
            mine.append(block(-half, half, low_top[0]+.2, low_top[0]+.9, low_top[1]+.25, z1))
            mine.append(block(-half, half, high_bottom[0]-.9, high_bottom[0]-.2, z0, high_bottom[1]-.25))
        for b in mine:
            if not fits(b):
                print(f'{name}: no room for a wall at', [round(v) for v in b.centre], [h.kind for h in towers.hits(b)][:3], {h.source for h in flown.hits(b)}-{id})
        mine = [b for b in mine if fits(b)]
        outer = half+SIDE
        for storeys in () if name in GLASS else (3, 2, 1):
            top = block(-outer, outer, y0+.15, y1-.15, z1+.01, z1+storeys*OVER/3)
            if fits(top):
                mine.append(top)
                break
        down = 0
        # As wide as the house, or narrower where something is in the way
        for inset in (0, 2, 4):
            while origin[2]+z0-(down+1)*UNDER > 0 and fits(low := block(-outer+inset, outer-inset, y0+.15+inset, y1-.15-inset, z0-(down+1)*UNDER, z0-down*UNDER-.01)) and not any(True for _ in hung.hits(low)):
                down += 1
            if down:
                mine.append(block(-outer+inset, outer-inset, y0+.15+inset, y1-.15-inset, z0-down*UNDER-.6, z0-.01))
                break
        print(f'{name}: {len(mine)} blocks, {down} floors down to {origin[2]+z0-down*UNDER:.0f} m')
        r = lambda *v: [round(q, 2) for q in v]
        houses += [[*r(*b.centre, *b.half), *r(b.yaw), kinds.index('tower')] for b in mine]
        taken += [*room, *mine]
        # The dressing of the city stays out of this box: its middle, half of its size and how it is turned
        m = turned(origin, leg.yaw, 0, 0, (y0+y1)/2, 0)
        clear.append([*r(m[0], m[1], origin[2]+(z0+z1)/2, (y1-y0)/2, half+.15, (z1-z0)/2, leg.yaw)])
        rooms.append({'model': name, 'name': leg.route['name'], 'route': id, 'at': r(*origin, leg.yaw, pitch), 'size': data['size'], 'aside': ASIDE.get(name, 0), 'sign': name in SIGNS, 'sign_z': SIGNS.get(name, 0),
                      'people': data['people'], 'lights': data['lights'], 'solid': data['solid']})
    # At the fork of the maze the ways are narrower. Hedges do that there, not the grey blocks
    pinch = kinds.index('pinch')
    models, decks, air, box = maze(Grid([b for b in solid if b.kind not in ('wall', 'cover', 'pinch')]), flown, [b for b in solid if b.kind == 'pinch'])
    r = lambda *v: [round(q, 2) for q in v]
    houses += [[*r(*b.centre, *b.half), *r(b.yaw), kinds.index('tower')] for b in decks]
    taken += air
    clear.append(r(*box))
    # Behind the Falls
    dry, wet, more, shaft, open_ = falls(city)
    houses += [[*r(*b.centre, *b.half), *r(b.yaw), kinds.index('tower')] for b in wet]
    models += more
    taken.append(shaft)
    clear.append(open_)
    # Nothing thin sticks into a room or its house
    thin = [kinds.index(k) for k in ('wall', 'cover')]
    gone = [row for row in city['blocks'] if row[7] in thin and any(Box(tuple(row[:3]), tuple(row[3:6]), row[6]).overlaps(b) for b in taken)]
    gone += [row for row in city['blocks'] if row[7] == pinch and any(Box(tuple(row[:3]), tuple(row[3:6]), row[6]).overlaps(b) for b in air)]
    gone += [row for row in dry if row not in gone]
    away = {id_ for id_ in map(id_of, gone)}
    write_city(path, city, [row for row in city['blocks'] if id_of(row) not in away]+houses)
    line = lambda rows: '[\n'+',\n'.join(json.dumps(v, separators=(',', ':')) for v in rows)+'\n]'
    target.write_text('{"rooms":'+line(rooms)+',\n"models":'+line(models)+',\n"clear":'+line(clear)+',\n"houses":'+line(houses)+',\n"cleared":'+line(gone)+'}\n')
    for p in build.read('map/places.json')['places']:
        if 'floor' in p:
            q = Box(build.position(p), (.5, .5, .5), 0)
            if any(q.overlaps(b) for b in taken):
                print('inside:', p['id'], p['name'])
    print(f'{len(rooms)} rooms, {len(houses)} blocks, {len(gone)} thin walls away')


def id_of(row):
    return tuple(row[:8])


if __name__ == '__main__':
    main()
