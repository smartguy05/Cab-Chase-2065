"""Makes the review page for the Sump and Halo district sheets from docs/world/. Run: python3 review-site/districts/build.py
Run content/map/check_map.py first, because it draws the plans. The page is the mission sheets page with other words."""
import json, pathlib, re, sys
H = pathlib.Path(__file__).parent; ROOT = H.parents[1]; sys.path.insert(0, str(H.parent / 'missions'))
src = (H.parent / 'missions/build.py').read_text(encoding='utf-8').split('FIRST =')[0]; exec(src.replace('H = pathlib.Path(__file__).parent; DOCS = H.parents[1]', 'DOCS = ROOT'))  # its small helpers
KIND = {'Landmark': 'landmark', '#': 'route', 'Hiding place': 'hiding', 'Hidden thing': 'hidden', 'Garden': 'garden', 'Way': 'choice'}
NAMES = {'landmark': 'Landmark', 'route': 'Route', 'hiding': 'Hiding place', 'hidden': 'Hidden things', 'garden': 'Private garden', 'choice': 'Choice', 'rule': 'Rule', 'place': 'Stops and services', 'note': 'Note', 'idea': 'Changed'}
plans = re.findall(r'<svg x="\d+" y="\d+" width="430" height="430" (viewBox="[^"]*")>(.*?)</svg>', (ROOT / 'docs/world/district-plans.svg').read_text(encoding='utf-8'), re.S)
parts = []
for layer in ('sump', 'halo'):
    L = layer.capitalize(); text = (ROOT / f'docs/world/districts/{layer}.md').read_text(encoding='utf-8')
    for sec in re.split(r'^## ', text, flags=re.M)[1:]:
        title, body = sec.split('\n', 1); items = []; blurb = ''; key = f'{layer}-{slug(title)}'[:24].strip('-')
        def put(kind, t, b='', facts=''): items.append(dict(id=f'{key}-{slug(t)}', name=name(t), kind=kind, brief=b, why='', facts=facts, table=[]))
        for kind, b in blocks(body):
            if kind == 'table':
                head, *rows = b
                for r in rows:
                    k = KIND[head[0]]
                    if k == 'route': put(k, r[1], r[4], f'Number {r[0]} on the plan · {r[2]} · {r[3]} at the narrowest')
                    elif k == 'landmark': put(k, r[0], r[-1], f'Floor {r[1]}' + (f' · Glow: {r[2]}' if len(r) > 3 else ''))
                    elif k == 'hidden': put(k, r[0], r[1])
                    else: put(k, r[0], r[-1], r[1])
            elif kind == 'list':
                for l in b:
                    t, r = lead(l); put('note' if title.startswith(('Notes', 'Between', 'Who')) else 'rule', t or l.split(',')[0], r if t else l)
            elif b.startswith('**Used by'): blurb += '\n' + b
            elif not blurb and not b.startswith('**'): blurb = b
            else:
                t, r = lead(b)
                if t in ('Respray booth', 'Watched by'): put('place', t, r)
                elif t: put('rule', t, r)
                else: blurb += '\n' + b
        if title == 'Private gardens':  # the exact rules live in the systems reference
            ref = (ROOT / 'docs/gameplay/systems-reference.md').read_text(encoding='utf-8').split('\n## Private gardens\n')[1].split('\n## ')[0]
            shown = items; items = []
            for kind, b in blocks(ref):
                for l in b if kind == 'list' else []: t, r = lead(l); put('rule', t, r)
            items += shown
        p = dict(title=title if title in ('Old Street', 'The Outfall', 'Crown Terrace', 'The Aviary') else f'{L}: {title[0].lower() + title[1:]}', blurb=blurb.strip(), items=items)
        if p['title'] == title:
            n = 9 + sum('plan' in q for q in parts); p['plan'] = f'plan-{slug(title)}.svg'
            (H / p['plan']).write_text(f'<svg xmlns="http://www.w3.org/2000/svg" {plans[n][0]} font-family="sans-serif" fill="#34102f">{plans[n][1]}</svg>\n', encoding='utf-8')
        parts.append(p)
