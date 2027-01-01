"""Puts the landmarks that have a real model into the grey city, each near its place on the map, and takes away the grey cube that stood for it.

A landmark stands on a deck that beams hold between the buildings, or hangs on ropes. Noodle Heights has its own, from build.py.
Run it last, after city.py and trams.py, because city.py puts the cubes back.
"""
import json
import math
import random
import sys

import build
import trams
from finds import grey, standing_there
from geometry import Box, Grid, legs

DECK = 1.4       # How thick a deck is
BEAM = 0.7       # Half of a beam
FAR = 90         # Metres from the place on the map, at most
LONG = 75        # Metres that a beam or rope reaches, at most
FACES = {'fish':-9,'pots':-3,'fruit':3,'flowers':9}, {'spices':-9,'lamps':-3,'watches':3,'radios':9}
# From where to where the model reaches: to its left and right, before and behind it, down and up. Every model looks at its own -y.
# before is how much stays free in front of it, to see it from. people stand on the deck
LANDMARKS = {
    'landmark_middles_08': dict(model='stopped_clock',box=(-9.6,9.6,-2.9,7.7,0,20.7),deck=(-14,14,-9,13),before=30,people=7),
    'landmark_middles_09': dict(model='line_9_memorial',box=(-14.5,14.5,-3.8,.9,0,6),deck=(-17,17,-11,2.5),before=25,people=5),
    'landmark_middles_04': dict(model='big_scale',box=(-19.7,19.7,-5.7,5.7,0,20.4),deck=(-22,22,-8,8),before=20,people=6),
    'landmark_middles_06': dict(model='tuna',up=13.5,box=(-12,12,-11,11,0,24),deck=(-13,13,-11.5,11.5),before=15,people=16,stalls=True,
                                ropes=[(x,s*1.2,19.5,s) for x in (-6,6) for s in (-1,1)]),
    'landmark_middles_05': dict(model='lantern_net',box=(-60.3,60.3,-45.5,45.5,-8.2,4),before=0,ropes=[(s*60,y,4,s) for s in (-1,1) for y in (-45,-15,15,45)],scales=(1,.8,.65,.5,.4)),
    'landmark_shade_04': dict(model='tiger',up=14.7,box=(-23.3,30.4,-10,6,0,28.1),deck=(-25,32,-14,9),before=30,people=16,scales=(1,.85,.7)),
    'landmark_shade_06': dict(model='bins',up=16.2,box=(-23.3,23.3,-1.2,5.2,0,35.9),deck=(-25,25,-13,6),before=25,people=22,who=('club','listen','student','stroll'),scales=(1,.85,.7)),
    'landmark_shade_02': dict(model='organ',box=(-43.2,43.2,-9.5,7.9,-35.5,35.8),before=25,ropes=[(x,y,z,s) for z in (-30,20) for x in (-42,42) for y,s in ((-7,-1),(6,1))],scales=(1,.85)),
    'landmark_shade_01': dict(model='heart',box=(-30.9,30.9,-18.3,10.1,-45.1,41.7),before=25,ropes=[(x,9,z,1) for z in (-40,0,36) for x in (-28,28)],scales=(1,.85,.7,.55)),
    'landmark_shade_05': dict(model='mile',box=(-103.8,103.8,-22.1,-11.6,-2.4,12.2),before=0,ropes=[(x,y,12,s) for x in (-100,-50,0,50,100) for y,s in ((-20,-1),(-13,1))],scales=(1,.8,.6)),
}
# Hidden things that belong on a landmark: which one, where on it, and the way they look, in degrees from the landmark's own x
SEATS = {
    'hidden_middles_08': ('big_scale',(-12.3,3,4.97),-90),
    'hidden_middles_10': ('tuna',(-12,1.5,.14-13.5),180),
    'hidden_shade_08': ('tiger',(-15.6,-8,6.84),-90),
    'hidden_shade_01': ('heart',(0,-16.7,21.16),-90),
    'hidden_middles_12': ('stopped_clock',(0,6,.14),-90),
}
# Those that are placed elsewhere
ELSEWHERE = {'landmark_middles_07','landmark_sump_04','landmark_sump_05','landmark_shade_03','landmark_shade_08',
             *(f'landmark_halo_0{i}' for i in range(1,7)),*(f'landmark_glassline_0{i}' for i in range(1,10)),'landmark_shade_07','landmark_shade_09'}


