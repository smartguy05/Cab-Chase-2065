"""Gives every way through a junction its own height, so that no two roads ever cross on the level.
Run after changing official lanes: python3 content/map/roads.py. It writes `rise_m` and `closed_turns` into routes.json.
check_map.py uses `meetings` to check the result. Standard library only."""
import collections, itertools, json, math, multiprocessing, pathlib, random, re
H = pathlib.Path(__file__).parent
STEP, MOST = 6, 3       # Heights are whole steps of so many metres, and at most so many steps up or down
GAP = 5.5               # Two vehicles need this many metres between their middles, one above the other
NEAR = 5                # and only if they come this close sideways
SHORT = 400             # A line shorter than this goes from one of its heights straight to the other
REACH = 90              # How far from the junction to look
RADII = (60, 25)        # Ramps are this wide, and narrower between buildings
GENTLE = 80             # As ramps.gentle_m: a slight bend begins this far before the corner, so that it can climb gently
SHARP, STRAIGHT = 110, 4  # As ramps.sharp_deg, and what the game does not bend

def is_road(e): return e['official'] or e.get('old_road', False)  # The Sump's old road has traffic, but neither the GPS nor the law knows it
def right(d): n = math.hypot(d[0], d[1]); return d[1] / n, -d[0] / n
def unit(*v): n = math.hypot(*v); return tuple(i / n for i in v)
def arms(net, path):
    """For each junction, its official lines: (line, the way out of the junction, how far aside to fly, whether it begins here, how long it is straight).
    A line for one way only is flown in its middle."""
    found = collections.defaultdict(list)
    for e in net['lines']:
        if not is_road(e): continue
        p, aside = path(e), 0 if e['one_way'] else e['width_m'] / 4
        found[e['from']].append((e, unit(*(j - i for i, j in zip(p[0], p[1]))), aside, True, math.dist(p[0], p[1])))
        found[e['to']].append((e, unit(*(j - i for i, j in zip(p[-1], p[-2]))), aside, False, math.dist(p[-1], p[-2])))
    return found
def open_ways(A):
    """Every way over a junction that the lines allow. From one column nobody goes straight back up or down the other."""
    return [(a, b) for a in range(len(A)) for b in range(len(A)) if a != b and not (A[a][0]['one_way'] and A[a][3]) and not (A[b][0]['one_way'] and not A[b][3])
            and not ('column' in A[a][0] and 'column' in A[b][0])]
def bend(arm_in, arm_out):
    a, b = arm_in[1], arm_out[1]
    return math.degrees(math.acos(max(-1, min(1, -sum(i * j for i, j in zip(a, b))))))
def way_over(a, b, radius):
    """Places every 3 m on the way in along arm a and out along arm b: x, y, the share of the change of height, and how high the lines are there by themselves."""
    In, Out, turn = tuple(-i for i in a[1]), b[1], math.radians(bend(a, b))
    straight = math.degrees(turn) < STRAIGHT
    cut = GENTLE if straight else max(radius * math.tan(turn / 2), GENTLE if radius == RADII[0] else radius)
    cut = min(cut, .45 * min(a[4], b[4])); radius = cut / math.tan(turn / 2) if not straight else 0
    side = None if straight else unit(*(j - i * math.cos(turn) for i, j in zip(In, Out)))
    out = []
    def add(p, d, aside, share): r = right(d); out.append((p[0] + r[0] * aside, p[1] + r[1] * aside, share, p[2]))
    for s in range(max(0, int((REACH - cut) / 3))): q = REACH - 3 * s; add([-i * q for i in In], In, a[2], 0)
    n = max(2, int(2 * cut / 3))
    for k in range(n + 1):
        u = k / n; aside = a[2] + (b[2] - a[2]) * u; share = u * u * (3 - 2 * u)
        if straight: add([i * cut * (2 * u - 1) for i in In], In, aside, share); continue
        s, c = math.sin(u * turn), math.cos(u * turn)
        add([-i * cut + i * radius * s + j * radius * (1 - c) for i, j in zip(In, side)], [i * c + j * s for i, j in zip(In, side)], aside, share)
    for s in range(max(0, int((REACH - cut) / 3))): q = cut + 3 * (s + 1); add([i * q for i in Out], Out, b[2], 1)
    return out
