"""Build one flyable district without running the game."""
import csv
import json
import math
import random
import sys
from pathlib import Path

from geometry import Box, Grid, clip, legs

HERE = Path(__file__).resolve().parent
CONTENT = HERE.parents[1] / 'content'
FLOOR = 3.5


def read(name):
    return json.loads((CONTENT / name).read_text(encoding='utf8'))


def position(p):
    return p['x'], p['y'], p['floor']*FLOOR


def lifted(e, path):
    """The air that each way of a lane needs where it flies higher or lower than the lane itself, near a junction."""
    r,out = read('tuning.json')['ramps'],[]
    if len(path) != 2 or not any(v for way in e.get('rise_m',{}).values() for v in way):
        return out
    a,b = path
    length = math.dist(a,b)
    hold,ease = min(r['rise_hold_m'],.3*length),r['rise_ease_m']
    short = length < 2*ease
    def smooth(m, m0, m1):
        u = max(0,min(1,(m-m0)/(m1-m0)))
        return u*u*(3-2*u)
    for name in ('with','against'):
        ends = e['rise_m'][name]
        for near,(m0,m1) in zip(ends,((0,length),(0,0)) if short else ((0,ease),(length-ease,length))):
            if m1 == m0 or not (near or short):
                continue
            def place(m):
                rise = (ends[0]+(ends[1]-ends[0])*smooth(m,hold,length-hold) if short
                        else ends[0]*(1-smooth(m,hold,ease))+ends[1]*(1-smooth(length-m,hold,ease)))
                return tuple(a[i]+(b[i]-a[i])*m/length+(0 if i<2 else rise) for i in range(3))
            steps = [m0+(m1-m0)*k/8 for k in range(9)]
            out.append(dict(e,id=f"{e['id']}:{name}:{'from' if m0==0 else 'to'}",kind='air',path=list(map(place,steps)),
                            joins=[]))
    return out


def train_room(t, way):
    """How wide and how high the air is that both tracks of a line need."""
    _,wide,high = t['kinds'][way['kind']]['size_m']
    return t['tracks_m']+wide+t['clear_m']['sideways'],high+2*t['clear_m']['above_below']


def load():
    districts = read('map/districts.json')['districts']
    net = read('map/routes.json')
    points = {p['id']: p for p in net['points']}
    routes = []
    for e in net['lines']:
        a,b = points[e['from']],points[e['to']]
        openings = [p for p in points.values() if p.get('joins') == e['id']]
        openings.sort(key=lambda p: math.dist(position(p),position(a)))
        path = [a, *e.get('via', []), b]
        routes.append(dict(e, path=list(map(position,path)), joins=openings))
        routes += lifted(e, routes[-1]['path'])
    tuning = read('tuning.json')
    for way in read('map/freight_ways.json')['ways']:
        path = [(v['x'],v['y'],way['floor']*FLOOR) for v in way['bends']]
        g = tuning['giants']
        routes.append(dict(way, path=path+path[:1], kind='freight', one_way=True,
                           width_m=g['narrowest_canyon_m'], height_m=g['largest_m'][1]+2*g['clear_m']['above_below']))
    for way in read('map/train_ways.json')['ways']:
        path = [(v['x'],v['y'],way['floor']*FLOOR) for v in way['bends']]
        wide,high = train_room(tuning['trains'],way)
        routes.append(dict(way, path=path+path[:1], kind='train', one_way=True, width_m=wide, height_m=high))
    with (CONTENT/'cabs.csv').open(encoding='utf8') as f:
        cabs = {c['id']: c for c in csv.DictReader(f)}
    return ({d['id']:d for d in districts},routes,[p for p in read('map/places.json')['places'] if p.get('set') != 'murals' and not p.get('in_garage') and not p.get('at_station')],     # They are on a wall, in a building or at a platform, and need no room
            tuning['flight'], cabs)


DATA = load()
# Passengers who wait inside a parking garage. garages.py checks that it is there
IN_GARAGES = [p for p in read('map/places.json')['places'] if p.get('in_garage')]
AT_STATIONS = [p for p in read('map/places.json')['places'] if p.get('at_station')]