def turned(at, yaw, x, y, z=0):
    c,s = math.cos(math.radians(yaw)),math.sin(math.radians(yaw))
    return at[0]+x*c-y*s,at[1]+x*s+y*c,at[2]+z


def part(at, yaw, box, more=0):
    a,b,c,d,e,f = box
    return Box(turned(at,yaw,(a+b)/2,(c+d)/2,(e+f)/2),((b-a)/2+more,(d-c)/2+more,(f-e)/2+more),yaw)


def first(at, way, solid, others, thick, longest):
    """How far it is to a building that way, or None if there is none or something else is in between."""
    yaw = math.degrees(math.atan2(way[1],way[0]))
    flat = math.hypot(*way[:2])
    for k in range(1,longest):
        q = Box((at[0]+way[0]*(k+.5),at[1]+way[1]*(k+.5),at[2]+way[2]*(k+.5)),(.5*flat+.1,thick,thick+abs(way[2])*.5),yaw)
        hit = list(solid.hits(q))
        if hit:
            return k+1 if any(b.kind == 'tower' for b in hit) else None
        if any(True for g in others for _ in g.hits(q)):
            return None
    return None


def beams(at, yaw, deck, solid, others):
    """Beams from the edges of a deck to the buildings round it: at least two, on two sides."""
    a,b,c,d = deck
    out,sides = [],set()
    for side,(x,y,wx,wy) in enumerate([(a,None,-1,0),(b,None,1,0),(None,c,0,-1),(None,d,0,1)]):
        # Two next to each other look as if they carry it
        for f in (.18,.82):
            px = x if x is not None else a+(b-a)*f
            py = y if y is not None else c+(d-c)*f
            p = turned(at,yaw,px,py,-DECK/2)
            q = turned((0,0,0),yaw,wx,wy)
            k = first(p,q,solid,others,BEAM,LONG)
            if k:
                out.append((p,q,k))
                sides.add(side)
    return (out,sum(k for *_,k in out)/len(out)) if len(sides) > 1 or len(out) > 1 and min(k for *_,k in out) < 25 else None


def ropes(at, yaw, points, scale, solid, others):
    """A rope from each point, up and out to a building."""
    out = []
    for x,y,z,s in points:
        p,best = turned(at,yaw,x*scale,y*scale,z*scale),None
        for turn in range(-75,76,15):
            for rise in (12,25,40,55):
                a,e = math.radians(yaw+(0 if s > 0 else 180)+turn),math.radians(rise)
                way = math.cos(a)*math.cos(e),math.sin(a)*math.cos(e),math.sin(e)
                k = first(p,way,solid,others,.1,LONG)
                if k and (not best or k+abs(turn)/4 < best[0]):
                    best = k+abs(turn)/4,p,way,k
        if not best:
            return None
        out.append(best[1:])
    return out


def find(p, it, solid, others):
    at = build.position(p)
    tries = sorted(((x,y,z,yaw) for x in range(-FAR,FAR+1,6) for y in range(-FAR,FAR+1,6) for z in range(-21,22,7) for yaw in range(0,360,15)),
                   key=lambda q: math.hypot(q[0],q[1],q[2]*2))
    for scale in it.get('scales',(1,)):
        whole = [v*scale for v in it['box']]
        if it.get('deck'):
            a,b,c,d = it['deck']
            whole = [min(whole[0],a),max(whole[1],b),min(whole[2],c),max(whole[3],d),-DECK,whole[5]]
        seen = [whole[0],whole[1],whole[2]-it['before'],whole[2],3,whole[5]] if it['before'] else None
        for x,y,z,yaw in tries:
            q = at[0]+x,at[1]+y,at[2]+z
            body = part(q,yaw,whole,1.5)
            if any(True for g in (solid,*others) for _ in g.hits(body)):
                continue
            if seen and any(True for _ in solid.hits(part(q,yaw,seen))):
                continue
            held = beams(q,yaw,it['deck'],solid,others) if it.get('deck') else ([],0)
            tied = ropes(q,yaw,it.get('ropes',()),scale,solid,others) if held else None
            if held and tied is not None:
                return q,yaw,scale,held[0],tied
    raise SystemExit(f"There is no room for {p['name']}")


