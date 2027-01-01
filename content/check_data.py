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

for n, items in (('cab', cabs), ('accessory', acc), ('achievement', ach), ('fare', fares['fares']), ('helper', fares['help']), ('passenger', fares['ordinary_passengers'])):
    ids = [i['id'] for i in items]
    need(len(ids) == len(set(ids)), f'duplicate {n} IDs')
    for i in ids: need(re.fullmatch('[a-z0-9_]+', i), f'{n} ID {i!r} should be lower case letters, digits and _')
need((len(cabs), len(acc), len(ach), len(fares['fares']), len(fares['help']), len(fares['ordinary_passengers'])) == (7, 21, 31, 14, 6, 9), 'the number of items is not what the docs say')

fac, missions = tune['reputation']['factions'], tune['pay']['missions']
def unlock(i):
    kind, *v = i['unlock'].split(':')
    ok = {'start': lambda: True, 'shop': lambda: True, 'rank': lambda: tune['rank_rewards'].get(v[0]) == i['id'], 'mission': lambda: v[0] in missions, 'reputation': lambda: v[0] in fac and 0 < int(v[1]) <= 100}.get(kind)
    need(ok and ok(), f"{i['id']}: unlock {i['unlock']!r} is not valid")
for looks, start in tune['paint']['from'].items():
    if start.startswith('achievement:'): need(start[12:] in {a['id'] for a in ach}, f'paint.from.{looks}: there is no achievement {start[12:]!r}')
    if start.startswith('rank:'): need(start[5:].isdigit() and 1 < int(start[5:]) <= tune['experience']['max_rank'], f'paint.from.{looks}: no such rank as {start!r}')
board = tune['paint']['signs']; TEXT_IDS = {r['id'] for r in rows('text.csv')}
need(board['ready'].split() and all('roof.'+w in TEXT_IDS for w in board['ready'].split()+['usual']), 'paint.signs.ready: a sign has no words in text.csv')
need(set(board['boards']) == {c['id'] for c in cabs} | {'decoy_sign'}, 'paint.signs.boards: every cab and the decoy sign need a board, and no other')
gear = load('gear.json')
need(set(gear) == {c['id'] for c in cabs} and len({tuple(g) for g in gear.values()}) == 1, 'gear.json: every cab needs a place for the same accessories')
for c, g in gear.items(): need(set(g) <= {a['id'] for a in acc} and all(len(r) == 7 for s in g.values() for r in s), f'gear.json: {c} has an accessory that does not exist, or a place without its 7 numbers')
need(tune['rank_rewards'].get(board['from'][5:]) == 'custom_sign', 'paint.signs.from differs from rank_rewards')
for name, t in tune['paint']['trails'].items(): need(all(c in tune['paint']['colours'] for c in t['colours'].split()) and name in tune['paint']['from'], f'paint.trails.{name}: a colour does not exist, or it is not earned')
STATS = ['speed', 'acceleration', 'handling', 'toughness', 'low_profile']
for c in cabs:
    unlock(c)
    for s in STATS: need(1 <= int(c[s]) <= 10, f"{c['id']}: {s} is out of range")
    r = next(table('gameplay/cabs-and-garage.md', c['name']))
    need([int(x) for x in r[1:6]] == [int(c[s]) for s in STATS], f"{c['id']}: stats differ from cabs-and-garage.md")
    need(r[6] == f"{c['slots_start']} → {c['slots_max']}" and num(r[7]) in (int(c['price']), 20), f"{c['id']}: slots or price differ from cabs-and-garage.md")
    r = next(table('gameplay/flight-feel.md', c['name'])); f = tune['flight']
    top = f['top_speed_kmh']['base'] + f['top_speed_kmh']['per_speed'] * int(c['speed'])
    need(int(r[1]) == top, f"{c['id']}: top speed {top} differs from flight-feel.md")
    need([float(x) for x in r[7].split('×')] == [float(c[k]) for k in ('width_m', 'height_m', 'length_m')], f"{c['id']}: size differs from flight-feel.md")
EFFECTS = set(re.findall(r'^\| `(\w+)` \|', (H / 'README.md').read_text(encoding='utf-8'), re.M))
for a in acc:
    unlock(a)
    need(a['type'] in ('passive', 'active'), f"{a['id']}: unknown type")
    for e in a['effects'].split('; '):
        k, _, v = e.partition(':')
        need(k in EFFECTS, f"{a['id']}: effect {k!r} is not explained in content/README.md")
        need(re.fullmatch(r'[+-]?\d+(\.\d+)?%?', v), f"{a['id']}: bad value {e!r}")
    r = next(table('gameplay/cabs-and-garage.md', a['name']))
    need(num(r[3]) == int(a['price']) if a['unlock'].split(':')[0] != 'rank' else r[1] == a['unlock'][5:], f"{a['id']}: price or rank differs from cabs-and-garage.md")
EVENTS = {'crash', 'hard_drop', 'chased', 'near_miss', 'smooth'}
for who, figures in fares['stand_ins'].items(): need(not set(figures) & {'reader', 'lunch', 'listen', 'rest'}, f'{who}: a passenger who sits would walk away sitting')
ROUTE_IDS = {r['id'] for r in load('map/routes.json')['lines']}
for c in tune['map']['chutes']: need(c in ROUTE_IDS, f'map.chutes: no route {c}')
RIDES = fares['fares'] + fares['help']  # everyone who can be a passenger in a job
for f in RIDES + fares['ordinary_passengers']: need(set(f['mood_multipliers']) <= EVENTS, f"{f['id']}: unknown mood event")
for f in RIDES:
    need(f['first_mission'] in missions, f"{f['id']}: unknown mission")
    need(f['faction'] is None or f['faction'] in fac, f"{f['id']}: unknown faction")
