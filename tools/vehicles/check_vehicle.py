#!/usr/bin/env python3
"""Checks a pack of vehicles. Run: python3 tools/vehicles/check_vehicle.py PACK_FOLDER
The rules are explained in docs/production/making-vehicles.md. Needs only Python."""
import csv, itertools, json, re, struct, sys
from pathlib import Path

CONTENT = Path(__file__).resolve().parents[2] / 'content'
SIZE = ('width_m', 'height_m', 'length_m')
STATS = ('speed', 'acceleration', 'handling', 'toughness', 'low_profile')
LAYERS = ('sump', 'shade', 'middles', 'glassline', 'halo')
# First draft, not tested. Smallest and largest width, height and length in metres, then the most triangles
KINDS = {'cab': {'size': ((1.4, 2.8), (1.4, 2.5), (4.0, 8.0)), 'triangles': 120000, 'materials': ('paint_main', 'glass', 'glow_head', 'glow_tail', 'glow_thruster', 'glow_sign')},
         'traffic': {'size': ((0.8, 3.5), (0.8, 4.0), (1.8, 14.0)), 'triangles': 20000, 'materials': ('paint_main', 'glow_head', 'glow_tail', 'glow_thruster')},
         'giant': {'size': ((7.0, 14.0), (6.0, 16.0), (28.0, 56.0)), 'triangles': 60000, 'materials': ('paint_main', 'glow_head', 'glow_tail', 'glow_thruster')}}
SIMPLE_TRIANGLES = {'cab': 1500, 'traffic': 1500, 'giant': 4000}
STAT_TOTAL, SIZE_ERROR = 26, 0.05
WORDS = ('wide', 'high', 'long')


def read_json(path):
    try: d = json.loads(path.read_text(encoding='utf-8'))
    except (OSError, ValueError) as e: raise ValueError(f'{path.name} cannot be read: {e}') from None
    if not isinstance(d, dict): raise ValueError(f'{path.name} must hold one JSON object')
    return d


def read_csv(path):
    with path.open(encoding='utf-8', newline='') as f: return list(csv.DictReader(f))


def node_matrix(n):
    if 'matrix' in n: m = n['matrix']; return [[m[c * 4 + r] for c in range(4)] for r in range(4)]
    x, y, z, w = n.get('rotation', (0, 0, 0, 1)); s = n.get('scale', (1, 1, 1)); t = n.get('translation', (0, 0, 0))
    r = [[1 - 2 * (y*y + z*z), 2 * (x*y - z*w), 2 * (x*z + y*w)], [2 * (x*y + z*w), 1 - 2 * (x*x + z*z), 2 * (y*z - x*w)], [2 * (x*z - y*w), 2 * (y*z + x*w), 1 - 2 * (x*x + y*y)]]
    return [[r[i][j] * s[j] for j in range(3)] + [t[i]] for i in range(3)] + [[0, 0, 0, 1]]


def read_glb(path):
    """Returns (triangles, {material: (low, high)}) with corners as (forward, side, up) in metres."""
    try:
        b = path.read_bytes(); magic, version, _ = struct.unpack_from('<4sII', b); size, kind = struct.unpack_from('<I4s', b, 12)
        if magic != b'glTF' or version != 2 or kind != b'JSON': raise ValueError
        g = json.loads(b[20:20 + size])
        total, boxes = 0, {}; nodes = g.get('nodes', []); todo = [(i, node_matrix({})) for i in g['scenes'][g.get('scene', 0)].get('nodes', [])]
        while todo:
            i, up = todo.pop(); n = nodes[i]; m = node_matrix(n); m = [[sum(up[r][k] * m[k][c] for k in range(4)) for c in range(4)] for r in range(4)]
            todo += [(c, m) for c in n.get('children', [])]
            for p in g['meshes'][n['mesh']]['primitives'] if 'mesh' in n else []:
                a = g['accessors'][p['attributes']['POSITION']]; total += g['accessors'][p['indices']]['count'] // 3 if 'indices' in p else a['count'] // 3
                name = g['materials'][p['material']].get('name', '') if 'material' in p else ''
                pts = [[sum(m[r][k] * v[k] for k in range(3)) + m[r][3] for r in range(3)] for v in itertools.product(*zip(a['min'], a['max']))]
                pts = [(x, -z, y) for x, y, z in pts]
                if name in boxes: pts += boxes[name]
                boxes[name] = (tuple(map(min, *pts)), tuple(map(max, *pts)))
        if not boxes: raise ValueError
        return total, boxes
    except (OSError, ValueError, KeyError, IndexError, TypeError, struct.error): raise ValueError(f'{path.name} is not a readable .glb model') from None


def limit_problems(kind, size):
    return [f'{v} m {w} is outside {lo} to {hi} m for {kind}' for v, w, (lo, hi) in zip(size, WORDS, KINDS[kind]['size']) if not lo <= v <= hi]


