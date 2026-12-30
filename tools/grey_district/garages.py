"""Mouths of parking garages in the walls along every road, where traffic comes from and goes to.

The sizes and how close together they are stand in content/tuning.json, under traffic.garages.
"""
import math
import random

import build
from geometry import Box, Grid


def garages(blocks, clear, routes, places):
    """[x, y, z, the way out in degrees] for each. In front of it is free air, and behind it a building thick enough to hold it."""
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
                z += rng.uniform(*t['above_m'])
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
                found.append([round(v,2) for v in (fx,fy,z,yaw)])
    return found


def write(blocks, clear):
    _,routes,places = build.DATA[:3]
    found = garages(blocks,clear,routes,places)
    path = build.HERE.parents[1]/'game'/'Grey'/'garages.json'
    path.write_text('{"garages":[\n'+',\n'.join(map(str,found))+'\n]}\n')
    print(len(found),'mouths of parking garages')
