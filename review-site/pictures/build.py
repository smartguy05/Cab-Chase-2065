"""Makes the review page for the finished pictures in art/. Run: python3 review-site/pictures/build.py
My findings are in findings.json. The small copies go in img/, which is not kept in Git. The page is the mission sheets page with pictures."""
import json, pathlib, re
from PIL import Image
H = pathlib.Path(__file__).parent; R = H.parents[1]
F = json.loads((H / 'findings.json').read_text(encoding='utf-8')); P = F['pictures']
NAMES = {'new': 'Changed, please check', 'fix': 'Still to do', 'small': 'Small thing', 'ask': 'Your choice', 'good': 'Approved' if F.get('approved') else 'Good'}
sets = json.loads((R / 'content/stills.json').read_text(encoding='utf-8'))['sets']
import csv
L = {r['id']: r for f in (R / 'content/script').glob('M*.csv') for r in csv.DictReader(f.open(newline='', encoding='utf-8'))}
WHO = {'dr_sorrel': 'Dr. Sorrel', 'refuge_lady': 'Old lady', 'pell_child': "Pell's child", 'understory_host': 'Radio Understory', 'tramline_host': 'Tramline host', 'uncle_bao': 'Uncle Bao', 'ad_ascendant': 'Ascendant advert'}
CAST = {'grin': 'Father Grin', 'lull': 'Big Lull', 'oriel': 'Madame Oriel', 'sorrel': 'Dr. Sorrel', 'marguerite': 'Old Marguerite', 'benny': 'Benny Two-Coats'}
used = set(); (H / 'img').mkdir(exist_ok=True)
def newest(files):
    """The highest version of each picture"""
    return sorted({f.stem.rsplit('_v', 1)[0]: f for f in sorted(files)}.values())
def picture(f):
    key = f.stem.rsplit('_v', 1)[0]; im = Image.open(f).convert('RGB'); im.thumbnail((1280, 1000)); im.save(H / f'img/{key}.webp', quality=80, method=4); used.add(key); return key, im.size
def item(f, name, facts='', shows='', lines=()):
    key, (w, h) = picture(f); one = P.get(key, {}); r = F['second'].get(key, one); kind = r.get('verdict', 'good'); v = int(f.stem.rsplit('_v', 1)[1])
    if v > 1: facts = (facts + '. ' if facts else '') + f'Version {v}'
    text = r['found'] if r else F['best'].get(key, 'Matches what was asked for.')
    return dict(id=key.lower().replace('_', '-'), name=name, kind=kind, brief=text, facts=facts, why='', img=f'img/{key}.webp', w=w, h=h, after=('**What I’d do:** ' + r['fix'] + '\n' if r.get('fix') else '') + ('**What was wrong in version 1:** ' + one['found'] + '\n' if one and v > 1 else '') + (f'**What was asked for:** {shows}' if shows else ''),
        table=[['', '']] + [[f"**{WHO.get(L[x]['speaker'], L[x]['speaker'].capitalize())}**", L[x]['text']] for x in lines] if lines else [])
parts = [dict(title='The whole set', blurb='Four things about all of the pictures.', items=[dict(id='whole-' + w['id'], name=w['name'], kind=w['verdict'], brief=w['found'], facts='', table=[], why='', after='**What I’d do:** ' + w['fix'] if w['fix'] else '') for w in F['whole_set']])]
for s in sets:
    end = {'S18_names': ' (broadcast)', 'S18_tram': ' (quiet deal)'}.get(s['id'], ''); items = []
    for n, p in enumerate(s['pictures'], 1):
        for f in newest((R / 'art/stills').glob(f"still_{s['id']}_{n}_*v*.png")):
            look = re.search(r'dell_(\d)', f.name); items.append(item(f, p['name'] + (f', look {look[1]}' if look else ''), f"Picture {n} of {len(s['pictures'])}", p['shows'], p['lines']))
    parts.append(dict(title=f"Mission {int(s['id'][1:3])}: {s['title']}{end}", blurb=s['place'] + '.', items=items))
