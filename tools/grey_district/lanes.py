#!/usr/bin/env python3
"""Cuts buildings back where they stand in a lane. Run it after hides.py and rooms.py, and after everything else that adds blocks.

city.py keeps the air of each lane free, but not that of the second lane beside it, nor all of the slope before a junction,
where each way has its own height. Hideouts and rooms came later still. Of the four sides, the top and the bottom of a block
it moves the one that costs least, and only if nothing floats afterwards. Usage: lanes.py [--check]
"""
import json
import pathlib
import sys

import numpy as np

ROOT = pathlib.Path(__file__).resolve().parents[2]
GREY = ROOT / 'game/Grey'
STEP, WIDE, HIGH, AIR = 2., 2.6, 2.6, .3  # Metres between two looks, half of what flies there, and how much further back a wall goes
TOUCH = .35
read = lambda path: json.loads((ROOT / path).read_text(encoding='utf-8'))


def smooth(a, b, x):
    t = np.clip((x - a) / max(1e-6, b - a), 0, 1)
    return t * t * (3 - 2 * t)


def lanes():
    """For each lane and way: where the middle of its traffic flies, and the direction to the right. As in FCabRouteLine::RiseM and CabLane::Spot."""
    net, tune = read('content/map/routes.json'), read('content/tuning.json')
    hold, ease = tune['ramps']['rise_hold_m'], tune['ramps']['rise_ease_m']
    points = {p['id']: p for p in net['points']}
    at = lambda p: np.array([p['x'], p['y'], p['floor'] * 3.5], float)
    for line in net['lines']:
        if line['kind'] != 'lane' or 'column' in line:
            continue
        way = np.array([at(points[line['from']])] + [at(v) for v in line.get('via', [])] + [at(points[line['to']])])
        legs = np.diff(way, axis=0)
        long = np.linalg.norm(legs, axis=1)
        ends = np.r_[0, np.cumsum(long)]
        s = np.arange(1, ends[-1], STEP)
        k = np.clip(np.searchsorted(ends, s, 'right') - 1, 0, len(legs) - 1)
        middle = way[k] + legs[k] * ((s - ends[k]) / long[k])[:, None]
        rows = tune['traffic']['rows'].get(points[line['from']]['layer'], 1) if line['official'] else 1
        for sign, name in ((1, 'with'),) + (() if line['one_way'] else ((-1, 'against'),)):
            along = s if sign > 0 else ends[-1] - s
            a, b = (line.get('rise_m') or {}).get(name, (0, 0))
            if ends[-1] < 2 * ease:
                rise = a + (b - a) * smooth(hold, ends[-1] - hold, along)
            else:
                rise = a * (1 - smooth(hold, ease, along)) + b * (1 - smooth(hold, ease, ends[-1] - along))
            d = legs[k] * sign
            right = np.stack([d[:, 1], -d[:, 0], 0 * s], 1) / np.hypot(d[:, 0], d[:, 1])[:, None]
            for row in range(rows):
                yield line['id'], name, row, middle + right * ((0 if line['one_way'] else line['width_m'] / 4) + row * tune['traffic']['row_m']) + np.outer(rise, (0, 0, 1)), right


def air():
    """The same as boxes of six metres, for those who look for a place."""
    from geometry import Box
    for line, way, row, spots, right in lanes():
        for at in range(0, len(spots), 3):
            a, b = spots[at], spots[min(at + 3, len(spots) - 1)]
            d = b - a
            yield Box(tuple((a + b) / 2), (float(np.hypot(*d[:2])) / 2 + 1, WIDE + .4, HIGH + .4 + abs(float(d[2])) / 2), float(np.degrees(np.arctan2(-right[at][0], right[at][1]))), 'lane')


