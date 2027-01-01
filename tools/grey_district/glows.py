"""Where the lit landmarks of the Sump stand: each on the nearest wall to its place on the map with enough room for its front, from tools/rooms/sump.py.

The sizes stand in content/tuning.json, under smog.glows. Run it after city.py, if the city has changed.
"""
import json
import math

import build
from finds import grey, standing_there
from geometry import Box, Grid
from landmarks import all_ways


# The front of each: its model, how wide and high it is, how far above its middle the sign hangs, and how far it stands out before the sign's own wall
FRONTS = {'landmark_sump_01':('sump_onair',20,14,2.6,0),'landmark_sump_02':('sump_pictures',30,20,2.9,0),'landmark_sump_03':('sump_carpark',16,20,-.3,2.2),
          'landmark_sump_06':('sump_post',16,14,2.9,-.2),'landmark_sump_07':('sump_store',42,26,3.5,0)}
DEEP = 2.4                                    # What stands solid before the wall. The car park is 5 m deep

OVER_THE_DOOR = {'landmark_sump_07':('hidden_sump_06',2.5,-6.9)}     # A hidden thing that hangs on a front: how far out, and how far above its middle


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
            for more in (0,-6,6,-12,12,-20,20,-30,30,-42,42):
                for up in (0,5,-5,10,-10,16,-16,24,34):
                    k,z = max(-room,min(room,uv[1-i]+more)),max(low,min(top,at[2]+up))
                    out.append(((b.centre[0]+n[0]*s*b.half[i]+t[0]*k,b.centre[1]+n[1]*s*b.half[i]+t[1]*k,z),math.degrees(math.atan2(n[1]*s,n[0]*s))))
    return sorted(out,key=lambda o: math.dist(o[0],at))


def main():
    blocks,taken = standing_there()
    solid,busy,ways = Grid(blocks),Grid(taken),all_ways()
    for name in ('hides','rooms','alleys'):
        for row in grey(name)['clear']:
            busy.add(Box(tuple(row[:3]),tuple(row[3:6]),row[6]))
    finds = grey('finds')['finds']
    for row in finds:
        if row[0] in (v[0] for v in OVER_THE_DOOR.values()):
            continue
        busy.add(Box(tuple(row[1:4]),(3,3,3)))
    before = {row[0]:tuple(row[1:]) for row in grey('glows')['glows']}
    sizes = build.read('tuning.json')['smog']['glows']['size_m']
    rows,wrong,models,clear,body = [],[],[],[],[]
    for p in build.read('map/places.json')['places']:
        if p['kind'] != 'landmark' or 'glow' not in p:
            continue
        at,(wide,high) = build.position(p),sizes[p['id']]
        found = None
        if p['glow'] == 'many':
            # The wheel stands free, seen from as many sides as there are. It may not touch anything while it turns
            tries = sorted(((at[0]+x,at[1]+y,at[2]+z,yaw) for x in range(-60,61,6) for y in range(-60,61,6) for z in range(-24,37,6) for yaw in range(0,180,15)),key=lambda q: math.dist(q[:3],at))
            tries.insert(0,before.get(p['id'],tries[0]))      # Where it turned before, if it still can
            found = next((q for q in tries if q[2] > high/2+4 and not any(solid.hits(Box(q[:3],(4,wide/2+2,high/2+2),q[3])))),None)
        else:
            model,wide,high,up,out = FRONTS[p['id']]
            # Near its place, and with much air before it: 10 m more of that are worth 8 m further away
            tries = sorted(((math.dist(w[0],at)-.8*air,air,w) for air in (40,26,20,12) for w in walls((at[0],at[1],at[2]-up),solid,(wide/2+.3,high/2+.3))),key=lambda q: q[0])
            for _,air,((x,y,z),yaw) in tries:
                c,s = math.cos(math.radians(yaw)),math.sin(math.radians(yaw))
                # Free before it, so that it can be seen
                room,front = Box((x+c*(air/2+.2),y+s*(air/2+.2),z),(air/2,wide/2*.7,high/2*.7),yaw),Box((x+c*6.2,y+s*6.2,z),(6,wide/2,high/2),yaw)
                if not any(solid.hits(room)) and not any(any(g.hits(front)) for g in (solid,busy,ways)):
                    found = (x+c*out,y+s*out,z+up,yaw)
                    r = lambda *v: [round(q,2) for q in v]
                    deep = 5 if out > 1 else DEEP
                    models.append([model,*r(x,y,z,(yaw+180) % 360),0,1])
                    if p['id'] in OVER_THE_DOOR:
                        it,far,above = OVER_THE_DOOR[p['id']]
                        next(row for row in finds if row[0] == it)[1:] = r(x+c*far,y+s*far,z+above,yaw % 360)
                    clear.append(r(x+c*3,y+s*3,z,3.2,wide/2,high/2,yaw))
                    body.append(r(x+c*deep/2,y+s*deep/2,z,deep/2,wide/2,high/2,yaw))
                    break
        if not found:
            wrong.append(p['name'])
            continue
        rows.append([p['id']]+[round(v,2) for v in (*found[:3],found[3]%360)])
        print(f"{p['name']}: {math.dist(found[:3],at):.0f} m from its place on the map, {air if p['glow'] != 'many' else '-'} m of air, {rows[-1][1:]}")
    if wrong:
        raise SystemExit('There is no room for '+', '.join(wrong))
    (build.HERE.parents[1]/'game'/'Grey'/'finds.json').write_text('{"finds":[\n'+',\n'.join(map(json.dumps,finds))+'\n]}\n')
    (build.HERE.parents[1]/'game'/'Grey'/'glows.json').write_text('{'+',\n'.join(f'"{name}":[\n'+',\n'.join(map(json.dumps,some))+'\n]' for name,some in (('glows',rows),('models',models),('clear',clear),('solid',body)))+'}\n')


if __name__ == '__main__':
    main()
