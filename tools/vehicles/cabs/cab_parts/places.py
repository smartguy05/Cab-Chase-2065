#!/usr/bin/env python3
"""Writes content/gear.json: where each accessory sits on each cab, from signs/*.json, which sockets.py made.

A row is [x, y, z, turn about x, about y, about z, scale]: metres and degrees on the model of the cab, x forwards, y to the left, z up,
turned about its own fixed axes in that order, as in Blender. Run it after sockets.py."""
import csv, json, pathlib
HERE = pathlib.Path(__file__).resolve().parent
CONTENT = HERE.parents[3] / 'content'

with open(CONTENT / 'accessories.csv', encoding='utf-8') as file:
    known = [row['id'] for row in csv.DictReader(file)]
lines = []
for sheet in sorted((HERE / 'signs').glob('*.json')):
    spots = json.loads(sheet.read_text())
    rows = [f'  "{name}": {json.dumps([[round(v, 4) for v in (*one["metres"], *one["xyz_degrees"], one["scale"])] for one in spots[name]])}' for name in known if name in spots]
    lines.append(f' "{sheet.stem}": {{\n' + ',\n'.join(rows) + '\n }')
(CONTENT / 'gear.json').write_text('{\n' + ',\n'.join(lines) + '\n}\n', encoding='utf-8')
print(len(lines), 'cabs')
