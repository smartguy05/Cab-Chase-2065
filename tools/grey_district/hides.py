"""Gives the hiding places their shape: shelters on ledges, steam vents and parking towers. Runs after rooms.py, and writes game/Grey/hides.json."""
import json
import math

from pathlib import Path

import build
import lanes
from geometry import Box, Grid
from landmarks import all_ways, fittings, standing_there, write_city
from rooms import OUT, id_of, take_away

TARGET = OUT/'hides.json'
# The model of a ledge. All others get a plain deck
LEDGES = {'hiding_middles_03': 'laundry', 'hiding_halo_06': 'laundry', 'hiding_middles_15': 'signal', 'hiding_middles_10': 'gantry', 'hiding_shade_04': 'gantry',
          'hiding_sump_04': 'canopy', 'hiding_glassline_03': 'cradle', 'hiding_halo_07': 'cradle', 'hiding_glassline_10': 'cradle', 'hiding_glassline_15': 'letter'}
VENTS = {'hiding_shade_13': 'burst'}            # The others have a grille
CROWDS = {'hiding_shade_18': 'pumps', 'hiding_shade_19': 'choir', 'hiding_shade_20': 'queue', 'hiding_shade_21': 'dance'}
SQUARES = {'hiding_shade_21': (9, 7)}            # Half of the square that a crowd stands on, where there is less room
SQUARE = (13, 10)
DENS = {'hiding_middles_06': 'choir', 'hiding_glassline_06': 'velvet', 'hiding_shade_06': 'plumbing', 'hiding_shade_12': 'cousin', 'hiding_sump_10': 'tidemark'}   # Hidden garages, from tools/rooms/dens.py
TOWERS = {'middles': 'soup', 'glassline': 'shareholder', 'halo': 'carriage'}
FAR = {'hiding_shade_02': 90, 'hiding_shade_14': 90, 'hiding_halo_01': 90}      # These find no room near their mark, and choose last
NO = {'hiding_shade_07': 'in the kitchens of the Paper Tiger'}
# Where a cab stands on the model, and what has to be free: middle and half of its size. y goes from its front edge inwards
STANDS = {'deck': (0, 2.83, 1.1), 'vent': (0, 0, 1.36), 'tower': (0, 10.5, 18), 'rank': (2, 4.8, 1.1), 'crowd': (0, 11, 2.2), 'den': (0, 13, 2.2)}     # Bay 06 of a rank is always free
BODY = {'deck': ((0, 3, 2.4), (6.1, 3.2, 2.75)), 'cradle': ((0, 3, 6), (6.1, 3.2, 6.3)), 'gantry': ((0, 3, 2.8), (6.1, 3.2, 3.15)), 'letter': ((0, 2.7, 1.9), (7.5, 3.5, 4.8)),
        'vent': ((0, 0, 1.2), (4.9, 3.3, 4.8)), 'tower': ((0, 10.3, 19.9), (13.9, 11.3, 20.7)), 'rank': ((0, 6, 2.6), (20.3, 6.4, 2.95)), 'crowd': ((0, 11, 4.2), (14.3, 11.3, 4.1)), 'den': ((0, 9.6, 4.6), (8.8, 12, 5.2))}
WAY_IN = {'deck': ((0, -8, 2), (3.5, 7.4, 1.9)), 'vent': ((0, 0, 12), (3, 3, 5)), 'tower': ((0, -12, 2.6), (4, 10.5, 2.4)), 'rank': ((0, -6, 2.5), (18, 5.5, 2.2)), 'crowd': ((0, -6, 4), (6, 5.5, 2)), 'den': ((0, -13, 2.8), (4, 10.5, 2.5))}
STOREY = 3.5
KEEP_M = {'deck': 18, 'vent': 16, 'tower': 130, 'rank': 160, 'crowd': 120, 'den': 190}   # As far as it may stand from its place on the map


def turned(at, yaw, x, y, z):
    """A place on the model, in the city. Its y goes the way that yaw says, and its x to the right of that."""
    a = math.radians(yaw)
    return (at[0]+y*math.cos(a)+x*math.sin(a), at[1]+y*math.sin(a)-x*math.cos(a), at[2]+z)


def part(at, yaw, middle, half):
    return Box(turned(at, yaw, *middle), (half[1], half[0], half[2]), yaw)