need(sum(missions.values()) == 20000 and len(missions) == 18, 'mission pay does not add up to 20,000')
need(sum(tune['experience']['rank_cost_per_rank'] * n for n in range(1, 20)) == 76000, 'rank cost does not add up to 76,000')
trips = {f"M{m['mission']:02d}" for m in load('map/mission_trips.json')['missions']}
need(trips == set(missions), 'missions differ between the map and tuning')
# Missions and their script
ACT1 = ['M01', 'M02', 'M03', 'M04']
STEPS = {'pickup', 'dropoff', 'reach', 'stop', 'follow_route', 'escape', 'lose_tail', 'keep_tail', 'survive', 'collect', 'race', 'police_check', 'protect', 'choose', 'change_destination', 'event', 'scene', 'pass_gate', 'fall', 'visit_all', 'load', 'deliver', 'help', 'steady'}
TRIGGERS = re.compile(r'start|end|leaves_lane|police_near|heat_clear|hard_drop|busted|wrecked|crash|crowd|missed_chute|chute_missed|collect|assist|alongside|clean|gate_blocked|gate_seen|flagged|check_ok|song_done|each|last|half_time|too_late|cargo_low|cargo_perfect|ping|battery_dead|refused|shaken_off|exploded|race_lost|missed_ring|rival_ahead|rival_behind|rival_dead_zone|fainted|woken|check_stop|dead_zone_near|dead_zone|dead_zone_end|water|seen|check_run|check_avoided|lift_doors|paused|sag|in_time|late|(after_s|heat_level|smooth|metal|shake|fall|after_stop):\d+|(enters|via|at|if|ally_in|ally_job|ally_done|not_chosen|start:if|start:unless):\w+|if:trade:records_20')
net = load('map/routes.json'); PL = {p['id'] for p in load('map/places.json')['places']} | {p['id'] for p in net['points']}
DONE_CHOICES = []  # who could be chosen in earlier missions
CAST = {v for f in RIDES for v in f['voices']} | {'dell', 'ozzie', 'tick', 'foreman', 'tolliver', 'roe', 'uncle_bao', 'ad_ascendant', 'understory_host', 'tramline_host'} | {p['id'] for p in fares['small_parts']}
need(CAST <= set(fares['subtitle_names']), f"no subtitle name for {CAST - set(fares['subtitle_names'])}")
book = load('records.json')
trip = {f"M{m['mission']:02d}": m for m in load('map/mission_trips.json')['missions']}
count = 0; seen = set(); unwritten = []
for path in sorted((H / 'missions').glob('*.json')):
    m = json.loads(path.read_text(encoding='utf-8')); i = m['id']; steps = [s['id'] for s in m['steps']]
    need(path.stem == i and i in missions, f'{path.name}: wrong ID')
    need(m['base_pay'] == missions.get(i), f'{i}: pay differs from tuning')
    need(m['fare'] in {f['id'] for f in fares['fares']} or (m['fare'] is None and m.get('passengers')), f'{i}: unknown fare')
    need(m['title'] == trip[i]['title'], f'{i}: title differs from the map')
    need(tune['layers_open'].get(m.get('opens_layer'), i) == i, f"{i}: opens {m.get('opens_layer')} at the wrong time")
    need(len(steps) == len(set(steps)) and m['steps'][-1]['type'] == 'dropoff', f'{i}: repeated steps, or no drop-off at the end')
    need(any(s.get('checkpoint') for s in m['steps']), f'{i}: no checkpoint')
    need('set_clock' not in m['steps'][-1] or m['steps'][-1].get('fade_s'), f'{i}: the clock jumps at the drop-off with no fade')
    need(m.get('after_in_cab', {'place': m['start']['place']})['place'] in PL, f'{i}: nowhere to park for the scene afterwards')
    need(set(m.get('blind_cameras', [])) <= {p['id'] for p in load('map/places.json')['places'] if p['kind'] == 'camera'}, f'{i}: blinds a camera that does not exist')
    need(set(m.get('reputation', {})) <= set(fac) and (m['base_pay'] or m.get('reputation')), f'{i}: unknown faction, or it pays nothing at all')
    work = [s['seconds'] for s in m['steps'] if s['type'] == 'steady' and 'place' in s]; quirk = next((f['quirk_values'] for f in fares['fares'] if f['id'] == m['fare']), {})
    need(not work or sum(work) == quirk.get('work_s'), f'{i}: the steady work does not add up to what fares.json says')
    need(sum(s['type'] == 'change_destination' for s in m['steps']) == quirk.get('changes', 0), f'{i}: wrong number of changes of destination')
    for s in m['steps']:
        if s['type'] == 'choose':
            need(set(s.get('from', [])) <= {f['id'] for f in fares['fares']} and len(s.get('jobs', [])) == s.get('count', 0) and len(s.get('from', [0])) >= s.get('count', 0), f"{i} {s['id']}: the choice does not add up")
            need(set(s.get('options', {}).values()) | set(s.get('jobs', [])) <= PL, f"{i} {s['id']}: a choice leads nowhere")
            for o in s.get('options', {}): need(any(x.get('only_if') == o and x['type'] == 'dropoff' for x in m['steps']), f'{i}: choosing {o} never ends')
        need(s.get('only_if') in (None, *(o for x in m['steps'] for o in x.get('options', {}))), f"{i} {s['id']}: waits for a choice nobody makes")
        need(s['type'] in STEPS, f"{i}: unknown step type {s['type']}")
        for p in [s.get('place'), s.get('gate'), s.get('said')] + s.get('any_of', []) + s.get('suggest', []) + s.get('places', []) + s.get('checks_at', []) + [s.get('police_at')] + list(s.get('people_at', {}).values()) + [p for leg in s.get('course', []) for p in leg.get('rings', []) + [leg.get('fall_to'), leg.get('finish')]]: need(p is None or p in PL, f"{i} {s['id']}: no place called {p}")
        need(set(s.get('police', {})) <= set(tune['police']['units']), f"{i} {s['id']}: unknown police unit")
        need(s.get('spawn_m', 999) >= tune['police']['no_spawn_within_m'], f"{i} {s['id']}: police appear too close")
    at = [m['start']['place']] + [p for s in m['steps'] for p in s.get('places', [s.get('place')]) if p]; k = 0
    for p in at: k += k < len(trip[i]['stops']) and p == trip[i]['stops'][k]
    stops = [p for p in trip[i]['stops']]
    need(all(p in at for p in stops) and k == len(stops), f'{i}: stops differ from map/mission_trips.json')
    ready = (H / f'script/{i}.csv').exists(); need(ready or i not in ACT1, f'{i}: no script')
    if not ready: unwritten.append(i)
    lines = rows(f'script/{i}.csv') if ready else []
    for s in m['steps']:
        for w in s.get('must_play', []): need(any(l['id'] == w and l['step'] == s['id'] and re.fullmatch(r'start|end|after_s:\d+', l['trigger']) for l in lines), f"{i} {s['id']}: {w} must play, but it is missing or depends on something that may not happen")
        need(set(s.get('people', [])) <= CAST and ('people' not in s or 'place' in s), f"{i} {s['id']}: unknown person, or nowhere to stand")
        need(set(s.get('people_at', {})) <= CAST and s.get('officer') in (None, 'varga', 'tolliver') and s.get('police_mode') in (None, 'patrol', 'follow', 'scan', 'talk'), f"{i} {s['id']}: unknown person, officer or police mode")
        need(set(s.get('spawn', {}).get('shut_lines', [])) <= {l['id'] for l in net['lines']}, f"{i} {s['id']}: shuts a route that does not exist")
        need('approach' not in s or s['approach']['unit'] in tune['police']['units'], f"{i} {s['id']}: unknown unit in approach")
    for l in lines:
        count += 1
        need(l['id'] not in seen, f"line {l['id']} is used twice"); seen.add(l['id'])
        need(l['id'].startswith(f"{i}_{l['speaker'].upper()}_"), f"line {l['id']} does not match its speaker")
        need(l['speaker'] in CAST, f"{l['id']}: unknown speaker {l['speaker']}")
        need(l['step'] in steps + ['any', 'fail', 'bonus'] + ['after'] * ('after_stills' in m or 'after_in_cab' in m) + [m[k]['id'] for k in ('after_in_cab', 'after_ride') if 'id' in m.get(k, {})], f"{l['id']}: no step called {l['step']}")
        need(TRIGGERS.fullmatch(l['trigger']), f"{l['id']}: unknown trigger {l['trigger']}")
        need(l['text'].strip() and l['direction'].strip() and len(l['text']) <= 160, f"{l['id']}: empty, or too long for a subtitle")
        k, _, v = l['trigger'].partition(':'); s = next((s for s in m['steps'] if s['id'] == l['step']), {})
        need(k not in ('via', 'at') or v in s.get('any_of', []) + s.get('places', []) + m.get('after_ride', {}).get('stops', []) * (l['step'] == m.get('after_ride', {}).get('id')), f"{l['id']}: {v} is not a place in that step")
    ends = {o for s in m['steps'] for o in s.get('options', {})}; allies = [a for s in m['steps'] for a in s.get('from', []) if s['type'] == 'choose']
    for l in lines:
        k, _, v = l['trigger'].partition(':')
        need(':if:' not in l['trigger'] and ':unless:' not in l['trigger'] or v.partition(':')[2] == book['all_found']['flag'] or v.partition(':')[2] in {a['id'] for p in (H / 'missions').glob('*.json') for a in json.loads(p.read_text(encoding='utf-8')).get('afterwards', []) if a.get('until', 'M99') <= i}, f"{l['id']}: depends on something that never happens, or could still happen later")
        need(k != 'if' or v.split(':')[0] in ends and l['step'] in ('after', 'last_scene'), f"{l['id']}: waits for an ending that does not exist")
        need(k not in ('ally_in', 'ally_job', 'ally_done', 'not_chosen') or v in {f['id'] for f in fares['fares']}, f"{l['id']}: no ally called {v}")
        need(not (l['speaker'] == 'nana' and i > 'M14' and l['trigger'] != 'if:broadcast') or not re.search(r'\bdear\b', l['text'], re.I), f"{l['id']}: Nana does not say “dear” again until the broadcast ending")
        need(not any(p['id'] == l['speaker'] and p['mission'] != i for p in fares['small_parts']), f"{l['id']}: that small part belongs to another mission")
    for kind in ('ally_in', 'ally_job', 'ally_done') if ready else (): need({l['trigger'] for l in lines if l['trigger'].startswith(kind + ':')} == {f'{kind}:{a}' for a in allies}, f'{i}: somebody has no {kind} line')
    if ready and ends: need({l['trigger'][11:] for l in lines if l['trigger'].startswith('not_chosen:')} == {a for x in DONE_CHOICES for a in x}, f'{i}: somebody who was not chosen has nothing to do')
    DONE_CHOICES += [allies] * bool(allies)
    ride = m.get('after_ride', {}); need(not ride or ride['only_if'] in ends and set(ride['stops']) <= {p['id'] for p in net['points']}, f'{i}: the ride afterwards goes nowhere')
    for s in [*m['steps'], m.get('after_in_cab', {})]:
        need('plays' not in s or any(l['id'] == s['plays'] for l in rows('script/radio.csv')), f"{i}: {s.get('plays')} is not a radio line")
        need(s.get('radio') in (None, *(x['id'] for x in load('radio.json')['stations'])), f"{i}: no station called {s.get('radio')}")
    need(set(m.get('mutes', [])) <= {'memorial', 'high_view', 'free_flight', 'fog', 'tick_jokes'}, f'{i}: mutes something unknown'); need(('tick_jokes' in m.get('mutes', [])) == (i in ('M13', 'M14', 'M18')), f'{i}: Tick must not joke about damage in missions 13, 14 and 18, and only then')
    for a in m.get('afterwards', []): need(a['place'] in PL and a.get('optional'), f"{i}: {a['id']} needs a real place, and must be optional")
    for v, until in fares['name_hidden_until'].items():
        need(i >= until or v not in {l['speaker'] for l in lines} or v in m.get('shown_as', {}), f'{i}: subtitles would give away {v}')
    need(not ready or set(m.get('shown_as', {})) <= {l['speaker'] for l in lines}, f'{i}: shown_as names somebody who never speaks')
