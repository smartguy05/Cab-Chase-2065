"""Makes the mission review pages from docs/story/missions/: Act 2 here, Act 3 in act-3/. Run: python3 review-site/missions/build.py"""
import json, pathlib, re
H = pathlib.Path(__file__).parent; DOCS = H.parents[1] / 'docs/story/missions'
plain = lambda s: re.sub(r'\[([^\]]*)\]\([^)]*\)', r'\1', s).replace('`', '').strip()
name = lambda s: plain(s).replace('**', '').strip(' .,:')
slug = lambda s: re.sub(r'[^a-z0-9]+', '-', name(s).lower().replace('’', '').replace("'", '')).strip('-')[:40].strip('-')
cells = lambda l: [plain(c) for c in l.strip().strip('|').split('|')]
def blocks(text):
    """Paragraphs, lists and tables, in order."""
    for b in re.split(r'\n\s*\n', text.strip()):
        L = b.split('\n')
        yield ('table', [cells(L[0])] + [cells(l) for l in L[2:]]) if L[0].startswith('|') else ('list', [plain(l[2:]) for l in L]) if L[0].startswith('- ') else ('text', plain(' '.join(L)))
def lead(s):
    """Splits '**Bold start.** The rest' into a title and a body."""
    m = re.match(r'\*\*(.+?)\*\*[ ,:.]*(.*)', s, re.S); return (name(m[1]), m[2]) if m else ('', s)
FIRST = ('Changed', 'New ideas', 'Questions')
def build(act, OUT):
    parts = []
    text = (DOCS / f'act-{act}.md').read_text(encoding='utf-8'); top, *rest = re.split(r'^## ', text, flags=re.M)
    sections = [('The whole act', top.split('\n', 1)[1])] + [(s.split('\n', 1)[0], s.split('\n', 1)[1]) for s in rest if not s.startswith(('Still to write', 'Agreed'))]
    for title, body in sections:
        key = 'm' + title.split('.')[0] if title[0].isdigit() else 'changed' if title.startswith('Changed') else 'new' if title.startswith('New ideas') else 'ask' if title.startswith('Questions') else slug(title); items = []; blurb = ''; head = ''; was = ''
        def put(kind, t, b='', why='', table=None): items.append(dict(id=f'{key}-{slug(t)}', name=t, kind=kind, brief=b[:1].upper() + b[1:], why=why, table=table or []))
        for kind, b in blocks(body):
            if kind == 'text':
                if b.startswith('**To review it'): continue
                if not blurb: blurb = b; continue
                t, r = lead(b)
                if t and r: put('point', t, r); head = t
                elif t: head = t
                elif items: items[-1]['after'] = (items[-1].get('after', '') + ' ' + b).strip()
                else: blurb += '\n' + b
            elif kind == 'list':
                for l in b:
                    t, r = lead(l); put('idea' if title.startswith(FIRST) else 'rule', t or l, r)
            elif b[0][0] == 'Beat':
                for r in b[1:]: put('beat', name(r[0]), r[1], r[2])
            elif was == 'text' and items and items[-1]['name'] == head and not items[-1]['table']: items[-1]['table'] = b
            else: put('numbers' if head.startswith('On paper') else 'choice', 'After the race' if was == 'text' and any(i['name'] == head for i in items) else head if was == 'text' and head else 'At a glance', table=b)
            was = kind
        parts.append(dict(title=title, blurb=blurb, items=items))
    order = lambda p: (not p['title'].startswith('New ideas'), not p['title'].startswith(FIRST))
    parts.sort(key=order)
    sums = parts.pop(next(i for i, p in enumerate(parts) if p['title'].startswith('What the act'))); sums['items'][0]['name'] = 'What it adds up to'; next(p for p in parts if p['title'] == 'The whole act')['items'] += sums['items']
    for p in parts:
        if p['title'].startswith('Changed'): p.update(title='What changed', blurb='The fixes from both reviews, newest first. Your nine ideas are agreed, so they are not listed again.')
    ids = [i['id'] for p in parts for i in p['items']]; assert len(ids) == len(set(ids)), [i for i in ids if ids.count(i) > 1]
    (OUT / 'items.json').write_text('[\n' + ',\n'.join(json.dumps(p, ensure_ascii=False) for p in parts) + '\n]\n', encoding='utf-8')
    print(f'Act {act}:', len(ids), 'things,', len(parts), 'parts')
build(2, H); (H / 'act-3').mkdir(exist_ok=True); build(3, H / 'act-3')
page = (H / 'index.html').read_text(encoding='utf-8')
for a, b in (('Act 2', 'Act 3'), ('Missions 5 to 9', 'Missions 10 to 14'), ('missions 5 to 9', 'missions 10 to 14'), ('cab-act2-1', 'cab-act3-1'), ('Start with “What changed”', 'Start with “New ideas”, then the questions'), ('>Changes<', '>Ideas and questions<'), ("idea:'Changed'", "idea:'Your call'")):
    assert a in page, a; page = page.replace(a, b)
(H / 'act-3/index.html').write_text(page, encoding='utf-8')