def spots(kind, aim, own, far=0):
    """Every place and turn to try, the best first: on its own old pillar, then further and further away."""
    stand = STANDS[kind]
    if own:
        for yaw in (90, -90):
            yield turned((own.centre[0], own.centre[1], own.centre[2]+own.half[2]), yaw, 0, -3, 0), yaw
    step, far = {'tower': 9, 'den': 6, 'vent': 2, 'deck': 2, 'rank': 8, 'crowd': 6}[kind], far or KEEP_M[kind]
    n = int(far/step)
    up = (0, -6, 6, -12, 12) if kind in ('tower', 'rank', 'crowd', 'den') else (0, -2, 2, -4, 4)
    if kind == 'den':
        up = (0, -6, 6, -12, 12, 18, -18, 24, 32)
    offs = sorted((((i*s, j*s, k) for s in ((step, step+1) if kind == 'den' else (step,)) for i in range(-n, n+1) for j in range(-n, n+1) for k in up)), key=lambda o: math.hypot(*o))
    for o in offs:
        if math.hypot(*o) > far:
            return
        for yaw in range(0, 360, 90 if kind == 'tower' else 30 if kind == 'rank' else 45):
            p = tuple(a+b for a, b in zip(aim, o))
            yield turned(p, yaw, -stand[0], -stand[1], -stand[2]), yaw


