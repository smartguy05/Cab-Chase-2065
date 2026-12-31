"""Mouths of parking garages in the walls along every road, where traffic comes from and goes to.

The sizes and how close together they are stand in content/tuning.json, under traffic.garages.
"""
import math
import random

import build
from air_way import air_way
from geometry import Box, Grid


BACK = 3.       # Metres of wall left round a room


def garages(blocks, clear, routes, places):
    """[x, y, z, the way out in degrees] for each, and its building. In front of it is free air, and behind it a building thick enough to hold it."""
    t = build.read('tuning.json')['traffic']['garages']
    wide,high,deep = (v/2 for v in t['mouth_m'])
    solid = Grid(blocks)
    near = Grid(Box(build.position(p),(20,20,15)) for p in places)
    rng = random.Random('garages')
    legs = [l for l in build.legs([e for e in routes if e['kind'] == 'lane' and 'column' not in e])]
    rng.shuffle(legs)
    found,taken,used = [],Grid(),{}
    for leg in legs:
        if leg.length < 80:
            continue
        ux,uy = (leg.b[0]-leg.a[0])/leg.run,(leg.b[1]-leg.a[1])/leg.run
        for k in range(int(leg.length/t['every_m'])):
            for side in (-1,1):
                m = (k+rng.random())*t['every_m']
                x,y,z = leg.point(min(1,m/leg.length))
                z = round((z+rng.uniform(*t['above_m']))/build.FLOOR)*build.FLOOR
                nx,ny = -uy*side,ux*side
                # The first wall to this side
                wall = None
                for far in range(26,int(t['within_m'])+1,3):
                    probe = Box((x+nx*far,y+ny*far,z),(1.5,1.5,1),0)
                    hit = next(iter(solid.hits(probe)),None)
                    if hit:
                        wall = hit,far
                        break
                if not wall or wall[0].kind != 'tower' or used.get(id(wall[0]),0) >= t['most_in_a_building']:
                    continue
                b = wall[0]
                # Its face towards the road, and where along that face
                best = None
                for axis,(ax,ay) in enumerate(b.axes):
                    for sign in (-1,1):
                        ox,oy = ax*sign,ay*sign
                        towards = -(ox*nx+oy*ny)
                        if best is None or towards > best[0]:
                            best = towards,axis,ox,oy
                towards,axis,ox,oy = best
                across = b.half[1-axis]
                if towards < .8 or across < wide+2 or b.half[axis] < 9 or not b.centre[2]-b.half[2]+high+2 < z < b.centre[2]+b.half[2]-high-3:
                    continue
                sx,sy = -oy,ox
                px,py = x+nx*wall[1],y+ny*wall[1]
                along = (px-b.centre[0])*sx+(py-b.centre[1])*sy
                along = max(-across+wide+1.5,min(across-wide-1.5,along))
                fx = b.centre[0]+ox*b.half[axis]+sx*along
                fy = b.centre[1]+oy*b.half[axis]+sy*along
                yaw = math.degrees(math.atan2(oy,ox))
                front = Box((fx+ox*(t['free_m']/2+.3),fy+oy*(t['free_m']/2+.3),z),(t['free_m']/2,wide+2,high+2),yaw)
                frame = Box((fx+ox*(deep+.3),fy+oy*(deep+.3),z),(deep,wide+1,high+1),yaw)
                around = Box((fx,fy,z),(t['apart_m']/2,)*2+(t['apart_m']/4,))
                if any(solid.hits(front)) or any(clear.hits(frame)) or any(near.hits(front)) or any(taken.hits(around)):
                    continue
                taken.add(around)
                used[id(b)] = used.get(id(b),0)+1
                found.append(([round(v,2) for v in (fx,fy,z,yaw)],b))
    return found


def room(mouth, size, more=0.):
    """The air inside an open garage, and so much more on every side but the front."""
    x,y,z,yaw = mouth
    wide,high,deep = size
    c,s = math.cos(math.radians(yaw)),math.sin(math.radians(yaw))
    far = (deep+more)/2
    return Box((x-c*far,y-s*far,z),(far,wide/2+more,high/2+more),yaw,'clear','garage')


