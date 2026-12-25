"""Makes the review page for screen text and prompts from content/. Run: python3 review-site/words/build.py
The page is the mission sheets page with other words."""
import csv, json, pathlib, re
H = pathlib.Path(__file__).parent; C = H.parents[1] / 'content'
rows = lambda n: list(csv.DictReader((C / n).open(newline='', encoding='utf-8')))
tune, keys = json.loads((C / 'tuning.json').read_text(encoding='utf-8')), {c['id']: c for c in rows('controls.csv')}
NAMES = {'idea': 'New rule', 'prompt': 'Prompt', 'goal': 'Goal', 'text': 'Sentence', 'tick': 'Tick', 'button': 'Buttons and labels'}
STEP = {}; M = {}
for f in sorted((C / 'missions').glob('*.json')):
    m = json.loads(f.read_text(encoding='utf-8')); M[m['id']] = m
    for s in m['steps']:
        for p in s.get('teaches', []): STEP.setdefault(p, (m, s))
EXAMPLE = {'name': 'Benny Two-Coats', 'place': 'Tangle Market', 'cost': '500', 'count': '2', 'done': '3', 'total': '10', 'seconds': '3', 'minutes': '4', 'hours': '6', 'number': '1', 'rank': '4', 'floor': '480', 'speed': '180', 'mission': 'Heavy Load', 'faction': 'Velvet Table', 'title': 'The Way Down', 'records_found': '9', 'records_total': '20'}
def fill(t, side, s={}):
    def one(m):
        k = m[1]
        if k[0] == '=':
            v = tune
            for x in k[1:].split('.'): v = v[x]
            return str(v)
        if k.startswith('step:'): return str(s[k[5:]])
        if k in keys: c = keys[k]; return f"{c[side + '_how']} **{c[side]}**"
        return EXAMPLE[k]
    return re.sub(r'\{(.*?)\}', one, t.replace('use your {name}', 'use your Smoke pot'))
ANY = {'first_flight': 'the first flight', 'first_collision_warning': 'the first crash warning', 'first_narrow_gap': 'the first gap too narrow to fit flat', 'second_chase': 'the second chase', 'first_boxed_in': 'the first time you are boxed in', 'first_low_mood': 'the first time a passenger is fed up', 'first_made': 'the first time police know who is aboard', 'first_steam_vent': 'the first steam vent', 'first_health_below_50': 'the first time the cab is half wrecked', 'first_burned': 'the first time police know the cab', 'first_dark_above_shade': 'the first dark flight above the Shade', 'first_mission_done': 'the end of mission 1', 'first_offer': 'the first job offer', 'first_offer_missed_or_120_s_free': 'the first offer you miss, or two minutes of free flight', 'first_ordinary_passenger': 'the first person waiting for a cab', 'free_flight_60_s': 'a minute of free flight', 'first_hidden_thing_near': 'the first hidden thing nearby', 'first_cat_near': 'the first cat nearby', 'first_active_accessory': 'the first accessory with a button'}
SHOP = {a['id']: a['name'] for a in rows('accessories.csv')}
def item(i, name, kind, brief='', facts='', table=[], why=''): return dict(id=re.sub(r'[^a-z0-9-]+', '-', i.lower()), name=name.replace('**', ''), kind=kind, brief=brief, why=why, facts=facts, table=table)
parts = [dict(title='New rules', blurb='Things I had to decide to write the words. Mark each one good, or say what you would rather have.', items=[item('new-' + str(n), t, 'idea', b) for n, (t, b) in enumerate([
    ('A prompt goes once you have done the thing', 'It waits until nobody is speaking, stays for up to 12 seconds, and comes back once, a minute later. Then it never bothers you again.'),
    ('People say why, prompts say how', 'Nana, Ozzie and Tick keep doing the explaining. The prompt only names the button, so the two never repeat each other.'),
    ('You can read them all again', 'Under “How to fly” on the pause screen. They can be switched off in the settings.'),
    ('A goal line', 'One line says what to do now. It shows for 5 seconds when it changes, and stays on the map and pause screens.'),
    ('Jobs open from the map button', 'Nothing said how to open the job board while flying. It is now the second tab of the city map.'),
    ('Six skills had no lesson', 'Accelerating, stopping beside a passenger, boost, hard drop, drifting and entering a chute. Each now has a prompt in missions 1 to 3.'),
    ("Marguerite's name was a spoiler", 'Her flat was labelled on the map from mission 2, but nobody names her until mission 8. Until then it is “A flat in Noodle Heights”.'),
    ('A flashing light warning', 'Shown once before the title, with a setting for softer flashing.'),
    ('Tick explains failures in writing', 'The meter shows one line on the failure screen. It is not spoken, so there is nothing extra to record.')], 1)])]
prompts = json.loads((C / 'prompts.json').read_text(encoding='utf-8'))['prompts']; groups = {}
for p in prompts:
    m, s = STEP.get(p['id'], (None, {})); g = 'Any time' if not m else f"Mission {int(m['id'][1:])} prompts" if m['id'] < 'M05' else 'Later prompts'
    when = 'At ' + ANY[p['when']] if not m else f"Mission {int(m['id'][1:])}, {m['title']}"
    if p.get('only_if'): when += ', only if they tell you to stop'
    a, b = fill(p['text'], 'gamepad', s), fill(p['text'], 'keyboard', s)
    done = p['done'] if p['done'][:4] in ('Heat', 'Mood') else p['done'][0].lower() + p['done'][1:]
    groups.setdefault(g, []).append(item('prompt-' + p['id'], a, 'prompt', (f'On a keyboard: {b}\n' if a != b else '') + f'Goes when: {done}', when))
