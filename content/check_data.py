"""Checks the game data, and that it matches the tables in docs/. Run: python3 content/check_data.py
Standard library only. Exits with an error if anything is wrong."""
import csv, json, pathlib, re, sys
H = pathlib.Path(__file__).parent; DOC = H.parent / 'docs'
rows = lambda n: list(csv.DictReader((H / n).open(newline='', encoding='utf-8')))
load = lambda n: json.loads((H / n).read_text(encoding='utf-8'))
bad = []
def need(ok, msg):
    if not ok: bad.append(msg)
cabs, acc, ach, fares, tune = rows('cabs.csv'), rows('accessories.csv'), rows('achievements.csv'), load('fares.json'), load('tuning.json')
num = lambda s: int(re.sub(r'\D', '', s) or 0)
def table(doc, name):
    """The cells of the first table row whose first cell is this name."""
    for l in (DOC / doc).read_text(encoding='utf-8').split('\n'):
        if l.startswith(f'| **{name}** |'): yield [c.strip() for c in l.strip('|').split('|')]

for n, items in (('cab', cabs), ('accessory', acc), ('achievement', ach), ('fare', fares['fares']), ('passenger', fares['ordinary_passengers'])):
    ids = [i['id'] for i in items]
    need(len(ids) == len(set(ids)), f'duplicate {n} IDs')
    for i in ids: need(re.fullmatch('[a-z0-9_]+', i), f'{n} ID {i!r} should be lower case letters, digits and _')
need((len(cabs), len(acc), len(ach), len(fares['fares']), len(fares['ordinary_passengers'])) == (7, 18, 30, 14, 8), 'the number of items is not what the docs say')

fac, missions = tune['reputation']['factions'], tune['pay']['missions']
def unlock(i):
    kind, *v = i['unlock'].split(':')
    ok = {'start': lambda: True, 'shop': lambda: True, 'rank': lambda: tune['rank_rewards'].get(v[0]) == i['id'], 'mission': lambda: v[0] in missions, 'reputation': lambda: v[0] in fac and 0 < int(v[1]) <= 100}.get(kind)
    need(ok and ok(), f"{i['id']}: unlock {i['unlock']!r} is not valid")
STATS = ['speed', 'acceleration', 'handling', 'toughness', 'low_profile']
for c in cabs:
    unlock(c)
    for s in STATS: need(1 <= int(c[s]) <= 10, f"{c['id']}: {s} is out of range")
    r = next(table('05-cabs-and-garage.md', c['name']))
    need([int(x) for x in r[1:6]] == [int(c[s]) for s in STATS], f"{c['id']}: stats differ from doc 05")
    need(r[6] == f"{c['slots_start']} → {c['slots_max']}" and num(r[7]) in (int(c['price']), 20), f"{c['id']}: slots or price differ from doc 05")
    r = next(table('11-flight-feel.md', c['name'])); f = tune['flight']
    top = f['top_speed_kmh']['base'] + f['top_speed_kmh']['per_speed'] * int(c['speed'])
    need(int(r[1]) == top, f"{c['id']}: top speed {top} differs from doc 11")
    need([float(x) for x in r[7].split('×')] == [float(c[k]) for k in ('width_m', 'height_m', 'length_m')], f"{c['id']}: size differs from doc 11")
EFFECTS = set(re.findall(r'^\| `(\w+)` \|', (H / 'README.md').read_text(encoding='utf-8'), re.M))
for a in acc:
    unlock(a)
    need(a['type'] in ('passive', 'active'), f"{a['id']}: unknown type")
    for e in a['effects'].split('; '):
        k, _, v = e.partition(':')
        need(k in EFFECTS, f"{a['id']}: effect {k!r} is not explained in content/README.md")
        need(re.fullmatch(r'[+-]?\d+(\.\d+)?%?', v), f"{a['id']}: bad value {e!r}")
    r = next(table('05-cabs-and-garage.md', a['name']))
    need(num(r[3]) == int(a['price']) if a['unlock'].split(':')[0] != 'rank' else r[1] == a['unlock'][5:], f"{a['id']}: price or rank differs from doc 05")
EVENTS = {'crash', 'hard_drop', 'chased', 'near_miss', 'smooth'}
for f in fares['fares'] + fares['ordinary_passengers']: need(set(f['mood_multipliers']) <= EVENTS, f"{f['id']}: unknown mood event")
for f in fares['fares']:
    need(f['first_mission'] in missions, f"{f['id']}: unknown mission")
    need(f['faction'] is None or f['faction'] in fac, f"{f['id']}: unknown faction")
need(sum(missions.values()) == 20000 and len(missions) == 18, 'mission pay does not add up to 20,000')
need(sum(tune['experience']['rank_cost_per_rank'] * n for n in range(1, 20)) == 76000, 'rank cost does not add up to 76,000')
trips = {f"M{m['mission']:02d}" for m in load('map/mission_trips.json')['missions']}
need(trips == set(missions), 'missions differ between the map and tuning')
print(f'{len(cabs)} cabs, {len(acc)} accessories, {len(fares["fares"])} fares, {len(fares["ordinary_passengers"])} ordinary passengers, {len(ach)} achievements')
if bad: print('\nPROBLEMS\n' + '\n'.join('- ' + b for b in bad)); sys.exit(1)
print('All checks passed.')