def opened(found, solid):
    """Which of them a player can fly into: where the building is thick enough, and not too close together."""
    t = build.read('tuning.json')['traffic']['garages']
    size,chosen = t['room_m'],[]
    for i,(mouth,b) in enumerate(found):
        r = room(mouth,size,BACK)
        # Along the building's own sides
        c,s = b.axes[0]
        for corner in ((u,v) for u in (-1,1) for v in (-1,1)):
            dx = r.centre[0]+corner[0]*r.half[0]*r.axes[0][0]+corner[1]*r.half[1]*r.axes[1][0]-b.centre[0]
            dy = r.centre[1]+corner[0]*r.half[0]*r.axes[0][1]+corner[1]*r.half[1]*r.axes[1][1]-b.centre[1]
            if abs(dx*c+dy*s) > b.half[0]+.1 or abs(dy*c-dx*s) > b.half[1]+.1:
                break
        else:
            low,high = b.centre[2]-b.half[2],b.centre[2]+b.half[2]
            # Two buildings may stand in each other
            alone = all(h is b for h in solid.hits(room(mouth,size)))
            if alone and mouth[2]-size[1]/2-BACK > low and mouth[2]+size[1]/2+BACK < high and all(math.dist(mouth[:3],found[j][0][:3]) >= t['open_apart_m'] for j in chosen):
                chosen.append(i)
    return chosen


def hollow(b, rooms):
    """The same building as boxes with these rooms in it. No two rooms are at the same height."""
    c,s = b.axes[0]
    parts,foot = [],b.centre[2]-b.half[2]
    def part(u0,u1,v0,v1,z0,z1):
        u,v = (u0+u1)/2,(v0+v1)/2
        parts.append(Box((b.centre[0]+u*c-v*s,b.centre[1]+u*s+v*c,(z0+z1)/2),((u1-u0)/2,(v1-v0)/2,(z1-z0)/2),b.yaw,b.kind,b.source,b.segment))
    a,d = b.half[:2]
    for r in sorted(rooms,key=lambda r: r.centre[2]):
        dx,dy = r.centre[0]-b.centre[0],r.centre[1]-b.centre[1]
        u,v = dx*c+dy*s,dy*c-dx*s
        p,q = (r.half[0],r.half[1]) if abs(r.axes[0][0]*c+r.axes[0][1]*s) > .5 else (r.half[1],r.half[0])
        u0,u1,v0,v1 = max(-a,u-p),min(a,u+p),max(-d,v-q),min(d,v+q)
        z0,z1 = r.centre[2]-r.half[2],r.centre[2]+r.half[2]
        part(-a,a,-d,d,foot,z0)
        for some in ((-a,u0,-d,d),(u1,a,-d,d),(u0,u1,-d,v0),(u0,u1,v1,d)):
            if some[1]-some[0] > .05 and some[3]-some[2] > .05:
                part(*some,z0,z1)
        foot = z1
    part(-a,a,-d,d,foot,b.centre[2]+b.half[2])
    return parts


def reached(at, routes, solid):
    """Whether the GPS gets there from the nearest road."""
    ways = [l for l in build.legs([e for e in routes if e['kind'] == 'lane' and e.get('official') and 'column' not in e])]
    road = min((l.point(i/40) for l in ways for i in range(41)),key=lambda q: math.dist(q,at))
    return bool(air_way(road,at,solid))


def write(blocks, clear):
    """Gives the blocks with the rooms cut into them."""
    _,routes,places = build.DATA[:3]
    found = garages(blocks,clear,routes,places)
    solid = Grid(blocks)
    chosen = opened(found,solid)
    size = build.read('tuning.json')['traffic']['garages']['room_m']
    rooms = {}
    for i in sorted(chosen,key=lambda i: found[i][0][2]):
        mine = rooms.setdefault(id(found[i][1]),[])
        if mine and found[i][0][2]-mine[-1].centre[2] < size[1]+2*BACK:
            chosen.remove(i)
            continue
        mine.append(room(found[i][0],size))
    blocks = [h for b in blocks for h in (hollow(b,rooms[id(b)]) if rooms.get(id(b)) else [b])]
    # Where passengers wait inside one, it has to be there, and the GPS has to find the way
    solid = Grid(blocks)
    for p in build.IN_GARAGES:
        at = build.position(p)
        near = min((found[i][0] for i in chosen),key=lambda m: math.dist(m[:3],at))
        if math.dist(near[:3],at) > 8:
            c,s = math.cos(math.radians(near[3])),math.sin(math.radians(near[3]))
            raise SystemExit(f"{p['id']} is in no open garage. The nearest has its place at {near[0]-4*c:.1f} {near[1]-4*s:.1f} floor {near[2]/build.FLOOR:.0f}")
        if not reached(at,routes,solid):
            raise SystemExit(f"The GPS finds no way to {p['id']}")
    found = [m+[1] if i in set(chosen) else m for i,(m,_) in enumerate(found)]
    path = build.HERE.parents[1]/'game'/'Grey'/'garages.json'
    path.write_text('{"garages":[\n'+',\n'.join(map(str,found))+'\n]}\n')
    print(len(found),'mouths of parking garages,',len(chosen),'of them open')
    return blocks
