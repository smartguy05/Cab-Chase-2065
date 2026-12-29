"""Draws round every cab from above, for the damage picture on the screen. Writes game/Outlines/cabs.json.

Each cab is a list of slices from its nose to its tail: how far it reaches to the left and to the right of its middle,
for the whole cab and for its cabin. All numbers are shares of its length."""
import json
import struct
import sys
from pathlib import Path

import numpy as np

REPO = Path(__file__).resolve().parents[2]
SLICES = 48
CABIN = .78  # The cabin is what stands higher than this share of the roof


def triangles(path):
    data = path.read_bytes()
    size = struct.unpack('<I', data[12:16])[0]
    doc, blob = json.loads(data[20:20+size]), data[28+size:]

    def read(i):
        a = doc['accessors'][i]
        view = doc['bufferViews'][a['bufferView']]
        kind = {5121: 'u1', 5123: '<u2', 5125: '<u4', 5126: '<f4'}[a['componentType']]
        wide = {'SCALAR': 1, 'VEC3': 3}[a['type']]
        start = view.get('byteOffset', 0)+a.get('byteOffset', 0)
        return np.frombuffer(blob, kind, a['count']*wide, start).reshape(-1, wide)
    out = []
    for node in doc['nodes']:
        if 'mesh' in node:
            if set(node) & {'matrix', 'rotation', 'scale', 'translation'}:
                raise SystemExit(f'{path.name}: its parts are moved, which this tool cannot read')
            for part in doc['meshes'][node['mesh']]['primitives']:
                out.append(read(part['attributes']['POSITION'])[read(part['indices'])[:, 0]].reshape(-1, 3, 3))
    return np.concatenate(out).astype(float)


def smooth(slices):
    """Without door handles and other small bumps."""
    out = []
    for k in range(len(slices)):
        near = slices[max(0, k-2):k+3]
        out.append([round(sorted(one[side] for one in near)[len(near)//2], 4) for side in (0, 1)])
    return out


def outline(tris):
    # Points all over each triangle. glTF: x towards the nose of the cab, y up, z to its right
    n = 7
    w = np.array([(i/n, j/n, 1-(i+j)/n) for i in range(n+1) for j in range(n+1-i)])
    points = np.einsum('kc,tcd->tkd', w, tris).reshape(-1, 3)
    low, high = points.min(0), points.max(0)
    length = high[0]-low[0]
    row = np.clip(((high[0]-points[:, 0])/length*SLICES).astype(int), 0, SLICES-1)
    middle = (low[2]+high[2])/2

    def reach(which):
        slices = []
        for k in range(SLICES):
            z = (points[which & (row == k), 2]-middle)/length
            slices.append([round(float(-z.min()), 4), round(float(z.max()), 4)] if len(z) else None)
        return slices
    # Only the part of the cabin around the middle, without fins and vents behind it
    cabin = reach(points[:, 1] > low[1]+CABIN*(high[1]-low[1]))
    first = last = min((k for k in range(SLICES) if cabin[k]), key=lambda k: abs(k-SLICES/2))
    while first and cabin[first-1]:
        first -= 1
    while last < SLICES-1 and cabin[last+1]:
        last += 1
    return {'body': smooth(reach(np.ones(len(points), bool))),
            'cabin': [None]*first+smooth(cabin[first:last+1])+[None]*(SLICES-1-last)}


def main():
    out = {}
    for path in sorted((REPO/'tools/vehicles/cabs').glob('*/cab_*_body_v01.glb')):
        out[path.parent.name] = outline(triangles(path))
    if not all(None not in one['body'] for one in out.values()) or len(out) < 7:
        raise SystemExit('A cab is missing, or has a gap in it')
    (REPO/'game/Outlines/cabs.json').write_text(json.dumps(out, separators=(',', ':'))+'\n')
    print(', '.join(out))


if __name__ == '__main__':
    sys.exit(main())