class City:
    """All blocks as rows of x, y, z, half sizes and yaw."""
    def __init__(self):
        self.city, self.home = json.loads((GREY / 'city.json').read_text()), json.loads((GREY / 'noodle_heights.json').read_text())
        self.n = len(self.city['blocks'])
        self.a = np.array([b[:7] for b in self.city['blocks']] + [b['centre'] + b['half'] + [b['yaw']] for b in self.home['blocks']], float)

    def local(self, i, p):
        t = np.radians(self.a[i, 6])
        d = p - self.a[i, :3]
        return np.stack([d[:, 0] * np.cos(t) + d[:, 1] * np.sin(t), -d[:, 0] * np.sin(t) + d[:, 1] * np.cos(t), d[:, 2]], 1)

    def near(self, low, high, among=None):
        a = self.a if among is None else self.a[among]
        r = np.hypot(a[:, 3], a[:, 4])
        reach = np.stack([r, r, a[:, 5]], 1)
        hit = np.where(((a[:, :3] + reach > low) & (a[:, :3] - reach < high)).all(1))[0]
        return hit if among is None else among[hit]

    def inside(self):
        """For each block in a lane: the spots in it, in its own directions, and the lanes."""
        found = {}
        for line, way, row, spots, right in lanes():
            # Piece by piece, so that few blocks are near
            along = self.near(spots.min(0) - 9, spots.max(0) + 9)
            for at in range(0, len(spots), 25):
                some, beside = spots[at:at + 25], right[at:at + 25]
                cloud = np.concatenate([some + beside * u + (0, 0, v) for u in np.linspace(-WIDE, WIDE, 5) for v in np.linspace(-HIGH, HIGH, 5)])
                for i in self.near(cloud.min(0), cloud.max(0), along):
                    q = self.local(i, cloud)
                    q = q[(np.abs(q) < self.a[i, 3:6] - .05).all(1)]
                    if len(q):
                        found.setdefault(int(i), ([], set()))
                        found[int(i)][0].append(q)
                        found[int(i)][1].add(f'{line} {way} {row}')
        return {i: (np.concatenate(q), names) for i, (q, names) in found.items()}

    def touches(self, i, j):
        """By separating lines, a hand's width apart still counts."""
        a, b = self.a[i], self.a[j]
        if abs(a[2] - b[2]) > a[5] + b[5] + TOUCH:
            return False
        s, t = np.radians(a[6]), np.radians(b[6])
        u = [np.array([np.cos(s), np.sin(s)]), np.array([-np.sin(s), np.cos(s)])]
        v = [np.array([np.cos(t), np.sin(t)]), np.array([-np.sin(t), np.cos(t)])]
        d = b[:2] - a[:2]
        return all(abs(d @ n) <= sum(h * abs(w @ n) for h, w in zip(a[3:5], u)) + sum(h * abs(w @ n) for h, w in zip(b[3:5], v)) + TOUCH for n in u + v)

    def friends(self, i):
        r = np.r_[np.hypot(*self.a[i, 3:5]), np.hypot(*self.a[i, 3:5]), self.a[i, 5]] + 1
        return [int(j) for j in self.near(self.a[i, :3] - r, self.a[i, :3] + r) if j != i and self.touches(i, j)]

    def cut(self, i, spots, floor):
        """Each way to clear the lane, the one that takes least away first."""
        was = self.a[i].copy()
        before = self.friends(i)
        ways = []
        for axis in range(3):
            for side in (1, -1):
                if floor and axis == 2 and side > 0:
                    continue  # Somebody stands on it
                edge = (spots[:, axis] * side).min() - AIR  # It may reach only this far to that side
                half = (edge + was[3 + axis]) / 2
                if half < (.5 if axis < 2 else 1):
                    continue
                new = was.copy()
                new[3 + axis] = half
                shift = np.zeros(3)
                shift[axis] = side * (half - was[3 + axis])
                t = np.radians(was[6])
                new[:3] += (shift[0] * np.cos(t) - shift[1] * np.sin(t), shift[0] * np.sin(t) + shift[1] * np.cos(t), shift[2])
                ways.append((was[3:6].prod() - new[3:6].prod(), ('length', 'width', 'height')[axis], new))
        for lost, what, new in sorted(ways, key=lambda w: w[0]):
            self.a[i] = new
            left = self.friends(i)
            # It still hangs on something, and so does everything that hung on it
            if (left or was[2] - was[5] < 1) and all(j in left or len(self.friends(j)) for j in before):
                return f'{what} {was[3:6].round(1)} to {new[3:6].round(1)}, {len(before)} neighbours, now {len(left)}'
        self.a[i] = was
        return None

    def save(self, changed):
        for i in changed:
            row = [round(float(v), 2) for v in self.a[i]]
            if i < self.n:
                self.city['blocks'][i][:7] = row
            else:
                b = self.home['blocks'][i - self.n]
                b['centre'], b['half'] = row[:3], row[3:6]
        c = self.city
        (GREY / 'city.json').write_text('{"without":' + json.dumps(c['without']) + ',"kinds":' + json.dumps(c['kinds']) + ',"blocks":[\n' + ',\n'.join(json.dumps(r, separators=(',', ':')) for r in c['blocks']) + '\n]}\n')
        if any(i >= self.n for i in changed):
            (GREY / 'noodle_heights.json').write_text(json.dumps(self.home, separators=(',', ':'), allow_nan=False))