# Side jobs
jobs = load('jobs.json'); kinds = jobs['types']; J = {j['id']: j for j in jobs['templates']}
for f in (H / 'script').glob('*.csv'):
    for l in rows(f'script/{f.name}'): need(not re.search(r'[*_#<>]', l['text']), f"{l['id']}: take out the marks, they would show in subtitles")
need(set(kinds) == set(tune['pay']['job_types']), 'job types differ from tuning')
for k in kinds.values():
    for s in k['steps']: need(s['type'] in STEPS, f"job step {s['type']} is unknown")
LAYERS = {p['layer'] for p in load('map/places.json')['places']}
for i, j in J.items():
    need(j['type'] in kinds, f'{i}: unknown type')
    f = next((f for f in RIDES if f['id'] == j['fare']), None)
    need(j['fare'] is None or (f and f['side_jobs'] and f['first_mission'] <= j['opens_after']), f'{i}: that fare cannot give side jobs yet')
    need(j['opens_after'] in missions and (j['faction'] is None or j['faction'] in fac), f'{i}: unknown mission or faction')
    need(j.get('closes_after', 'M99') > j['opens_after'] and j.get('closes_after', 'M18') in missions and j.get('ending', 'trade') in ('broadcast', 'trade') and ('ending' not in j or j['opens_after'] == 'M18'), f'{i}: closes too early, or needs an ending that does not exist')
    need('min_reputation' not in j or j['faction'], f'{i}: needs reputation but has no faction')
    need(j['type'] != 'package' or j.get('cargo') in jobs['cargo'] or j['fare'], f'{i}: package with no cargo')
    need((j['type'] == 'rush') == ('journeys' in j and 'limit_share' in j), f'{i}: rush jobs need journeys and a limit, and others must not have them')
    need(j['type'] != 'errands' or j.get('stop_count'), f'{i}: errands need stops')
    need(j['type'] != 'decoy' or (j.get('chase_s') and j.get('pay_km')), f'{i}: decoys need a time and a pay distance')
    for p in (j['from'] or []) + j.get('to', []) + j.get('stops', []) + [p for r in j.get('journeys', []) for p in r]:
        need(p in PL or (p.startswith('stops:') and p[6:] in LAYERS), f'{i}: no place called {p}')
for f in fares['help']:
    need(f['id'] in tune['help']['favours'], f"{f['id']}: no favour")
    need(any(j['fare'] == f['id'] for j in J.values()), f"{f['id']}: has no side job")
