"""Dresses the side streets, with fronts of 20 by 20 metres from tools/middles/alleys/streets.py, and the zigzags and the Sideways Lift, with pieces of
10 by 10 metres from tools/rooms/zigzags.py, on every stretch of wall that is flat enough.
Run after hides.py, before harbor.py. Writes game/Grey/streets.json and changes nothing else. With --models it makes the fronts first, in Blender."""
import json
import math
import subprocess
import sys

import build
from geometry import Box, Grid, legs
from landmarks import all_ways, fittings, grey, standing_there

ROOT = build.HERE.parents[1]
OUT = ROOT/'game'/'Grey'/'streets.json'
# Which street has which kind of front. The name on its sign is the one on the map
KINDS = {'HAL_CT_A02': 'halo', 'HAL_AV_A05': 'halo', 'GLA_LR_A04': 'glassline', 'GLA_BG_A07': 'glassline', 'GLA_BG_A08': 'glassline', 'GLA_AP_A05': 'glassline',
         'MID_NH_A05': 'kettle', 'MID_NH_A06': 'broom', 'MID_TM_A07': 'kettle', 'SHA_PW_A07': 'shade', 'SHA_LN_A05': 'shade', 'SHA_LN_A06': 'shade', 'SHA_SL_A05': 'shade',
         'SUM_OS_L002': 'sump', 'SUM_OS_L006': 'sump', 'SUM_OS_A01': 'sump', 'SUM_OF_A04': 'sump'}
# How wide and high a piece is, how far it stands out from its wall, how near to the middle of the way it may come, down to how much of its depth it is flattened
# for that, how uneven the wall may be, and the step of the search
STREET, BEND, SHAFT = (20, 2.95, 9.2, .5, 1.3, 2), (10, 1, 6, .5, 1, 1), (10, 1, 3.9, .4, .8, 1)
BENDS = {'GLA_BG_A05': 'boards', 'SHA_PW_A06': 'condenser', 'SUM_OS_A04': 'ramps', 'SUM_OF_A02': 'weir', 'HAL_CT_A03': 'underside', 'HAL_CT_A05': 'cascade', 'HAL_AV_A01': 'canopy', 'SHA_SL_A02': 'lift'}
EVERY = 3                                    # Every so many fronts one with a sign


def called(name):
    return 'street_'+''.join(c for c in name.lower().replace('the ', '') if c.isalpha() or c == ' ').replace(' ', '_')


def models():
    """Every front that the game needs, for Blender: name, kind and what stands on its sign."""
    names = {e['id']: e['name'] for e in build.DATA[1] if e['id'] in KINDS}
    return [(f'street_{k}', k, '') for k in sorted(set(KINDS.values()))]+[(called(names[id]), k, names[id].upper().replace(' ', '   ')) for id, k in KINDS.items()]


