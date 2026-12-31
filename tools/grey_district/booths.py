"""Where the respray booths stand in the grey city: each on the nearest wall to its place on the map, with its front open to the air.

The sizes stand in content/tuning.json, under booths.
"""
import math

import build
from air_way import air_way
from geometry import Box, Grid


def booths(blocks, routes, places, taken):
    """[x, y, z, the way out in degrees, 0, ID], as a pier: the middle of the front edge of the floor."""
    t = build.read('tuning.json')['booths']
    wide,deep,high = (v/2 for v in t['size_m'])
    solid,ways,near = Grid(blocks),Grid(),Grid(taken)
    for leg in build.legs(e for e in routes if 'column' not in e):
        leg.reserve(ways)
    lanes = [l for l in build.legs(routes) if l.canyon and 'column' not in l.route]
    roads = [l.point(i/40) for l in lanes if l.route.get('official') for i in range(41)]
    def straight(a, b, solid):
        n = math.ceil(math.dist(a,b)/3)+1
        return not any(any(solid.hits(Box(tuple(u+(v-u)*i/n for u,v in zip(a,b)),(3,3,2.5)))) for i in range(n+1))
    def beside(leg, at):
        return leg.point(max(0,min(1,sum((v-a)*(b-a) for v,a,b in zip(at,leg.a,leg.b))/leg.length**2)))
    def reached(at, place, solid):
        # City.py keeps a straight way from the nearest lane to the place. In the Sump it is all there is
        lane = min((beside(l,place) for l in lanes),key=lambda q: math.dist(q,place))
        if straight(at,place,solid) and straight(place,lane,solid):
            return True
        return bool(air_way(min(roads,key=lambda q: math.dist(q,at)),at,solid))
    rows,wrong = [],[]
    for p in places:
        if p['kind'] != 'respray_booth':
            continue
        x,y,z = build.position(p)
        best = None
        for deg in range(0,360,10):
            c,s = math.cos(math.radians(deg)),math.sin(math.radians(deg))
            for side in (0,-6,6,-12,12,-20,20,-30,30):
                for up in (0,-4,4,-8,8,-14,14,-21,21):
                    # Out of the front, away from the wall
                    px,py,pz = x-s*side,y+c*side,z+up
                    def at(on, half, across, tall, lift=0):
                        return Box((px+c*on,py+s*on,pz+lift),(half,across,tall),deg)
                    wall = next((d for d in range(0,t['wall_within_m']) if any(solid.hits(at(d,.5,1,1)))),None)
                    if wall is None:
                        continue
                    back = wall-.4
                    if back-2*deep-t['free_m'] < -45:
                        continue
                    middle = back-deep-.1
                    room = at(middle,deep,wide,high)
                    front = at(back-2*deep-t['free_m']/2,t['free_m']/2,t['free_wide_m']/2,high)
                    # Its back is on the wall, or a frame leads there
                    if any(solid.hits(room)) or any(solid.hits(front)) or any(ways.hits(room)) or any(near.hits(room)) or any(near.hits(front)):
                        continue
                    whole = sum(any(solid.hits(Box((px+c*(back+.6)-s*k,py+s*(back+.6)+c*k,pz+h),(.3,.3,.3),deg))) for k in (-wide+1,0,wide-1) for h in (-high+1,high-1))
                    far = math.dist((px+c*middle,py+s*middle,pz),(x,y,z))+(6-whole)*4
                    if best and far >= best[0]:
                        continue
                    hover = (px+c*(back-2*deep-6),py+s*(back-2*deep-6),pz)
                    if reached(hover,(x,y,z),Grid(blocks+[room])):
                        on = back-2*deep-.1
                        best = far,[round(v,2) for v in (px+c*on,py+s*on,pz-high,(deg+180)%360)]+[0,p['id']],whole
        if not best:
            wrong.append(f"{p['name']} ({p['id']})")
            continue
        print(f"{p['name']}: {best[0]:.0f} m, {best[2]} of 6 corners on the wall")
        rows.append(best[1])
    if wrong:
        raise SystemExit('There is no wall for '+', '.join(wrong))
    return rows


def rooms(rows):
    """What a booth takes up, and the free air before it."""
    t = build.read('tuning.json')['booths']
    out = []
    for x,y,z,yaw,*_ in rows:
        c,s = math.cos(math.radians(yaw)),math.sin(math.radians(yaw))
        long = t['size_m'][1]+t['free_m']
        on = t['free_m']-long/2
        out.append(Box((x+c*on,y+s*on,z+t['size_m'][2]/2),(long/2,t['size_m'][0]/2,t['size_m'][2]/2),yaw))
    return out
