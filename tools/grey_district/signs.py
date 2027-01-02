#!/usr/bin/env python3
"""Finds a free place for each sign before a junction that would stand in a building. Run it after lanes.py.

Most signs stand at their usual place, so only the others are written, to game/Grey/signs.json: how many metres further from
the junction, and how many higher. Null means that there is no room. The places to try are in content/tuning.json.
Usage: signs.py [--check]
"""
import json
import sys

import numpy as np

import lanes

OUT = lanes.GREY / 'signs.json'


def main():
    tune = lanes.read('content/tuning.json')['lane_markers']
    sign, before = tune['junction_sign'], tune['junction_sign_before_m']
    lines = {line['id']: line for line in lanes.read('content/map/routes.json')['lines']}
    city = lanes.City()
    high = sign['most_rows'] * sign['row_m'] + .6  # The tallest, whatever is written on it
    wide = sign['wide_m'] + 2 * sign['air_m']
    sheet = [(u, v) for u in np.linspace(-wide / 2, wide / 2, 29) for v in np.linspace(-high / 2 - sign['air_m'], high / 2 + sign['air_m'], 19)]
    found, seen = {}, 0
    for line, way, row, spots, right in lanes.lanes():
        long = len(spots) * lanes.STEP
        if row or long < before * 1.5:
            continue
        seen += 1
        places = [(move, lift) for move in sign['move_m'] for lift in sign['lift_m'] if 10 < before + move < long - 10]
        for move, lift in places:
            back = int((before + move) / lanes.STEP)
            at = len(spots) - 1 - back if way == 'with' else back
            middle = spots[at] + (0, 0, lines[line]['height_m'] / 2 + sign['over_m'] + high / 2 + lift)
            board = np.array([middle + right[at] * u + (0, 0, v) for u, v in sheet])
            if not any((np.abs(city.local(i, board)) < city.a[i, 3:6]).all(1).any() for i in city.near(board.min(0), board.max(0))):
                break
        else:
            move = None
        if move is None or move or lift:
            found[f'{line} {way}'] = None if move is None else [move, lift]
    text = json.dumps(found, indent=1) + '\n'
    print(f'{seen} places for signs, {len(found)} move, no room for {sum(v is None for v in found.values())}')
    if '--check' in sys.argv:
        if not OUT.exists() or OUT.read_text() != text:
            sys.exit('game/Grey/signs.json is out of date: run signs.py')
    else:
        OUT.write_text(text)


if __name__ == '__main__':
    main()
