"""Makes the review page for the screen text of missions 5 to 18 from content/. Run: python3 review-site/words-later/build.py
The page is the mission sheets page with other words. Act 1's words have their own page in review-site/words."""
import csv, json, pathlib, re
H = pathlib.Path(__file__).parent; C = H.parents[1] / 'content'
rows = lambda n: list(csv.DictReader((C / n).open(newline='', encoding='utf-8'))); load = lambda n: json.loads((C / n).read_text(encoding='utf-8'))
W = [w for w in rows('text.csv') if w['milestone'] == '3']; ALL = {w['id']: w for w in rows('text.csv')}; used = set()
NAMES = {'idea': 'Choice', 'card': 'Job card', 'goals': 'Goals', 'tick': 'Tick', 'who': 'Passenger', 'button': 'Labels and buttons'}
EXAMPLE = {'name': 'Benny', 'place': 'the Drop', 'count': '3', 'done': '1', 'total': '3', 'seconds': '2', 'number': '2', 'records_found': '18', 'records_total': '20', 'time': '3:02'}
def say(i): used.add(i); return re.sub(r'\{(\w+)\}', lambda m: EXAMPLE[m[1]], ALL[i]['text'])
def item(i, name, kind, brief='', facts='', table=[], after=''): return dict(id=re.sub(r'[^a-z0-9-]+', '-', i.lower()), name=name, kind=kind, brief=brief, why='', after=after, facts=facts, table=table)
CHOICES = [
    ('Goals say where, never why', 'They never give away a name or a surprise. Mission 6 calls Pell nothing at all, and mission 12 says “the man in the hood” until he gets in.'),
    ('The rehearsal hall gives no hint about the singing', 'In mission 13 the goal only says “Get to the rehearsal hall”. The player notices the singing alone.'),
    ('The last choice does not lean', '“Go to the council hall, or to the terrace.” Nothing says what each one means.'),
    ('A bonus is a surprise the first time', 'The results screen names it, even if you missed it: “Missed: Not a leaf lost”. From then on the job card shows it, so it is a reason to fly again.'),
    ('Tick is plainer on three nights', 'In missions 13, 14 and 18 the failure screen has its own quiet lines. Everywhere else Tick keeps its jokes.'),
    ('Failing the race is still a joke', '“We came second. There were two of us.”'),
    ('Nana and Varga have no quirk on their cards', 'They each ride once, and the missions already say what is different about them.'),
    ('Four passengers are kept back', 'Nobody, Pell, Hask and Varga. Until you have finished their mission, the card has no name, and says “Nana couldn’t say.”')]
parts = [dict(title='Choices', blurb='Things I decided while writing these. Mark each one good, or say what you would rather have.', items=[item(f'choice-{n}', t, 'idea', b) for n, (t, b) in enumerate(CHOICES, 1)])]
for n in range(5, 19):
    m = load(f'missions/M{n:02}.json'); i = m['id']; items = [item(f'{i}-card', 'On the job card', 'card', say(f'card.{i}'), after='**In small text underneath:** ' + say('card.M18.small') if n == 18 else '')]
    g = [w for w in W if w['id'].startswith(f'goal.{i}.')]; ids = [s['id'] for s in m['steps']]; g.sort(key=lambda w: ids.index(w['id'].split('.')[2]) if w['id'].split('.')[2] in ids else 99)
    items.append(item(f'{i}-goals', 'Goals, in order', 'goals', table=[['', 'Goal']] + [[str(k), say(w['id'])] for k, w in enumerate(g, 1)]))
    t = [w for w in W if re.fullmatch(rf'failed\.\w+\.tick\.{i}', w['id'])]
    if t: items.append(item(f'{i}-tick', 'If it goes wrong, Tick writes', 'tick', table=[['When', 'Tick']] + [[ALL[f"failed.{w['id'].split('.')[1]}"]['text'], say(w['id'])] for w in t]))
    if 'bonus' in m: items.append(item(f'{i}-bonus', 'The bonus, named afterwards', 'button', say(f'bonus.{i}')))
    parts.append(dict(title=f"Mission {n}: {m['title']}", blurb='', items=items))
F = load('fares.json'); who = []
for f in F['fares']:
    k = f['id']
    if k in F['kept_back_on_first_ride']: who.append(item(f'first-{k}', f"{f['name']}, the first time", 'who', table=[['On the card', 'Words'], ['Name', say(f'name.{k}.first')]] + ([['Watch out for', say('job.unknown')], ['Can help by', say('job.unknown')]] if f.get('quirk') else [])))
    if f"quirk.{f['id']}" in ALL and ALL[f"quirk.{f['id']}"]['milestone'] == '3':
        who.append(item(f"who-{f['id']}", f['name'], 'who', table=[['On the card', 'Words'], ['Watch out for', say(f"quirk.{f['id']}")], ['Can help by', say(f"assist.{f['id']}" if f.get('assist') else 'job.no_assist')]]))
