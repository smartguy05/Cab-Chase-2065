"""Builds index.html from template.html and the spec in ../docs. Run: python3 review-site/build.py"""
import re, json, html, pathlib
R = pathlib.Path(__file__).parent
DOC = {p.name[:2]: p.read_text() for p in (R.parent / 'docs').glob('*.md')}

def inl(s):
    s = html.escape(s.strip(), quote=False)
    s = re.sub(r'\[([^\]]+)\]\([^)]+\)', r'\1', s)
    s = re.sub(r'\*\*(.+?)\*\*', r'<b>\1</b>', s)
    s = re.sub(r'\*(.+?)\*', r'<i>\1</i>', s)
    return re.sub(r'`(.+?)`', r'\1', s)

def sec(doc, head):
    """Text under a heading, up to the next heading of the same or higher level."""
    m = re.search(r'^(#+) ' + re.escape(head) + r'.*$', DOC[doc], re.M)
    assert m, (doc, head)
    rest = DOC[doc][m.end():]
    e = re.search(r'^#{1,%d} ' % len(m[1]), rest, re.M)
    return rest[:e.start()] if e else rest

def tables(t):
    out = []
    for b in re.findall(r'(?:^\|.*\n?)+', t, re.M):
        rows = [[inl(c) for c in l.strip().strip('|').split('|')] for l in b.strip().split('\n')]
        out.append([rows[0]] + rows[2:])
    return out

def rows(t, i=0): return tables(t)[i][1:]

def subs(t, lvl='###'):
    p = re.split(r'^' + lvl + r' (.+)$', t, flags=re.M)
    return list(zip(p[1::2], p[2::2]))

def bullets(t): return [inl(x) for x in re.findall(r'^- (.+)$', t, re.M)]

def md(t):
    t = re.sub(r'```.*?```', '', t, flags=re.S)
    out = []
    for b in re.split(r'\n\s*\n', t.strip()):
        ls = b.strip().split('\n')
        if not b.strip(): continue
        if ls[0].startswith('|'):
            tb = tables(b)[0]
            out.append('<table class="stack"><thead><tr>' + ''.join(f'<th>{c}</th>' for c in tb[0]) + '</tr></thead><tbody>'
                + ''.join('<tr>' + ''.join(f'<td>{c}</td>' for c in r) + '</tr>' for r in tb[1:]) + '</tbody></table>')
        elif ls[0].startswith('#'): out.append('<h4>' + inl(ls[0].lstrip('# ')) + '</h4>')
        elif ls[0].startswith('>'): out.append('<p>' + inl(' '.join(l.lstrip('> ') for l in ls)) + '</p>')
        else:
            buf, kind, para = [], None, []
            for l in ls:
                m = re.match(r'(- (?:\[ \] )?|\d+\. )(.+)', l)
                if m: kind = kind or ('ul' if m[1][0] == '-' else 'ol'); buf.append('<li>' + inl(m[2]) + '</li>')
                else: para.append(l)
            if para: out.append('<p>' + inl(' '.join(para)) + '</p>')
            if buf: out.append(f'<{kind}>' + ''.join(buf) + f'</{kind}>')
    return ''.join(out)

def people(t):
    return [dict(name=re.split(r',', n)[0], role=(n.split(',', 1) + [''])[1].strip(), bits=bullets(b)) for n, b in subs(t)]

layers = []
for n, b in subs(sec('03', 'The five layers')):
    name, fl = n.split(', floors ')
    layers.append(dict(name=name, floors=fl, line=inl(re.search(r'^\*(.+)\*$', b, re.M)[1]), bits=bullets(b), dist=rows(b)))

acts = [dict(name=n, rows=rows(b)) for n, b in subs(sec('04', 'Campaign'))]
sysm = lambda h: md(sec('02', h))
data = dict(
    pitch=md(sec('01', 'Pitch')), pillars=md(sec('01', 'What makes it different')), ride=md(sec('01', 'A sample ride')),
    tone=md(sec('01', 'Tone')) + md(sec('01', 'Inspiration and originality')), scope=md(sec('01', 'Scope of the first full version')),
    decisions=rows(sec('06', 'Decisions needed')),
    plumb=md(sec('03', 'Plumb')), layers=layers, routes=md(sec('03', 'Ways between layers')), alleys=md(sec('03', 'Alley types')), divided=md(sec('03', 'How it is divided up')),
    flying=sysm('Flying'), heat=rows(sec('02', 'What raises Heat')), levels=rows(sec('02', 'Heat levels')), idup=rows(sec('02', 'What raises ID')),
    rules=md(sec('02', 'What raises Heat').split('\n|')[0]) + md('Larger vehicles' + sec('02', 'What raises ID').split('Larger vehicles')[1]), idlow=sysm('Lowering ID'),
    police=sysm('Police behaviour'), escape=sysm('Escaping and hiding'), faresys=sysm('Fares'), failing=sysm('Failing'), money=sysm('Money'),
    back=md(sec('04', 'Background')), crew=people(sec('04', 'Last Call Cabs')), fares=rows(sec('04', 'The fares')), factions=rows(sec('04', 'Crime factions')),
    opp=people(sec('04', 'The opposition')), acts=acts, ending=inl(re.search(r'^\*\*Ending choice.+$', DOC['04'], re.M)[0]),
    beats=rows(sec('04', 'Example mission in detail')), beatx=bullets(sec('04', 'Example mission in detail')),
    cabs=rows(sec('05', 'Cabs')), cabx=rows(sec('05', 'Cabs'), 1), cabnote=inl(re.search(r'^Wasp, Brick.+$', DOC['05'], re.M)[0]),
    upg=md(sec('05', 'Upgrades')), accrules=md(sec('05', 'Accessories').split('###')[0]),
    passive=rows(sec('05', 'Always on')), active=rows(sec('05', 'Button-activated')), loads=md(sec('05', 'Example loadouts')), looks=md(sec('05', 'Looks')),
    risks=md(sec('06', 'Biggest risks')), stages=md(sec('06', 'Planning stages')), ready=md(sec('06', 'Ready-to-build checklist')), parked=md(sec('06', 'Ideas parked for later')))
assert (len(layers), sum(len(l['dist']) for l in layers), len(data['fares']), sum(len(a['rows']) for a in acts), len(data['cabs']), len(data['passive']) + len(data['active'])) == (5, 13, 12, 18, 6, 14)
out = (R / 'template.html').read_text().replace('/*DATA*/null', json.dumps(data, ensure_ascii=False).replace('</', '<\\/'))
(R / 'index.html').write_text(out)
print('built', len(out))