def handling(layer):
    f,cabs = DATA[3:]
    def stat(key, name):
        return f[key]['base']+f[key]['per_'+name]*float(cabs['hackney'][name])
    def size(name):
        return [float(cabs[name][k+'_m']) for k in ('length','width','height')]
    return dict(top=stat('top_speed_kmh','speed'), turn=stat('turn_deg_s','handling'),
                share=f['turn_deg_s']['share_at_top_speed'], brake=200/f['brake_200_to_0_s'],
                accel=100/stat('zero_to_100_s','acceleration'), reverse=f['reverse_kmh'],
                climb=f['climb_ms']*f['lift'][layer], dive=f['dive_ms'],
                hackney=size('hackney'), wasp=size('wasp'))


def bounds(d):
    return [(d[k]-d['size_'+k]/2,d[k]+d['size_'+k]/2) for k in 'xy'] + [
        tuple(z*FLOOR for z in d['floors'])]


def section(d, routes, places):
    limits = bounds(d)
    selected = []
    for e in routes:
        parts = []
        for leg in legs([e]):
            w = max(60 if leg.canyon else 0,leg.width)
            if clip(leg.a,leg.b,limits,(w,w,leg.height)):
                span = clip(leg.a,leg.b,limits)
                if span:
                    parts.append([leg.index,*span])
        if parts or any(clip(l.a,l.b,limits,(max(l.width,60 if l.canyon else 0),)*2+(l.height,))
                        for l in legs([e])):
            selected.append(dict(e, parts=parts))
    local = [dict(p,z=position(p)[2]) for p in places if p.get('district') == d['id']
             or all(a-5 <= v <= b+5 for (a,b),v in zip(limits,position(p)))]
    return selected,local


def stand_model(p, grid, blocks, low, models):
    """Finds room for a landmark that has a real model, near its place and facing the hub, with a roof under it."""
    half = [v/2+.2 for v in p['size_m']]
    x,y,z = p['x'],p['y'],p['floor']*FLOOR
    hub = next((q for q in read('map/routes.json')['points'] if q['id']==p['district']+'_hub'),None)
    # A model faces -y when it is not turned
    want = math.degrees(math.atan2(hub['y']-y,hub['x']-x))+90 if hub else 0
    tries = sorted((math.hypot(dx,dy)+abs(turn)/6,dx,dy,turn)
                   for dx in range(-20,21,2) for dy in range(-20,21,2) for turn in range(-90,91,15))
    for _,dx,dy,turn in tries:
        yaw = round(want+turn,1)
        body = Box((x+dx,y+dy,z+4+half[2]),half,yaw,'model',p['id'])
        if any(grid.hits(body)):
            continue
        for deep in (z+4-low,60,25,10,3):
            roof = Box((x+dx,y+dy,z+4-deep/2),(half[0]+1.5,half[1]+1.5,deep/2-.05),yaw,'tower',p['id'])
            if deep>0 and not any(grid.hits(roof)):
                break
        else:
            continue
        for box in (body,roof):
            grid.add(box)
        blocks.append(roof)
        a,(mx,my,mz) = math.radians(yaw),p['middle_m']
        models.append({'id':p['model'],'source':p['id'],'position':[round(x+dx-mx*math.cos(a)+my*math.sin(a),3),
                            round(y+dy-mx*math.sin(a)-my*math.cos(a),3),round(z+4+half[2]-.2-mz,3)],'yaw':yaw})
        return True
    return False