def main():
    if '--models' in sys.argv:
        for name, kind, title in models():
            made = subprocess.run(['nice', '/snap/bin/blender', '-b', '--factory-startup', '-P', str(ROOT/'tools/vehicles/run_build.py'), '--', str(ROOT/'tools/middles/alleys/streets.py'), f'{name}={kind}={title}'], capture_output=True, text=True, cwd=ROOT)
            print(name, 'made' if made.returncode == 0 else made.stdout[-2000:]+made.stderr[-2000:])
    solid = standing_there()[0]
    walls, other = Grid([b for b in solid if b.kind in ('tower', 'wall')]), Grid([b for b in solid if b.kind not in ('tower', 'wall')])
    used = fittings(all_ways())
    for name in ('hides', 'rooms', 'alleys'):
        for row in grey(name)['clear']:
            used.add(Box(tuple(row[:3]), tuple(row[3:6]), row[6], name))
    for row in grey('finds')['finds']:
        used.add(Box(tuple(row[1:4]), (3, 3, 3), 0, 'find'))
    for p in build.read('map/places.json')['places']:
        if 'floor' in p and p.get('kind') in ('hidden', 'hiding', 'garage', 'stop', 'pickup', 'landmark'):
            used.add(Box(build.position(p), (4, 4, 4), 0, 'place'))
    # The houses of the lit landmarks, the scenes at the stops, the market, the freight locks and the landmarks stand in the same lists
    lit, scenes, market, locks, sights = grey('glows'), grey('scenes'), grey('market'), grey('locks'), grey('sights')
    drop, lifts, shafts, curtain = grey('drop'), grey('lifts'), grey('shafts'), grey('curtain')
    fronts, clear, solids, count = lit['models']+scenes['models']+market['models']+locks['models'], lit['clear']+scenes['clear']+market['clear']+locks['clear']+sights['clear']+drop['clear']+lifts['clear']+shafts['clear']+curtain['clear'], lit['solid']+locks['solid']+sights['solid']+drop['solid']+lifts['solid']+shafts['solid']+curtain['solid'], {}
    for row in clear:
        used.add(Box(tuple(row[:3]), tuple(row[3:6]), row[6], 'landmark'))
    for e in build.DATA[1]:
        if e['id'] not in KINDS and e['id'] not in BENDS:
            continue
        bend = BENDS.get(e['id'])
        LONG, DEEP, FREE, THIN, FLAT, STEP = SHAFT if bend == 'lift' else BEND if bend else STREET
        kind, mine, n = KINDS.get(e['id']), called(e['name']), {1: 0, -1: 1}
        for leg in legs([e]):
            a = math.radians(leg.yaw)
            for side in (1, -1):                      # 1 is the left
                aim = leg.yaw+90*side
                out = (-side*math.sin(a), side*math.cos(a))

                def at(s, d, up=0):
                    p = leg.point(s/leg.run)
                    return (p[0]+out[0]*d, p[1]+out[1]*d, leg.point(min(1, max(0, middle/leg.run)))[2]+up)
                s = LONG/2
                while s <= leg.run-LONG/2:
                    middle = s
                    faces = []
                    for i in range(5):
                        for j in range(5):
                            d = FREE-.95
                            while d < FREE+7.8 and not any(True for _ in walls.hits(Box(at(s+(i-2)*LONG/5, d, (j-2)*LONG/5), (LONG/10-.1, .125 if bend else .25, LONG/10-.1), leg.yaw))):
                                d += .25 if bend else .5
                            faces.append(d-(.125 if bend else .25))
                        if max(faces) > FREE+6.8 or max(faces)-min(faces) > FLAT:
                            break
                    near = min(faces)
                    thick = min(1, (near-FREE)/DEEP)
                    if len(faces) < 25 or max(faces)-near > FLAT or thick < THIN:
                        s += STEP
                        continue
                    own = Box(at(s, near-DEEP*thick/2), (LONG/2-.1, DEEP*thick/2-.05, LONG/2), leg.yaw)
                    if any(True for _ in other.hits(own)) or any(h.source != e['id'] for h in used.hits(own)):
                        s += STEP
                        continue
                    r = lambda *v: [round(q, 2) for q in v]
                    fronts.append([f'zig_{bend}_{"ab"[n[side] % 2]}' if bend else mine if n[side] % EVERY == 0 else f'street_{kind}', *r(*at(s, near-DEEP*thick), aim), 0, round(thick, 3)])
                    clear.append(r(*own.centre, LONG/2, DEEP*thick/2, LONG/2, leg.yaw))
                    solids.append(r(*at(s, near-DEEP*thick/2+.1), LONG/2, DEEP*thick/2, LONG/2, leg.yaw))
                    used.add(own)
                    n[side] += 1
                    count[e['name']] = count.get(e['name'], 0)+1
                    s += LONG
    line = lambda rows: '[\n'+',\n'.join(json.dumps(v, separators=(',', ':')) for v in rows)+'\n]'
    OUT.write_text('{"models":'+line(fronts)+',\n"clear":'+line(clear)+',\n"solid":'+line(solids)+',\n"rooms":'+line(market['rooms'])+',\n"sights":'+line(sights['sights'])+',\n"plinths":'+line(sights['plinths'])+',\n"many":'+line(drop['many']+lifts['many']+shafts['many']+curtain['many'])+',\n"lifts":'+line(lifts['lifts'])+'}\n')
    print(len(fronts), 'fronts:', count)


if __name__ == '__main__':
    main()
