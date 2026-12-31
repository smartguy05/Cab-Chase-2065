"""Drop-off places: ledges on the walls along every road, and a pier from the nearest building to each stop.

The sizes and how close together they are stand in content/tuning.json, under dropoffs.
"""
import json
import math
import random

import build
from booths import booths, rooms
from garages import reached, wall_beside
from geometry import Box, Grid
from finds import write as write_finds
from stations import stations


def turned(yaw):
    t = math.radians(yaw)
    return math.cos(t),math.sin(t)


def ledges(blocks, clear, mouths, places, routes, stands):
    """[x, y, z, the way out in degrees]: the middle of the front edge, on top of the deck."""
    t = build.read('tuning.json')['dropoffs']
    wide,deep = t['deck_m'][0]/2,t['deck_m'][1]
    solid = Grid(blocks)
    near = Grid([Box(build.position(p),(20,20,15)) for p in places]+stands)
    size = build.read('tuning.json')['traffic']['garages']
    # A garage needs its way in, and the P above it
    taken = Grid(Box((m[0]+turned(m[3])[0]*15,m[1]+turned(m[3])[1]*15,m[2]),(15,size['mouth_m'][0]/2+2,9),m[3]) for m in mouths)
    rng = random.Random('dropoffs')
    legs = [l for l in build.legs([e for e in routes if e['kind'] == 'lane' and 'column' not in e])]
    rng.shuffle(legs)
    found,used = [],{}
    for leg in legs:
        if leg.length < 80:
            continue
        ux,uy = (leg.b[0]-leg.a[0])/leg.run,(leg.b[1]-leg.a[1])/leg.run
        for k in range(int(leg.length/t['every_m'])):
            for side in (-1,1):
                m = (k+rng.random())*t['every_m']
                x,y,z = leg.point(min(1,m/leg.length))
                z = round((z+rng.uniform(*t['above_m']))/build.FLOOR)*build.FLOOR
                wall = wall_beside((x,y,z),(-uy*side,ux*side),t['within_m'],solid)
                if not wall:
                    continue
                b,(ox,oy),half,along,off = wall
                if used.get(id(b),0) >= t['most_in_a_building'] or half < wide+1.5 or not b.centre[2]-b.half[2]+6 < z < b.centre[2]+b.half[2]-5:
                    continue
                along = max(-half+wide+1,min(half-wide-1,along))
                fx,fy = b.centre[0]+ox*off-oy*along,b.centre[1]+oy*off+ox*along
                yaw = math.degrees(math.atan2(oy,ox))
                def ahead(low, high, across, up):
                    return Box((fx+ox*(low+high)/2,fy+oy*(low+high)/2,z+up),((high-low)/2,across,4.5),yaw)
                deck,front = ahead(.2,deep,wide+.5,0),ahead(.2,deep+t['free_m'],wide+2,0)
                around = Box((fx,fy,z),(t['apart_m']/2,t['apart_m']/2,t['apart_m']/4))
                if any(solid.hits(front)) or any(clear.hits(deck)) or any(near.hits(front)) or any(taken.hits(front)) or any(taken.hits(around)):
                    continue
                # A wall all the way behind it, and not the hole of a garage
                if not all(any(solid.hits(Box((fx-ox*.5-oy*s,fy-oy*.5+ox*s,z+1.5),(.2,.2,1.2),yaw))) for s in (-wide,0,wide)):
                    continue
                taken.add(around)
                used[id(b)] = used.get(id(b),0)+1
                found.append([round(v,2) for v in (fx+ox*deep,fy+oy*deep,z,yaw)])
    return found


def piers(blocks, routes, places, stands):
    """The same for each stop, how long the way back to the building is, and whose it is. A 1 at the end: it floats, because no building is near."""
    t = build.read('tuning.json')['dropoffs']
    wide,deep = t['deck_m'][0]/2,t['deck_m'][1]
    solid,ways = Grid(blocks),Grid(stands)
    for leg in build.legs(e for e in routes if 'column' not in e):
        leg.reserve(ways)
    made = []
    for p in places:
        if p['kind'] not in ('stop','passenger_stop') or p.get('in_garage'):
            continue
        x,y,z = build.position(p)
        z -= t['below_m']
        front,back = t['gap_m'],t['gap_m']+deep
        best = None
        for deg in range(0,360,10):
            c,s = turned(deg)
            d = next((d for d in range(math.ceil(back)+1,t['longest_m']) if any(solid.hits(Box((x+c*d,y+s*d,z),(.5,1.4,1),deg)))),None)
            if d is None:
                continue
            parts = [Box((x+c*(front+back)/2,y+s*(front+back)/2,z),(deep/2,wide,2),deg),Box((x+c*(back+d-1)/2,y+s*(back+d-1)/2,z),((d-1-back)/2,1.4,2),deg)]
            if any(any(solid.hits(q)) for q in parts) or any(any(ways.hits(q)) for q in parts):
                continue
            if best is None or d < best[0]:
                best = d,deg,parts
        # The GPS has to get past it
        goal = (x,y,z+t['below_m'])
        could = reached(goal,routes,solid)
        def passed(parts):
            return not could or reached(goal,routes,Grid(blocks+parts))
        if best and passed(best[2]):
            d,deg,_ = best
            c,s = turned(deg)
            made.append([round(v,2) for v in (x+c*front,y+s*front,z,(deg+180)%360,d-back+.6)]+[p['id']])
            continue
        # No building to lead to, so it floats, with a cabin at the end of a short walk
        walk,cabin = t['float']['walk_m'],t['float']['cabin_m']
        for deg in range(0,360,10):
            c,s = turned(deg)
            end = back+walk+cabin
            parts = [Box((x+c*(front+end)/2,y+s*(front+end)/2,z+.5),((end-front)/2,wide,4),deg)]
            if not any(solid.hits(parts[0])) and not any(ways.hits(parts[0])) and passed(parts):
                made.append([round(v,2) for v in (x+c*front,y+s*front,z,(deg+180)%360,walk)]+[p['id'],1])
                break
        else:
            print('No pier for',p['id'],'because nothing fits there')
    return made


def write(blocks, clear, mouths):
    _,routes,places = build.DATA[:3]
    # Those in garages are not in DATA
    platforms,stands = stations(blocks,routes,mouths)
    painters = booths(blocks,routes,places,stands+[Box((m[0]+turned(m[3])[0]*8,m[1]+turned(m[3])[1]*8,m[2]),(12,10,7),m[3]) for m in mouths])
    stands = stands+rooms(painters)
    on_walls = ledges(blocks,clear,mouths,places+build.IN_GARAGES,routes,stands)
    at_stops = piers(blocks,routes,places,stands)
    path = build.HERE.parents[1]/'game'/'Grey'/'ledges.json'
    path.write_text('{"ledges":[\n'+',\n'.join(map(json.dumps,on_walls))+'\n],"piers":[\n'+',\n'.join(map(json.dumps,at_stops))+'\n],"platforms":[\n'+',\n'.join(map(json.dumps,platforms))+'\n],"booths":[\n'+',\n'.join(map(json.dumps,painters))+'\n]}\n')
    print(len(on_walls),'drop-off places and',len(at_stops),'piers at stops,',len(platforms)//2,'stations')
    write_finds(blocks,mouths,stands,on_walls+at_stops)