def stand_home(p, grid, blocks, low, models):
    """Puts a place that cabs fly into so that its door is in front of the map's place and faces the hub, on a tower."""
    x,y,z = position(p)
    hub = next(q for q in read('map/routes.json')['points'] if q['id']==p['district']+'_hub')
    want = math.degrees(math.atan2(hub['y']-y,hub['x']-x))+90
    a0,a1 = p['low_m'],p['high_m']
    half = [(b-a)/2 for a,b in zip(a0,a1)]
    mid = [(b+a)/2 for a,b in zip(a0,a1)]
    solids = json.loads((HERE.parents[1]/'tools'/'middles'/p['id']/'solids.json').read_text(encoding='utf8'))['solids']
    for _,away,turn in sorted((abs(turn)/10+away-6,away,turn) for away in range(6,17,2) for turn in range(-180,180,10)):
        yaw = round(want+turn,1)
        a = math.radians(yaw)
        def at(mx,my,mz):
            """A point of the model in the city."""
            mx,my,mz = mx-p['door_m'][0],my-p['door_m'][1]+away,mz-p['door_m'][2]
            return (x+mx*math.cos(a)-my*math.sin(a),y+mx*math.sin(a)+my*math.cos(a),z+mz)
        body = Box(at(*mid),half,yaw,'model',p['id'])
        if any(grid.hits(body)):
            continue
        floor = at(0,0,-.55)[2]
        for deep in (floor-low,60,25,10):
            c = at(0,3.5,0)
            base = Box((c[0],c[1],floor-deep/2),(7,7.9,deep/2),yaw,'tower',p['id'])
            if not any(grid.hits(base)):
                break
        else:
            continue
        for box in (body,base):
            grid.add(box)
        blocks.append(base)
        spot = [round(v,3) for v in at(0,0,0)]
        for k,name in enumerate(p['models']):
            models.append({'id':name,'source':p['id'],'position':spot,'yaw':yaw,'solids':solids if k==0 else []})
        print(p['id'],'stands',away,'m behind its place, turned',turn,'from the hub, on a tower of',round(deep),'m')
        return
    raise SystemExit(f"There is no room for {p['id']}")


def decorate(places, grid, blocks, bottom, top):
    models = []
    for p in places:
        x,y,z = position(p)
        if p.get('hiding') == 'ledge':
            grid.add(Box((x,y,(z+top)/2),(3,5,(top-z)/2+1.4),kind='access'))
        else:
            r = 3
            grid.add(Box((x,y,z),(r,r,1.7),kind='hover'))
    for p in places:
        if p.get('models'):
            stand_home(p,grid,blocks,bottom,models)
    for p in places:
        x,y,z = position(p)
        if p.get('hiding') == 'ledge':
            # Keep the mapped approach. A crossing may force the deck lower.
            for drop in range(0,24):
                deck = z-1.4-drop
                slab = Box((x,y,deck-.3),(2,4.5,.3),0,'ledge',p['id'])
                def clear(box):
                    return not any(b.kind!='access' for b in grid.hits(box))
                if not clear(slab):
                    continue
                for h in (deck-bottom, 25, 10, 4):
                    base = Box((x,y,deck-.6-h/2),(3,5,h/2),0,'tower',p['id'])
                    if h>0 and clear(base):
                        blocks.extend([slab,base])
                        grid.add(Box((x,y,(deck+top)/2),(3,5,(top-deck)/2),kind='access'))
                        break
                else:
                    continue
                break
        if p.get('model') and stand_model(p,grid,blocks,bottom,models):
            continue
        if p['kind'] == 'landmark':
            for r,gap in ((7,0),(4,0),(2,0),(1,0),(4,6),(4,12),(4,26)):
                for dx,dy,dz in [(0,0,1),(0,0,-1),(1,0,0),(-1,0,0),(0,1,0),(0,-1,0)]:
                    marker = Box((x+dx*(5+r+gap),y+dy*(5+r+gap),z+dz*(4+2*r+gap)),
                                 (r,r,2*r),0,'landmark',p['id'])
                    if not any(grid.hits(marker)):
                        blocks.append(marker)
                        grid.add(marker)
                        break
                else:
                    continue
                break
    return models


def towers(d, grid, blocks, fill):
    rng = random.Random(d['id'])
    (west,east),(south,north),(low,high) = bounds(d)
    nx,ny = round((east-west)/45),round((north-south)/45)
    for i in range(nx):
        for j in range(ny):
            x,y = west+(i+.5)*(east-west)/nx,south+(j+.5)*(north-south)/ny
            a,b = rng.uniform(11,20),rng.uniform(11,20)
            roof = low+(high-low)*rng.uniform(.3,1)
            for scale in (1,.68,.4):
                box = Box((x,y,(low+roof)/2),(a*scale,b*scale,(roof-low)/2))
                if not any(grid.hits(box)) and not any(fill.hits(box)):
                    blocks.append(box)
                    break


