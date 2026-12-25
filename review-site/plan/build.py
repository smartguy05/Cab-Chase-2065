"""Makes the review page for docs/overview/four-later-items.md. Run: python3 review-site/plan/build.py
The page is the mission sheets page with other words."""
import json, pathlib, re
H = pathlib.Path(__file__).parent; ROOT = H.parents[1]
src = (H.parent / 'missions/build.py').read_text(encoding='utf-8').split('FIRST =')[0]; exec(src.replace('H = pathlib.Path(__file__).parent; DOCS = H.parents[1]', 'DOCS = ROOT'))  # its small helpers
NAMES = {'step': 'Step', 'order': 'Order', 'spot': 'Hidden thing', 'place': 'Two-player place', 'set': 'Picture set', 'act': 'Act', 'rule': 'Rule', 'point': 'Note'}
KIND = {'Order': 'order', 'Step': 'step', 'On the map now': 'spot', 'Place': 'place', 'Set': 'set', 'Act': 'act'}
parts = []
for sec in re.split(r'^## ', (ROOT / 'docs/overview/four-later-items.md').read_text(encoding='utf-8'), flags=re.M)[1:]:
    title, body = sec.split('\n', 1); items = []; blurb = ''
    def put(kind, t, b='', facts=''): items.append(dict(id=f'{slug(title)[:20]}-{slug(t)}', name=name(t), kind=kind, brief=b, why='', after='', facts=facts, table=[]))
    for kind, b in blocks(body):
        if kind == 'table':
            head, *rows = b; k = KIND[head[0]]
            for r in rows:
                if k == 'order': put(k, r[1], f'Start: {r[2]}\nMust be done before: {r[3]}', f'Number {name(r[0])}')
                elif k == 'spot': put(k, r[0], f'**Move it to:** {r[1]}', r[2])
                elif k == 'step': put(k, re.sub(r'\*\*(.*?)\*\*', r'**\1**', r[0]), f'Done when: {r[2]}' if r[2] else '', r[1])
                else: put(k, r[0], '\n'.join(f'{h}: {c}' for h, c in zip(head[1:], r[1:])))
        elif kind == 'list':
            for l in b: t, r = lead(l); put('rule', t or l, r[:1].upper() + r[1:])
        elif not blurb: blurb = b
        else:
            t, r = lead(b)
            if t and r: put('point', t, r[:1].upper() + r[1:])
    parts.append(dict(title=title, blurb=blurb, items=items))
ids = [i['id'] for p in parts for i in p['items']]; assert len(ids) == len(set(ids)), ids
(H / 'items.json').write_text('[\n' + ',\n'.join(json.dumps(p, ensure_ascii=False) for p in parts) + '\n]\n', encoding='utf-8')
page = (H.parent / 'missions/index.html').read_text(encoding='utf-8')
def swap(a, b):
    global page
    assert a in page, a; page = page.replace(a, b)
swap('<title>Act 2 mission sheets</title>', '<title>Plan for four later items</title>'); swap('<h1>Act 2 mission sheets</h1>', '<h1>Four later items</h1>')
page = re.sub(r'(claude:search" content=")[^"]*', r'\1Review page for a plan in the making of the game Cab Chase 2165: story picture lists, hidden things that sound indoors, places for two-player games, and lists of what to make for later acts. Filter, search, mark each step good or to change, add notes, and copy the notes as text. Yellow and plum, text led.', page)
page = re.sub(r'<p>Missions 5 to 9.*?</p>', '<p>How each one gets finished, by whom and when. Start with “Order”. The eight new hiding spots need your yes or no.</p>', page)
page = re.sub(r'const KIND=\{.*?\};', lambda m: 'const KIND=' + json.dumps(NAMES) + ';', page)
page = re.sub(r'(<select id="kind"><option value="">Everything</option>).*?</select>', lambda m: m[1] + ''.join(f'<option value="{k}">{v}</option>' for k, v in NAMES.items()) + '</select>', page)
swap('cab-act2-1', 'cab-plan-1'); swap('# Act 2 mission sheets notes', '# Notes on the plan for four later items'); swap('aria-label="Missions"', 'aria-label="Parts"')
swap('<span class="tag">${KIND[l.kind]}</span></div>', '<span class="tag">${KIND[l.kind]}</span> ${esc(l.facts)}</div>'); swap('[l.name,l.brief,', '[l.name,l.brief,l.facts,')
(H / 'index.html').write_text(page, encoding='utf-8'); print(len(ids), 'things:', ', '.join(f"{p['title']} {len(p['items'])}" for p in parts))
