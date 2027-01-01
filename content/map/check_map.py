"""Checks the city map and redraws the diagrams in docs/world/. Run: python3 content/map/check_map.py
Standard library only. Exits with an error if anything is wrong."""
import collections, json, math, heapq, pathlib, sys
import freight, roads
from map_shapes import path_of, pos
H = pathlib.Path(__file__).parent
load = lambda n: json.loads((H / n).read_text())
city, net, places, trips = load('districts.json'), load('routes.json'), load('places.json')['places'], load('mission_trips.json')['missions']
LAY = {l['id']: l for l in city['layers']}
PT = {p['id']: p for p in net['points']}
PL = {p['id']: p for p in places}
bad = []
def need(ok, msg):
    if not ok: bad.append(msg)
# metres a second on routes that have no speed limit: (down or level, up)
FREE = {'shaft': (90, 25), 'chute': (40, 0), 'lift': (12, 12), 'alley': (22, 22), 'tunnel': (25, 25), 'street': (41, 25), 'tram': (19, 19)}

for name, items in (('point', net['points']), ('line', net['lines']), ('place', places), ('district', city['districts'])):
    ids = [i['id'] for i in items]
    need(len(ids) == len(set(ids)), f'duplicate {name} IDs')
for i in net['points'] + places:
    lo, hi = LAY[i['layer']]['floors']
    need(lo <= i['floor'] <= hi, f"{i['id']} is outside its layer")
    need(abs(i['x']) <= 2500 and abs(i['y']) <= 2500, f"{i['id']} is outside the city")
D = city['districts']
for a in D:
    lo, hi = LAY[a['layer']]['floors']
    need(lo <= a['floors'][0] < a['floors'][1] <= hi, f"{a['id']} is outside its layer")
    for b in D:
        if a['id'] < b['id'] and a['layer'] == b['layer']:
            need(abs(a['x'] - b['x']) >= (a['size_x'] + b['size_x']) / 2 or abs(a['y'] - b['y']) >= (a['size_y'] + b['size_y']) / 2, f"{a['id']} overlaps {b['id']}")

OPENS = {'middles': 1, 'glassline': 2, 'shade': 3, 'sump': 7, 'halo': 12}  # the mission that opens each layer
path = path_of(net)
OPENINGS = collections.defaultdict(list)  # places partway along a lane where an alley begins
for p in PT.values():
    if 'joins' in p: OPENINGS[p['joins']].append(p)
def pieces(e):
    """A lane cut into pieces at its openings, so a route can leave it partway."""
    a, b = PT[e['from']], PT[e['to']]
    stops = [a] + sorted(OPENINGS[e['id']], key=lambda p: math.dist(pos(p), pos(a))) + [b]
    if len(stops) == 2: return [(a, b, e['length_m'], 3)]
    return [(p, q, math.dist(pos(p), pos(q)), 3 / (len(stops) - 1)) for p, q in zip(stops, stops[1:])]
def graph(official, mission=18):
    """The routes a player can use during a mission. The service spine opens in mission 18."""
    g = {}
    for e in net['lines']:
        a, b = PT[e['from']], PT[e['to']]
        spine = mission >= 18 and 'spine' in a['id'] + b['id']
        if e['official'] < official or e.get('old_road') or not (e['open'] or spine): continue
        if max(OPENS[a['layer']], OPENS[b['layer']]) > mission: continue
        for p, q, m, turn in pieces(e):
            for s, t in ((p, q), (q, p))[:1 if e['one_way'] else 2]:
                if 'column' in e:
                    up = abs(a['floor'] - b['floor']) * 3.5 - 2 * e['column']['turn_m']
                    v = e['length_m'] / ((e['length_m'] - up) / e['speed_kmh'] + up / e['column']['speed_kmh']) / 3.6
                elif e['official']: v = e['speed_kmh'] / 3.6
                else: v = FREE[e['kind']][t['floor'] > s['floor'] + 3]
                if v: g.setdefault(s['id'], []).append((t['id'], m / v + turn, m, e['id']))
    return g
OFFICIAL = {i for e in net['lines'] if e['official'] for i in (e['from'], e['to'])} | {p['id'] for p in PT.values() if 'joins' in p}
# The Sump has no lanes, so its main ways (lines numbered L, not A) stand in for them
OFFICIAL |= {i for e in net['lines'] if e['id'].startswith('SUM_') and '_L' in e['id'] for i in (e['from'], e['to'])}
def route(g, a, b):
    """Quickest way between two places. Each joins the network at the three nearest points
    in its layer, and the three nearest on official lanes (or the Sump's main ways),
    In the Halo it looks at the twelve nearest, because alley openings would crowd the junctions out."""
    def near(p):
        c = [q for q in PT.values() if q['layer'] == p['layer'] and q['id'] in g]
        levels = sorted((math.dist(pos(p), pos(q)), q['id']) for q in c if 'level' in q)[:3]  # Besides the others, not in place of them
        c = sorted((math.dist(pos(p), pos(q)), q['id']) for q in c if 'level' not in q)
        c, lanes = c[:12 if p['layer'] == 'halo' else None], [i for i in c if i[1] in OFFICIAL]
        if p['layer'] == 'halo': return c + lanes[:12]  # Everything that the official route may start from, or that could seem quicker
        return c[:3] + lanes[:3] + levels
    goal = {i: d for d, i in near(b)}
    best, q, n = {}, [], 0
    for d, i in near(a): n += 1; heapq.heappush(q, (d / 22, n, i, d, []))
    end = None
    while q:
        t, _, i, m, used = heapq.heappop(q)
        if end and t >= end[0]: break
        if i in best: continue
        best[i] = 1
        if i in goal and (not end or t + goal[i] / 22 < end[0]): end = (t + goal[i] / 22, m + goal[i], used)
        for j, w, length, by in g.get(i, []):
            if j not in best: n += 1; heapq.heappush(q, (t + w, n, j, m + length, used + [by]))
    return end

def fine(e, step=12):
    p = path(e)
    return [tuple(s + (t - s) * i / n for s, t in zip(a, b)) for a, b in zip(p, p[1:]) for n in [max(1, int(math.dist(a, b) / step))] for i in range(n)]
