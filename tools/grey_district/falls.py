"""The alley Behind the Falls: the houses on one side of it go, and the water comes down there. Used by rooms.py, which puts it into the city."""
import json
import math

import build
from geometry import Box, legs

WAY, LEG = 'SUM_OF_A01', 0
# Metres along the leg, and to the left of it
ALONG, AWAY = (40.6, 94.6), (6, 21)          # The shaft that the water falls in
BACK = 3                                     # How thick the wall behind it is
BASIN = 36                                   # Floor of the basin, in metres over the ground
PIPE_Y = 42                                  # Where the pipe ends
TALL = 114                                   # As high as the houses that stood there


def falls(city):
    """Rows of the city that go, blocks that come, models, and the air of the shaft."""
    water = build.read('tuning.json')['smog']['glows']['curtain']
    leg = next(l for l in legs(e for e in build.DATA[1] if e['id'] == WAY) if l.index == LEG)
    a = math.radians(leg.yaw)

    def at(t, off, z):
        return (leg.a[0]+t*math.cos(a)-off*math.sin(a), leg.a[1]+t*math.sin(a)+off*math.cos(a), z)

    def box(t0, t1, o0, o1, z0, z1):
        return Box(at((t0+t1)/2, (o0+o1)/2, (z0+z1)/2), ((t1-t0)/2, (o1-o0)/2, (z1-z0)/2), leg.yaw)
    shaft = box(ALONG[0]+.5, ALONG[1]-.5, AWAY[0]+.5, AWAY[1], BASIN, TALL-1)
    kinds = city['kinds']
    own = lambda row: abs((row[6]-leg.yaw+90) % 180-90) < .1
    gone = [row for row in city['blocks'] if kinds[row[7]] in ('tower', 'pinch') and own(row) and Box(tuple(row[:3]), tuple(row[3:6]), row[6]).overlaps(shaft)]
    narrow = [row for row in gone if kinds[row[7]] == 'pinch']
    blocks = [box(*ALONG, AWAY[1], AWAY[1]+BACK, 0, TALL), box(*ALONG, *AWAY, 0, BASIN)]
    for row in narrow:                       # What made the way narrow there is a pillar in the water now
        dx, dy = row[0]-leg.a[0], row[1]-leg.a[1]
        t, off = dx*math.cos(a)+dy*math.sin(a), -dx*math.sin(a)+dy*math.cos(a)
        blocks.append(box(t-row[4], t+row[4], off-row[4], off+row[4], BASIN, TALL))
    middle = (AWAY[0]+AWAY[1])/2
    r = lambda *v: [round(q, 2) for q in v]
    models = [['falls_main', *r(*at(PIPE_Y, water['away_m'], water['top_m']), leg.yaw), 0, ''], ['falls_basin', *r(*at(sum(ALONG)/2, middle, BASIN), leg.yaw), 0, '']]
    print(f'The Falls: {len(gone)} blocks go, {len(blocks)} come. The water comes down from', r(*at(water['along_m'][0], water['away_m'], water['foot_m'])), 'to', r(*at(water['along_m'][1], water['away_m'], water['foot_m'])))
    clear = r(*shaft.centre, *shaft.half, leg.yaw)
    return gone, blocks, models, shaft, clear
