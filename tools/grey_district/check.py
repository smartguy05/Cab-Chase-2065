"""Check solids separately from flight and map warnings."""
import math
import sys
from collections import defaultdict

import build
from geometry import Box, Grid, EPS, clip, legs, mix


def sweep(leg, box, width, height, length=0):
    """Intersect time intervals along each separating axis of a moving box."""
    probe = leg.box(0,0,width/2,height/2,length/2)
    lo,hi = 0.,1.
    for u,v in (*box.axes,*probe.axes,(0,0)):
        z = int(u==v==0)
        def radius(b):
            return b.half[2] if z else sum(abs(u*x+v*y)*h for (x,y),h in zip(b.axes,b.half))
        r = radius(probe)+radius(box)-EPS
        def project(p):
            return u*p[0]+v*p[1]+z*p[2]
        start = project(leg.a)-project(box.centre)
        speed = project(leg.b)-project(leg.a)
        if abs(speed)<EPS:
            if abs(start)>=r:
                return False
        else:
            a,b = (-r-start)/speed,(r-start)/speed
            lo,hi = max(lo,min(a,b)),min(hi,max(a,b))
            if hi<=lo:
                return False
    return True


def cab_size(e, flight):
    length,width,height = flight['hackney']
    if e.get('type')=='slot':
        if e['min_width_m']<2.2:
            length,width,height = flight['wasp']
        width,height = height,width
    return length,width,height


def samples(leg, span, grid, flight, errors, shared):
    length,width,height = cab_size(leg.route,flight)
    n = math.ceil(leg.length*(span[1]-span[0])/2)
    hits = total = opened = 0
    for j in range(n+1):
        t = span[0]+(span[1]-span[0])*j/n
        cab = leg.box(t,t,width/2,height/2,length/2)
        if any(grid.hits(cab)):
            errors.add(leg.id+' cab blocked')
        if leg.route['kind']!='alley':
            continue
        def wall(s):
            probe = leg.box(t,t,leg.width/4+1.5,.15,.12,side=s*(leg.width/4+1.5))
            return any(grid.hits(probe))
        both = wall(-1) and wall(1)
        if not both and any(h.source!=leg.id for s in (-1,1) for h in shared.hits(
                leg.box(t,t,.5,leg.height/2+4,.3,side=s*(leg.width/2+.51)))):
            opened += 1  # another route needs this space, so no upright wall may stand here. Low ones look like stairs
            continue
        hits += both
        total += 1
    return hits,total,opened


def reserved(scene):
    grid = Grid()
    for leg in legs(scene['routes']):
        leg.reserve(grid)
    return grid


def validate(scene):
    errors = set()
    shared = reserved(scene)
    blocks = [Box(**b) for b in scene['blocks']]
    grid = Grid(blocks)
    limits = build.bounds(scene['district'])
    coverage = defaultdict(lambda:[0,0])
    for leg in legs(scene['routes']):
        w = max(leg.width,60 if leg.canyon else 0)
        size = w if leg.stack else 0
        broad = leg.box(0,1,w/2,leg.height/2,max(size/2,3))
        for b in blocks:
            if not broad.overlaps(b):
                continue
            actual = leg.minimum if (b.kind=='pinch' and b.source==leg.id
                                     and b.segment==leg.index) else w
            if sweep(leg,b,actual,leg.height,size):
                errors.add(f'{leg.id} clear space hit by {b.kind} {b.source}')
        span = clip(leg.a,leg.b,limits)
        if span:
            a,n,_ = samples(leg,span,grid,scene['flight'],errors,shared)
            if n:
                coverage[leg.id][0] += a
                coverage[leg.id][1] += n
    for key,(a,n) in coverage.items():
        if a*2<=n:
            errors.add(f'{key} both walls only {a}/{n}')
    for p in scene['places']:
        if p.get('hiding')=='ledge':
            slab = next((b for b in blocks if b.kind=='ledge' and b.source==p['id']),None)
            if not slab or slab.half[:2]!=(2,4.5):
                errors.add(p['id']+' missing ledge')
                continue
            x,y,z = slab.centre
            access = Box((x,y,z+500.3),(1.2,2.6,500))
            if any(grid.hits(access)):
                errors.add(p['id']+' blocked landing')
        if p['kind']=='landmark' and not any(b.source==p['id'] and b.kind=='landmark' for b in blocks) and not any(m['source']==p['id'] for m in scene['models']):
            errors.add(p['id']+' missing landmark')
    return sorted(errors)