def model_problems(kind, size, path, simple=False):
    tris, boxes = read_glb(path); most = SIMPLE_TRIANGLES[kind] if simple else KINDS[kind]['triangles']; out = []
    lo = [min(b[0][i] for b in boxes.values()) for i in range(3)]; hi = [max(b[1][i] for b in boxes.values()) for i in range(3)]
    real = (hi[1] - lo[1], hi[2] - lo[2], hi[0] - lo[0])
    for have, want, w in zip(real, size, WORDS):
        if abs(have - want) > max(want * SIZE_ERROR, .05): out.append(f'the model is {have:.2f} m {w}, but size_m says {want}')
    if tris > most: out.append(f'{tris} triangles, and the most is {most}')
    if max(abs(lo[0] + hi[0]), abs(lo[1] + hi[1])) / 2 > .15: out.append('the model is not over its centre: put the origin in the middle of it')
    if abs(lo[2]) > .25: out.append(f'the underside is at {lo[2]:.2f} m, and should be at 0')
    if not simple: out += [f'no material called {m}' for m in KINDS[kind]['materials'] if m not in boxes]
    if 'glow_tail' in boxes and 'glow_head' in boxes and boxes['glow_tail'][0][0] + boxes['glow_tail'][1][0] > min(0, 2 * boxes['glow_head'][1][0]): out.append('it looks backwards: the front must point along +X')
    return [f'{path.name}: {x}' for x in out]


def stat_problems(row):
    out, stats = [], []
    for s in STATS:
        try: v = int(row[s])
        except (ValueError, TypeError, KeyError): v = 0
        stats.append(v)
        if not 1 <= v <= 10: out.append(f'{s} must be a whole number from 1 to 10')
    if sum(stats) > STAT_TOTAL: out.append(f'the five stats add up to {sum(stats)}, and the most is {STAT_TOTAL}')
    return out


def check_vehicle(folder, pack_id, rows):
    d = read_json(folder / 'vehicle.json'); out = []; kind = d.get('kind')
    if d.get('id') != folder.name or not re.fullmatch(r'[a-z][a-z0-9_]*', folder.name): out.append('id must match the folder name, in small letters, digits and _')
    if kind not in KINDS: return out + [f"kind must be one of: {', '.join(KINDS)}"]
    for k in ('name', 'made_with', 'licence'):
        if not isinstance(d.get(k), str) or not d[k].strip(): out.append(f'{k} is missing')
    if not isinstance(d.get('sources'), list): out.append('sources must be a list, and is empty if nothing was borrowed')
    size = d.get('size_m')
    if not (isinstance(size, list) and len(size) == 3 and all(type(v) in (int, float) and v > 0 for v in size)): return out + ['size_m must be [width, height, length]']
    out += limit_problems(kind, size)
    for key, simple in (('model', False), ('simple_model', True)):
        name = d.get(key)
        if simple and name is None:
            if kind != 'cab': out.append(f'{kind} needs a simple_model for far away')
        elif not isinstance(name, str) or Path(name).name != name: out.append(f'{key} must be the name of a file in the same folder')
        else:
            try: out += model_problems(kind, size, folder / name, simple)
            except ValueError as e: out.append(str(e))
    if kind != 'cab' and not (d.get('layers') and isinstance(d['layers'], list) and all(x in LAYERS for x in d['layers'])): out.append(f"layers must be one or more of: {', '.join(LAYERS)}")
    if kind == 'cab':
        full = f'{pack_id}:{folder.name}'; row = next((r for r in rows if r.get('id') == full), None)
        if row is None: return out + [f'cabs.csv has no row with the ID {full}']
        out += [f'cabs.csv: {x}' for x in stat_problems(row)]
        if [row.get(k) for k in SIZE] != [str(float(v)) for v in size] and [float(row.get(k) or 0) for k in SIZE] != [float(v) for v in size]: out.append('cabs.csv: the size differs from size_m')
        known = {r['trait'] for r in read_csv(CONTENT / 'cabs.csv')} | {''}
        if (row.get('trait') or '') not in known: out.append(f"cabs.csv: the trait {row['trait']!r} does not exist. Packs cannot add new ones")
    return out


def check_pack(folder):
    out = []
    try: pack = read_json(folder / 'pack.json')
    except ValueError as e: return [str(e)]
    if not re.fullmatch(r'[a-z][a-z0-9_]*', str(pack.get('id', ''))): out.append('pack.json: id must be small letters, digits and _')
    out += [f'pack.json: {k} is missing' for k in ('name', 'version', 'author', 'game_version', 'needs') if k not in pack]
    rows = read_csv(folder / 'cabs.csv') if (folder / 'cabs.csv').exists() else []
    cars = sorted(p for p in (folder / 'vehicles').glob('*') if p.is_dir())
    if not cars: out.append('there is nothing in the vehicles folder')
    for c in cars:
        try: out += [f'{c.name}: {x}' for x in check_vehicle(c, pack.get('id'), rows)]
        except (ValueError, KeyError) as e: out.append(f'{c.name}: {e}')
    return out


if __name__ == '__main__':
    if len(sys.argv) != 2: sys.exit(__doc__)
    found = check_pack(Path(sys.argv[1]))
    print('\n'.join(found) or 'All checks passed.'); sys.exit(bool(found))
