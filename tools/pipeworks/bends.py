"""Rounds the corners of the Big Pipe and of the Dead Letter Drain. Its line in content/map/routes.json has `corners`, which the model is made on, and `bend_m`, how wide it
turns. This works out `via`, the places that the game flies through, and `length_m`. After changing either, from the root of the repository:
    python3 tools/pipeworks/bends.py [SUM_OF_A06]
    blender -b --factory-startup -P tools/pipeworks/outlet.py
    python3 tools/grey_district/landmarks.py        # opens the buildings where it goes through them
    game/tools/import_vehicles.sh junction
For the drain, drain.py takes the place of outlet.py, and `import_vehicles.sh drain drain_mail` that of the last line.
Standard library only, as Blender uses it too."""
import json, math, pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parents[2]
FLOOR, EVERY = 3.5, 6      # Metres in a floor, and degrees between two places in a bend
LINE, DRAIN = 'SHA_PW_A01', 'SUM_OF_A06'

def sub(a, b): return tuple(i - j for i, j in zip(a, b))
def add(a, b, k=1): return tuple(i + j * k for i, j in zip(a, b))
def dot(a, b): return sum(i * j for i, j in zip(a, b))
def unit(a): n = math.sqrt(dot(a, a)); return tuple(i / n for i in a)

def read(id=LINE):
    net = json.loads((ROOT / 'content/map/routes.json').read_text())
    line = next(l for l in net['lines'] if l['id'] == id)
    points = {p['id']: p for p in net['points']}
    at = lambda p: (p['x'], p['y'], p['floor'] * FLOOR)
    return line, [at(points[line['from']]), *map(at, line['corners']), at(points[line['to']])]

def rounded(corners, radius, every=EVERY):
    """The places of the round way, and for each corner how far along it the middle of its bend is, with 0 and the whole length at the ends."""
    out, middles = [corners[0]], [0]
    for a, c, b in zip(corners, corners[1:], corners[2:]):
        u, v = unit(sub(c, a)), unit(sub(b, c))
        turn = math.acos(max(-1, min(1, dot(u, v))))
        cut = radius * math.tan(turn / 2)
        if cut > .5 * min(math.dist(a, c), math.dist(c, b)): raise SystemExit(f'A bend of {radius} m does not fit at {c}')
        first, inward = add(c, u, -cut), unit(sub(v, tuple(i * dot(u, v) for i in u)))
        n = 2 * max(1, math.ceil(math.degrees(turn) / every / 2))
        for i in range(n + 1):
            t = turn * i / n
            out.append(add(add(first, u, radius * math.sin(t)), inward, radius * (1 - math.cos(t))))
            if i == n // 2: middles.append(sum(math.dist(p, q) for p, q in zip(out, out[1:])))
    out.append(corners[-1])
    middles.append(sum(math.dist(p, q) for p, q in zip(out, out[1:])))
    return out, middles

if __name__ == '__main__':
    ID = sys.argv[1] if len(sys.argv) > 1 else LINE
    line, corners = read(ID)
    way, middles = rounded(corners, line['bend_m'])
    file = ROOT / 'content/map/routes.json'
    text = file.read_text()
    start = text.index(f'"id": "{ID}"')
    end = text.index('\n  }', start)
    mine = json.loads('{' + text[start:end] + '}')
    mine['length_m'] = round(middles[-1])
    mine['via'] = [{'x': round(x, 1), 'y': round(y, 1), 'floor': round(z / FLOOR, 2)} for x, y, z in way[1:-1]]
    body = json.dumps(mine, indent=1, ensure_ascii=False)[2:-2].strip()
    body = re.sub(r'\{\s+("x": [^,]+),\s+("y": [^,]+),\s+("floor": [^\s]+)\s+\}', r'{\1, \2, \3}', body)
    file.write_text(text[:start] + body.replace('\n', '\n  ') + text[end:])
    print(f"{len(mine['via'])} places, {mine['length_m']} m long")
