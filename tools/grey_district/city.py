"""Build the whole city in grey: all districts, every tower down to the old ground, and ordinary towers between them.

The district that the game flies in keeps its own file. This one holds the rest, as short rows to keep it small.
"""
import json
import math
import random
import sys

import build
from geometry import Box, Grid, legs

GROUND_THICK = 2.
CELL = 75       # Metres between ordinary towers
EDGE = 2450
DROP = 110      # Half the open square round the Drop
MOST = 800.     # No block is longer
LEAST = 12.     # No piece of a tower is shorter
KINDS = ('tower', 'wall', 'cover', 'ledge', 'landmark', 'pinch', 'ground')


def spiral_reach(line):
    s = line['spiral']
    a,b = line['path'][0],line['path'][-1]
    level = math.sqrt(max(0, line['length_m']**2-(b[2]-a[2])**2))
    return s['straight_m']+2*(level-2*s['straight_m'])/s['turns']/(2*math.pi)+20


def keep_clear():
    """Everything that flies, with more room than inside a district: junctions, spirals, locks and the Drop."""
    _,routes,places = build.DATA[:3]
    grid,extra = Grid(),Grid()
    for leg in legs(routes):
        leg.reserve(grid)
    def keep(box):
        grid.add(box)
        extra.add(box)
    top = 1000*build.FLOOR
    keep(Box((0,0,top/2),(DROP,DROP,top/2),0,'clear','drop'))
    ends = {}
    for e in routes:
        if 'spiral' in e:
            r,(x,y,z0),z1 = spiral_reach(e),e['path'][0],e['path'][-1][2]
            keep(Box((x,y,(z0+z1)/2),(r,r,abs(z1-z0)/2+30),0,'clear',e['id']))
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
    lanes = [leg for leg in legs(routes) if leg.canyon and 'spiral' not in leg.route]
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
            lane = min(map(nearest,lanes),key=lambda q: math.dist(q,at))
            if math.dist(lane,at) > 1:
                way = dict(id=p['id'],kind='air',width_m=14,height_m=10,path=[at,lane])
                for leg in legs([way]):
                    leg.reserve(grid)
                    leg.reserve(extra)
    return grid,extra


def cut(x, y, a, b, yaw, low, high, clear):
    """What is left of a tower between low and high once everything that flies through it is taken out."""
    whole = Box((x,y,(low+high)/2),(a,b,(high-low)/2),yaw)
    left,at = [],low
    for z0,z1 in sorted((h.centre[2]-h.half[2],h.centre[2]+h.half[2]) for h in clear.hits(whole)):
        if z0-at >= LEAST:
            left.append((at,z0))
        at = max(at,z1)
    if high-at >= LEAST:
        left.append((at,high))
    return left


def piece(x, y, a, b, yaw, span, source):
    return Box((round(x,1),round(y,1),round(sum(span)/2,2)),(round(a,1),round(b,1),round((span[1]-span[0])/2,2)),yaw,'tower',source)


def generate(home):
    clear,extra = keep_clear()
    districts = build.DATA[0]
    # The district that the game flies in stays as it is, with nothing from above running through it
    (w,e),(s,n),(lo,hi) = build.bounds(districts[home])
    inside = Box(((w+e)/2,(s+n)/2,(lo+hi)/2),((e-w)/2,(n-s)/2,(hi-lo)/2),0,'clear',home)
    clear.add(inside)
    extra.add(inside)
    blocks = [Box((0,0,-GROUND_THICK/2),(2600,2600,GROUND_THICK/2),0,'ground','ground')]
    for key,d in districts.items():
        mine = [Box(**b) for b in build.build(key)['blocks']]
        low = build.bounds(d)[2][0]
        if key != home:
            for b in mine:
                if not any(extra.hits(b)):
                    blocks.append(b)
                elif b.kind == 'tower':
                    span = b.centre[2]-b.half[2],b.centre[2]+b.half[2]
                    blocks += [piece(*b.centre[:2],*b.half[:2],b.yaw,s,key) for s in cut(*b.centre[:2],*b.half[:2],b.yaw,*span,extra)]
        # Down to the ground, except in the Halo, which floats
        for b in mine:
            if d['layer'] != 'halo' and b.kind == 'tower' and low > 1 and abs(b.centre[2]-b.half[2]-low) < 1:
                x,y,_ = b.centre
                blocks += [piece(x,y,b.half[0],b.half[1],b.yaw,s,key) for s in cut(x,y,b.half[0],b.half[1],b.yaw,0,low,clear)]
    boxes = [build.bounds(d) for d in districts.values()]
    rng = random.Random('plumb')
    n = int(2*EDGE/CELL)
    for i in range(n):
        for j in range(n):
            x0,y0 = -EDGE+(i+.5)*CELL,-EDGE+(j+.5)*CELL
            a,b,yaw = rng.uniform(16,28),rng.uniform(16,28),rng.choice((0,0,0,15,-15))
            layer = rng.choices(((140,350),(350,600),(600,850),(850,985)),(34,34,21,11))[0]
            high = rng.uniform(*layer)*build.FLOOR
            narrow,back = rng.uniform(.55,.85),rng.uniform(.6,.9)
            if any(l-a-10 < x0 < h+a+10 and m-b-10 < y0 < k+b+10 for (l,h),(m,k),_ in boxes):
                continue
            # A little to one side, where less of it is in the way
            best = None
            for dx,dy in ((0,0),(14,0),(-14,0),(0,14),(0,-14)):
                x,y = x0+dx,y0+dy
                spans = [(s,1.) for s in cut(x,y,a,b,yaw,0,high*back,clear)]
                spans += [(s,narrow) for s in cut(x,y,a*narrow,b*narrow,yaw,high*back,high,clear)]
                size = sum((s[1]-s[0])*k*k for s,k in spans)
                if not best or size > best[0]*1.05:
                    best = size,x,y,spans
            _,x,y,spans = best
            blocks += [piece(x,y,a*k,b*k,yaw,s,'city') for s,k in spans]
    return blocks


def check(blocks):
    """Nothing that was made here may stand where something flies."""
    clear,extra = keep_clear()
    wrong = {h.source for b in blocks for h in (clear if b.source == 'city' else extra).hits(Box(b.centre,tuple(v-.1 for v in b.half),b.yaw))}
    if wrong:
        raise SystemExit('These are blocked by a tower: '+', '.join(sorted(wrong)[:20]))


def write(home='noodle_heights'):
    blocks = generate(home)
    check(blocks)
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