def meetings(A):
    """Pairs of ways over a junction that pass over each other, with their shares there. Ways that begin or end together part or merge instead."""
    moves = [(a, b) for a, b in open_ways(A) if bend(A[a], A[b]) <= SHARP]
    found = collections.defaultdict(set)
    for r in RADII:
        ways = {m: way_over(A[m[0]], A[m[1]], r) for m in moves}
        for m, n in itertools.combinations(moves, 2):
            if m[0] == n[0] or m[1] == n[1]: continue
            found[m, n] |= {(round(p[2] * 20) / 20, round(q[2] * 20) / 20, round(p[3] - q[3])) for p in ways[m] for q in ways[n] if (p[0] - q[0]) ** 2 + (p[1] - q[1]) ** 2 < NEAR ** 2}
    return moves, {k: v for k, v in found.items() if v}
def too_close(L, met, closed=()):
    """L holds, for each arm, the height of the way in and of the way out."""
    bad = []
    for (m, n), shares in met.items():
        if m in closed or n in closed: continue
        a, b, c, d = L[m[0]][0], L[m[1]][1], L[n[0]][0], L[n[1]][1]
        if min(abs(a + (b - a) * u - c - (d - c) * v + h) for u, v, h in shares) < GAP: bad.append((m, n))
    return bad
def levels(e, begins):
    """The heights of a line at one of its ends: in to the junction, out of it."""
    r = e.get('rise_m', {'with': [0, 0], 'against': [0, 0]}); i = 0 if begins else 1
    return [r['against'][i], r['with'][i]] if begins else [r['with'][i], r['against'][i]]
def in_the_way(A, at, places):
    """Places that a way must not be lifted into: which arm, in or out, and how high over the junction. What already is in a lane stays: gates, haulers."""
    found = []
    for i, (e, d, aside, *_) in enumerate(A):
        if 'column' in e: continue
        for p in places:
            x, y, z = p['x'] - at[0], p['y'] - at[1], p['floor'] * 3.5 - at[2]
            far, side = x * d[0] + y * d[1], x * right(d)[0] + y * right(d)[1]
            if abs(z) < 3 or not 0 <= far <= 130: continue
            found += [(i, s, z) for s, own in ((0, -aside), (1, aside)) if abs(side - own) < 8]
    return found
def pipes_in_the_way(A, at, pipes):
    """The same for pipes that cabs fly in: a truck once came through the wall of one. Given as heights that may not be come near to."""
    found = set()
    for i, (e, d, aside, *_) in enumerate(A):
        if 'column' in e: continue
        for q in pipes:
            x, y, z = (a - b for a, b in zip(q, at))
            far, side = x * d[0] + y * d[1], x * right(d)[0] + y * right(d)[1]
            if 0 <= far <= 130 and abs(z) < 40: found |= {(i, s, STEP * round(z / STEP) + up) for s, own in ((0, -aside), (1, aside)) if abs(side - own) < 9 for up in (-6, 0, 6)}
    return sorted(found) * 10  # Worse than closing a turn
def close(A, L, moves, met):
    """Closes turns until nothing meets, if it can: whichever is in the most of what is left. Every way keeps a choice, and straight on stays open."""
    closed = set()
    while bad := too_close(L, met, closed):
        count = collections.Counter(m for pair in bad for m in pair)
        free = lambda m: sum(n[0] == m[0] and n not in closed for n in moves) > 1 and sum(n[1] == m[1] and n not in closed for n in moves) > 1
        may = [m for m in count if bend(A[m[0]], A[m[1]]) >= 50 and free(m)] or [m for m in count if bend(A[m[0]], A[m[1]]) >= 35 and free(m)]
        if not may: break
        closed.add(max(may, key=lambda m: (count[m], bend(A[m[0]], A[m[1]]), m)))
    return closed, len(too_close(L, met, closed))
def solve(A, name, stands, known, last):
    """The best heights found from many random starts. The name is the seed, so the answer is always the same."""
    rng, (moves, met) = random.Random(name), meetings(A)
    flat = [(a, b) for a, b in moves if bend(A[a], A[b]) < 35]  # Straight on stays level
    # A short line has no room to climb between its ends, so they are alike
    ends = [(i, s, known[e['id'], s == begins, not begins]) for i, (e, _, _, begins, _) in enumerate(A) if e['length_m'] < SHORT for s in (0, 1) if (e['id'], s == begins, not begins) in known]
    def comfort(L):
        return (300 * sum(abs(L[i][s] - z) < 8 for i, s, z in stands) + sum(abs(v) for w in L for v in w) + sum(100 * abs(L[i][s] - v) for i, s, v in ends)
                + sum(6 * abs(L[a][0] - L[b][1]) for a, b in flat) + sum(4 * max(0, abs(L[a][0] - L[b][1]) - 18) for a, b in moves))
    def cost(L): return 1000 * len(too_close(L, met)) + comfort(L)
    best = None
    for go in range(12 if len(A) < 5 else 200 if last else 40):
        most = 2 if go % 2 == 0 else MOST
        L = [[STEP * rng.randint(-most, most) for _ in (0, 1)] for _ in A]; c = cost(L); better = True
        while better:
            better = False
            for w, s, v in itertools.product(range(len(A)), (0, 1), range(-most, most + 1)):
                old = L[w][s]; L[w][s] = STEP * v; n = cost(L)
                if n < c: c = n; better = True
                else: L[w][s] = old
        closed, bad = close(A, L, moves, met)
        c = 10000 * bad + 150 * len(closed) + comfort(L)
        if best is None or c < best[0]: best = c, L, closed, bad
    return *best[1:], len(met)
