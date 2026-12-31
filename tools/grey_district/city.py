"""Build the whole city in grey: all districts, every tower down to the old ground, and ordinary towers between them.

The district that the game flies in keeps its own file. This one holds the rest, as short rows to keep it small.
"""
import json
import math
import random
import sys
from collections import Counter

import build
from air_way import air_way
from geometry import Box, Grid, legs
from dropoffs import write as write_dropoffs
from garages import write as write_garages
from parks import parks
from standing import allowed, carry, own, tower

sys.path.append(str(build.CONTENT/'map'))
import map_shapes

NET = build.read('map/routes.json')

GROUND_THICK = 2.
STOP_ROOM = 40  # Metres to each side of a stop in the district that the game flies in
CELL = 75       # Metres between ordinary towers
EDGE = 2450
COLUMN = 24     # Half the open square round a column between two layers
DROP = 110      # Half the open square round the Drop
MOST = 800.     # No block is longer
BEAMS = {'landmark_middles_02': (190,92)}    # Which way a beam leads from a place, and how far
KINDS = ('tower', 'wall', 'cover', 'ledge', 'landmark', 'pinch', 'ground', 'park')


def column_room(line):
    """The air that a column between two layers needs: the level ways to and from it, with their heights, and the column itself."""
    way = map_shapes.path_of(NET)(line)
    side = math.radians(line['column']['towards_deg'])
    out = line['column']['out_m']
    x,y = way[0][0]+out*math.cos(side),way[0][1]+out*math.sin(side)
    low,high = sorted((way[0][2],way[-1][2]))
    rise = max(abs(v) for ends in line.get('rise_m',{'':[0]}).values() for v in ends)
    level = [dict(id=line['id'],kind='lane',width_m=60,height_m=line['height_m']+2*rise+4,path=[p,(x,y,p[2])]) for p in (way[0],way[-1])]
    return legs(level),Box((x,y,(low+high)/2),(COLUMN,COLUMN,(high-low)/2+30),side*180/math.pi,'clear',line['id'])


def keep_clear(home='noodle_heights'):
    buildings = Grid(Box(**b) for b in build.build(home)['blocks'])
    """Everything that flies, with more room than inside a district: junctions, columns, locks and the Drop."""
    _,routes,places = build.DATA[:3]
    grid,extra = Grid(),Grid()
    # The map only gives the foot and the top of a column
    for leg in legs(e for e in routes if 'column' not in e):
        leg.reserve(grid)
    def keep(box):
        grid.add(box)
        extra.add(box)
    top = 1000*build.FLOOR
    keep(Box((0,0,top/2),(DROP,DROP,top/2),0,'clear','drop'))
    ends = {}
    for e in routes:
        if 'column' in e and e['kind'] != 'air':
            level,shaft = column_room(e)
            keep(shaft)
            for leg in level:
                leg.reserve(grid)
                leg.reserve(extra)
        elif e['kind'] in ('lane','street','ramp'):
            for p in (e['path'][0],e['path'][-1]):
                ends[tuple(p)] = ends.get(tuple(p),0)+1
    for p,n in ends.items():
        if n > 1:
            keep(Box(p,(90,90,24),0,'clear','junction'))
    ways = build.read('map/freight_ways.json')['ways']
    g = build.read('tuning.json')['giants']['locks']['frame_m']
    for w in ways:
        # After a lock a ship flies the same bends at another level
        for z in {f*build.FLOOR for f in (w['floor'],*(k['to_floor'] for k in w.get('locks',())))}:
            around = [(b['x'],b['y'],z) for b in w['bends']]
            for leg in legs([dict(w,path=around+around[:1],kind='freight',width_m=60,height_m=40)]):
                leg.reserve(grid)
            for b in around:
                grid.add(Box(b,(75,75,30),0,'clear',w['id']))
        for lock in w.get('locks',()):
            i = lock['after_bend']-1
            a,b = w['bends'][i],w['bends'][(i+1)%len(w['bends'])]
            zs = [f*build.FLOOR for f in (w['floor'],*(k['to_floor'] for k in w['locks']))]
            # Anywhere on the straight piece, because the game finds the shaft's place along it
            mid = ((a['x']+b['x'])/2,(a['y']+b['y'])/2,(min(zs)+max(zs))/2)
            keep(Box(mid,(math.dist((a['x'],a['y']),(b['x'],b['y']))/2,g['wide'],(max(zs)-min(zs))/2+30),
                     math.degrees(math.atan2(b['y']-a['y'],b['x']-a['x'])),'clear',w['id']))
    for e in routes:
        if e['kind'] == 'train':
            # A train cuts the corner of a bend, and each car swings out a little
            for x,y,z in e['path'][:-1]:
                grid.add(Box((x,y,z),(26,26,e['height_m']/2),0,'clear',e['id']))
    lanes = [leg for leg in legs(routes) if leg.canyon and 'column' not in leg.route]
    roads = [leg for leg in legs(e for e in routes if e['kind'] in ('lane','street','ramp') and 'column' not in e)]
    around = build.bounds(build.DATA[0][home])
    for p in places:
        at = build.position(p)
        r = p.get('across_m',12)/2+4
        grid.add(Box(at,(r,r,8),0,'clear',p['id']))
        if p['kind'] in ('stop','passenger_stop','garage','respray_booth'):
            # Room to come and go, and a straight way from the nearest lane
            keep(Box(at,(18,18,10),0,'clear',p['id']))
            def nearest(leg):
                t = sum((v-a)*(b-a) for v,a,b in zip(at,leg.a,leg.b))/leg.length**2
                return leg.point(max(0,min(1,t)))
            def reach(lane, wide, high, *grids):
                if math.dist(lane,at) > 1:
                    for leg in legs([dict(id=p['id'],kind='air',width_m=wide,height_m=high,path=[at,lane])]):
                        for g in grids:
                            leg.reserve(g)
            reach(min(map(nearest,lanes),key=lambda q: math.dist(q,at)),14,10,grid,extra)
            if all(l <= v <= h for v,(l,h) in zip(at,around)):
                # What holds up this district was added later. The GPS needs room to find its way between its buildings
                grid.add(Box(at,(STOP_ROOM,STOP_ROOM,20),0,'clear',p['id']))
                for some in (roads,lanes):
                    road = min(map(nearest,some),key=lambda q: math.dist(q,at))
                    way = [road,at] if math.dist(road,at) < 20 else air_way(road,at,buildings)
                    for leg in legs([dict(id=p['id'],kind='air',width_m=16,height_m=16,path=way)]):
                        leg.reserve(grid)
    return grid,extra