def piers():
    """The decks at stops that reach into a lane. These are not cut: the stop has to move."""
    rows = json.loads((GREY / 'ledges.json').read_text())['piers']
    found = set()
    for line, way, row, spots, _ in lanes():
        for x, y, z, yaw, long, name, *_ in rows:
            t, d = np.radians(yaw), spots - (x, y, z)
            u, v = d[:, 0] * np.cos(t) + d[:, 1] * np.sin(t), d[:, 1] * np.cos(t) - d[:, 0] * np.sin(t)
            if ((u > -1.5) & (u < long + 1.5) & (abs(v) < 6.5) & (d[:, 2] > -3) & (d[:, 2] < 2.5)).any():
                found.add(f'{name} in {line} {way} {row}')
    return sorted(found)


def main():
    city = City()
    found = city.inside()
    for i, (spots, names) in found.items():
        print(i, city.a[i].round(1).tolist(), sorted(names))
    decks = piers()
    for one in decks:
        print('The deck at', one)
    if '--check' in sys.argv:
        sys.exit(f'{len(found)} blocks and {len(decks)} decks stand in a lane. lanes.py cuts the blocks back, and a stop has to be moved by hand' if found or decks else 0)
    was, stuck = city.a.copy(), []
    stood_on = np.array([h[:7] for name in ('hides', 'rooms') for h in json.loads((GREY / f'{name}.json').read_text()).get('houses', [])], float)
    for i, (spots, names) in found.items():
        done = city.cut(i, spots, (np.abs(stood_on - was[i]).max(1) < .02).any())
        print(i, done or 'CANNOT BE CUT')
        stuck += [] if done else [i]
    left = city.inside()
    if stuck or left:
        sys.exit(f'Nothing was saved. Cannot be cut: {stuck}, still in a lane: {sorted(left)}')
    # The same blocks are also in the lists of those who put them there
    for name in ('hides', 'rooms'):
        path = GREY / f'{name}.json'
        text = path.read_text()
        data = json.loads(text)
        for house in data.get('houses', []):
            for i in found:
                if np.abs(np.array(house[:7], float) - was[i]).max() < .02:
                    house[:6] = [round(float(v), 2) for v in city.a[i, :6]]
                    print(name, 'house', i)
        if data != json.loads(text):
            path.write_text('{' + ',\n'.join(json.dumps(k) + ':' + ('[\n' + ',\n'.join(json.dumps(v, separators=(',', ':'), ensure_ascii=False) for v in rows) + '\n]' if isinstance(rows, list) else json.dumps(rows, separators=(',', ':'), ensure_ascii=False)) for k, rows in data.items()) + '}\n')
    city.save(found)


if __name__ == '__main__':
    main()