CHANGED = [
    ('Somebody at the bus stop', 'Nobody waits in the Sump until the ending. Then one person stands at the Last bus stop, always the same one. Nobody in the game remarks on it. They have five lines, on the Act 4 script page.'),
    ('No garden Heat in a chase', 'Private gardens do not count during a chase or a search, or anywhere in mission 18.'),
    ('The birdsong advert stays', 'Now it is only the Halo itself that may not hint at it.'),
    ("The Tradesmen's Entrance goes round", "It keeps clear of Pell's garden and the Croquet Lawn, on the plan too. Pell's garden is a little smaller to make room."),
    ('Four hidden things moved outside', "The two at the council hall are now on its terrace. In the Sump, one moved from inside the Sorting Office to the post box outside, and one from Hask's wall to his windowsill."),
    ("Ada's favour gets used", "Her job is the first offered after mission 13. While you hold her favour, The Other Duchess stays on the board, and the Croquet Lawn gets you out without passing a gate. After the ending, she gives you any one of the other five favours."),
    ('Route numbers are never hidden', 'On all 13 plans. The checker now refuses a plan that hides one.'),
    ('Every glow is different', 'The Big Wheel has bulbs of every colour but white, amber and red.'),
    ('Two chairs turn', 'In mission 18, one chair scrapes round to face the window. Then another. Then hands.')]
parts.insert(0, dict(title='What changed', blurb='The fixes from your review.', items=[dict(id='changed-' + slug(t), name=t, kind='idea', brief=b, why='', facts='', table=[]) for t, b in CHANGED]))
parts.sort(key=lambda p: (p['title'] != 'What changed', 'plan' in p or any(i['kind'] == 'note' for i in p['items'])))
ids = [i['id'] for p in parts for i in p['items']]; assert len(ids) == len(set(ids)), [i for i in ids if ids.count(i) > 1]
(H / 'items.json').write_text('[\n' + ',\n'.join(json.dumps(p, ensure_ascii=False) for p in parts) + '\n]\n', encoding='utf-8')
page = (H.parent / 'missions/index.html').read_text(encoding='utf-8')
def swap(a, b):
    global page
    assert a in page, a; page = page.replace(a, b)
swap('<title>Act 2 mission sheets</title>', '<title>Sump and Halo districts</title>'); swap('<h1>Act 2 mission sheets</h1>', '<h1>The Sump and the Halo</h1>')
page = re.sub(r'(claude:search" content=")[^"]*', r'\1Review page for the bottom and top layers of the city in the game Cab Chase 2165. Four districts with a plan of each, and their landmarks, routes, hiding places and hidden things. Filter, search, mark each one good or to change, add notes, and copy the notes as text. Yellow and plum, text led.', page)
page = re.sub(r'<p>Missions 5 to 9.*?</p>', '<p>The last four districts. Start with “What changed”. Nobody has flown any of it, so skip the widths if you like.</p>', page)
page = re.sub(r'const KIND=\{.*?\};', lambda m: 'const KIND=' + json.dumps(NAMES) + ';', page)
page = re.sub(r'(<select id="kind"><option value="">Everything</option>).*?</select>', lambda m: m[1] + ''.join(f'<option value="{k}">{v}</option>' for k, v in NAMES.items()) + '</select>', page)
swap("cab-act2-1", "cab-districts-1"); swap('# Act 2 mission sheets notes', '# Sump and Halo district notes'); swap('aria-label="Missions"', 'aria-label="Districts"')
swap("<span class=\"tag\">${KIND[l.kind]}</span></div>", "<span class=\"tag\">${KIND[l.kind]}</span> ${esc(l.facts)}</div>"); swap('[l.name,l.brief,', '[l.name,l.brief,l.facts,')
swap("<p>${rich(s.blurb)}</p>`+(", "<p>${rich(s.blurb)}</p>${s.plan?`<img class=\"plan\" src=\"${s.plan}\" alt=\"Plan of ${esc(s.title)}\"><p class=\"d\">Numbers are routes. L landmark, H hiding place, R respray booth, P passenger stop, yellow diamond: hidden thing. Dark ring: dead zone. Gold ring: private garden.</p>`:''}`+(")
swap('</style></head>', '.plan{display:block;width:100%;max-width:620px;border-radius:12px;margin:14px 0 8px}.d{color:var(--soft);font-size:15px;max-width:62ch}\n</style></head>')
(H / 'index.html').write_text(page, encoding='utf-8'); print(len(ids), 'things,', len(parts), 'parts'); [print(' ', p['title'], len(p['items'])) for p in parts]