parts.append(dict(title='Character sheets', blurb='Used to keep each face the same.', items=[item(f, CAST.get(k := f.name.split('_')[1], k.capitalize())) for f in newest((R / 'art/cast').glob('*.png'))]))
parts.append(dict(title='Gleam adverts', blurb='For the Three Smiles, in the Glassline.', items=[item(f, 'Gleam advert ' + f.name.split('_')[2]) for f in newest((R / 'art/billboards').glob('billboard_gleam_*.png'))]))
if F.get('approved'):
    for p in parts:
        for i in p['items']: i['kind'] = 'good'
ids = [i['id'] for p in parts for i in p['items']]; assert len(ids) == len(set(ids)); assert not (set(P) | set(F['best']) | set(F['second'])) - used, (set(P) | set(F['best'])) - used
assert len(used) == len({f.stem.rsplit('_v', 1)[0] for f in (R / 'art').rglob('*.png') if f.parent.name != 'billboards' or '_gleam_' in f.name})
(H / 'items.json').write_text('[\n' + ',\n'.join(json.dumps(p, ensure_ascii=False) for p in parts) + '\n]\n', encoding='utf-8')
page = (H.parent / 'missions/index.html').read_text(encoding='utf-8')
def swap(a, b):
    global page
    assert a in page, a; page = page.replace(a, b)
swap('<title>Act 2 mission sheets</title>', '<title>Finished pictures review</title>'); swap('<h1>Act 2 mission sheets</h1>', '<h1>Finished pictures</h1>')
page = re.sub(r'(claude:search" content=")[^"]*', r'\1Review page for the first drafts of every story picture, character sheet and Gleam advert in the game Cab Chase 2165, with what to fix in each. Filter, search, mark each one good or to change, add notes, and copy the notes as text. Yellow and plum, picture led.', page)
page = re.sub(r'<p>Missions 5 to 9.*?</p>', '<p>Every picture is approved. This page is a record of them, and of what changed.</p>', page)
page = re.sub(r'const KIND=\{.*?\};', lambda m: 'const KIND=' + json.dumps(NAMES) + ';', page)
page = re.sub(r'(<select id="kind"><option value="">Everything</option>).*?</select>', lambda m: m[1] + ''.join(f'<option value="{k}">{v}</option>' for k, v in NAMES.items()) + '</select>', page)
swap('cab-act2-1', 'cab-pictures-1'); swap('# Act 2 mission sheets notes', '# Finished picture notes'); swap('aria-label="Missions"', 'aria-label="Sets"')
swap("s.id=s.title.toLowerCase().replace(/[^a-z]+/g,'-')", "s.id=s.title.toLowerCase().replace(/[^a-z0-9]+/g,'-')")
swap('<span class="tag">${KIND[l.kind]}</span></div>', '<span class="tag k-${l.kind}">${KIND[l.kind]}</span> ${esc(l.facts)}</div>'); swap('[l.name,l.brief,', '[l.name,l.brief,l.facts,')
swap('<div class="t">${esc(l.name)}</div>', '<div class="t">${esc(l.name)}</div>${l.img?`<img class="pic" src="${l.img}" width="${l.w}" height="${l.h}" loading="lazy" alt="${esc(l.name)}">`:\'\'}')
swap('</style>', '.pic{display:block;width:100%;height:auto;max-height:78vh;object-fit:contain;object-position:left;border-radius:8px;margin:8px 0 10px}.k-new{background:var(--sign);color:var(--ink)}.k-fix{background:var(--red);color:var(--bg)}.k-good{background:var(--teal);color:var(--bg)}.k-ask{background:var(--ink);color:var(--bg)}\n</style>')
(H / 'index.html').write_text(page, encoding='utf-8')
n = {k: sum(i['kind'] == k for p in parts for i in p['items']) for k in NAMES}; print(len(ids), 'things:', n)