def line_walls(leg, span, grid, blocks, narrowed, floor, steps=False):
    e = leg.route
    if e['kind'] not in ('alley','shaft','lift','tunnel') and not e.get('min_width_m'):
        return
    w,h = leg.width/2,leg.height/2
    def free(box, pinch=False):
        return not any(not (pinch and b.kind=='clear' and b.source==leg.id and b.segment==leg.index)
                       for b in grid.hits(box))

    def panels(l,r):
        for side in (-1,1):
            for thick,tall in ((3,h+2),(.6,h),(.5,2),(.4,.8),(.3,.45)):
                wall = leg.box(l,r,thick,tall,w if leg.stack else 0,
                               side*(w+thick),kind='wall')
                if free(wall):
                    blocks.append(wall)
                    break
        if leg.stack:
            # Horizontal steps on the front and back of a sloping chimney.
            for sign in (-1,1):
                inset = (leg.run*(r-l)/2 + w + 1 + abs(leg.run/leg.rise)*(h+3))
                cap = leg.box(l,r,w+2,0,1,forward=sign*inset,kind='wall')
                if free(cap):
                    blocks.append(cap)
        elif e.get('type') in ('through_room','pipe') or e['kind']=='tunnel':
            for sign in (-1,1):
                dz = h+1+abs(leg.rise)*(r-l)/2+2.8*abs(leg.rise)/leg.run+3
                cap = leg.box(l,r,w+1,1-abs(leg.rise)*(r-l)/2,up=sign*dz,kind='cover')
                if free(cap):
                    blocks.append(cap)

    if leg.minimum < leg.width and leg.id not in narrowed :
        for l,r in leg.intervals(*span,10):
            if (r-l)*leg.length < 5:
                continue
            t = leg.minimum/2
            pair = [leg.box(l,r,(w-t)/2+1,h,w if leg.stack else 0,side=s*((w+t)/2+1),kind='pinch') for s in (-1,1)]
            if all(free(b,True) for b in pair):
                blocks.extend(pair)
                narrowed.add(leg.id)
                break
    roofed = e.get('type') in ('through_room','pipe') or e['kind']=='tunnel'
    if not leg.vertical and (abs(leg.rise) > 3 or not roofed):
        return slope_walls(leg,span,free,blocks,floor,steps)
    step = .7 if leg.length < 80 else 2 if leg.length < 120 else 4
    if e.get('type') in ('through_room','pipe') or e['kind']=='tunnel':
        step = min(step,1.5*leg.length/max(.01,abs(leg.rise)))
    for l,r in leg.intervals(*span,step):
        panels(l,r)


def mural_room():
    """In front of each mural, so that no wall covers it."""
    for p in read('map/places.json')['places']:
        if p.get('set') == 'murals':
            t = math.radians(p['faces'])
            yield Box((p['x']+7.2*math.cos(t),p['y']+7.2*math.sin(t),p['floor']*FLOOR),(6.9,6.5,6.5),p['faces'],'clear',p['id'])


def stop_room(ways, places):
    """From each stop to the nearest alley and the nearest road, where the GPS comes from, so that no wall shuts it off."""
    for p in places:
        if p['kind'] not in ('stop','passenger_stop'):
            continue
        s = position(p)
        for kinds in (('alley',),('lane','street')):
            near = min((leg.point(i/40) for leg in ways if leg.route['kind'] in kinds for i in range(41)),
                       key=lambda q: math.dist(q,s),default=s)
            far = math.dist(near[:2],s[:2])
            if 8 < far < 60:
                yield Box(tuple((a+b)/2 for a,b in zip(near,s)),(far/2,10,8+abs(near[2]-s[2])/2),
                          math.degrees(math.atan2(near[1]-s[1],near[0]-s[0])),'clear',p['id'])