for e in net['lines']:
    if e['kind'] != 'ramp': continue
    need('column' in e and e['one_way'], f"{e['id']} needs a column, and must be one way")
    way, ends = fine(e), (pos(PT[e['from']]), pos(PT[e['to']]))
    need(abs(sum(math.dist(a, b) for a, b in zip(way, way[1:] + [ends[1]])) - e['length_m']) < 5, f"{e['id']} has another length than its column")
    for f in net['lines']:
        if f is e or min(math.dist(pos(PT[f[i]])[:2], ends[0][:2]) for i in ('from', 'to')) > 2500: continue
        meets = {e['from'], e['to']} & {f['from'], f['to']}
        need(all(math.dist(a, b) >= 25 for b in fine(f) if math.dist(b[:2], ends[0][:2]) < 400 for a in way if not meets or min(math.dist(a, x) for x in ends) > 100), f"{e['id']} is too close to {f['id']}")
for e in net['lines']:
    need(e['from'] in PT and e['to'] in PT, f"{e['id']} has a missing end")
    a, b = PT[e['from']], PT[e['to']]
    if e['official']:
        need('sump' not in (a['layer'], b['layer']), f"{e['id']} is official but enters the Sump")
        need('column' in e or abs(a['floor'] - b['floor']) * 3.5 <= e['length_m'] * .5, f"{e['id']} is too steep")
    need(e['length_m'] >= math.dist(pos(a), pos(b)) - 1, f"{e['id']} is shorter than a straight line")
    for w in e.get('watched_by', []): need(w in PL, f"{e['id']} is watched by something missing")
# Every way through a junction has its own height, so that nothing crosses on the level
closed = {(t['at'], t['from'], t['to']) for t in net['closed_turns']}; shut_ = 0
for name, A in roads.arms(net, path).items():
    moves, met = roads.meetings(A); L = [roads.levels(e, begins) for e, _, _, begins, _ in A]
    shut = {m for m in moves if (name, A[m[0]][0]['id'], A[m[1]][0]['id']) in closed}; shut_ += len(shut)
    shut_ += sum((name, a['id'], b['id']) in closed for a, *_ in A for b, *_ in A if 'column' in a and 'column' in b)
    for m, n in roads.too_close(L, met, shut): need(False, f"{name}: from {A[m[0]][0]['id']} to {A[m[1]][0]['id']} meets from {A[n[0]][0]['id']} to {A[n[1]][0]['id']}. Run roads.py")
    for i in range(len(A)): need(any(m[0] == i and m not in shut for m in moves) or not any(m[0] == i for m in moves), f"{name}: no way on from {A[i][0]['id']}")
need(shut_ == len(closed), 'a closed turn is not a turn. Run roads.py')
RISE = {e['id']: max(abs(v) for w in e['rise_m'].values() for v in w) if roads.is_road(e) else 0 for e in net['lines']}
off = graph(True)
seen, todo = set(), ['noodle_heights_hub']
while todo:
    i = todo.pop()
    if i not in seen: seen.add(i); todo += [j for j, *_ in off[i]]
need(seen == set(off), f'official network is split: {sorted(set(off) - seen)}')
touched = {i for e in net['lines'] for i in (e['from'], e['to'])}
for p in PT: need(p in touched, f'{p} is not joined to anything')
seg = [(e, PT[e['from']], PT[e['to']]) for e in net['lines'] if e['kind'] == 'lane']
o = lambda a, b, c: (b['x'] - a['x']) * (c['y'] - a['y']) - (b['y'] - a['y']) * (c['x'] - a['x'])
for i, (e, a, b) in enumerate(seg):
    for f, c, d in seg[i + 1:]:
        if a['layer'] == c['layer'] and a['floor'] == c['floor'] and len({a['id'], b['id'], c['id'], d['id']}) == 4:
            need(not (o(a, b, c) * o(a, b, d) < 0 and o(c, d, a) * o(c, d, b) < 0), f"{e['id']} crosses {f['id']} with no junction")

# District details: alleys, hiding places, cameras and hidden things
LINE = {e['id']: e for e in net['lines']}
def off_line(p, a, b):
    """Metres from a point to a straight piece of route."""
    d = [j - i for i, j in zip(a, b)]; n = sum(x * x for x in d)
    t = max(0, min(1, sum((x - i) * k for x, i, k in zip(p, a, d)) / n)) if n else 0
    return math.dist(p, [i + t * k for i, k in zip(a, d)])
for p in PT.values():
    if 'joins' in p:
        e = LINE.get(p['joins']); need(e and e['kind'] == 'lane', f"{p['id']} joins a lane that does not exist")
        if e: need(off_line(pos(p), *path(e)) < 2, f"{p['id']} is not on the lane it joins")
KINDS = {'cab_rank': 'glassline middles', 'parking_tower': 'halo glassline middles', 'ledge': 'halo glassline middles shade sump', 'steam_vent': 'shade', 'crowd': 'shade', 'smog_bank': 'sump', 'hauler': 'glassline middles sump', 'garage': 'halo glassline middles shade sump'}
TYPES = {'laundry_run': 6, 'zigzag': 12, 'slot': 1.8, 'fork': 7, 'through_room': 3.5, 'chimney': 5, 'closing_gap': 4, 'street': 20, 'pipe': 12}
PLACED = {'glassline', 'middles', 'shade', 'sump', 'halo'}  # layers whose district sheets are written
hide = [p for p in places if p['kind'] == 'hiding']; finds = [p for p in places if p['kind'] == 'hidden']
for e in net['lines']:
    if 'type' not in e: continue
    need(e['type'] in TYPES and TYPES.get(e['type'], 0) <= e['min_width_m'] <= e['width_m'], f"{e['id']} is too narrow, or an unknown type")
    P = path(e)
    need(abs(sum(math.dist(a, b) for a, b in zip(P, P[1:])) - e['length_m']) < 2, f"{e['id']} has the wrong length")
    # A round pipe has many places in each bend. Its `corners` are the bends, and tools/pipeworks/bends.py works the places out from them
    turns = [P[0], *map(pos, e['corners']), P[-1]] if 'corners' in e else P
    need(all(math.dist(a, b) >= 40 for a, b in zip(turns, turns[1:])), f"{e['id']} has two bends less than 40 m apart")
    need('corners' not in e or all(any(math.dist(c, p) < e['bend_m'] / 2 for p in P) for c in turns), f"{e['id']} has other corners than its places")
    if e['type'] == 'closing_gap': need('cycle_s' in e, f"{e['id']} has no opening times")
    if e['type'] != 'street' and not e.get('dead_end'):
        l = PT[e['from']]['layer']
        near = min(math.dist(pos(h), q) for h in hide if h['layer'] == l and h['hiding'] != 'garage' for q in (P[0], P[-1]))
        need(near <= 350, f"{e['id']} ({e['name']}) has no hiding place within 350 m of either end: {near:.0f}")
