"""Checks the docs: every link works, no page is too long, and every page can be found from docs/README.md.
Run: python3 docs/check_docs.py
Standard library only. Exits with an error if anything is wrong."""
import pathlib, re, subprocess, sys

DOCS = pathlib.Path(__file__).resolve().parent; ROOT = DOCS.parent; MOST = 500
bad = []


def text(p): return p.read_text(encoding='utf-8')
def name(p): return p.relative_to(ROOT).as_posix()
def prose(s): return re.sub(r'(?ms)^\s*```.*?^\s*```\s*$', '', s)  # code samples hold no real links


def anchors(p):
    seen, out = {}, set()
    for h in re.findall(r'(?m)^#{1,6} (.+)$', prose(text(p))):
        a = re.sub(r'[^\w\- ]', '', re.sub(r'\[([^\]]*)\]\([^)]*\)', r'\1', h).lower()).strip().replace(' ', '-')
        n = seen.get(a, 0); seen[a] = n + 1; out.add(f'{a}-{n}' if n else a)
    return out


listed = subprocess.run(['git', 'ls-files', '-co', '--exclude-standard'], cwd=ROOT, capture_output=True, text=True, check=True).stdout.split('\n')
files = [ROOT / f for f in sorted(set(listed)) if f and (ROOT / f).is_file()]
pages = [f for f in files if f.suffix == '.md']
links = {}
for p in pages:
    links[p] = set()
    for t in re.findall(r'\]\(([^)\s]+)\)', prose(text(p))):
        if re.match(r'[a-z]+:', t): continue
        path, _, a = t.partition('#'); q = (p.parent / path).resolve() if path else p
        if q.is_dir() and (q / 'README.md').exists(): q = q / 'README.md'
        links[p].add(q)
        if not q.exists(): bad.append(f'{name(p)}: no file at {t}')
        elif a and q.suffix == '.md' and a not in anchors(q): bad.append(f'{name(p)}: no heading for {t}')
for p in files:  # paths written as plain text, in notes for agents and in code
    if p.suffix in ('.md', '.py', '.h', '.cpp', '.sh'):
        for t in set(re.findall(r'\bdocs/[\w./-]+\.(?:md|svg)\b', text(p))):
            if not (ROOT / t).exists(): bad.append(f'{name(p)}: no file at {t}')
mine = [p for p in pages if DOCS in p.parents]
for p in mine:
    n = len(text(p).splitlines())
    if n >= MOST: bad.append(f'{name(p)}: {n} lines. Keep pages under {MOST}: trim it, or split it and link the parts')
    if re.match(r'\d', p.name): bad.append(f'{name(p)}: no numbers at the start of a name, because two people pick the same one')
found, todo = set(), [DOCS / 'README.md']
while todo:
    p = todo.pop()
    if p in found: continue
    found.add(p)
    if p.name == 'README.md': todo += [q for q in links.get(p, ()) if q.suffix == '.md' and DOCS in q.parents]
bad += [f'{name(p)}: not listed in docs/README.md, or in the README of its own folder' for p in mine if p not in found]
print(f'{len(mine)} pages, the longest {max(len(text(p).splitlines()) for p in mine)} lines, {sum(map(len, links.values()))} links')
print('\n'.join(bad) or 'All checks passed.'); sys.exit(bool(bad))