def without_cubes(places):
    """The city without the cubes that stood for these, and without the beams that only held those."""
    path = build.HERE.parents[1]/'game'/'Grey'/'city.json'
    city = grey('city')
    kind = city['kinds'].index('landmark')
    wall = city['kinds'].index('wall')
    near = [build.position(p) for p in places]
    gone = [r for r in city['blocks'] if r[7] == kind and any(math.dist(r[:3],q) < 40 for q in near)]
    held = [Box(tuple(r[:3]),tuple(v+.3 for v in r[3:6]),r[6]) for r in gone]
    # A beam is long and thin
    also = [r for r in city['blocks'] if r[7] == wall and min(r[3:5]) <= 2 and r[5] <= 2 and max(r[3:5]) > 4 and any(Box(tuple(r[:3]),tuple(r[3:6]),r[6]).overlaps(b) for b in held)]
    if gone:
        away = {id(r) for r in gone+also}
        rows = [r for r in city['blocks'] if id(r) not in away]
        write_city(path,city,rows)
    print(f'{len(gone)} cubes and {len(also)} beams taken away')


def without_part(r, span):
    """The pieces of a block that are left when a part is taken out of it. span is that part, from and to, along each of its own axes."""
    c,s = math.cos(math.radians(r[6])),math.sin(math.radians(r[6]))
    # What is left on each side of the opening, then what is under and over it. Nothing thinner than 1.5 m is kept
    low,top,out = [-v for v in r[3:6]],list(r[3:6]),[]
    for i,(a,b) in enumerate(span):
        for l,h in ((low[i],a),(b,top[i])):
            if h-l < 1.5:
                continue
            m,k = [(p+q)/2 for p,q in zip(low,top)],[(q-p)/2 for p,q in zip(low,top)]
            m[i],k[i] = (l+h)/2,(h-l)/2
            out.append([*(round(v,2) for v in (r[0]+m[0]*c-m[1]*s,r[1]+m[0]*s+m[1]*c,r[2]+m[2],*k)),*r[6:]])
        low[i],top[i] = a if a-low[i] >= 1.5 else low[i],b if top[i]-b >= 1.5 else top[i]
    return out


def chute_rooms():
    """Takes away what stands in the mouths of the chutes, right under them, or over their openings. A second run finds nothing more."""
    path = build.HERE.parents[1]/'game'/'Grey'/'city.json'
    ways = {q['id']:q for q in build.DATA[1]}
    points = {q['id']:q for q in build.read('map/routes.json')['points']}
    rooms = []
    for id in build.read('tuning.json')['map']['chutes']:
        (tx,ty,tz),(bx,by,bz) = [build.position(points[ways[id][e]]) for e in ('from','to')]
        # Over the opening for the arrows and for whoever comes down on it. Round the mouth, and where the cab comes to rest
        rooms += [Box((tx,ty,tz+17.5),(8.5,8.5,18.5)),Box((bx-1.6,by,bz+9),(6.3,5.8,19.5))]
    city = grey('city')
    kept,cut = [],0
    for r in city['blocks']:
        rest = [r]
        for room in rooms:
            if math.dist(r[:2],room.centre[:2]) > 500 or abs(r[2]-room.centre[2]) > r[5]+room.half[2]:
                continue
            left = []
            for q in rest:
                # Where buildings only touch, they stay
                if not Box(tuple(q[:3]),tuple(v-.3 for v in q[3:6]),q[6]).overlaps(room):
                    left.append(q)
                    continue
                cut += 1
                c,s = math.cos(math.radians(q[6])),math.sin(math.radians(q[6]))
                x,y,z = (p-o for p,o in zip(room.centre,q))
                wide = [abs(c)*room.half[0]+abs(s)*room.half[1],abs(s)*room.half[0]+abs(c)*room.half[1],room.half[2]]
                left += without_part(q,[(m-h,m+h) for m,h in zip((x*c+y*s,y*c-x*s,z),wide)])
            rest = left
        kept += rest
    if cut:
        write_city(path,city,kept)
    print(f'{cut} pieces of building made room for the chutes')


def openings():
    """Opens the buildings where the round bends of the Big Pipe and of the Dead Letter Drain go through them. A second run finds nothing more to open."""
    sys.path.append(str(build.HERE.parent/'pipeworks'))
    import bends
    for id in (bends.LINE,bends.DRAIN):
        opening(bends,id)