SEG = collections.defaultdict(list)
for e in net['lines']:
    P = path(e)
    for a, b in zip(P, P[1:]):
        for l in {PT[e['from']]['layer'], PT[e['to']]['layer']}: SEG[l].append((a, b))
for p in places:
    d = min(off_line(pos(p), a, b) for a, b in SEG[p['layer']])
    p['_off'] = d
    if p['layer'] in PLACED: need(d <= (700 if p['floor'] - (LAY[p['layer']]['main_lane_floor'] or 0) > 60 else 300), f"{p['id']} ({p['name']}) is {d:.0f} m from any route")
for h in hide: need(h['layer'] in KINDS.get(h.get('hiding'), '').split(), f"{h['id']}: {h.get('hiding')} is not allowed in this layer")
for d in D:
    if d['layer'] not in PLACED: continue
    n = collections.Counter(p['kind'] for p in places if p['district'] == d['id'])
    kinds = {h['hiding'] for h in hide if h['district'] == d['id'] and h['hiding'] != 'garage'}
    alleys = {e['name'] for e in net['lines'] if e.get('type') and d['code'] in e['id'].split('_')}
    need(n['landmark'] >= 3 and len(alleys) >= 4 and n['respray_booth'] and n['passenger_stop'] >= 3, f"{d['id']} is missing landmarks, alleys, stops or a respray booth")
    need(sum(h['district'] == d['id'] for h in hide) >= 5 and len(kinds) >= 2, f"{d['id']} needs five hiding places of at least two kinds")
# In the Sump you find your way by glow and by sound, so every named route there needs one in reach
glow_m = json.loads((H.parent / 'tuning.json').read_text())['glow_in_smog_m']['landmark']
BEACON = [(pos(p), glow_m if 'glow' in p else p.get('heard_m', 0)) for p in places if p['kind'] == 'landmark' and p['layer'] == 'sump']
for e in net['lines']:
    if 'type' in e and PT[e['from']]['layer'] == 'sump':
        P = path(e); dark = [q for a, b in zip(P, P[1:]) for q in [tuple(i + (j - i) * k / 10 for i, j in zip(a, b)) for k in range(11)] if not any(math.dist(q, c) <= r for c, r in BEACON)]
        need(not dark, f"{e['id']} ({e['name']}) is out of reach of every landmark at {dark[0][:2] if dark else ''}")
for p in places: need(not (p['kind'] == 'camera' and p['layer'] == 'sump') and not (p.get('glow') in ('white', 'amber', 'red')), f"{p['id']}: the Sump has no cameras, and no landmark may look like a searchlight or the Sweeper")
# Private gardens: only the air above them, never an official lane, and every route through one says so
own = json.loads((H.parent / 'tuning.json').read_text())['private_gardens']; GARDENS = [p for p in places if p['kind'] == 'private_garden']
def inside(q, g): return math.dist(q[:2], (g['x'], g['y'])) < g['across_m'] / 2 and -own['below_m'] <= q[2] - g['floor'] * 3.5 <= own['above_m']
def crosses(P): return any(inside([i + (j - i) * k / 40 for i, j in zip(a, b)], g) for a, b in zip(P, P[1:]) for k in range(41) for g in GARDENS)
for e in net['lines']:
    if PT[e['from']]['layer'] == PT[e['to']]['layer'] == 'halo': need(crosses(path(e)) == e.get('private', False) and not (e['official'] and e.get('private')), f"{e['id']} ({e.get('name')}) is wrong about crossing a private garden")
for p in places: need(p['kind'] not in ('passenger_stop', 'hiding', 'respray_booth') or not any(inside(pos(p), g) for g in GARDENS), f"{p['id']} ({p['name']}) is in a private garden")
for e in net['lines']:  # on the plan too, a route that is not private keeps clear of every garden, unless it says that it runs underneath
    if PT[e['from']]['layer'] == PT[e['to']]['layer'] == 'halo' and not e.get('private'):
        over = any(math.dist([i + (j - i) * k / 40 for i, j in zip(a, b)][:2], (g['x'], g['y'])) < g['across_m'] / 2 for a, b in zip(path(e), path(e)[1:]) for k in range(41) for g in GARDENS)
        need(over == e.get('under_private', False), f"{e['id']} ({e.get('name')}) looks as if it crosses a private garden")
need(not any(p['kind'] == 'camera' and p['layer'] == 'halo' for p in places), 'the Halo has no street cameras')
glows = [p['glow'] for p in places if p['kind'] == 'landmark' and 'glow' in p]; need(len(glows) == len(set(glows)), 'two landmarks in the Sump have the same glow')
TOTAL = {'dogs': 25, 'records': 20, 'cats': 15, 'signs': 12, 'boosters': 10, 'gaps': 18, 'murals': 9}
sets = collections.Counter(p.get('set') for p in finds)
need(sorted(p['picture'] for p in finds if p['set'] == 'murals') == list(range(1, 10)) and all(p['layer'] == 'sump' and 0 <= p['faces'] < 360 for p in finds if p['set'] == 'murals'), 'each of the nine murals is on one wall in the Sump')
need(dict(sets) == TOTAL, f'the hidden things do not add up: {dict(sets)}')
for l in PLACED: need(sum(p['layer'] == l and p['set'] == 'dogs' for p in finds) == 5, f'{l} does not have five Nodding Dogs')
for g, v in collections.Counter(p.get('group') for p in finds if p['set'] == 'records').items(): need(v <= 4 and g, f'record group {g} has {v}')