need(len({v['kind'] for v in tune['help']['favours'].values()}) == len(fares['help']), 'two of the help give the same favour')
said = {}; PAST = {a['id'] for p in (H / 'missions').glob('*.json') for a in json.loads(p.read_text(encoding='utf-8')).get('afterwards', [])}
for l in rows('script/jobs.csv'):
    count += 1; i = l['id'][:3]
    need(i in J and l['id'] not in seen and l['id'].startswith(f"{i}_{l['speaker'].upper()}_"), f"line {l['id']} has a bad ID"); seen.add(l['id'])
    if i not in J: continue
    said.setdefault(i, set()).add(l['step'])
    need(l['speaker'] in CAST and (l['speaker'] in ('nana', 'tick', 'dell') or l['speaker'] in next(f['voices'] for f in RIDES if f['id'] == J[i]['fare'])), f"{l['id']}: {l['speaker']} is not in this job")
    need(l['step'] in [s['id'] for s in kinds[J[i]['type']]['steps']] + ['offer', 'any', 'fail', 'bonus'], f"{l['id']}: no step called {l['step']}")
    on, _, when = l['trigger'].partition(':if:' if ':if:' in l['trigger'] else ':unless:'); need(not when or when in PAST or when in ('broadcast', 'trade'), f"{l['id']}: {when} never happens")
    need(TRIGGERS.fullmatch(on) and l['text'] and l['direction'] and len(l['text']) <= 160, f"{l['id']}: bad trigger, or empty, or too long")
for i in J: need('offer' in said.get(i, ()), f'{i}: Nana never offers it')
# Lines used anywhere: radio, remarks, passengers and GPS
radio = load('radio.json'); DIST = {d['id']: d['layer'] for d in load('map/districts.json')['districts']}
hosts = {s['host']: s for s in radio['stations']}; ads = {a['voice'] for a in radio['advertisers']}
offences = {k.removesuffix('_per_s') for k in tune['heat']['offences']}
GPS_VOICES = {f'gps_{v}' for v in ('standard', 'executive', 'night_shift', 'old_hand', 'budget')}
riders = {p['id'] for p in fares['ordinary_passengers']}
SITUATIONS = ('roadblock', 'jam', 'fog', 'your_chase')
FARE = {'greet', 'chase', 'hard_drop', 'crash', 'near_miss', 'escaped', 'mood_low', 'mood_high', 'arrived'}
DONE = {p.stem: json.loads(p.read_text(encoding='utf-8')) for p in (H / 'missions').glob('*.json')}  # things a player may or may not have done
ENDINGS = {i: [o for s in m['steps'] for o in s.get('options', {})] for i, m in DONE.items()}
OPTIONAL = {i: [s['id'] for s in m['steps'] if s.get('optional')] for i, m in DONE.items()}; EVENTS = {a['id'] for m in DONE.values() for a in m.get('afterwards', [])}
QUIET = f"quiet:{radio['quiet_period']['from']}"
AFTER_END = {'stage:4', *(f'stage:4:if:{o}' for o in ENDINGS.get('M18', ()))}
ENDED = re.compile(r':stage:4(:if:(broadcast|trade))?$')  # on the end of any trigger: only after the ending
LATER = {'stage:2', 'stage:3', QUIET} | AFTER_END | {f'since:{m}' for m in missions if m not in ACT1}  # radio lines that come in as the story goes on
GROUPS = {g['id']: g for g in book['groups']}  # Line 9 Records
RECORD_ON = {r['id'] for r in book['records']} | {f"{r['id']}:since:{k}" for r in book['records'] if (k := r.get('known_after', GROUPS[r['group']].get('known_after')))}
RULES = {  # part of the script: who may speak, which triggers
    'ident': (set(hosts), {'always'}), 'host': (set(hosts), {'any', 'morning', 'night', 'rain', 'fog', 'after_chase', 'clock:20:14'} | LATER),
    'news': (set(hosts), {f'after:{m}{x}' for m in missions for x in ('', *(f':{w}:{s}' for w in ('if', 'unless') for s in OPTIONAL.get(m, ())), *(f':if:{o}' for o in ENDINGS.get(m, ())))} | {f'event:{e}' for e in EVENTS}), 'traffic': (set(hosts), {f'{s}:{d}' for s in SITUATIONS for d in DIST}),
    'advert': (ads, {'stage:1'} | LATER), 'heat': ({'tick'}, offences),
    'id': ({'tick'}, {'gate', 'drone', 'camera', 'police_alongside', 'tip_off', 'flagged', 'made'}),
    'cab': ({'tick', 'dell'}, {f'health:{h}' for h in (75, 50, 25, 10)} | {'near_miss', 'hard_drop', 'paid', 'clean_ride', 'burned', 'light_on', 'light_off', 'free_flight', 'escaped', 'memorial', 'memorial:until:M10', 'memorial:since:M10', 'high_view', 'shade_first', 'fog'}),
    'record': ({'dell'}, RECORD_ON), 'returned': ({'dell'}, {'start'}), 'police': ({'foreman'}, {f'heat_level:{n}' for n in range(2, 6)} | {'search', 'search_lights', 'same_hiding_kind', 'search_end', 'roadblock', 'check_order', 'check_ok', 'caught'}),
    'office': ({'nana'}, {'light_on', 'light_off', 'ordinary_done', 'caught', 'wrecked', 'offer_waiting', 'board_open', 'low_money', 'rank_up', 'bad_streak', 'tip_off'}),
    'office_after': ({'nana'}, {'light_on', 'light_off', 'ordinary_done', 'caught', 'wrecked', 'offer_waiting', 'board_open', 'low_money', 'rank_up', 'bad_streak', 'tip_off', 'offer', 'offer_help', 'half_time', 'job_done'} | {f'offer:{j}' for j in J}),
    'garage': ({'ozzie'}, {'greet', 'repair_light', 'repair_heavy', 'repair_free', 'upgrade', 'paint', 'new_cab'} | {f"buy:{a['id']}" for a in acc} | {f'tip:{t}' for t in (*tune['police']['units'], 'searchlight')}),
    'fare': ({v for f in RIDES for v in f['voices']}, FARE), 'ordinary': (riders, {'hail', 'crash', 'chase', 'quirk', 'arrived'}),
    'gps': (GPS_VOICES, None), 'number': ({'all_gps'}, None)}
have = {}
for name, longest in (('radio', 280), ('common', 160), ('passengers', 160), ('gps', 160), ('gps_numbers', 160)):
    for l in rows(f'script/{name}.csv'):
        count += 1; who, on = RULES.get(l['step'], (set(), None))
        need(l['id'] not in seen, f"line {l['id']} is used twice"); seen.add(l['id'])
        need(l['step'] in RULES and l['speaker'] in who, f"{l['id']}: {l['speaker']} cannot speak in {l['step']!r}")
        need(on is None or ENDED.sub('', l['trigger']) in on, f"{l['id']}: unknown trigger {l['trigger']}")
        need(l['text'].strip() and l['direction'].strip() and len(l['text']) <= longest, f"{l['id']}: empty, or too long")
        have.setdefault((l['speaker'], l['step']), []).append(l['trigger'])
for s in radio['stations']:
    need(s['layer'] in LAYERS and 0 <= s['floors'][0] < s['floors'][1] <= 1000, f"{s['id']}: bad layer or floors")
    if s['layer'] in ('sump', 'halo'): need(DONE.get(s.get('on_air_from'), {}).get('opens_layer') == s['layer'], f"{s['id']}: must stay off the air until its layer opens")
    if s['ready']:
        need((s['host'], 'ident') in have, f"{s['id']}: no station ident")
        need(s['host'] == 'adstream' or len(have.get((s['host'], 'host'), [])) >= 10, f"{s['id']}: fewer than 10 host lines")
