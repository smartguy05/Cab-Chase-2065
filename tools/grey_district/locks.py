"""Builds the steel of the freight locks round their shafts, from the pieces of tools/rooms/locks.py and the places in content/map/freight_ways.json.

Writes game/Grey/locks.json. Run streets.py after it, which hands it to the game with the fronts."""
import json
import math

import build
from hides import OUT, turned

LONG, WIDE, MAST, TALL = 68, 28, 4, 25            # As in tools/rooms/locks.py
X, Y = WIDE/2+.5+MAST/2, LONG/2+.5+MAST/2
UNDER, EVERY = 22, 50                             # How far the masts go on under the lower gate, and from ring to ring


def main():
    models, clear, solid = [], [], []
    r = lambda *v: [round(q, 2) for q in v]
    for way in build.read('map/freight_ways.json')['ways']:
        now = way['floor']*3.5
        for lock in way.get('locks', []):
            a, b = way['bends'][lock['after_bend']-1], way['bends'][lock['after_bend'] % len(way['bends'])]
            yaw = math.degrees(math.atan2(b['y']-a['y'], b['x']-a['x']))
            to = lock['to_floor']*3.5
            low, high, now = min(now, to), max(now, to), to
            at = lambda x, y, z: turned((lock['x'], lock['y'], 0), yaw, x, y, z)
            put = lambda name, z, turn=0: models.append([name, *r(*at(0, 0, z), yaw+turn), 0, ''])
            box = lambda x, y, z, half_y, half_x, half_z: solid.append(r(*at(x, y, z), half_y, half_x, half_z, yaw))
            pieces = math.ceil((high-low+2*UNDER)/TALL)
            foot, top = low-UNDER, low-UNDER+pieces*TALL
            for sx in (-1, 1):
                for sy in (-1, 1):
                    for k in range(pieces):
                        models.append(['lock_mast', *r(*at(sx*X, sy*Y, foot+k*TALL), yaw+(0 if sy < 0 else 180)), 0, ''])
                    box(sx*X, sy*Y, (foot+top)/2, MAST/2, MAST/2, (top-foot)/2)
                    box(sx*X, sy*Y, top+3, 2.3, .9, 3)
            rings = [(top, 1)]
            put('lock_crown', top)
            name = 'lock_gate_'+('low' if 'Low' in lock['name'] else 'high')
            for z in (low, high):
                put(name, z)
                rings += [(z-15.3, 1.1), (z+15.3, 1.1)]
                for s in (-1, 1):
                    box(0, s*(LONG/2+2), z+18.9, .4, 12.1, 2.2)
                box(WIDE/2+4.6, 0, z-1.6, 6.5, 2.5, 2.4)
            z = low+EVERY
            while z < high-EVERY/2:
                put('lock_ring', z)
                rings.append((z, .75))
                z += EVERY
            for z, half in rings:
                for s in (-1, 1):
                    box(s*(WIDE/2+1.2), 0, z, LONG/2, .6, half)
                    box(0, s*(LONG/2+1.2), z, .6, WIDE/2, half)
            clear.append(r(*at(0, 0, (foot+top)/2), Y+MAST/2+1, X+MAST/2+6, (top-foot)/2+8, yaw))
    line = lambda rows: '[\n'+',\n'.join(json.dumps(v, separators=(',', ':')) for v in rows)+'\n]'
    (OUT/'locks.json').write_text('{"models":'+line(models)+',\n"clear":'+line(clear)+',\n"solid":'+line(solid)+'}\n')
    print(len(models), 'pieces,', len(solid), 'boxes')


if __name__ == '__main__':
    main()