def slope_walls(leg, span, free, blocks, floor, steps=False):
    """Whole upright buildings beside an alley. Walls that follow it in small steps look like stairs.
    Gives how many metres have one on both sides, and of how many. Only with steps also short ones."""
    w,h = leg.width/2,leg.height/2
    ends = sorted((leg.a[2],leg.b[2]))
    def building(b):
        """As one building: down to the foot of the district, and with one roof for all its parts, where nothing flies."""
        x,y,z = b.centre
        foot,roof = z-b.half[2],z+b.half[2]
        def made(foot,roof):
            return Box((x,y,(foot+roof)/2),(*b.half[:2],(roof-foot)/2),b.yaw,
                       'tower' if foot == floor and min(b.half[:2]) >= 6 else 'wall',leg.id,leg.index)
        foot = next((f for f in (floor,ends[0]-60,ends[0]-h-8) if f < foot and free(made(f,roof))),foot)
        roof = next((t for t in (ends[1]+30,ends[1]+h+8) if t > roof and free(made(foot,t))),roof)
        return made(foot,roof)
    def stand(l,r,side):
        for thick in (9,6,3,1):
            b = leg.box(l,r,thick,h+4,0,side*(w+thick),kind='wall')
            if free(b):
                blocks.append(building(b))
                stood[side].append((l,r))
                return
        if (r-l)*leg.length > least:
            stand(l,(l+r)/2,side)
            stand((l+r)/2,r,side)
            return
        if steps and abs(leg.rise) < 1:    # Low ones are no stairs where the alley is level
            b = next((b for b in (leg.box(l,r,thick,tall,0,side*(w+thick),kind='wall') for thick,tall in ((.6,h),(.5,2),(.4,.8))) if free(b)),None)
            if b:
                blocks.append(b)
                stood[side].append((l,r))
    before = len(blocks)
    for least in (14,6,3) if steps else (14,):
        del blocks[before:]
        stood = {-1:[],1:[]}
        for side in (-1,1):
            stand(*span,side)
        if sum(b.half[0]*2 for b in blocks[before:]) >= 1.6*leg.run*(span[1]-span[0]):
            break
    both = sum(max(0,min(r,R)-max(l,L)) for l,r in stood[-1] for L,R in stood[1])
    return both*leg.length,(span[1]-span[0])*leg.length


def generate(d, routes, places):
    routes,places = section(d,routes,places)
    grid,blocks = Grid(),[]
    for leg in legs(routes):
        leg.reserve(grid)
    low,high = bounds(d)[2]
    models = decorate(places,grid,blocks,low,high)
    fill = Grid(blocks)
    for p in places:
        if 'across_m' in p:
            r = p['across_m']/2
            fill.add(Box(position(p),(r,r,3)))
    for leg in legs(routes):
        if leg.canyon:
            fill.add(leg.box(0,1,30,high-low,30))
    towers(d,grid,blocks,fill)
    narrowed = set()
    for room in (*mural_room(),*stop_room(list(legs(routes)),places)):
        grid.add(room)
    ways = {}
    for leg in legs(routes):
        ways.setdefault(leg.id,[]).append(leg)
    for way in ways.values():
        spans = [(leg,clip(leg.a,leg.b,bounds(d))) for leg in way]
        before,had = len(blocks),set(narrowed)
        # An alley needs walls along more than half of it, not along every stretch. Only one that would have too few gets short ones
        for steps in (False,True):
            del blocks[before:]
            narrowed.clear(); narrowed.update(had)
            found = [line_walls(leg,span,grid,blocks,narrowed,low,steps) for leg,span in spans if span]
            if None in found or sum(f[0] for f in found) > .6*sum(f[1] for f in found):
                break
    starts = []
    for e in routes:
        if e['parts']:
            i,t,_ = e['parts'][0]
            a,b = e['path'][i:i+2]
            e['start'] = dict(position=next(l for l in legs([e]) if l.index==i).point(t),
                              heading=math.degrees(math.atan2(b[0]-a[0],b[1]-a[1])))
            starts.append(e)
    start = next((e for e in starts if e.get('type') and e['kind']=='alley'),starts[0])
    return dict(district=d,origin=[d['x'],d['y'],low],floor_m=FLOOR,flight=handling(d['layer']),
                start=start['start'],routes=routes,places=places,models=models,
                rooms=[b.record() for b in {id(b):b for c in grid.cells.values() for b in c if b.kind=='model'}.values()],blocks=[b.record() for b in blocks])


def build(key):
    return generate(DATA[0][key],*DATA[1:3])


def write(key):
    import model
    scene = build(key)
    out = HERE/'out'/key
    out.mkdir(parents=True,exist_ok=True)
    data = json.dumps(scene,separators=(',',':'),allow_nan=False)
    (out/'blocks.json').write_text(data)
    path = out/(key+'.glb')
    path.write_bytes(model.encode(scene))
    model.verify(path.read_bytes(),scene)
    html = (HERE/'viewer.html').read_text(encoding='utf8')
    (out/'fly.html').write_text(html.replace('__SCENE__',data.replace('<',r'\u003c')),encoding='utf8')
    print(key,len(scene['blocks']),'blocks, GLB verified')


if __name__=='__main__':
    write(sys.argv[1] if len(sys.argv)>1 else 'noodle_heights')