def around(clear, x, y, a, b, yaw, low, high):
    """Everything that flies through this part of a tower."""
    if high <= low:
        return []
    whole = Box((x,y,(low+high)/2),(a,b,(high-low)/2),yaw)
    return list({id(h):h for h in clear.hits(whole)}.values())


def generate(home):
    clear,extra = keep_clear(home)
    districts = build.DATA[0]
    built = {key:build.build(key) for key in districts}
    # Places with a real model, such as the garage, stay free of towers
    for scene in built.values():
        for r in scene['rooms']:
            for grid in (clear,extra):
                grid.add(Box(**r))
    blocks = [Box((0,0,-GROUND_THICK/2),(2600,2600,GROUND_THICK/2),0,'ground','ground')]
    kept = []       # The district that the game flies in has its own file, and stays as it is
    for key,d in districts.items():
        low = build.bounds(d)[2][0]
        for r in built[key]['blocks']:
            b = Box(**r)
            x,y,z = b.centre
            foot = z-b.half[2]
            if key == home:
                kept.append(b)
            elif b.kind != 'tower':
                if not any(extra.hits(b)):
                    blocks.append(b)
                continue
            if b.kind != 'tower':
                continue
            # Every tower stands on the old ground. Inside its own district only the junctions and the like go through it
            size = x,y,b.half[0],b.half[1],b.yaw
            top = foot if key == home else z+b.half[2]
            hits = around(clear,*size,0,min(foot,top))
            if key != home:
                hits += around(extra,*size,foot,top)
            if top > 1:
                blocks += tower(*size,top,hits,source=key)
    boxes = [build.bounds(d) for d in districts.values()]
    rng = random.Random('plumb')
    n = int(2*EDGE/CELL)
    for i in range(n):
        for j in range(n):
            x0,y0 = -EDGE+(i+.5)*CELL,-EDGE+(j+.5)*CELL
            a,b,yaw = rng.uniform(16,28),rng.uniform(16,28),rng.choice((0,0,0,15,-15))
            layer = rng.choices(((140,350),(350,600),(600,850),(850,985)),(34,34,21,11))[0]
            high = round(rng.uniform(*layer))*build.FLOOR
            back = rng.uniform(.6,.9)
            if any(l-a-10 < x0 < h+a+10 and m-b-10 < y0 < k+b+10 for (l,h),(m,k),_ in boxes):
                continue
            # A little to one side, where it can be taller
            best = 0,[]
            for dx,dy in ((0,0),(14,0),(-14,0),(0,14),(0,-14)):
                x,y = x0+dx,y0+dy
                made = tower(x,y,a,b,yaw,high,around(clear,x,y,a,b,yaw,0,high),high*back)
                size = sum(math.prod(m.half) for m in made)
                if size > best[0]*1.05:
                    best = size,made
            blocks += best[1]
    # The nearest thing to hold Last Call's shop is on the side where the roads curve past it. West is free
    for b in kept:
        if b.source in BEAMS and b.kind == 'tower':
            turn,long = BEAMS[b.source]
            t = math.radians(turn)
            x,y,z = b.centre
            beam = Box((x+long/2*math.cos(t),y+long/2*math.sin(t),z),(long/2,1.5,1.4),turn,'wall','city')
            blocks += allowed([beam],own(b,clear))
    city,loose = carry(blocks+kept,clear)
    # An alley wall between two roads can stand on nothing, so it goes
    chips = {i for i in loose if city.blocks[i].kind in ('wall','cover')}
    mine = {id(b) for b in kept}
    for i in loose:
        b = city.blocks[i]
        if i not in chips or id(b) in mine:
            raise SystemExit(f'{b.kind} {b.source} at {b.centre} floats')
    print(len(chips),'pieces of wall left out')
    rest = [b for i,b in enumerate(city.blocks) if i not in chips]
    return [b for b in rest if id(b) not in mine]+parks(rest,clear)


