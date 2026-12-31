"""Where the small hidden things are in the grey city: the nearest wall or roof to the place on the map that a cab can get to.

Only the sets under finds.sets in content/tuning.json. The murals are on walls that were chosen by hand.
"""
import json
import math

import build
from air_way import air_way
from booths import rooms
from geometry import Box, Grid


def spots(p, solid, high):
    """Walls near a place, or roofs, from the nearest: the point, and the way out of the wall in degrees."""
    at,out = build.position(p),[]
    for b in {id(b):b for b in solid.hits(Box(at,(130,130,160)))}.values():
        low,top = b.centre[2]-b.half[2],b.centre[2]+b.half[2]
        dx,dy = at[0]-b.centre[0],at[1]-b.centre[1]
        u,v = (dx*a+dy*c for a,c in b.axes)
        if high:
            if min(b.half[:2]) > 5:
                u,v = (max(3-h,min(h-3,k)) for k,h in zip((u,v),b.half))
                out.append(((b.centre[0]+u*b.axes[0][0]+v*b.axes[1][0],b.centre[1]+u*b.axes[0][1]+v*b.axes[1][1],top),b.yaw))
            continue
        z = max(low+3,min(top-4,at[2]))
        if top-low < 8:
            continue
        for i,s in ((0,1),(0,-1),(1,1),(1,-1)):
            wide = b.half[1-i]
            if wide < 4:
                continue
            along = max(3-wide,min(wide-3,(u,v)[1-i]))
            # Also a little further along, where something else may be in the way
            for more in (0,-9,9,-20,20):
                k = along+more
                if abs(k) > wide-3:
                    continue
                n,t = b.axes[i],b.axes[1-i]
                out.append(((b.centre[0]+n[0]*s*b.half[i]+t[0]*k,b.centre[1]+n[1]*s*b.half[i]+t[1]*k,z),math.degrees(math.atan2(n[1]*s,n[0]*s))))
    return sorted(out,key=lambda o: math.dist(o[0],at))


def write(blocks, mouths, stands, ledges):
    t = build.read('tuning.json')['finds']
    solid = Grid(blocks)
    # From anything that a cab flies through. There are no official lanes in the Sump
    ways = [l.point(i/20) for l in build.legs(e for e in build.DATA[1] if e['kind'] not in ('freight','train','air')) for i in range(21)]
    def reached(at):
        return bool(air_way(min(ways,key=lambda q: math.dist(q,at)),at,solid))
    rooms = [Box(**r) for key in build.DATA[0] for r in build.build(key)['rooms']]
    busy = Grid(rooms+stands+[Box(m[:3],(14,14,8)) for m in mouths]+[Box(l[:3],(9,9,7)) for l in ledges])
    rows,far,wrong = [],[],[]
    for p in build.read('map/places.json')['places']:
        if p['kind'] != 'hidden' or p['set'] not in t['sets']:
            continue
        high = t['sets'][p['set']]['on'] == 'roof'
        for (x,y,z),yaw in spots(p,solid,high)[:600]:
            c,s = math.cos(math.radians(yaw)),math.sin(math.radians(yaw))
            room = Box((x,y,z+7),(3,3,6.9),yaw) if high else Box((x+c*5.2,y+s*5.2,z+1),(5,3.5,3.5),yaw)
            # Where a cab hangs to take it
            hover = (x+c*t['hover_m'],y+s*t['hover_m'],z+1.5) if not high else (x,y,z+t['mast_m']+4)
            if any(solid.hits(room)) or any(busy.hits(room)) or not reached(hover):
                continue
            busy.add(room)
            rows.append([p['id']]+[round(v,2) for v in (x,y,z,yaw%360)])
            far.append((math.dist((x,y,z),build.position(p)),p['name']))
            break
        else:
            wrong.append(f"{p['id']} ({p['name']})")
    if wrong:
        raise SystemExit('No wall or roof that a cab can reach is near '+', '.join(wrong))
    path = build.HERE.parents[1]/'game'/'Grey'/'finds.json'
    path.write_text('{"finds":[\n'+',\n'.join(map(json.dumps,rows))+'\n]}\n')
    print(len(rows),'hidden things. The furthest from its place on the map:',', '.join(f'{n} {d:.0f} m' for d,n in sorted(far)[-3:]))


def grey(name):
    return json.loads((build.HERE.parents[1]/'game'/'Grey'/(name+'.json')).read_text())


def city_again():
    """The city as it was built last: its blocks, the decks on it and the ledges."""
    city,old = grey('city'),grey('ledges')
    blocks = [Box(tuple(r[:3]),tuple(r[3:6]),r[6],city['kinds'][r[7]]) for r in city['blocks']]+[Box(**b) for b in grey('noodle_heights')['blocks']]
    decks = [Box((r[0],r[1],r[2]+2),(16,62,8),r[3]) for r in old['platforms']]
    decks += rooms(old['booths'])
    return blocks,decks,old['ledges']+old['piers']


def standing_there():
    blocks,decks,ledges = city_again()
    return blocks,decks+[Box(l[:3],(9,9,7)) for l in ledges]


def again():
    blocks,decks,ledges = city_again()
    write(blocks,grey('garages')['garages'],decks,ledges)


if __name__ == '__main__':
    again()