def main():
    path = OUT/'city.json'
    city = json.loads(path.read_text())
    before = json.loads(TARGET.read_text()) if TARGET.exists() else {}
    if before:
        take_away(path, city, before)
    kinds = city['kinds']
    places = [p for p in build.read('map/places.json')['places'] if p.get('hiding') in ('ledge', 'steam_vent', 'parking_tower', 'cab_rank', 'crowd', 'garage') and p['id'] not in NO]
    solid = standing_there()[0]
    old = {}
    for b in solid:
        for p in places:
            if p['hiding'] == 'ledge' and b.kind == 'ledge' and b.half[:2] == (2, 4.5) and math.dist(b.centre[:2], build.position(p)[:2]) < .1 and abs(b.centre[2]-build.position(p)[2]) < 30:
                old[p['id']] = b
    slabs = {tuple(round(v, 1) for v in b.centre) for b in old.values()}
    grid = Grid([b for b in solid if tuple(round(v, 1) for v in b.centre) not in slabs and b.kind != 'cover'])
    flown = all_ways()
    fittings(flown)
    flies = Grid()
    for b in lanes.air():                      # all_ways() knows neither the second lane nor where a lane rises before a junction
        flies.add(b)
        flown.add(b)
    free = lambda b: not any(True for _ in grid.hits(b)) and not any(True for _ in flown.hits(b))
    r = lambda *v: [round(q, 2) for q in v]
    about = json.loads((Path(__file__).resolve().parents[1]/'rooms'/'dens.json').read_text())
    rooms = []
    # Whoever has a place keeps it, unless it is in a lane
    stood = {m[-1]: (tuple(m[1:4]), m[4]) for m in before.get('models', [])} | {m['id']: (tuple(m['at'][:3]), m['at'][3]) for m in before.get('rooms', [])}
    for m in before.get('crowds', []):
        stood[m[-1]] = (turned(m[1:4], m[4], 0, -11, -.02), m[4])
    keeps = {}
    for room, house in zip(before.get('clear', []), before.get('houses', [])):
        a, b = (Box(tuple(q[:3]), tuple(q[3:6]), q[6]) for q in (room, house))
        mine = min(stood, key=lambda id: math.dist(stood[id][0], room[:3]))
        if not any(True for q in (a, b) for _ in flies.hits(q)):
            keeps[mine] = (*stood[mine], a, b)
            grid.add(a)
            grid.add(b)
        else:
            print(mine, 'stands in a lane')
    models, houses, spot, clear, inside, crowds, missed = [], [], {}, [], {}, [], []
    for p in sorted(places, key=lambda p: (p['id'] in FAR, p['hiding'] not in ('parking_tower', 'cab_rank', 'crowd', 'garage'))):
        id, aim = p['id'], build.position(p)
        kind = {'ledge': 'deck', 'steam_vent': 'vent', 'parking_tower': 'tower', 'cab_rank': 'rank', 'crowd': 'crowd', 'garage': 'den'}[p['hiding']]
        name = {'deck': LEDGES.get(id, 'deck'), 'vent': VENTS.get(id, 'grille'), 'tower': TOWERS.get(p['layer']), 'rank': 'rank', 'crowd': 'crowd', 'den': 'den'}[kind]
        body = BODY.get(name) or (BODY['gantry'] if name in ('laundry', 'signal', 'canopy') else BODY[kind])
        square = SQUARES.get(id, SQUARE)
        if kind == 'crowd':
            body = ((0, 11, 4.2), (square[0]+1.3, square[1]+1.3, 4.1))
        slab = old.get(id)
        own = slab if slab and abs(slab.centre[2]-aim[2]) < 6 else None
        for at, yaw in [] if id in keeps else spots(kind, aim, own, FAR.get(id, 0)):
            room = part(at, yaw, *body)
            # The middle alone first. That is quick, and rules out most
            if at[2] < 4 or not free(Box(room.centre, (.5, .5, room.half[2]), 0)) or not free(room) or not free(part(at, yaw, *WAY_IN[kind])):
                continue
            # What carries it: a pillar down to a roof or to the ground. Nothing may fly through it
            wide, deep, middle, top = {'deck': (4.9, 2.9, 3, -.45), 'vent': (4.8, 3.1, -.2, -3.72), 'tower': (12.4, 10.4, 10.5, -.85), 'rank': (9.5, 5.4, 6.2, -.9), 'crowd': (square[0]+1, square[1]+1, 11, 0), 'den': (7.6, 10.2, 10.6, -.6)}[kind]
            if name == 'letter':
                wide, deep, top = 3, 2.6, -2.95
            down, stands = 0, False
            while True:
                low = at[2]+top-(down+1)*STOREY
                b = Box(turned(at, yaw, 0, middle, top-(down+.5)*STOREY), (deep, wide, STOREY/2-.02), yaw)
                if any(True for _ in flown.hits(b)):
                    break
                down += 1
                if low < 0 or any(True for _ in grid.hits(b)):
                    stands = True
                    break
            if stands:
                break
        else:
            if id not in keeps:
                missed.append(p['name'])
                continue
            at, yaw, room, pillar = keeps[id]
            down = round(pillar.half[2]*2/STOREY)
        if id not in keeps:
            pillar = Box(turned(at, yaw, 0, middle, top-down*STOREY/2), (deep, wide, down*STOREY/2), yaw)
        houses.append([*r(*pillar.centre, *pillar.half, yaw), kinds.index('tower')])
        if id not in keeps:
            grid.add(room)
            grid.add(pillar)
        if kind == 'crowd':
            crowds.append([CROWDS[id], *r(*turned(at, yaw, 0, 11, .02), yaw), *square, id])
        elif kind == 'den':
            rooms.append({'id': id, 'faction': p['faction'], 'model': 'den_'+DENS[id], 'name': p['name'], 'at': r(*at, yaw, 0), **about['den_'+DENS[id]], 'sign': True, 'sign_z': 7.4})
        else:
            models.append([name, *r(*at, yaw), id])
        spot[id] = r(*turned(at, yaw, *STANDS[kind]))
        clear.append(r(*room.centre, *room.half, yaw))
        if kind == 'tower':
            inside[id] = clear[-1]
        if kind == 'den':                      # Only behind the door
            inside[id] = r(*turned(at, yaw, 0, 11, 3.4), 10, 7.8, 3.6, yaw)
        print(f"{p['name']}: {name}, {math.dist(spot[id], aim):.0f} m from its place, {down} storeys under it{'' if own else ', new pillar'}")
    gone = [row for row in city['blocks'] if row[7] == kinds.index('ledge') and tuple(round(v, 1) for v in row[:3]) in slabs and any(math.dist(row[:3], old[m[5]].centre) < 1 for m in models if m[5] in old)]
    gone += [row for row in city['blocks'] if row[7] == kinds.index('cover') and any(Box(tuple(row[:3]), tuple(row[3:6]), row[6]).overlaps(Box(tuple(c[:3]), tuple(c[3:6]), c[6])) for c in clear)]
    away = {id_of(row) for row in gone}
    write_city(path, city, [row for row in city['blocks'] if id_of(row) not in away]+houses)
    line = lambda rows: '[\n'+',\n'.join(json.dumps(v, separators=(',', ':')) for v in rows)+'\n]'
    TARGET.write_text('{"models":'+line(models)+',\n"places":'+json.dumps(spot, separators=(',', ':'))+',\n"inside":'+json.dumps(inside, separators=(',', ':'))+',\n"rooms":'+line(rooms)+',\n"crowds":'+line(crowds)+',\n"clear":'+line(clear)+',\n"houses":'+line(houses)+',\n"cleared":'+line(gone)+'}\n')
    print(len(models)+len(crowds)+len(rooms), 'hiding places have their shape. No room for:', missed, '. Gone:', len(gone))


if __name__ == '__main__':
    main()