for h in ('ledger_news', 'uncle_bao', 'understory_host'):
    on = have.get((h, 'news'), [])
    for m in missions:
        if (H / f'script/{m}.csv').exists(): need(f'after:{m}' in on or any({f'after:{m}:if:{s}', f'after:{m}:unless:{s}'} <= set(on) for s in OPTIONAL[m]) or (ENDINGS[m] and {f'after:{m}:if:{o}' for o in ENDINGS[m]} <= set(on)), f'{h}: news is missing for {m}, or only plays if the player did something')
for a in acc: need(f"buy:{a['id']}" in have.get(('ozzie', 'garage'), []), f"{a['name']}: Ozzie says nothing about it")
station = {s['id']: s['host'] for s in radio['stations']}
for d, layer in DIST.items():
    if layer in radio['traffic_read_by']:
        for s in SITUATIONS: need(f'{s}:{d}' in have.get((station[radio['traffic_read_by'][layer]], 'traffic'), []), f'no traffic report for {s} in {d}')
for a in ads: need('stage:1' in have.get((a, 'advert'), []), f'{a}: no first-stage advert')
if (H / 'script/M09.csv').exists():  # Act 2 is written
    for a in ads: need(have.get((a, 'advert'), []).count('stage:2') >= 2, f'{a}: fewer than two second-stage adverts')
    for h in ('old_world_auto', 'hermit'): need((h, 'ident') in have and len(have.get((h, 'host'), [])) >= 10, f'{h}: no station name, or fewer than 10 host lines')
if (H / 'script/M18.csv').exists():  # Act 4 is written
    for who, step in [(a, 'advert') for a in ads] + [(s['host'], 'host') for s in radio['stations'] if s['layer'] != 'sump']:
        for o in ENDINGS['M18']:
            on = have.get((who, step), []); need(on.count('stage:4') + on.count(f'stage:4:if:{o}') >= (1 if who == 'adstream' else 2), f'{who}: too little to say after the ending, if {o}')
    for l, t in radio['stops_playing'].items(): need(l in seen and t in AFTER_END, f'{l}: cannot stop playing at {t}')
    for layer, gone in tune['after_ending']['layers_without'].items():
        need(layer in LAYERS and set(gone) <= {'patrols', 'roadblocks', 'checks', 'gates'}, f'after the ending: unknown layer or rule for {layer}')
        for l in rows('script/radio.csv'):
            k, _, d = l['trigger'].partition(':')
            need(not (k == 'roadblock' and 'roadblocks' in gone and DIST.get(d.split(':')[0]) == layer) or radio['stops_playing'].get(l['id']) == 'stage:4', f"{l['id']}: there are no roadblocks there after the ending")
if (H / 'script/M14.csv').exists():  # Act 3 is written
    for a in ads - {'nana'}: need(have.get((a, 'advert'), []).count('stage:3') >= 2, f'{a}: fewer than two third-stage adverts')
    for h in ('perpetua', 'terrace_host'): need((h, 'ident') in have and len(have.get((h, 'host'), [])) >= 10, f'{h}: no station name, or fewer than 10 host lines')
    need('stage:3' not in have.get(('nana', 'advert'), []), 'Last Call has no adverts after mission 14')
    for s in radio['stations']: need(s['layer'] == 'sump' or QUIET in have.get((s['host'], 'host'), []), f"{s['id']}: nothing to say after the blackout")
    need({t for t in have[('nana', 'office')] if 'stage:4' not in t} <= set(have.get(('nana', 'office_after'), [])), 'Nana has nothing to say after mission 14 for something she used to talk about')
    told = [s['id'] for s in DONE['M14']['steps']]; told = [*told[told.index('confession') + 1:], 'after', 'bonus']
    for l in rows('script/M14.csv') + rows('script/common.csv'):
        need(l['speaker'] != 'nana' or l['step'] not in ['office_after', *told] or not re.search(r'\bdear\b', l['text'], re.I), f"{l['id']}: Nana does not say “dear” after her confession")
for o in offences: need(have.get(('tick', 'heat'), []).count(o) >= 2, f'Tick has fewer than two lines for {o}')
for f in RIDES:
    if f['side_jobs'] and (H / f"script/{f['first_mission']}.csv").exists():
        for v in f['voices']: need(set(have.get((v, 'fare'), [])) == FARE, f'{v}: everyday lines are missing')
for l in rows('script/common.csv') + rows('script/M02.csv'):
    if l['speaker'] == 'oriel' and l['trigger'] in ('crash', 'hard_drop', 'near_miss'): need(len(l['text'].split()) <= 8, f"{l['id']}: too long for a split-second moment")
need(all(o in offences for o in tune['dialogue']['tick_quiet_while_hiding']), 'unknown offence in tick_quiet_while_hiding')
for p in fares['ordinary_passengers']: need(p.get('opens_after', 'M01') in missions and all(s in PL and s.startswith('passenger_stop') for s in p.get('waits_at', [])), f"{p['id']}: waits nowhere")
need(all(v.get('keeps_on_board', 'J01') in J for v in tune['help']['favours'].values()), 'a favour keeps an unknown job on the board')
for r in riders: need(len(set(have.get((r, 'ordinary'), []))) == 5, f'{r}: everyday lines are missing')
need(sorted(have.get(('dell', 'record'), [])) == sorted(RECORD_ON), 'Dell needs exactly one line for each record, and another once the truth is known')
for g in GROUPS.values(): need(g['appears_after'] in missions and sum(r['group'] == g['id'] for r in book['records']) == 4, f"records: {g['id']} needs four, and a mission to appear after")
# Nothing may be shut away: after each mission but the last there is free flight, so list the layers open then
free = {}; open_now = set()
for m in sorted(DONE)[:-1]:
    d = DONE[m]; need(all(x[6:] in open_now for x in d.get('closes', []) + d.get('reopens', []) if x.startswith('layer:')) or d.get('reopens'), f'{m}: shuts a layer that is not open')
    need(bool(d.get('lid')) == ('layer:halo' in d.get('reopens', [])), f'{m}: the lid and the open layers disagree')
    open_now = (open_now | {l for l, o in tune['layers_open'].items() if o == m} | {x[6:] for x in d.get('reopens', [])}) - {x[6:] for x in d.get('closes', [])}; free[m] = set(open_now)
for m, d in DONE.items():
    if 'board_note' in d: need(any(w['id'] == d['board_note'] and len(w['text']) <= 80 for w in rows('text.csv')), f'{m}: the small text under its card is missing or too long')
need('board_note' in DONE['M18'], 'the last mission must say on its card that it is the last')
need(tune['jobs']['story_mission_waits'], 'a story mission must wait until the player takes it')
for p in load('map/places.json')['places']:
    if p.get('set') == 'records': need(sum(p['layer'] in o for m, o in free.items() if m >= GROUPS[p['group']]['appears_after']) >= 2, f"{p['id']}: needs two chances to find it before mission 18")