# Freight ways: loops for giants, clear of everything else, and never crowded
WAYS = load('freight_ways.json')['ways']; G = json.loads((H.parent / 'tuning.json').read_text())['giants']; CLEAR = G['clear_m']; WIDE, TALL, LONG = G['largest_m']
def beside(P, Q, step=3):
    """The least metres between two ways, measured every few metres."""
    def spots(R): return [[i + (j - i) * k / n for i, j in zip(a, b)] for a, b in zip(R, R[1:]) for n in [int(math.dist(a, b) / step) + 1] for k in range(n + 1)]
    q = spots(Q)
    return min(math.dist(i, j) for i in spots(P) for j in q)
# A truck once flew in through the wall of the Big Pipe. Its last metres lead to a lane, so they are left out
for tube in (e for e in net['lines'] if e.get('type') == 'pipe'):
    P = path(tube)[:-1]
    for e in net['lines']:
        if not (e['official'] or e.get('old_road')) or 'rise_m' not in e: continue
        Q = path(e)
        if any(min(q[i] for q in Q) > max(p[i] for p in P) + 40 or max(q[i] for q in Q) < min(p[i] for p in P) - 40 for i in range(3)): continue
        for a, b in e['rise_m'].values():
            R = [[*q[:2], q[2] + (a if n == 0 else b if n == len(Q) - 1 else (a + b) / 2)] for n, q in enumerate(Q)]
            need(beside(P, R) > 12, f"{e['id']} goes through {tube['id']} ({tube.get('name')})")
def walk(P, step):
    """Points along a path, about `step` metres apart."""
    for a, b in zip(P, P[1:]):
        n = max(1, round(math.dist(a, b) / step))
        for k in range(n): yield tuple(i + (j - i) * k / n for i, j in zip(a, b))
    yield P[-1]
def loop(w):
    """The whole way with its shafts, back to where it begins."""
    z, out = w['floor'] * 3.5, []
    for i, b in enumerate(w['bends'], 1):
        out.append((b['x'], b['y'], z))
        for l in w.get('locks', []):
            if l['after_bend'] == i: out.append((l['x'], l['y'], z)); z = l['to_floor'] * 3.5; out.append((l['x'], l['y'], z))
    return out + out[:1]
MODELS = {}
for f in (H.parents[1] / 'tools/vehicles').glob('*/vehicles/*/vehicle.json'):
    v = json.loads(f.read_text(encoding='utf-8'))
    if v['kind'] == 'giant': MODELS[v['id']] = v
crowd = {k: collections.defaultdict(int) for k in G['most_within_800_m']}
for w in WAYS:
    P = loop(w); line = list(walk(P, 10)); locks = w.get('locks', [])
    if locks:
        F = freight.Way(w, G); need(F.closes, f"{w['id']} does not come back to its own floor")
        for l, (s, *_), b, c in ((l, a, w['bends'][l['after_bend'] - 1], w['bends'][l['after_bend'] % len(w['bends'])]) for l, a in zip(locks, F.locks)):
            need(math.dist((l['x'], l['y']), F.on(s)) < 2 and off_line((l['x'], l['y']), (b['x'], b['y']), (c['x'], c['y'])) < 2, f"{w['id']}: {l['name']} is not on its way")
            need(min(math.dist((l['x'], l['y']), (q['x'], q['y'])) for q in (b, c)) > G['turn_radius_m'], f"{w['id']}: {l['name']} is in a bend")
        # Never two ships in one lock, nor close together
        for n in w['ships'].values():
            for t in range(0, int(F.period), 2):
                at = [F.at(t + F.period * k / n) for k in range(n)]
                need(all(math.dist(a[0], b[0]) > 120 and (a[1] is None or a[1] != b[1]) for i, a in enumerate(at) for b in at[:i]), f"{w['id']}: two ships are close together after {t} s")
        for v in WAYS:
            if v is not w: need(all(math.dist(p, q) >= 80 for p in line for q in walk(loop(v), 20) if abs(p[2] - q[2]) < TALL + CLEAR['above_below']), f"{w['id']} is too close to {v['id']}")
    L = L = w['length_m'] = sum(math.dist(a, b) for a, b in zip(P, P[1:]))
    need(locks or LAY[w['layer']]['floors'][0] <= w['floor'] <= LAY[w['layer']]['floors'][1], f"{w['id']} is outside its layer")
    need(locks or w['floor'] * 3.5 - LAY[w['layer']]['main_lane_floor'] * 3.5 >= G['above_lanes_m'], f"{w['id']} is too low over the lanes")
    for v in w['order']:
        need(v in MODELS and w['layer'] in MODELS[v]['layers'], f"{w['id']}: {v} is not a giant for this layer")
        if v in MODELS: need(all(a <= b for a, b in zip(MODELS[v]['size_m'], G['largest_m'])), f'{v} is larger than giants may be')
    P = [p for p, q in zip(P, P[1:]) if p[:2] != q[:2] and p[:2] not in {(l['x'], l['y']) for l in locks}]; P.append(P[0])
    for a, b, c in zip(P[-2:-1] + P, P, P[1:]):
        turn = abs((math.atan2(c[1] - b[1], c[0] - b[0]) - math.atan2(b[1] - a[1], b[0] - a[0]) + math.pi) % (2 * math.pi) - math.pi)
        need(math.degrees(turn) <= 75, f"{w['id']} turns too sharply at {b[:2]}: {math.degrees(turn):.0f} degrees")
        need(G['turn_radius_m'] * math.tan(turn / 2) * 2 <= min(math.dist(a, b), math.dist(b, c)), f"{w['id']} has no room to turn at {b[:2]}")
    need(min(math.hypot(x, y) for x, y, _ in line) >= CLEAR['drop'], f"{w['id']} is too close to the Drop")
    for e in net['lines']:
        room = CLEAR.get(e['kind'], WIDE / 2 + e['width_m'] / 2 + CLEAR['sideways'])
        near = [math.dist(p[:2], q[:2]) for p in walk(path(e), 10) for q in line if abs(p[2] - q[2]) < TALL / 2 + e['height_m'] / 2 + RISE[e['id']] + CLEAR['above_below']]
        need(not near or min(near) >= room, f"{w['id']} passes {min(near, default=0):.0f} m from {e['id']} ({e.get('name', e['kind'])})")
    for p in places:
        d = min((math.dist(pos(p)[:2], q[:2]) for q in line if abs(p['floor'] * 3.5 - q[2]) < 30), default=99); need(d >= 60, f"{w['id']} passes {d:.0f} m from {p['id']} ({p['name']})")