def check(blocks, clear, extra):
    """Nothing that was made here may stand where something flies."""
    wrong = {h.source for b in blocks for h in (clear if b.source == 'city' else extra).hits(Box(b.centre,tuple(v-.1 for v in b.half),b.yaw))
             if h.source not in getattr(b,'may',())}
    if wrong:
        raise SystemExit('These are blocked by a tower: '+', '.join(sorted(wrong)[:20]))


def write(home='noodle_heights'):
    blocks = generate(home)
    clear,extra = keep_clear()
    check(blocks,clear,extra)
    scene = build.build(home)
    blocks,mouths = write_garages(blocks+[Box(**dict(b,source='home '+b['source'])) for b in scene['blocks']],clear)
    write_dropoffs(blocks,clear,mouths)
    # The district with its own file gets its garages too
    mine = [b for b in blocks if b.source.startswith('home ')]
    blocks = [b for b in blocks if not b.source.startswith('home ')]
    scene['blocks'] = [dict(b.record(),source=b.source[5:]) for b in mine]
    (build.HERE.parents[1]/'game'/'Grey'/(home+'.json')).write_text(json.dumps(scene,separators=(',',':'),allow_nan=False))
    # Unreal tests everything longer than a kilometre each time that anybody looks for a way, so nothing is
    whole,blocks = blocks,[]
    for b in whole:
        n = [math.ceil(2*h/MOST) for h in b.half]
        t = math.radians(b.yaw)
        half = tuple(h/k for h,k in zip(b.half,n))
        for i in range(n[0]):
            for j in range(n[1]):
                for k in range(n[2]):
                    u,v,w = ((2*q+1)*h-H for q,h,H in zip((i,j,k),half,b.half))
                    at = (b.centre[0]+u*math.cos(t)-v*math.sin(t),b.centre[1]+u*math.sin(t)+v*math.cos(t),b.centre[2]+w)
                    blocks.append(Box(at,half,b.yaw,b.kind,b.source))
    rows = [[round(v,2) for v in (*b.centre,*b.half,b.yaw)]+[KINDS.index(b.kind)] for b in blocks]
    path = build.HERE.parents[1]/'game'/'Grey'/'city.json'
    path.write_text('{"without":'+json.dumps(home)+',"kinds":'+json.dumps(KINDS)+',"blocks":[\n'
                    +',\n'.join(json.dumps(r,separators=(',',':')) for r in rows)+'\n]}\n')
    print(len(rows),'blocks,',round(path.stat().st_size/1e6,1),'MB')


if __name__ == '__main__':
    write(*sys.argv[1:])