for i, v in tune['help']['favours'].items():
    if 'layer' in v and v['layer'] in tune['layers_open']: need(v['layer'] in free['M17'], f'{i}: that favour cannot be used before mission 18')
for g in GROUPS.values(): need('silent_after' not in g or g['appears_after'] < g['silent_after'] < g.get('known_after', ''), f"records: {g['id']} goes silent at the wrong time")
for r in book['records']: need(r['group'] in GROUPS and r['name'].strip() and r['looks'].strip() and 0 < len(r['text']) <= 160 and not re.search(r'[*_#<>]', r['looks'] + r['text']), f"record {r['id']}: unknown group, empty, too long, or has marks in it")
need(len(book['records']) == 20 and book['all_found']['place'] in PL and have.get(('dell', 'returned'), []) == ['start'] * len(book['all_found']['returns']) and set(book['all_found']['returns']) <= {r['id'] for r in book['records']}, 'records: there must be 20, and one line for each thing Dell takes back')
# Route lessons
teach = load('lessons.json')['lessons']; ls = rows('script/lessons.csv')
for t in teach:
    steps = {s['id']: s for s in t['steps']}; mine = [l for l in ls if l['id'].startswith(t['code'] + '_')]
    need(f"lesson:{t['id']}" in DONE[t['opens_after']]['unlocks'], f"lesson {t['id']}: mission {t['opens_after']} does not open it"); need(len(steps) == len(t['steps']) and t['steps'][-1]['type'] == 'dropoff', f"lesson {t['id']}: repeated steps, or no drop-off")
    for s in t['steps']:
        need(s['type'] in STEPS and {*s.get('any_of', []), *([s['place']] if 'place' in s else [])} <= PL, f"lesson {t['id']} {s['id']}: unknown step type or place")
        need(all(any(l['id'] == w and l['step'] == s['id'] for l in mine) for w in s.get('must_play', [])), f"lesson {t['id']} {s['id']}: a line that must play is missing")
    for l in mine:
        count += 1; need(l['id'] not in seen, f"line {l['id']} is used twice"); seen.add(l['id'])
        need(l['step'] in [*steps, 'any', 'fail'] and (TRIGGERS.fullmatch(ENDED.sub('', l['trigger'])) or l['trigger'] in ('compactor_shuts', 'compactor_opens')) and l['speaker'] in {t['teacher'], 'dell', 'tick'} and l['text'].strip() and l['direction'].strip() and len(l['text']) <= 160, f"{l['id']}: wrong step, trigger or speaker, or empty, or too long")
need(len(ls) == sum(l['id'][:3] in {t['code'] for t in teach} for l in ls), 'a lesson line belongs to no lesson')
need({v for v, k in have if k == 'gps'} == GPS_VOICES, 'a GPS voice is missing')
need(len({tuple(sorted(have[v, 'gps'])) for v in GPS_VOICES if (v, 'gps') in have}) == 1, 'GPS voices do not all have the same lines')
need(all(i in seen for i in radio['replay_in_garage']), 'a garage bulletin does not exist')
# The asset list for milestone 1: everything the game data names must have a row
assets = rows('assets.csv'); CABS_M1 = ('hackney', 'wasp', 'brick'); OPEN = ('middles', 'glassline', 'shade')
need(len({a['id'] for a in assets}) == len(assets), 'two assets have the same ID')
covered = {c for a in assets for c in a['covers'].split()}
for a in assets:
    need(re.fullmatch(r'[a-z]+(_[a-z0-9-]+)+', a['id']), f"asset {a['id']}: use the form type_name_part")
    need(a['kind'] in ('model', 'picture', 'effect', 'sound', 'song', 'voice') and a['need'] in ('must', 'can wait', 'decide') and a['status'] in ('to make', 'started', 'done'), f"asset {a['id']}: unknown kind, need or status")
    need(re.fullmatch(r'[23]\.(\d+|[A-E])', a['step']) and re.fullmatch(r'[1-9]\d*', a['count']), f"asset {a['id']}: bad step or count")
    need(all(a[k].strip() for k in ('name', 'group', 'used_in', 'brief', 'tool', 'licence')), f"asset {a['id']}: something is empty")
want = {f'{p}:{c}' for c in CABS_M1 for p in ('cab', 'damage', 'engine')} | {f'{p}:{l}' for l in OPEN for p in ('layer', 'ambient')}
want |= {f"accessory:{a['id']}" for a in acc} | {f"police:{u}" for u in tune['police']['units']} | {f'siren:{u}' for u in ('wrench', 'snake', 'drip')}
want |= {f"passenger:{p['id']}" for p in fares['ordinary_passengers'] if p.get('opens_after', 'M01') in ACT1} | {f'cargo:{c}' for c in jobs['cargo']} | {f'mission:{m}' for m in ACT1}
want |= {f"advertiser:{a['voice']}" for a in radio['advertisers']} | {f"station:{s['id']}" for s in radio['stations'] if s['ready']}
want |= {f'character:{v}' for v in ('nana', 'ozzie', 'dell', 'tick')}
for f in RIDES:
    if f['first_mission'] in ACT1: want |= {f"portrait:{f['id']}"} | {f'character:{v}' for v in f['voices']}
for p in load('map/places.json')['places']:
    if p['layer'] not in OPEN: continue
    k = p['kind']
    want.add(f"{k}:{p['set' if k == 'hidden' else 'hiding']}" if k in ('hidden', 'hiding') else f"kind:{k}" if k in ('camera', 'scanner_gate', 'respray_booth', 'passenger_stop') else f"place:{p['id']}")
for l in net['lines']:
    if l['id'][:3] in ('MID', 'GLA', 'SHA') and (l.get('type') or l['kind'] != 'alley'):
        want.add('route:' + (l['id'] if l.get('type') == 'through_room' else l.get('type') or {'lift': 'freight_lift'}.get(l['kind'], l['kind'])))
for m in ACT1:
    for s in load(f'missions/{m}.json')['steps']:
        for v in [s, *s.values()]:
            if isinstance(v, dict) and 'what' in v: want.add(f"spawn:{v['what']}")
shut = {s['host'] for s in radio['stations'] if not s['ready']}  # stations nobody can hear in Act 1
LATE_RECORDS = {r['id'] for r in book['records'] if GROUPS[r['group']]['appears_after'] not in ACT1}
GONE = {p['id'] for p in fares['ordinary_passengers'] if p.get('opens_after', 'M01') not in ACT1}
later = {i for i, j in J.items() if j['opens_after'] not in ACT1}; said = {}
for n in (*ACT1, 'jobs', 'common', 'lessons', 'passengers', 'radio', 'gps', 'gps_numbers'):
    for l in rows(f'script/{n}.csv'):
        if (n != 'jobs' or l['id'][:3] not in later) and l['speaker'] not in GONE and 'stage:4' not in l['trigger'] and l['trigger'] != 'memorial:since:M10' and ':if:broadcast' not in l['trigger'] and not (n == 'radio' and (l['trigger'] in LATER or l['speaker'] in shut)) and not (l['step'] == 'news' and l['trigger'][6:] not in ACT1) \
          and not (l['step'] == 'returned' or l['step'] == 'record' and (':since:' in l['trigger'] or l['trigger'] in LATE_RECORDS)) and not (n == 'lessons' and next(t['opens_after'] for t in teach if t['code'] == l['id'][:3]) not in ACT1) and l['step'] != 'office_after' and not (l['step'] == 'fare' and next(f['first_mission'] for f in RIDES if l['speaker'] in f['voices']) not in ACT1): said[l['speaker']] = said.get(l['speaker'], 0) + 1