# The most giants that could ever be within 800 m of one spot. Loops take different times, so each is counted at its worst.
spots = {(x + i, y + j) for w in WAYS for x, y, _ in walk(loop(w), 200) for i in (-300, 0, 300) for j in (-300, 0, 300)}
heights = sorted({w['floor'] * 3.5 for w in WAYS}); heights += [(a + b) / 2 for a, b in zip(heights, heights[1:])]
for w in WAYS:
    F = freight.Way(w, G); P = [F.at(F.period * i / 480)[0] for i in range(480)]
    for kind, n in w['ships'].items():
        when_ = [[P[int((k + t / 16) * len(P) / n) % len(P)] for k in range(n)] for t in range(16)]
        for s in spots:
            for h in heights:
                if w.get('locks') or abs(h - w['floor'] * 3.5) < 800: crowd[kind][s, h] += max(sum(math.dist((*s, h), q) <= 800 for q in ships) for ships in when_)
LOCK_AT = [(l['x'], l['y']) for w in WAYS for l in w.get('locks', [])]
most = lambda kind, at: (G['locks'] if any(math.dist(at[0], l) <= 1600 for l in LOCK_AT) else G)['most_within_800_m'][kind]
for kind, c in crowd.items(): need(all(n <= most(kind, at) for at, n in c.items()), f'{max(c.values())} giants can be within 800 m at once on {kind}, at {max(c, key=c.get)}')

# Whoever gets in or out needs something to stand on. One stop hung in the open sky until 1 January 2027
grey = json.loads((H.parent.parent / 'game/Grey/ledges.json').read_text())
decks = {d[5] for d in grey['piers']} | {p['id'] for p in places if p.get('in_garage') or p.get('at_station')}
for p in places: need(p['kind'] not in ('stop', 'passenger_stop') or p['id'] in decks, f"{p['id']} ({p['name']}) has no deck: run tools/grey_district/scenes.py")

# Train lines: two tracks that nothing else uses
TR = json.loads((H.parent / 'tuning.json').read_text())['trains']; RAIL = load('train_ways.json')['ways']; TC = TR['clear_m']
for w in RAIL:
    need(w['kind'] in TR['kinds'], f"{w['id']}: there is no train called {w['kind']}")
    _, wide, high = TR['kinds'][w['kind']]['size_m']; half = (TR['tracks_m'] + wide) / 2
    P = loop(w); line = list(walk(P, 8)); L = w['length_m'] = sum(math.dist(a, b) for a, b in zip(P, P[1:]))
    need(LAY[w['layer']]['floors'][0] <= w['floor'] <= LAY[w['layer']]['floors'][1], f"{w['id']} is outside its layer")
    for a, b, c in zip(P[-2:-1] + P, P, P[1:]):
        turn = abs((math.atan2(c[1] - b[1], c[0] - b[0]) - math.atan2(b[1] - a[1], b[0] - a[0]) + math.pi) % (2 * math.pi) - math.pi)
        need(math.degrees(turn) <= 75 and w['turn_radius_m'] * math.tan(turn / 2) * 2 <= min(math.dist(a, b), math.dist(b, c)), f"{w['id']} turns too sharply at {b[:2]}: {math.degrees(turn):.0f} degrees")
    halt = sum(1 for _ in w.get('stations', [])) * (w['speed_kmh'] / 3.6 / TR['slow_ms2'] + TR['stop_s']); w['round_s'] = L / w['speed_kmh'] * 3.6 + halt
    for s in w.get('stations', []):
        a, b = P[s['after_bend'] - 1], P[s['after_bend']]; run = math.dist(a, b); m = ((s['x'] - a[0]) * (b[0] - a[0]) + (s['y'] - a[1]) * (b[1] - a[1])) / run
        long = TR['stations']['modules'] * TR['stations']['module_m'][0] / 2 + w['turn_radius_m']
        need(long <= m <= run - long and math.dist((s['x'], s['y']), (a[0] + (b[0] - a[0]) * m / run, a[1] + (b[1] - a[1]) * m / run)) < 2, f"the platforms of {s['name']} are in a bend: {m:.0f} m after one and {run - m:.0f} m before the next")
    # The next train may not run into one that stands
    for n in w['trains'].values(): need(w['round_s'] / n > w['cars'] * TR['car_m'] / w['speed_kmh'] * 3.6 + w['speed_kmh'] / 3.6 / TR['slow_ms2'] + TR['stop_s'] + 5, f"{w['id']} has too many trains to stop")
    for n in w['trains'].values(): need(L / n > w['cars'] * TR['car_m'] + 100, f"{w['id']} has too many trains")
    need(min(math.hypot(x, y) for x, y, _ in line) >= TC['drop'], f"{w['id']} is too close to the Drop")
    for e in net['lines']:
        Q = list(walk(path(e), 8)); room = half + (TC['shaft'] if 'column' in e or e['kind'] in ('shaft', 'chute', 'lift', 'ramp') else e['width_m'] / 2 + TC['sideways'] / 2)
        near = min((math.dist(p[:2], q[:2]) for p in Q if abs(p[2] - w['floor'] * 3.5) < high / 2 + e['height_m'] / 2 + RISE[e['id']] + TC['above_below'] for q in line), default=999)
        need(near >= room, f"{w['id']} passes {near:.0f} m from {e['id']} ({e.get('name', e['kind'])})")
    for v in WAYS + RAIL:
        tall = TALL if v in WAYS else high
        if v is not w: need(all(math.dist(p, q) >= 60 for q in walk(loop(v), 20) if abs(w['floor'] * 3.5 - q[2]) < (tall + high) / 2 + TC['above_below'] for p in line), f"{w['id']} meets {v['id']}")
    for p in places:
        if p.get('at_station'): continue  # tools/grey_district/stations.py checks that it has room
        d = min((math.dist(pos(p)[:2], q[:2]) for q in line if abs(p['floor'] * 3.5 - q[2]) < 20), default=99); need(d >= TC['place'], f"{w['id']} passes {d:.0f} m from {p['id']} ({p['name']})")

