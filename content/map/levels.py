"""Adds the other levels of road: the same streets again, higher or lower, joined by lanes straight up and down.
Run after moving a road that they copy: python3 content/map/levels.py, then roads.py and check_map.py. Standard library only."""
import json, math, pathlib
from roads import text, unit
H = pathlib.Path(__file__).parent
FLOOR = 3.5
OUT, TURN = 160, 25     # A lane up or down stands so far from its junction, and its corners are this wide
# name, where it is copied from, its layer and floor, what its lines are called, whether the GPS and the law know it, speed, how many junctions join it to the first
LEVELS = [
    dict(key='middles_high', of='middles', layer='middles', floor=530, code='MID_HI', name='Upper Middles', official=True, kmh=110, joins=4),
    dict(key='middles_low', of='middles', layer='middles', floor=395, code='MID_LO', name='Lower Middles', official=True, kmh=110, joins=4),
    dict(key='sump_road', of='shade', layer='sump', floor=80, code='SUM_RD', name='The Underroad', official=False, kmh=80, joins=0)]
MAIN = {'middles': 460, 'shade': 240}

def bearing(a, b): return math.degrees(math.atan2(b['y'] - a['y'], b['x'] - a['x'])) % 360
def apart(a, b): return abs((a - b + 180) % 360 - 180)
WAYS = [([(b['x'], b['y']) for b in w['bends']], room) for f, room in (('freight_ways', 152), ('train_ways', 60)) for w in json.loads((H / f'{f}.json').read_text())['ways']]
PLACES = [(p['x'], p['y']) for p in json.loads((H / 'places.json').read_text())['places'] if 330 < p['floor'] < 600]
def off(p, a, b):
    d = b[0] - a[0], b[1] - a[1]; t = max(0, min(1, ((p[0] - a[0]) * d[0] + (p[1] - a[1]) * d[1]) / (d[0] ** 2 + d[1] ** 2)))
    return math.hypot(p[0] - a[0] - d[0] * t, p[1] - a[1] - d[1] * t)
def clear(p, towards, lines):
    """No train, freight way, shortcut or place where the lane would stand."""
    t = math.radians(towards)
    q = p['x'] + OUT * math.cos(t), p['y'] + OUT * math.sin(t)
    if any(off(q, a, b) < room for way, room in WAYS for a, b in zip(way, way[1:] + way[:1])): return False
    return all(math.dist(q, i) > 45 for i in PLACES) and all(off(q, a, b) > 45 for a, b in lines if a != b)
def gaps(taken, fits):
    """The two directions that are furthest from every road here and from each other, and how far that is."""
    best = 0, None
    free = [a for a in range(0, 360, 5) if fits(a)]
    for a in free:
        ga = min(apart(a, t) for t in taken)
        for b in free:
            if b <= a or apart(a, b) < 45: continue
            g = min(ga, min(apart(b, t) for t in taken))
            if g > best[0]: best = g, (a, b)
    return best
def main():
    file = H / 'routes.json'; net = json.loads(file.read_text())
    net['points'] = [p for p in net['points'] if 'level' not in p]
    net['lines'] = [e for e in net['lines'] if 'level' not in e]
    P = {p['id']: p for p in net['points']}
    used = {i for e in net['lines'] if 'column' in e for i in (e['from'], e['to'])}  # These have lanes up and down already
    for L in LEVELS:
        copied = [e for e in net['lines'] if e['official'] and e['kind'] == 'lane' and 'level' not in e
                  and all(P[e[i]]['layer'] == L['of'] and P[e[i]]['floor'] == MAIN[L['of']] and '_circle_' not in e[i] for i in ('from', 'to'))]
        twin = lambda i: i.replace(L['of'], L['key'], 1) if i.startswith(L['of']) else f"{L['key']}_{i}"
        ends = sorted({e[i] for e in copied for i in ('from', 'to')})
        for i in ends:
            p = P[i]
            net['points'].append({'id': twin(i), 'name': f"{p['name']}, {L['name']}", 'layer': L['layer'], 'district': None, 'x': p['x'], 'y': p['y'], 'floor': L['floor'], 'level': L['key']})
        for n, e in enumerate(copied, 1):
            made = {'id': f"{L['code']}_L{n:03d}", 'from': twin(e['from']), 'to': twin(e['to']), 'kind': 'lane', 'official': L['official'], 'one_way': False, 'speed_kmh': L['kmh'],
                    'length_m': e['length_m'], 'width_m': e['width_m'], 'height_m': e['height_m'], 'open': True, 'name': L['name'], 'level': L['key']}
            if not L['official']: made['old_road'] = True
            net['lines'].append(made)
        # Lanes up and down where the roads leave the most room, and not two junctions beside each other
        chosen, known = [], {}
        lines = [((P[e['from']]['x'], P[e['from']]['y']), (P[e['to']]['x'], P[e['to']]['y'])) for e in net['lines'] if e['kind'] not in ('lane', 'ramp') and 'level' not in e]
        def room(i):
            if i not in known: known[i] = gaps([bearing(P[e['from'] if e['from'] == i else e['to']], P[e['to'] if e['from'] == i else e['from']]) for e in net['lines'] if i in (e['from'], e['to']) and e['kind'] == 'lane'], lambda a: clear(P[i], a, lines))
            return known[i]
        for i in sorted((i for i in ends if i not in used), key=lambda i: -room(i)[0]):
            if len(chosen) >= L['joins']: break
            if room(i)[0] >= 14 and all(math.dist((P[i]['x'], P[i]['y']), (P[j]['x'], P[j]['y'])) > 1200 for j in chosen): chosen.append(i)
        for n, i in enumerate(chosen):
            used.add(i)
            tall = abs(L['floor'] - MAIN[L['of']]) * FLOOR
            up_down = [(i, twin(i)), (twin(i), i)]
            for k, ((a, b), towards) in enumerate(zip(up_down, room(i)[1])):
                net['lines'].append({'id': f"{L['code']}_R{2 * n + k + 1:03d}", 'from': a, 'to': b, 'kind': 'ramp', 'official': True, 'one_way': True, 'speed_kmh': 80,
                    'length_m': round(2 * OUT + tall - (4 - math.pi) * TURN), 'column': {'towards_deg': towards, 'out_m': OUT, 'turn_m': TURN, 'speed_kmh': 220},
                    'width_m': 20, 'height_m': 8, 'open': True, 'name': f"{L['name']} lift", 'level': L['key']})
        print(L['name'], len(copied), 'roads, joined at', [(i, room(i)) for i in chosen])
    file.write_text(text(net))
if __name__ == '__main__': main()