numbers = said.pop('all_gps'); dell = load('dell.json')
for v, n in said.items():
    want.add(f'speaker:{v}'); n = n + numbers if v in GPS_VOICES else n * len(dell['voices']) if v == 'dell' else n
    need(any(f'speaker:{v}' in a['covers'].split() and int(a['count']) == n for a in assets), f'asset list: {v} should have {n} recordings')
# Story pictures: every line of a scene sits under one picture, in order
stills = load('stills.json')['sets']; SETS = {s['id']: s for s in stills}; shown = set()
need(len(SETS) == len(stills), 'stills.json: repeated set')
def pictures(m, i, lines):
    shown.add(i)
    need(i in SETS, f'{m}: stills.json has no set {i}')
    if i in SETS:
        P = SETS[i]['pictures']; need([x for p in P for x in p['lines']] == [l['id'] for l in lines], f'{i}: its lines are not the lines of the scene, in order')
        by = {l['id']: l for l in lines}
        for n, p in enumerate(P, 1):
            for x in p['lines']: need(x not in by or (p['only_if'] in by[x]['trigger'].split(':') if 'only_if' in p else 'records_' not in by[x]['trigger']), f'{i}_{n}: only_if does not match {x}')
for f in sorted((H / 'missions').glob('*.json')):
    m = json.loads(f.read_text(encoding='utf-8')); L = rows(f"script/{m['id']}.csv"); a = m.get('after_stills')
    for s in m['steps']:
        if 'stills' in s: pictures(m['id'], s['stills'], [l for l in L if l['step'] == s['id']])
    if isinstance(a, str): pictures(m['id'], a, [l for l in L if l['step'] == 'after'])
    for end, i in (a.items() if isinstance(a, dict) else ()): pictures(m['id'], i, [l for l in L if l['step'] == 'after' and l['trigger'].split(':')[1:2] == [end]])
need(shown == set(SETS), f'stills.json: no mission uses {sorted(set(SETS) - shown)}')
frames = {f"{s['id']}_{n}" for s in stills for n in range(1, len(s['pictures']) + 1)}
for s in stills:
    for n, p in enumerate(s['pictures'], 1):
        k = f"{s['id']}_{n}"; need(p['name'].strip() and p['camera'].strip() and 20 <= len(p['shows']) <= 330, f'{k}: no name or camera, or what it shows is missing or too long')
        need(p['lines'] or p.get('hold_s') or p.get('carries_on') and n > 1, f'{k}: no line, and nothing says how long it stays'); need(0 < p.get('hold_s', 1) <= 6, f'{k}: stays too long')
        need(p.get('dell') in (None, 'hidden', 'hands', 'far', 'back') and (p.get('dell') == 'back') == p.get('each_look', False), f"{k}: a picture of the back of Dell's head is made once for each look")
        need(p.get('same_view_as', k) in frames, f'{k}: no picture called {p.get("same_view_as")}')
        if s['id'][1:3] in ('01', '02', '03', '04'): want.add(f'still:{k}'); need(f'still:{k}' in covered, f'asset list: nothing covers still:{k}')
print(f"{len(stills)} sets of story pictures, {len(frames)} pictures")
# Words on the screen, and what the game teaches
words, controls, guide = rows('text.csv'), {c['id']: c for c in rows('controls.csv')}, load('prompts.json')['prompts']
W = {w['id']: w for w in words}; G = {p['id']: p for p in guide}
need(len(W) == len(words) and len(G) == len(guide), 'text.csv or prompts.json: repeated ID')
for side in ('gamepad', 'keyboard'):
    need(len({(c[side + '_how'] if c[side + '_how'] in ('Tap', 'Hold', 'Move') and side == 'gamepad' else '', c[side]) for c in controls.values()}) == len(controls), f'controls.csv: two actions share a {side} button')
def dig(path):
    v = tune
    for k in path.split('.'): v = v.get(k) if isinstance(v, dict) else None
    return v
LONGEST = {'goal': 64, 'label': 44, 'button': 28, 'text': 150, 'tick': 100}
FILL = {'name', 'faction', 'place', 'mission', 'title', 'cost', 'count', 'done', 'total', 'seconds', 'minutes', 'hours', 'number', 'rank', 'floor', 'speed', 'records_found', 'records_total', 'time', 'metres', 'what', 'km', 'pay', 'old', 'new', 'state', 'group'}
for i, t, most, ok in [(w['id'], w['text'], LONGEST.get(w['kind'], 0), FILL) for w in words] + [(f"prompt {p['id']}", p['text'], 115, FILL | set(controls)) for p in guide]:
    need(0 < len(t) <= most and t == t.strip() and not re.search(r'[*_#<>]', re.sub(r'\{.*?\}', '', t)), f'{i}: empty, too long or an odd character')
    for h in re.findall(r'\{(.*?)\}', t):
        need(dig(h[1:]) is not None if h[0] == '=' else h.startswith('step:') or h in ok, f'{i}: nothing fills {{{h}}}')
taught = set()
for f in sorted((H / 'missions').glob('*.json')):
    m = json.loads(f.read_text(encoding='utf-8')); own = {s['id'] for s in [*m['steps'], *m.get('afterwards', []), m.get('after_ride', {'id': ''})]}
    for s in m['steps']:
        for p in s.get('teaches', []):
            taught.add(p); need(p in G and 'when' not in G[p], f"{m['id']} {s['id']}: teaches {p}, which prompts.json lacks or shows at any time")
            for h in re.findall(r'\{step:(\w+)\}', G.get(p, {'text': ''})['text']): need(h in s, f"{m['id']} {s['id']}: the prompt needs {h}")
        if s['type'] not in ('scene', 'event') or 'said' in s: need(f"goal.{m['id']}.{s['id']}" in W, f"text.csv: no goal for {m['id']} {s['id']}")
    for x in [*m.get('afterwards', []), *([m['after_ride']] if 'after_ride' in m else [])]: need(f"goal.{m['id']}.{x['id']}" in W, f"text.csv: no goal for {m['id']} {x['id']}")
    need(m['id'] == 'M01' or f"card.{m['id']}" in W, f"text.csv: no card for {m['id']}"); need('bonus' not in m or f"bonus.{m['id']}" in W, f"text.csv: no bonus line for {m['id']}")
    for w in words:
        p = w['id'].split('.')
        if p[0] == 'goal' and p[1] == m['id']: need(p[2] in own, f"{w['id']}: no such step")
        if p[0] == 'failed' and p[-1] == m['id']: need(p[1] in m['fail_if'], f"{w['id']}: that cannot happen in this mission")
        if m['id'] in p: need(w['milestone'] == ('1' if m['id'] in ACT1 else '3'), f"{w['id']}: wrong milestone")
    for s in m['steps']:
        for j in s.get('jobs', []): need(f'ally.job.{j}' in W, f'text.csv: no ally.job.{j}')