print(f"{len(D)} districts, {len(PT)} points, {len(net['lines'])} lines, {len(places)} places, {len(hide)} hiding places, {len(finds)} of {sum(TOTAL.values())} hidden things")
print('\n| Freight way | Floor | Length | Once round | One passes every |\n|---|---|---|---|---|')
mins = lambda s: f'{int(s // 60)}:{int(s % 60):02d}'
for w in WAYS: T_ = freight.Way(w, G).period; print(f"| {w['name']} | {w['floor']} | {w['length_m'] / 1000:.1f} km | {mins(T_)} | {mins(T_ / w['ships']['desktop'])}, or {mins(T_ / w['ships']['steam_deck'])} on the Steam Deck |")
print('\n| Train line | Floor | Length | Once round | One passes every |\n|---|---|---|---|---|')
for w in RAIL: T_ = w['round_s']; print(f"| {w['name']} | {w['floor']} | {w['length_m'] / 1000:.1f} km | {mins(T_)} | {mins(T_ / w['trains']['desktop'] / 2)}, or {mins(T_ / w['trains']['steam_deck'] / 2)} on the Steam Deck |")
print('\n| Mission | Journey | Official route | Quickest with shortcuts |\n|---|---|---|---|')
fmt = lambda r: f"{r[1] / 1000:.1f} km, {int(r[0] // 60)}:{int(r[0] % 60):02d}"
AT = {**PT, **PL}  # a mission can stop at a junction as well as at a place
for m in trips:
    allg, off = graph(False, m['mission']), graph(True, m['mission'])
    O = [0, 0]; Q = [0, 0]; okO = True
    for s, t in zip(m['stops'], m['stops'][1:]):
        for i in (s, t): need(i in AT, f"mission {m['mission']}: no place called {i}")
        if s not in AT or t not in AT: continue
        q = route(allg, AT[s], AT[t]); need(q, f"mission {m['mission']}: no way from {s} to {t}")
        if q: Q[0] += q[0]; Q[1] += q[1]
        r = None if 'sump' in (AT[s]['layer'], AT[t]['layer']) else route(off, AT[s], AT[t])
        if r:
            O[0] += r[0]; O[1] += r[1]
            need(not q or q[0] <= r[0] + .1, f"mission {m['mission']}: the quickest route is slower than the official one")
        else: okO = False
    print(f"| {m['mission']}. {m['title']} | {' → '.join(AT[i].get('name', 'Service spine') for i in m['stops'])} | {fmt(O) if okO else 'None. Includes the Sump'} | {fmt(Q)} |")

# Side jobs: is every journey possible, long enough, and fairly paid?
jobs = json.loads((H.parent / 'jobs.json').read_text()); tune = json.loads((H.parent / 'tuning.json').read_text())
pay, rule = tune['pay'], tune['jobs']; graphs = {}; known = {}
PL.update({p['id']: p for p in PT.values() if p['id'] not in PL})
def trip(m, a, b):
    """Official and quickest route between two places, with the layers open after mission m."""
    if m not in graphs: graphs[m] = graph(True, m), graph(False, m)
    if (m, a, b) not in known: known[m, a, b] = tuple(None if g is graphs[m][0] and 'sump' in (PL[a]['layer'], PL[b]['layer']) else route(g, PL[a], PL[b]) for g in graphs[m])
    return known[m, a, b]
HELP = {f['id'] for f in json.loads((H.parent / 'fares.json').read_text())['help']}
def pool(names): return [q for n in names for q in ([p['id'] for p in places if p['kind'] == 'passenger_stop' and p['layer'] == n[6:]] if n.startswith('stops:') else [n])]
def base(j, km, layers):
    p = (pay['job_base'] + pay['per_km'] * km + max(pay['layer_bonus'][l] for l in layers)) * pay['job_types'][j['type']]
    if j['fare'] in HELP: p *= tune['help']['base_share']
    return min(pay['max_base'], round(p * (rule['better_job_pay'] if j.get('min_reputation') else 1), -1))
