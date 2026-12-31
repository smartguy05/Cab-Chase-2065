"""Where the lit landmarks of the Sump hang in the grey city, until their real models are there: each on the nearest wall to its place on the map with enough room for it.

The sizes stand in content/tuning.json, under smog.glows. Run it after city.py, if the city has changed.
"""
import json
import math

import build
from finds import grey, standing_there
from geometry import Box, Grid


def walls(at, solid, half):
    """Points on walls that are wide enough, from the nearest, and the way out in degrees."""
    out = []
    for b in {id(b):b for b in solid.hits(Box(at,(110,110,60)))}.values():
        dx,dy = at[0]-b.centre[0],at[1]-b.centre[1]
        uv = [dx*a+dy*c for a,c in b.axes]
        low,top = b.centre[2]-b.half[2]+half[1],b.centre[2]+b.half[2]-half[1]
        if low > top:
            continue
        for i,s in ((0,1),(0,-1),(1,1),(1,-1)):
            room = b.half[1-i]-half[0]
            if room < 0:
                continue
            n,t = b.axes[i],b.axes[1-i]
            for more in (0,-6,6,-12,12,-20,20):
                for up in (0,5,-5,10,-10,16):
                    k,z = max(-room,min(room,uv[1-i]+more)),max(low,min(top,at[2]+up))
                    out.append(((b.centre[0]+n[0]*s*b.half[i]+t[0]*k,b.centre[1]+n[1]*s*b.half[i]+t[1]*k,z),math.degrees(math.atan2(n[1]*s,n[0]*s))))
    return sorted(out,key=lambda o: math.dist(o[0],at))


def main():
    blocks,taken = standing_there()
    solid,busy = Grid(blocks),Grid(taken)
    sizes = build.read('tuning.json')['smog']['glows']['size_m']
    rows,wrong = [],[]
    for p in build.read('map/places.json')['places']:
        if p['kind'] != 'landmark' or 'glow' not in p:
            continue
        at,(wide,high) = build.position(p),sizes[p['id']]
        found = None
        if p['glow'] == 'many':
            # The wheel stands free, seen from as many sides as there are. It may not touch anything while it turns
            tries = sorted(((at[0]+x,at[1]+y,at[2]+z,yaw) for x in range(-60,61,6) for y in range(-60,61,6) for z in range(-24,37,6) for yaw in range(0,180,15)),key=lambda q: math.dist(q[:3],at))
            found = next((q for q in tries if q[2] > high/2+4 and not any(solid.hits(Box(q[:3],(4,wide/2+2,high/2+2),q[3])))),None)
        else:
            for (x,y,z),yaw in walls(at,solid,(wide/2+1,high/2+1)):
                c,s = math.cos(math.radians(yaw)),math.sin(math.radians(yaw))
                # Free before it, so that it can be seen
                room = Box((x+c*7.7,y+s*7.7,z),(7.5,wide/2,high/2),yaw)
                if not any(solid.hits(room)) and not any(busy.hits(room)):
                    found = (x,y,z,yaw)
                    break
        if not found:
            wrong.append(p['name'])
            continue
        rows.append([p['id']]+[round(v,2) for v in (*found[:3],found[3]%360)])
        print(f"{p['name']}: {math.dist(found[:3],at):.0f} m from its place on the map, {rows[-1][1:]}")
    if wrong:
        raise SystemExit('There is no room for '+', '.join(wrong))
    (build.HERE.parents[1]/'game'/'Grey'/'glows.json').write_text('{"glows":[\n'+',\n'.join(map(json.dumps,rows))+'\n]}\n')


if __name__ == '__main__':
    main()