parts.append(dict(title='Passengers', blurb='What each job card says about who is getting in.', items=who))
parts.append(dict(title='Favours', blurb='The people who hear everything, what they are like to carry, and the favour you get for it.', items=[item(f"help-{f['id']}", f['name'], 'who', table=[['On the card', 'Words'], ['Watch out for', say(f"quirk.{f['id']}")], ['Favour', say(f"favour.{f['id']}")]]) for f in F['help'] if f['id'] != 'posy']))
parts.append(dict(title='Lessons', blurb='The other five. Each takes about three minutes.', items=[item(t['code'], f"{t['title']}, with {next((f['name'] for f in F['fares'] if f['id'] == t['teacher']), t['teacher'].capitalize())}", 'goals', table=[['', 'Goal']] + [[str(k), say(f"goal.{t['code']}.{s['id']}")] for k, s in enumerate([s for s in t['steps'] if s['type'] != 'event'], 1)]) for t in load('lessons.json')['lessons'] if t['code'] != 'L01']))
def small(i, name, ids, brief=''): return item(i, name, 'button', brief, table=[['Words', 'When']] + [[say(x), ALL[x]['note'] or ''] for x in ids])
rest = lambda p: [w['id'] for w in W if w['id'].startswith(p) and w['id'] not in used]
parts.append(dict(title='Everything else', blurb='Names and numbers here are examples.', items=[
    item('tick-new', 'Two new ways to fail', 'tick', table=[['Label', 'Tick writes']] + [[say(f'failed.{r}'), say(f'failed.{r}.tick')] for r in ('race_lost', 'exploded')]),
    small('race', 'During the race', [f'flight.{x}' for x in ('lap', 'ahead', 'behind', 'race_won')]), small('meters', 'New meters and messages', rest('flight.')),
    small('allies', 'Choosing three people in mission 17', rest('ally.')), small('other', 'Shut, moved or finished', [*rest('map.'), *rest('garage.'), *rest('results.'), *rest('ending.')])]))
left = [w['id'] for w in W if w['id'] not in used]; assert not left, left
ids = [i['id'] for p in parts for i in p['items']]; assert len(ids) == len(set(ids))
(H / 'items.json').write_text('[\n' + ',\n'.join(json.dumps(p, ensure_ascii=False) for p in parts) + '\n]\n', encoding='utf-8')
page = (H.parent / 'missions/index.html').read_text(encoding='utf-8')
def swap(a, b):
    global page
    assert a in page, a; page = page.replace(a, b)
swap('<title>Act 2 mission sheets</title>', '<title>Screen text, missions 5 to 18</title>'); swap('<h1>Act 2 mission sheets</h1>', '<h1>Screen text, missions 5 to 18</h1>')
page = re.sub(r'(claude:search" content=")[^"]*', r'\1Review page for the words on the screens of missions 5 to 18 of the game Cab Chase 2165: job cards, goals, failure lines, passengers, favours and lessons. Filter, search, mark each one good or to change, add notes, and copy the notes as text. Yellow and plum, text led.', page)
page = re.sub(r'<p>Missions 5 to 9.*?</p>', '<p>What the screen says in the rest of the story. Start with “Choices”, then one mission at a time. Each mission is three or four things.</p>', page)
page = re.sub(r'const KIND=\{.*?\};', lambda m: 'const KIND=' + json.dumps(NAMES) + ';', page)
page = re.sub(r'(<select id="kind"><option value="">Everything</option>).*?</select>', lambda m: m[1] + ''.join(f'<option value="{k}">{v}</option>' for k, v in NAMES.items()) + '</select>', page)
swap('cab-act2-1', 'cab-words-later-1'); swap('# Act 2 mission sheets notes', '# Screen text notes, missions 5 to 18'); swap('aria-label="Missions"', 'aria-label="Parts"')
swap("s.id=s.title.toLowerCase().replace(/[^a-z]+/g,'-')", "s.id=s.title.toLowerCase().replace(/[^a-z0-9]+/g,'-')")
swap('<span class="tag">${KIND[l.kind]}</span></div>', '<span class="tag">${KIND[l.kind]}</span> ${esc(l.facts)}</div>'); swap('[l.name,l.brief,', '[l.name,l.brief,l.facts,')
(H / 'index.html').write_text(page, encoding='utf-8'); print(len(W), 'words,', len(ids), 'things,', len(parts), 'parts')