BLURB = {'Any time': 'These can come up whenever they are first needed.', 'Later prompts': 'For missions 5 to 13. Written now so that they are not forgotten.'}
order = [f'Mission {n} prompts' for n in range(1, 5)] + ['Any time', 'Later prompts']; assert set(order) == set(groups)
parts += [dict(title=g, blurb=BLURB.get(g, 'In the order they appear, as on a gamepad. The game shows pictures of the buttons.'), items=groups[g]) for g in order]
screens = {}
for w in (w for w in rows('text.csv') if w['milestone'] == '1'): screens.setdefault(w['screen'], []).append(w)
for scr, ws in screens.items():
    long, small = [w for w in ws if w['kind'] in ('goal', 'text', 'tick')], [w for w in ws if w['kind'] in ('label', 'button')]
    def fact(w):
        m = re.match(r'(?:goal|card)\.(M\d\d)', w['id']); L = {'goal.job': 'Side jobs', 'goal.L01': "Astrid's lesson"}
        a = w['id'].split('.'); return f"Mission {int(m[1][1:])}, {M[m[1]]['title']}" if m else L.get('.'.join(a[:2]), '') or {'accessory': SHOP.get(a[1], '') + ': ' + a[-1], 'cab': a[1].replace('_', ' ').capitalize()}.get(a[0], '')
    items = [item(w['id'], fill(w['text'], 'gamepad'), w['kind'], w['note'], fact(w)) for w in long]
    for n in range(0, len(small), 12): items.append(item(f'{scr}-labels-{n // 12 + 1}', f'{scr}: short words' + (f', part {n // 12 + 1}' if len(small) > 12 else ''), 'button', table=[['Words', 'Kind']] + [[fill(w['text'], 'gamepad') + (f" ({w['note']})" if w['note'] else ''), w['kind'].capitalize()] for w in small[n:n + 12]]))
    if scr in ('Accessories',):  # good and catch together
        items = [item('accessory-' + a, SHOP[a], 'text', table=[['Good', 'Catch'], [next(w['text'] for w in ws if w['id'] == f'accessory.{a}.{k}') for k in ('good', 'catch')]]) for a in dict.fromkeys(w['id'].split('.')[1] for w in ws)]
    parts.append(dict(title=scr, blurb='Names and numbers here are examples.' if any('{' in w['text'] for w in ws) else '', items=items))
ids = [i['id'] for p in parts for i in p['items']]; assert len(ids) == len(set(ids)), [i for i in ids if ids.count(i) > 1]
for p in parts:
    for i in p['items']: i['after'] = ''
(H / 'items.json').write_text('[\n' + ',\n'.join(json.dumps(p, ensure_ascii=False) for p in parts) + '\n]\n', encoding='utf-8')
page = (H.parent / 'missions/index.html').read_text(encoding='utf-8')
def swap(a, b):
    global page
    assert a in page, a; page = page.replace(a, b)
swap('<title>Act 2 mission sheets</title>', '<title>Screen text and prompts</title>'); swap('<h1>Act 2 mission sheets</h1>', '<h1>Screen text and prompts</h1>')
page = re.sub(r'(claude:search" content=")[^"]*', r'\1Review page for the words on the screens of the game Cab Chase 2165: the prompts that teach you to fly, mission goals, menus, warnings and settings for Act 1. Filter, search, mark each one good or to change, add notes, and copy the notes as text. Yellow and plum, text led.', page)
page = re.sub(r'<p>Missions 5 to 9.*?</p>', '<p>Every word Act 1 shows you. Start with “New rules”, then missions 1 to 4. Skim the rest.</p>', page)
page = re.sub(r'const KIND=\{.*?\};', lambda m: 'const KIND=' + json.dumps(NAMES) + ';', page)
page = re.sub(r'(<select id="kind"><option value="">Everything</option>).*?</select>', lambda m: m[1] + ''.join(f'<option value="{k}">{v}</option>' for k, v in NAMES.items()) + '</select>', page)
swap('cab-act2-1', 'cab-words-1'); swap('# Act 2 mission sheets notes', '# Screen text and prompt notes'); swap('aria-label="Missions"', 'aria-label="Parts"')
swap("s.id=s.title.toLowerCase().replace(/[^a-z]+/g,'-')", "s.id=s.title.toLowerCase().replace(/[^a-z0-9]+/g,'-')")
swap('<span class="tag">${KIND[l.kind]}</span></div>', '<span class="tag">${KIND[l.kind]}</span> ${esc(l.facts)}</div>'); swap('[l.name,l.brief,', '[l.name,l.brief,l.facts,')
(H / 'index.html').write_text(page, encoding='utf-8'); print(len(ids), 'things,', len(parts), 'parts'); [print(' ', p['title'], len(p['items'])) for p in parts]