print('\n| Job | Type | Journeys | Distance | Base pay |\n|---|---|---|---|---|')
for j in jobs['templates']:
    m = int(j['opens_after'][1:]); near, far = rule['journey_km']; good = []
    if j['type'] == 'decoy': good = [(j['pay_km'], [PL[p]['layer']]) for p in pool(j['from'])]
    else:
        pairs = j.get('journeys') or [(a, b) for a in pool(j['from']) for b in pool(j['to'])]
        for a, b in pairs:
            legs = [(a, b)]
            if j['type'] == 'errands':
                s = [p for p in pool(j['stops']) if p not in (a, b)]
                need(len(s) >= j['stop_count'] + 2 or len(j['stops']) == j['stop_count'], f"{j['id']}: too few stops to choose from")
                legs = list(zip([a] + s[::max(1, len(s) // j['stop_count'])][:j['stop_count']], s[::max(1, len(s) // j['stop_count'])][:j['stop_count']] + [b]))
            elif a == b: continue
            R = [trip(m, *l) for l in legs]
            if not all(r[1] for r in R): need(False, f"{j['id']}: no way from {a} to {b} after mission {m}"); continue
            km = sum((o or q)[1] for o, q in R) / 1000
            if near <= km <= far: good.append((km, [PL[p]['layer'] for l in legs for p in l]))
            elif j['type'] == 'rush': need(False, f"{j['id']}: {a} to {b} is {km:.1f} km")
            if j['type'] == 'rush':
                o, q = R[0]; need(q[0] <= .85 * j['limit_share'] * o[0], f"{j['id']}: {a} to {b} cannot be done in time ({q[0]:.0f} s of {j['limit_share'] * o[0]:.0f})")
    ways = len(good) * (math.comb(len(pool(j['stops'])), j['stop_count']) if j['type'] == 'errands' else 1)
    need(ways >= (1 if j.get('once') else 4), f"{j['id']}: only {ways} usable journeys")
    if not good: continue
    P = [base(j, *g) for g in good]; K = [g[0] for g in good]
    print(f"| {j['id']} {j['title']} | {jobs['types'][j['type']]['name']} | {ways:,} | {min(K):.1f}–{max(K):.1f} km | {min(P):,.0f}–{max(P):,.0f} |")

# diagram: five plans and one side view
COL = {'halo': '#f3dfa8', 'glassline': '#a9dde0', 'middles': '#ffc089', 'shade': '#c9a6e4', 'sump': '#c4b67d'}
S = 330; out = []; T = lambda x, y, s, z=11, w=400, a='middle': out.append(f'<text x="{x:.0f}" y="{y:.0f}" font-size="{z}" font-weight="{w}" text-anchor="{a}">{s}</text>')
for n, l in enumerate(['halo', 'glassline', 'middles', 'shade', 'sump']):
    ox, oy = 20 + (n % 3) * (S + 20), 44 + (n // 3) * (S + 50); k = S / 5000
    X = lambda x: ox + (x + 2500) * k; Y = lambda y: oy + (2500 - y) * k
    lo, hi = LAY[l]['floors']; T(ox, oy - 9, f'{l.capitalize()}, floors {lo}–{hi}', 15, 700, 'start')
    out.append(f'<rect x="{ox}" y="{oy}" width="{S}" height="{S}" fill="{COL[l]}"/>')
    for d in D:
        if d['layer'] == l: out.append(f'<rect x="{X(d["x"] - d["size_x"] / 2):.1f}" y="{Y(d["y"] + d["size_y"] / 2):.1f}" width="{d["size_x"] * k:.1f}" height="{d["size_y"] * k:.1f}" fill="#fff" fill-opacity=".75"/>')
    for w in WAYS:
        if w['layer'] == l: out.append(f'<path fill="none" d="M{"L".join(f"{X(q[0]):.1f} {Y(q[1]):.1f}" for q in loop(w))}Z" stroke="#1f5fae" stroke-opacity=".45" stroke-width="6" stroke-linejoin="round"/>')
    for w in RAIL:
        if w['layer'] == l: out.append(f'<path fill="none" d="M{"L".join(f"{X(q[0]):.1f} {Y(q[1]):.1f}" for q in loop(w))}Z" stroke="#7a2fae" stroke-opacity=".8" stroke-width="2.5" stroke-dasharray="7 3" stroke-linejoin="round"/>')
    for e in net['lines']:
        a, b = PT[e['from']], PT[e['to']]
        if a['layer'] == b['layer'] == l and e['kind'] != 'tram' and e.get('type', 'street') == 'street': out.append(f'<path fill="none" d="M{"L".join(f"{X(q[0]):.1f} {Y(q[1]):.1f}" for q in path(e))}" stroke="{"#34102f" if e["official"] else "#c22f2a"}" stroke-width="{1.4 if e["official"] else 1.2}" {"" if e["official"] else "stroke-dasharray=\'3 2\'"}/>')
    for e in net['lines']:
        for p in (PT[e['from']], PT[e['to']]):
            if p['layer'] == l and e['kind'] in ('ramp', 'shaft', 'chute', 'lift'):
                f = '#34102f' if e['kind'] == 'ramp' else '#c22f2a'
                out.append(f'<circle cx="{X(p["x"]):.1f}" cy="{Y(p["y"]):.1f}" r="{5 if e["kind"] in ("ramp", "shaft") else 3}" fill="{f}"/>')
    for d in D:
        if d['layer'] == l: T(X(d['x']), Y(d['y'] - d['size_y'] / 2) + 13 if d['y'] < 0 else Y(d['y'] + d['size_y'] / 2) - 4, d['name'], 12, 700)
ox, oy = 20 + 2 * (S + 20), 44 + S + 50; T(ox, oy - 9, 'From the south: heights', 15, 700, 'start')
X = lambda x: ox + (x + 2500) * S / 5000; Z = lambda f: oy + S - f * S / 1000
for l in LAY.values():
    lo, hi = l['floors']; out.append(f'<rect x="{ox}" y="{Z(hi):.1f}" width="{S}" height="{(hi - lo) * S / 1000:.1f}" fill="{COL[l["id"]]}"/>'); T(ox + 5, Z(hi) + 14, l['id'].capitalize(), 11, 700, 'start')
for e in net['lines']:
    a, b = PT[e['from']], PT[e['to']]
    if e['kind'] in ('ramp', 'shaft', 'chute', 'lift'): out.append(f'<path d="M{X(a["x"]):.1f} {Z(a["floor"]):.1f}L{X(b["x"]):.1f} {Z(b["floor"]):.1f}" stroke="{"#34102f" if e["official"] else "#c22f2a"}" stroke-width="{5 if e.get("name") == "The Drop" else 2}"/>')
W, HH = 3 * S + 80, 2 * S + 130
T(20, HH - 14, 'Dark lines: official lanes and ramps, used by the GPS. Red: shortcuts and side streets. Wide blue: freight ways for giants. Dashed violet: train lines. Dots: places to change layer. North is up. Squares are 5 km.', 13, 400, 'start')
(H.parent.parent / 'docs' / 'world' / 'city-map.svg').write_text(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} {HH}" font-family="sans-serif" fill="#34102f"><rect width="{W}" height="{HH}" fill="#fff"/>' + ''.join(out).replace("\\'", "'") + '</svg>')

# diagram: a plan of each finished district
S, G, out = 430, 26, []
ICON = {'landmark': ('#8a4fd0', 'L'), 'hiding': ('#1f7a4d', 'H'), 'camera': ('#c22f2a', 'C'), 'respray_booth': ('#0f7f93', 'R'), 'passenger_stop': ('#7d6a50', 'P')}
todo = [d for d in D if d['layer'] in PLACED]; todo.sort(key=lambda d: ['middles', 'glassline', 'shade', 'sump', 'halo'].index(d['layer']))
for n, d in enumerate(todo):
    ox, oy = 20 + n % 3 * (S + G), 48 + n // 3 * (S + 56); k = S / 1400; l = d['layer']
    X = lambda x: ox + S / 2 + (x - d['x']) * k; Y = lambda y: oy + S / 2 - (y - d['y']) * k
    out.append(f'<svg x="{ox}" y="{oy}" width="{S}" height="{S}" viewBox="{ox} {oy} {S} {S}"><rect x="{ox}" y="{oy}" width="{S}" height="{S}" fill="{COL[l]}"/><rect x="{X(d["x"] - d["size_x"] / 2):.0f}" y="{Y(d["y"] + d["size_y"] / 2):.0f}" width="{d["size_x"] * k:.0f}" height="{d["size_y"] * k:.0f}" fill="#fff" fill-opacity=".72"/>')
    key = {}
    for e in net['lines']:
        if PT[e['from']]['layer'] == PT[e['to']]['layer'] == l and e['kind'] != 'tram':
            own = e.get('type') and d['code'] in e['id'].split('_')
            c, wd = ('#34102f', 7) if e['official'] else ('#c22f2a', 5 if e.get('type') == 'street' else 2.5) if own else ('#c22f2a', 1.2)
            out.append(f'<path fill="none" stroke-linejoin="round" stroke="{c}" stroke-opacity="{.28 if e["official"] else 1 if own else .45}" stroke-width="{wd}" {"stroke-dasharray='5 4'" if e.get("dead_end") else ""} d="M{"L".join(f"{X(q[0]):.1f} {Y(q[1]):.1f}" for q in path(e))}"/>')
            if own: key.setdefault(e['name'], []).append(path(e))
    for p in places:
        if p['layer'] == l and p['kind'] in ICON:
            c, t = ICON[p['kind']]; x, y = X(p['x']), Y(p['y'])
            out.append(f'<circle cx="{x:.0f}" cy="{y:.0f}" r="7" fill="{c}"/><text x="{x:.0f}" y="{y + 3.5:.0f}" font-size="10" font-weight="700" text-anchor="middle" fill="#fff">{t}</text>')
        if p['layer'] == l and p['kind'] == 'dead_zone': out.append(f'<circle cx="{X(p["x"]):.0f}" cy="{Y(p["y"]):.0f}" r="{p["across_m"] * k / 2:.0f}" fill="#34102f" fill-opacity=".18" stroke="#34102f" stroke-width="1.5" stroke-dasharray="3 3"/>')
        if p['layer'] == l and p['kind'] == 'private_garden': out.append(f'<circle cx="{X(p["x"]):.0f}" cy="{Y(p["y"]):.0f}" r="{p["across_m"] * k / 2:.0f}" fill="#b8860b" fill-opacity=".18" stroke="#b8860b" stroke-width="1.5" stroke-dasharray="3 3"/>')
        if p['layer'] == l and p['kind'] == 'hidden': out.append(f'<path d="M{X(p["x"]):.0f} {Y(p["y"]) - 5:.0f}l5 5l-5 5l-5 -5z" fill="#e0a100" stroke="#34102f"/>')
    # route numbers go on last, on the clearest part of their own route
    busy = [(X(p['x']), Y(p['y'])) for p in places if p['layer'] == l and (p['kind'] in ICON or p['kind'] == 'hidden')]
    for m, ways in enumerate(key.values(), 1):
        spots = [(X(a[0] + (b[0] - a[0]) * t / 12), Y(a[1] + (b[1] - a[1]) * t / 12)) for P in ways for a, b in zip(P, P[1:]) for t in range(1, 12)]
        others = [(X(a[0] + (b[0] - a[0]) * t / 6), Y(a[1] + (b[1] - a[1]) * t / 6)) for n2, W2 in key.items() if W2 is not ways for P in W2 for a, b in zip(P, P[1:]) for t in range(7)]
        spots = [q for q in spots if ox + 14 < q[0] < ox + S - 14 and oy + 14 < q[1] < oy + S - 14]
        x, y = max(spots, key=lambda q: min(22, min(math.dist(q, b) for b in busy)) + .4 * min([12] + [math.dist(q, b) for b in others]))
        need(min(math.dist((x, y), b) for b in busy) >= 12, f"{d['name']}: route number {m} is hidden on the plan"); busy.append((x, y))
        out.append(f'<circle cx="{x:.0f}" cy="{y:.0f}" r="8.5" fill="#fff" stroke="#c22f2a" stroke-width="1.5"/>'); T(x, y + 4, m, 11, 700)
    out.append('</svg>'); T(ox, oy - 10, f'{d["name"]} ({l.capitalize()})', 16, 700, 'start')
W, HH = 3 * S + 2 * G + 40, 48 + math.ceil(len(todo) / 3) * (S + 56) + 16
T(20, HH - 24, 'L landmark, H hiding place, C camera, R respray booth, P passenger stop, dark ring: dead zone, gold ring: private garden, yellow diamond: hidden thing. Each square is 1.4 km.', 13, 400, 'start')
T(20, HH - 6, 'Wide pale lines: official lanes. Red with a number: routes in the district sheet, wide for streets. Dashed: dead end.', 13, 400, 'start')
(H.parent.parent / 'docs' / 'world' / 'district-plans.svg').write_text(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} {HH}" font-family="sans-serif" fill="#34102f"><rect width="{W}" height="{HH}" fill="#fff"/>' + ''.join(out) + '</svg>')
if bad: print('\nPROBLEMS\n' + '\n'.join('- ' + b for b in bad)); sys.exit(1)
print('\nAll checks passed.')