need(taught == {p['id'] for p in guide if 'when' not in p}, f"prompts.json: never taught: {sorted({p['id'] for p in guide if 'when' not in p} - taught)}")
HIDDEN = {'nobody': 'Nobody', 'pell': 'Pell', 'hask': 'Hask', 'marguerite': 'Marguerite'}; SHOWN = {**fares['name_hidden_until'], 'marguerite': 'M08'}
for w in words:
    if re.fullmatch(r'(goal|card|bonus)\.M\d\d.*', w['id']):
        for who, n in HIDDEN.items(): need(w['id'].split('.')[1] >= SHOWN[who] or not re.search(rf'\b{n}\b', w['text']), f"{w['id']}: gives away {n} before {SHOWN[who]}")
need(not re.search('Pell|council', W['card.M12']['text']) and not re.search('Hask', W['card.M15']['text']) and not re.search('Varga|Inspector|police', W['card.M16']['text']), 'text.csv: a card gives away its passenger')
names = {f['id']: f['name'] for f in fares['fares']}
for who in fares['kept_back_on_first_ride']:
    first = W.get(f'name.{who}.first', {}).get('text', ''); need(who in names and first and not set(re.findall(r'\w{4,}', names[who].lower())) & set(re.findall(r'\w{4,}', first.lower())), f'text.csv: no first name for {who}, or it gives them away')
need('dust' in G['dead_zones']['text'], 'prompts.json: Dr. Sorrel and Tolliver both talk about the dust, so the dead zone prompt must too')
for t in teach:
        for s in t['steps']: need(s['type'] == 'event' or f"goal.{t['code']}.{s['id']}" in W, f"text.csv: no goal for {t['code']} {s['id']}")
JT = load('jobs.json')
reasons = {r.split(':')[0] for x in [*[json.loads(f.read_text(encoding='utf-8')) for f in (H / 'missions').glob('*.json')], *JT['types'].values()] for r in x['fail_if']}
for want_id in [f'{a}{r}{b}' for r in reasons for a, b in (('failed.', ''), ('failed.', '.tick'))] + [f'type.{t}' for t in JT['types']] + [f'cargo.{c}' for c in JT['cargo']] + [f"goal.job.{s['id']}" for t in JT['types'].values() for s in t['steps']] \
        + [f"difficulty.{d}{x}" for d in tune['difficulty'] for x in ('', '.about')] + [f"cab.{c['id']}.special" for c in cabs] + [f"{k}.{f['id']}" for f in fares['fares'] for k in ('quirk', 'assist') if f.get(k)] + [f"{k}.{f['id']}" for f in fares['help'] for k in ('quirk', 'favour')]:
    need(want_id in W, f'text.csv: no {want_id}')
for a in acc:
    c = next(r for r in table('gameplay/cabs-and-garage.md', a['name']) if len(r) > 3 or a['unlock'][:4] != 'rank'); c = c[3:5] if a['unlock'].startswith('rank') else c[1:3]
    need([W.get(f"accessory.{a['id']}.{k}", {}).get('text') for k in ('good', 'catch')] == c, f"text.csv: {a['name']} is described differently in the garage doc")
for l in (DOC / 'gameplay/gameplay-systems.md').read_text(encoding='utf-8').split('\n| Action |')[1].split('\n\n')[0].split('\n')[2:]:
    need(any(c['name'].split(',')[0].split()[0].lower()[:8] in l.lower() for c in controls.values()), f'controls.csv: nothing for {l[2:40]}')
print(f'{len(words)} pieces of screen text, {len(guide)} prompts')
# Dell's looks, and the prompts for songs
piece = {a['id']: int(a['count']) for a in assets}
need(piece.get('person_dell_looks') == piece.get('still_s01_2') == len(dell['looks']), "asset list: Dell's looks and the picture that shows them must match dell.json")
music = load('music.json'); tracks = {t['id']: t for t in music['tracks']}
need(len(tracks) == len(music['tracks']) and set(music['test']) <= set(tracks), 'music: repeated track, or an unknown one in the test')
for t in tracks.values():
    need(re.fullmatch(r'mus(_[a-z0-9]+)+', t['id']) and (t.get('later') or t['asset'] in piece), f"{t['id']}: bad ID or asset")
    need(10 <= t['seconds'] <= 600 and 30 <= t['bpm'] <= 300 and re.fullmatch(r'[A-G]( flat| sharp)? (major|minor)', t['key']), f"{t['id']}: length, speed or key is out of range")
    need(t['style'].strip() and (not t['lyrics'] or t['lyrics'].startswith('[')), f"{t['id']}: no style, or lyrics without a section tag")
for a in assets:
    if a['kind'] == 'song' and a['id'] != 'song_test': need(sum(t['asset'] == a['id'] and not t.get('later') for t in tracks.values()) == int(a['count']), f"asset list: {a['id']} should match the prompts in music.json")
need(any(l['text'].split(',')[:3] == re.split(r',|\n', tracks['mus_lull_solo']['lyrics'].split('\n', 1)[1])[:3] for l in rows('script/M04.csv') if l['id'] == 'M04_BIG_LULL_003'), "Big Lull's song does not match the script")
for s in radio['stations']: need(set(s['songs']) <= set(tracks) and len(s['songs']) >= 6, f"{s['id']}: unknown song, or fewer than 6")
for x in radio['song_times']: need(x['song'] in tracks and set(x.get('stages', [])) <= {a['stage'] for a in radio['advert_stages']} and all((H / f'missions/{i}.json').exists() for i in x.get('not_during', [])) and ('stages' in x or 'not_during' in x), f"{x['song']}: held back for a stage or mission that does not exist")
for b in radio['beside_songs']: need(any(l['id'] == b['line'] and any(s['host'] == l['speaker'] and (b.get('before') or b.get('after')) in s['songs'] for s in radio['stations']) for l in rows('script/radio.csv')), f"{b['line']}: no such line, or its station does not play that song")
for w in sorted(want - covered): bad.append(f'asset list: nothing covers {w}')
print(f'{len(assets)} rows in the asset list, {len(tracks)} music prompts')
print(f"{len(J)} side jobs")
print(f"{len(list((H / 'missions').glob('*.json')))} missions, {count} lines of script" + (f". Still to script: {', '.join(unwritten)}" if unwritten else ''))
print(f'{len(cabs)} cabs, {len(acc)} accessories, {len(fares["fares"])} fares, {len(fares["ordinary_passengers"])} ordinary passengers, {len(ach)} achievements')
if bad: print('\nPROBLEMS\n' + '\n'.join('- ' + b for b in bad)); sys.exit(1)
print('All checks passed.')