def opening(bends, id):
    line,corners = bends.read(id)
    way,middles = bends.rounded(corners,line['bend_m'],2)
    built = middles[-1]-build.read('tuning.json')['tubes']['pipes'][id]
    spots,far = [],0
    for a,b in zip(way,way[1:]):
        long = math.dist(a,b)
        n = max(1,math.ceil(long/1.5))
        spots += [tuple(p+(q-p)*i/n for p,q in zip(a,b)) for i in range(n) if far+long*i/n < built]
        far += long
    wide,high = line['width_m']/2,line['height_m']/2
    room = wide+.8,wide+.8,high+1.5
    path = build.HERE.parents[1]/'game'/'Grey'/'city.json'
    city = grey('city')
    rows,opened = [],0
    for r in city['blocks']:
        c,s = math.cos(math.radians(r[6])),math.sin(math.radians(r[6]))
        if math.dist(r[:2],spots[len(spots)//2][:2]) > 400:
            rows.append(r)
            continue
        seen = [((x-r[0])*c+(y-r[1])*s,(y-r[1])*c-(x-r[0])*s,z-r[2]) for x,y,z in spots]
        hits = [p for p in seen if math.hypot(max(0,abs(p[0])-r[3]),max(0,abs(p[1])-r[4])) < wide-.2 and abs(p[2]) < r[5]+high+.5]
        if not hits:
            rows.append(r)
            continue
        opened += 1
        rows += without_part(r,[(min(p[i] for p in hits)-room[i],max(p[i] for p in hits)+room[i]) for i in range(3)])
    if opened:
        write_city(path,city,rows)
    print(opened,'pieces of building opened for',line['name'])


def all_ways():
    """Where anything flies: every way on the map, and the trams."""
    flown = Grid()
    for leg in legs(e for e in build.DATA[1] if e['kind'] not in ('air',)):
        leg.reserve(flown)
    rail = grey('trams')
    for x,y,z,yaw,_,long in rail['rails']:
        flown.add(Box((x,y,z-1.2),(long/2+2,3.5,4),yaw,'track'))
    x,y,z,yaw = rail['star']
    for i in range(3):
        flown.add(Box((x,y,z+8*i-1),(46,8,4.5),yaw+60*i,'track'))
    flown.add(Box((x,y,z+13),(22,22,16),yaw,'track'))
    return flown


def fittings(taken=None, out_m=13):
    """What hangs on the houses, with so many metres of air in front of it: garage mouths, drop-off decks, piers, station platforms and respray booths."""
    taken = taken or Grid()
    def front(x, y, z, yaw, wide, deep, low, high, source):
        a = math.radians(yaw)
        taken.add(Box((x+math.cos(a)*deep/2,y+math.sin(a)*deep/2,z+(low+high)/2),(deep/2,wide/2,(high-low)/2),yaw,source))
    for x,y,z,yaw,*_ in grey('garages')['garages']:
        front(x,y,z,yaw,8,out_m,-.5,5,'garage')
    decks = grey('ledges')
    for x,y,z,yaw,*_ in decks['ledges']:
        front(x,y,z,yaw,11,out_m,-1.5,4.5,'deck')
    for x,y,z,yaw,long,*_ in decks['piers']:
        front(x,y,z,yaw,10 if out_m < 5 else 12,long+(out_m-3 if out_m > 5 else 0),-1.5,2.8 if out_m < 5 else 5,'pier')
    for x,y,z,yaw,*_ in decks['platforms']:
        front(x,y,z,yaw,72,9,-4,6,'platform')
    for x,y,z,yaw,*_ in decks['booths']:
        front(x,y,z,yaw,12,26,-2,10,'booth')
    return taken


def write_city(path, city, rows):
    path.write_text('{"without":'+json.dumps(city['without'])+',"kinds":'+json.dumps(city['kinds'])+',"blocks":[\n'
                    +',\n'.join(json.dumps(r,separators=(',',':')) for r in rows)+'\n]}\n')


def chutes():
    """The eight rubbish chutes with their mouths, and the Big Pipe under Chute 7. They stand exactly where the map has their ways.
    A row is the model, where it is, and where its own x and z point to. The walls are what a cab in the chute meets: smooth, as joints
    would catch it. A wall is its middle, where its x and z point to, and half of its size."""
    ways = {q['id']:q for q in build.DATA[1]}
    points = {q['id']:q for q in build.read('map/routes.json')['points']}
    out,walls,rows = [],[],[]
    for id in build.read('tuning.json')['map']['chutes']:
        chute(points,ways[id],out,walls,rows)
    # And the Dead Letter Drain, which drain.py makes along its whole way
    start = build.position(points[ways['SUM_OF_A06']['from']])
    out += [['drain',*start,1,0,0,0,0,1],['drain_mail',*start,1,0,0,0,0,1]]
    # Where the water of the Overflow comes from, in the recess of the tower behind it, and the culvert that leads up there. overflow.py makes them
    fall = build.read('tuning.json')['smog']['glows']['falls_water']
    out.append(['weir',fall['middle_m'][0]+10.9,fall['middle_m'][1],fall['top_m'],0,-1,0,0,0,1])
    start = build.position(points[ways['SHA_XX_L040']['from']])
    out += [['culvert',*start,1,0,0,0,0,1],['culvert_wet',*start,1,0,0,0,0,1]]
    linen(points,ways['HAL_AV_L006'],out,walls)
    return [[n,*(round(v,4) for v in q)] for n,*q in out],walls,rows


def linen(points, way, out, walls):
    """The linen chute, which linen.py makes along its whole way. A cab lies level in a tube that leans, for those who ask what it meets,
    so its walls stand further out than what you see."""
    a,b = (build.position(points[way[e]]) for e in ('from','to'))
    out += [['linen',*a,1,0,0,0,0,1],['linen_mail',*a,1,0,0,0,0,1]]
    long = math.dist(a,b)
    on = [(q-p)/long for p,q in zip(a,b)]
    flat = math.hypot(*on[:2])
    side = on[1]/flat,-on[0]/flat,0
    up = side[1]*on[2],-side[0]*on[2],side[0]*on[1]-side[1]*on[0]
    tubes = build.read('tuning.json')['tubes']
    first,last,inner,thick = tubes['mouths'][way['id']]+3,long-tubes['pipes'][way['id']],3.4,.3
    for x,y in ((1,0),(-1,0),(0,1),(0,-1)):
        o = inner+thick
        q = [a[i]+on[i]*(first+last)/2+side[i]*x*o+up[i]*y*o for i in range(3)]
        walls.append([round(v,4) for v in (*q,*side,*on,thick if x else inner+2*thick,thick if y else inner+2*thick,(last-first)/2)])


def chute(points, way, out, walls, rows):
    """One of them. Chute 7 has its number on the model, and the game writes those of the others"""
    number = int(way['name'].split()[-1])
    ends = [points[way[e]] for e in ('from','to')]
    (tx,ty,tz),(bx,by,bz) = [build.position(q) for q in ends]
    long = math.dist((tx,ty,tz),(bx,by,bz))
    up = (tx-bx)/long,(ty-by)/long,(tz-bz)/long
    if abs(up[1]) > 1e-6:
        raise SystemExit(f'Chute {number} leans another way now, and its mouth is made for the old one')
    side = up[2],0,-up[0]
    if number == 7:
        out.append(['junction',bx,by,bz,1,0,0,0,0,1])
    out.append(['seven' if number == 7 else 'mouth',bx,by,bz+7,1,0,0,0,0,1])
    # The mouth reaches 20.7 m up the chute from 7 m above its end
    low = 7/up[2]+20.7
    many = round((long-low)/10)
    if abs(low+10*many-long) > .5:
        raise SystemExit(f'Chute {number} is no longer a whole number of pieces')
    at = lambda m: (bx+up[0]*m,by+up[1]*m,bz+up[2]*m)
    out += [['duct',*at(low+10*i),*side,0,-1,0] for i in range(many)]
    out.append(['rim',*at(long),*side,0,1,0])
    # A compactor, between two pieces, where whoever hovers over the mouth can watch it
    out.append(['press',*at(low+10*(many-4)),*side,0,1,0])
    # From the lip of the mouth to the top of the rim
    a,b,inner,thick = 7/up[2]+5.3,long+.85,2.45,.3
    for x,y in ((1,0),(-1,0),(0,1),(0,-1)):
        q,o = at((a+b)/2),inner+thick
        walls.append([round(v,4) for v in (q[0]+side[0]*x*o,q[1]+y*o,q[2]+side[2]*x*o,*side,*up,thick if x else inner+2*thick,thick if y else inner+2*thick,(b-a)/2)])
    rows.append([number,*(round(v,4) for v in (*at(low-5),bx-60*7/665,by,bz+7))])


def seats():
    """Moves the hidden things onto the landmarks that their names speak of. finds.py put them on a wall near by."""
    path = build.HERE.parents[1]/'game'/'Grey'/'finds.json'
    stand = {m[0]:m for m in grey('landmarks')['models']}
    rows = grey('finds')['finds']
    for row in rows:
        if row[0] in SEATS:
            model,spot,look = SEATS[row[0]]
            _,x,y,z,yaw,_ = stand[model]
            row[1:] = [round(v,2) for v in (*turned((x,y,z),yaw,*spot),(yaw+look)%360)]
    path.write_text('{"finds":[\n'+',\n'.join(map(json.dumps,rows))+'\n]}\n')


def main():
    rng = random.Random('landmarks')
    places = {p['id']:p for p in build.read('map/places.json')['places']}
    without_cubes([places[i] for i in (*LANDMARKS,*ELSEWHERE)])
    openings()
    chute_rooms()
    blocks,taken = standing_there()
    flown = all_ways()
    solid,others = Grid(blocks),[Grid(taken),flown]
    pipes,walls,rows = chutes()
    out = {'models':[],'pipes':pipes,'walls':walls,'chutes':rows,'pieces':[],'boxes':[],'ropes':[]}
    r = lambda *v: [round(q,2) for q in v]
    for id,it in LANDMARKS.items():
        p = places[id]
        at,yaw,scale,held,tied = find(p,it,solid,others)
        print(f"{p['name']}: {math.dist(at,build.position(p)):.0f} m from its place on the map, turned {yaw}, {scale} of its size, {len(held)} beams, {len(tied)} ropes")
        out['models'].append([it['model'],*r(*turned(at,yaw,0,0,it.get('up',0)),yaw,scale)])
        flown.add(part(at,yaw,[v*scale for v in it['box']],2))
        for q,way,k in tied:
            out['ropes'].append(r(*q,math.degrees(math.atan2(way[1],way[0])),math.degrees(math.asin(way[2])),k))
        for q,way,k in held:
            out['boxes'].append(['beam',*r(q[0]+way[0]*k/2,q[1]+way[1]*k/2,q[2],math.degrees(math.atan2(way[1],way[0])),k,2*BEAM,2*BEAM)])
        if not it.get('deck'):
            continue
        a,b,c,d = it['deck']
        flown.add(part(at,yaw,(a,b,c,d,-DECK,0),1))
        out['boxes'].append(['deck',*r(*turned(at,yaw,(a+b)/2,(c+d)/2,-DECK/2),yaw,b-a,d-c,DECK)])
        for x,y,w,l in ((a,(c+d)/2,.12,d-c),(b,(c+d)/2,.12,d-c),((a+b)/2,c,b-a,.12),((a+b)/2,d,b-a,.12)):
            out['boxes'].append(['light',*r(*turned(at,yaw,x,y,-.35),yaw,w,l,.18)])
        busy = [(it['box'][0],it['box'][1],-4.2,it['box'][3])] if not it.get('stalls') else []
        if it.get('stalls'):
            for row,y,turn in zip(FACES,(8,-8),(0,180)):
                for name,x in row.items():
                    out['pieces'].append(['stall_'+name,*r(*turned(at,yaw,x,y),(yaw+turn)%360)])
                    busy.append((x-3,x+3,min(y-1.5,y+3*(-1 if turn else 1)),max(y+1.5,y+3*(-1 if turn else 1))))
        if it.get('stalls'):
            # Each stall hangs from the beam over its row
            for y in (-8,8):
                out['boxes'].append(['beam',*r(*turned(at,yaw,0,y+.8*(1 if y > 0 else -1),8.2),yaw,b-a-1,.3,.3)])
                for x in (a+.6,b-.6):
                    out['boxes'].append(['beam',*r(*turned(at,yaw,x,y+.8*(1 if y > 0 else -1),4.1),yaw,.3,.3,8.2)])
        for _ in range(it['people']):
            for _ in range(60):
                x,y = rng.uniform(a+1,b-1),rng.uniform(c+1,d-1)
                if not any(l-.6 < x < h+.6 and m-.6 < y < n+.6 for l,h,m,n in busy):
                    # Most look at what is there
                    look = math.degrees(math.atan2(-y,-x)) if rng.random() < .7 else rng.uniform(0,360)
                    out['pieces'].append(['person_'+rng.choice(it.get('who') or ('stroll','office','tourist','shopper','student','courier','rain','hail')),*r(*turned(at,yaw,x,y),(yaw+look+90)%360)])
                    break
    text = '{'+',\n'.join(f'"{k}":[\n'+',\n'.join(json.dumps(q,separators=(',',':')) for q in rows)+'\n]' for k,rows in out.items())+'}\n'
    (build.HERE.parents[1]/'game'/'Grey'/'landmarks.json').write_text(text)
    seats()


if __name__ == '__main__':
    main()
