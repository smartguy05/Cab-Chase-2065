"""Makes the review page for the story pictures of Acts 3 and 4 from content/stills.json. Run: python3 review-site/stills/build.py
The page is the mission sheets page with other words."""
import csv, json, pathlib, re
H = pathlib.Path(__file__).parent; C = H.parents[1] / 'content'
NAMES = {'idea': 'Choice', 'spoken': 'Has a line', 'silent': 'No line'}
WHO = {'dr_sorrel': 'Dr. Sorrel', 'refuge_lady': 'Old lady', 'pell_child': "Pell's child", 'understory_host': 'Radio Understory', 'tramline_host': 'Tramline host'}
DELL = {'hands': 'Dell: hands or sleeve only', 'far': 'Dell: far off, hat and collar'}
L = {r['id']: r for f in (C / 'script').glob('M*.csv') for r in csv.DictReader(f.open(newline='', encoding='utf-8'))}
sets = json.loads((C / 'stills.json').read_text(encoding='utf-8'))['sets']; name_of = {f"{s['id']}_{n}": p['name'] for s in sets for n, p in enumerate(s['pictures'], 1)}
CHOICES = [
    ("The player's cab is never shown whole", 'Players own different cabs by then, so a picture of the Hackney could be wrong. You see an open door or a dashboard.'),
    ("Dell is only hands, or far off", 'Nobody has to make a picture four times for the four looks.'),
    ('No clock at fourteen minutes past', 'When Ada reads out the time, the picture shows her finger on the plan and everybody leaning in. The words are enough.'),
    ('Nobody explains Varga counting', 'She has her back to us, with no smile and no look round. The next picture only shows that Dell has gone.'),
    ('The same table twice', 'The quiet ending uses the same view as mission 17, with the paper swept into a pile. Nobody mentions it.'),
    ('The same tomato plant in both endings', 'In real sunlight in one, and under its lamp in the other. Same view, so it is one model and two lights.'),
    ('New words on the plaque', 'It says “There was a fault.” Those are the only new words in the pictures.')]
def item(i, name, kind, brief='', facts='', table=[], why='', after=''): return dict(id=i.lower().replace('_', '-'), name=name, kind=kind, brief=brief, why=why, after=after, facts=facts, table=table)
parts = [dict(title='Choices', blurb='Things I decided while writing these. Mark each one good, or say what you would rather have.', items=[item(f'choice-{n}', t, 'idea', b) for n, (t, b) in enumerate(CHOICES, 1)])]
for s in sets:
    if s['id'] < 'S14': continue
    end = {'S18_names': ' (broadcast)', 'S18_tram': ' (quiet deal)'}.get(s['id'], ''); items = []
    for n, p in enumerate(s['pictures'], 1):
        facts = ' · '.join(x for x in (f"Picture {n} of {len(s['pictures'])}", DELL.get(p.get('dell'), ''), 'Only with all 20 records' if p.get('only_if') else '') if x)
        extra = [f"**Camera:** {p['camera']}." + (f" Stays {p['hold_s']} seconds" + (' after the line.' if p['lines'] else '.') if p.get('hold_s') else '')]
        if p.get('words'): extra.append('**Words you can read:** ' + ' '.join(p['words']))
        if p.get('same_view_as'): extra.append(f"**Same view as:** “{name_of[p['same_view_as']]}”")
        if p.get('note'): extra.append('**Careful:** ' + p['note'])
        items.append(item(f"{s['id']}-{n}", p['name'], 'spoken' if p['lines'] else 'silent', p['shows'], facts, [['', '']] + [[f"**{WHO.get(L[x]['speaker'], L[x]['speaker'].capitalize())}**", L[x]['text']] for x in p['lines']] if p['lines'] else [], after='\n'.join(extra)))
    parts.append(dict(title=f"Mission {int(s['id'][1:3])}: {s['title']}{end}", blurb=s['place'] + '.', items=items))
ids = [i['id'] for p in parts for i in p['items']]; assert len(ids) == len(set(ids))
(H / 'items.json').write_text('[\n' + ',\n'.join(json.dumps(p, ensure_ascii=False) for p in parts) + '\n]\n', encoding='utf-8')
page = (H.parent / 'missions/index.html').read_text(encoding='utf-8')
def swap(a, b):
    global page
    assert a in page, a; page = page.replace(a, b)
swap('<title>Act 2 mission sheets</title>', '<title>Story pictures, Acts 3 and 4</title>'); swap('<h1>Act 2 mission sheets</h1>', '<h1>Story pictures</h1>')
page = re.sub(r'(claude:search" content=")[^"]*', r'\1Review page for the still story pictures in Acts 3 and 4 of the game Cab Chase 2165: what each picture shows, how the camera moves, and the lines spoken over it. Filter, search, mark each one good or to change, add notes, and copy the notes as text. Yellow and plum, text led.', page)
page = re.sub(r'<p>Missions 5 to 9.*?</p>', '<p>What every picture in Acts 3 and 4 shows, with the lines that play over it. Start with “Choices”, then go in order.</p>', page)
page = re.sub(r'const KIND=\{.*?\};', lambda m: 'const KIND=' + json.dumps(NAMES) + ';', page)
page = re.sub(r'(<select id="kind"><option value="">Everything</option>).*?</select>', lambda m: m[1] + ''.join(f'<option value="{k}">{v}</option>' for k, v in NAMES.items()) + '</select>', page)
swap('cab-act2-1', 'cab-stills-1'); swap('# Act 2 mission sheets notes', '# Story picture notes'); swap('aria-label="Missions"', 'aria-label="Sets"')
swap("s.id=s.title.toLowerCase().replace(/[^a-z]+/g,'-')", "s.id=s.title.toLowerCase().replace(/[^a-z0-9]+/g,'-')")
swap('<span class="tag">${KIND[l.kind]}</span></div>', '<span class="tag">${KIND[l.kind]}</span> ${esc(l.facts)}</div>'); swap('[l.name,l.brief,', '[l.name,l.brief,l.facts,')
(H / 'index.html').write_text(page, encoding='utf-8'); print(len(ids), 'things:', ', '.join(f"{p['title']} {len(p['items'])}" for p in parts))