def crossing(a,b):
    """Unconnected centre lines meeting in 3D, including vertical lines."""
    d = [x-y for x,y in zip(b.a,a.a)]
    u = [x-y for x,y in zip(a.b,a.a)]
    v = [x-y for x,y in zip(b.b,b.a)]
    for i,j in ((0,1),(0,2),(1,2)):
        det = u[i]*v[j]-u[j]*v[i]
        if abs(det)<EPS:
            continue
        s = (d[i]*v[j]-d[j]*v[i])/det
        t = (d[i]*u[j]-d[j]*u[i])/det
        if -EPS<=s<=1+EPS and -EPS<=t<=1+EPS and math.dist(a.point(s),b.point(t))<.01:
            return a.point(s)
        return


def findings(scene):
    f = scene['flight']
    limits = build.bounds(scene['district'])
    radius = (80/3.6)/math.radians(f['turn']*(1-(1-f['share'])*80/f['top']))
    messages = defaultdict(set)
    def label(e):
        return e['id']+' '+e.get('name',e['kind'])
    def inside(point):
        return all(l<=x<=h for x,(l,h) in zip(point,limits))
    local = []
    grid,shared = Grid(Box(**b) for b in scene['blocks']),reserved(scene)
    for e in scene['routes']:
        path = list(legs([e]))
        name = label(e)
        counts = [samples(leg,span,grid,f,set(),shared) for leg in path
                  if (span := clip(leg.a,leg.b,limits))]
        if sum(c[2] for c in counts)>sum(c[1] for c in counts):
            messages['mostly open, shares its space with other routes'].add(name)
        for leg in path:
            if not clip(leg.a,leg.b,limits):
                continue
            local.append(leg)
            if (leg.rise if e.get('one_way') else abs(leg.rise))*80/3.6>f['climb']*leg.run:
                messages['climb at 80 km/h'].add(name)
            for p in scene['places']:
                point = build.position(p)
                if sweep(leg,Box(point,(0,0,0)),leg.width,leg.height,leg.width if leg.stack else 0):
                    messages['place in route'].add(name+' / '+p['id']+' '+p['name'])
        last = 0
        for a,b in zip(path,path[1:]):
            angle = math.radians(abs((b.yaw-a.yaw+180)%360-180))
            if a.vertical or b.vertical or angle<EPS:
                last = 0
                continue
            tangent = radius*math.tan(angle/2)
            if inside(b.a):
                if (tangent+last>a.run or tangent>b.run or
                        radius*(1-math.cos(angle/2))>(a.width-f['hackney'][1])/2):
                    messages['bend at 80 km/h'].add(name)
                if min(a.length,b.length if not e.get('one_way') else math.inf)<1.5*100/3.6:
                    messages['short view at 100 km/h'].add(name)
            last = tangent
    for i,a in enumerate(local):
        for b in local[i+1:]:
            if a.id==b.id:
                continue
            p = crossing(a,b)
            if not p or not inside(p):
                continue
            def junction(e):
                return {e[k] for k in ('from','to') if k in e} | {v['id'] for v in e.get('joins',[])}
            if junction(a.route)&junction(b.route) and any(math.dist(p,q)<2 for q in (a.a,a.b,b.a,b.b)):
                continue
            messages['crossing'].add(label(a.route)+' / '+label(b.route))
    return {k: sorted(v) for k,v in messages.items()}


def main(keys):
    failed = False
    for key in keys or build.DATA[0]:
        scene = build.build(key)
        errors = validate(scene)
        print(key,len(scene['blocks']),'blocks', 'FAIL' if errors else 'OK')
        for err in errors:
            print('  BLOCK',err)
        for reason,items in findings(scene).items():
            print('  MAP',reason,'—',', '.join(items))
        failed |= bool(errors)
    return int(failed)


if __name__=='__main__':
    sys.exit(main(sys.argv[1:]))