def solve_together(jobs):
    """Junctions with short lines between them, one after another, and then again now that all the others are known."""
    known, out = {}, {}
    for last in (False, True) if len(jobs) > 1 else (True,):
        for A, name, stands in jobs:
            out[name] = solve(A, name, stands, known, last)
            # Which way of the line it is, True for the one that it is written in, and at which end
            for (e, _, _, begins, _), w in zip(A, out[name][0]):
                for s in (0, 1): known[e['id'], s == begins, begins] = w[s]
    return out

def text(net):
    """As the file is written: small groups of numbers and turns on one line."""
    out = json.dumps(net, indent=1, ensure_ascii=False)
    flat = lambda m: m[1] + json.dumps(json.loads(m[2]), ensure_ascii=False)
    out = re.sub(r'("(?:column|rise_m)": )(\{(?:[^{}]|\{[^{}]*\})*\})', flat, out)
    return re.sub(r'(\n  )(\{\s+"id": "[^"]*:[^{}]*\})', flat, out) + '\n'
def main():
    file = H / 'routes.json'; net = json.loads(file.read_text())
    from map_shapes import path_of, pos
    at, places = {p['id']: pos(p) for p in net['points']}, json.loads((H / 'places.json').read_text())['places']
    found = arms(net, path_of(net)); was = left = 0; net['closed_turns'] = []
    for e in net['lines']:
        e.pop('rise_m', None)
        if is_road(e): e['rise_m'] = {'with': [0, 0], 'against': [0, 0]}
    group = {name: name for name in found}
    def top(n): return n if group[n] == n else top(group[n])
    for e in net['lines']:
        if is_road(e) and e['length_m'] < SHORT: group[top(e['from'])] = top(e['to'])
    jobs = collections.defaultdict(list)
    pipes = [[a + (b - a) * k / 40 for a, b in zip(p, q)] for e in net['lines'] if e.get('type') == 'pipe' for w in [path_of(net)(e)[:-1]] for p, q in zip(w, w[1:]) for k in range(41)]
    block = {name: in_the_way(A, at[name], places) + pipes_in_the_way(A, at[name], pipes) for name, A in found.items()}
    for name, A in found.items(): jobs[top(name)].append((A, name, block[name]))
    with multiprocessing.Pool() as pool: answers = {k: v for part in pool.map(solve_together, sorted(jobs.values(), key=len, reverse=True), 1) for k, v in part.items()}
    for name, A in found.items():
        L, closed, bad, met = answers[name]
        was += met; left += bad
        for (e, _, _, begins, _), (inward, outward) in zip(A, L):
            i = 0 if begins else 1
            e['rise_m']['against' if begins else 'with'][i] = inward; e['rise_m']['with' if begins else 'against'][i] = outward
        net['closed_turns'] += [{'id': f"{name}:{A[a][0]['id']}:{A[b][0]['id']}", 'at': name, 'from': A[a][0]['id'], 'to': A[b][0]['id']} for a, b in sorted(closed | {(a, b) for a in range(len(A)) for b in range(len(A)) if 'column' in A[a][0] and 'column' in A[b][0] and not A[a][3] and A[b][3]})]
        blocked = sum(abs(L[i][s] - z) < 8 for i, s, z in in_the_way(A, at[name], places))
        if blocked: print(f'{name}: {blocked} ways pass through a place')
        if bad: print(f'{name}: {bad} ways still meet')
    file.write_text(text(net))
    tops = collections.Counter(max(abs(v) for w in e['rise_m'].values() for v in w) for e in net['lines'] if is_road(e))
    print(f"{len(found)} junctions, {was} crossings before, {left} left, {len(net['closed_turns'])} turns closed. Highest rise of a line: {dict(sorted(tops.items()))}")
if __name__ == '__main__': main()
