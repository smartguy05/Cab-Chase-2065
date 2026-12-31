"""The tram tracks of Tramway Cross in the grey city: six single tracks from the map, joined two and two through the double rails of the Star.

The city keeps a slot of 6 by 6 metres free along each line of the map. A tram and the beam above it fill it. In the square round the Star the tracks bend and climb to its three levels.
The numbers stand in content/tuning.json, under trams. Run it after city.py, garages.py and stations.py, if the city has changed.
With the word line_9 it only lays what is left of Line 9 again.
"""
import collections
import json
import math
import sys

import build
from finds import standing_there
from geometry import Box, Grid, legs

STEP = 5  # Metres between the points that are written
T = build.read('tuning.json')['trams']
STAR = T['star']
LOW, HIGH, WIDE = 3.95, 1.5, 1.6  # Below the rail hangs a tram, above it is the beam
HALF = STAR['half_m']
WHY = collections.Counter()


def soft(t):
    t = max(0,min(1,t))
    return t*t*(3-2*t)


def arm(star, k, up, end, z, join):
    """From the middle of the Star over one of its arms to a line of the map, and along that to its end."""
    sx,sy,yaw = star
    a = math.radians(yaw+60*k)
    c,s = math.cos(a),math.sin(a)
    hub,(ex,ey) = end[0],end[1][:2]
    long = math.dist(hub,(ex,ey))
    dx,dy = (ex-hub[0])/long,(ey-hub[1])/long
    p,q = (sx+c*HALF,sy+s*HALF),(hub[0]+dx*join,hub[1]+dy*join)
    pull = math.dist(p,q)
    bend = []
    for i in range(1,60):
        t = i/60
        h = 2*t**3-3*t*t+1,t**3-2*t*t+t,-2*t**3+3*t*t,t**3-t*t
        bend.append(tuple(h[0]*u+h[1]*pull*v+h[2]*w+h[3]*pull*o for u,v,w,o in ((p[0],c,q[0],dx),(p[1],s,q[1],dy))))
    way,left = [(sx,sy)],STEP
    rough = [(sx,sy),p,*bend,q,(ex,ey)]
    for u,v in zip(rough,rough[1:]):
        size,done = math.dist(u,v),0
        while size-done >= left:
            done += left
            way.append((u[0]+(v[0]-u[0])*done/size,u[1]+(v[1]-u[1])*done/size))
            left = STEP
        left -= size-done
    bent = HALF+sum(math.dist(u,v) for u,v in zip(rough[1:],rough[2:-1]))
    way = way[:len(way)-round(T['end_before_m']/STEP)]
    return way,[z+up*(1-soft((i*STEP-HALF)/(bent-HALF))) for i in range(len(way))],bent


def radius(way):
    """The tightest bend, measured over 10 metres to each side."""
    out = 1e9
    for a,b,c in zip(way,way[2:],way[4:]):
        area = abs((b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0]))/2
        if area > .01:
            out = min(out,math.dist(a,b)*math.dist(b,c)*math.dist(a,c)/(4*area))
    return out


def apart(m):
    """How far each rail is from the middle of the line, so many metres from the middle of the Star."""
    return T['tracks_m']/2*(1-soft((m-HALF)/T['merge_m']))


def tiles(way, heights):
    for i,((a,b),(p,q)) in enumerate(zip(zip(way,way[1:]),zip(heights,heights[1:]))):
        yield Box(((a[0]+b[0])/2,(a[1]+b[1])/2,(p+q)/2+(HIGH-LOW)/2),(math.dist(a,b)/2+.3,WIDE+apart(i*STEP),(HIGH+LOW)/2+abs(p-q)/2),
                  math.degrees(math.atan2(b[1]-a[1],b[0]-a[0])),'track')


def free(boxes, *grids):
    return not any(True for b in boxes for g in grids for _ in g.hits(b))


def lay(ends, hub, z, taken, *grids):
    """The best place for the Star, with the way of each line: gentle slopes and wide bends, near its place on the map."""
    order = sorted(ends,key=lambda n: math.atan2(ends[n][1]-hub[1],ends[n][0]-hub[0])%math.tau)
    tries = []
    for down in (0,1):  # How many of its levels lie below the lines
        for x in range(-32,33,8):
            for y in range(-32,33,8):
                for yaw in range(0,360,5):
                    at,cost,arms = (hub[0]+x,hub[1]+y,yaw),math.hypot(x,y)/40,[]
                    for i,n in enumerate(order):
                        up = STAR['levels_m'][i%3]-STAR['levels_m'][down]
                        far = abs((math.degrees(math.atan2(ends[n][1]-at[1],ends[n][0]-at[0]))-yaw-60*i+180)%360-180)
                        cost += (far/25)**2+(abs(up)/8)**2*(2 if n in (4,6,8) else 1)/2
                    tries.append((cost,down,at))
    for cost,down,at in sorted(tries)[:1500]:
        base = z-STAR['levels_m'][down]
        parts = [Box((at[0],at[1],base+up+(HIGH-LOW)/2),(HALF+4,WIDE+T['tracks_m']/2,(HIGH+LOW)/2),at[2]+60*i) for i,up in enumerate(STAR['levels_m'])]
        parts += [Box((at[0],at[1],base+12.7),(15,15,14.2),at[2]+turn) for turn in (0,45)]
        if not free(parts,taken,*grids):
            continue
        found = {}
        for i,n in enumerate(order):
            up = STAR['levels_m'][i%3]-STAR['levels_m'][down]
            best = None
            for join in range(80,261,10):
                way,heights,bent = arm(at,i,up,(hub,ends[n]),z,join)
                bend,steep = radius(way),max(abs(p-q) for p,q in zip(heights,heights[1:]))/STEP
                why = 'bend' if bend < T['tightest_m'] else 'steep' if steep > T['steepest'] else None
                if not why:
                    road = list(tiles(way[8:],heights[8:]))
                    # The slot is kept free already, and stops may stand right beside it
                    why = None if free(road,*grids) and free(road[:round(bent/STEP)-7],taken) else 'touch'
                WHY[n,why] += 1
                if why:
                    continue
                if not best or steep+8/bend < best[0]:
                    best = steep+8/bend,way,heights,bend,steep
            if not best:
                break
            found[i] = n,*best[1:]
        if len(found) == 6 and all(free(tiles(found[a][1][11:80],found[a][2][11:80]),Grid(tiles(found[b][1][11:80],found[b][2][11:80]))) for a in range(6) for b in range(a)):
            return at,base,found
    raise SystemExit(f'There is no room for the Star and its lines: {dict(WHY)}')


def beside(way, side):
    """The rail on one side of the way, 1 for the right."""
    out = []
    for i,(x,y,h,m) in enumerate(way):
        a,b = way[max(0,i-1)],way[min(len(way)-1,i+1)]
        d = math.atan2(b[1]-a[1],b[0]-a[0])
        out.append((x+math.sin(d)*side*apart(m),y-math.cos(d)*side*apart(m),h))
    return out


def main():
    blocks,taken = standing_there()
    flown = Grid()
    for leg in legs(e for e in build.DATA[1] if e['kind'] not in ('tram','air','alley')):
        leg.reserve(flown)
    solid = Grid(blocks)
    points = build.read('map/routes.json')['points']
    ends = {int(p['id'].split('_')[1]):(p['x'],p['y']) for p in points if p['id'].startswith('tram_') and p['id'].endswith('_end')}
    hub = next(p for p in points if p['id'] == 'tram_cross')
    z = hub['floor']*build.FLOOR+T['rail_up_m']
    at,base,found = lay(ends,(hub['x'],hub['y']),z,Grid(taken),solid,flown)
    print(f"The Star: {math.dist(at[:2],(hub['x'],hub['y'])):.0f} m from its place, turned {at[2]} degrees, its lowest rail at {base:.1f} m")
    lines,rails,wires = [],[],[]
    for a in range(3):
        (one,back,up,*_),(two,way,to,*_) = found[a],found[a+3]
        for n,_,_,bend,steep in (found[a],found[a+3]):
            print(f'  Line {n}: tightest bend {bend:.0f} m, steepest {steep*100:.0f}%')
        middle = len(back)-1
        line = [(*p,h,(middle-i)*STEP) for i,(p,h) in enumerate(zip(reversed(back),reversed(up)))]+[(*p,h,(i+1)*STEP) for i,(p,h) in enumerate(zip(way[1:],to[1:]))]
        both = [beside(line,side) for side in (1,-1)]
        lines.append({'lines':[one,two],'star':middle,'right':[[round(v,2) for v in p] for p in both[0]],'left':[[round(v,2) for v in p] for p in both[1]]})
        every = round(20/STEP)
        for start,stop,on in ((middle-round(HALF/STEP),0,-every),(middle+round(HALF/STEP),len(line)-1,every)):
            for i in range(start,stop,on):
                j = max(0,min(len(line)-1,i+on))
                for k in range(1 if apart(line[i][3]) < .05 else 2):
                    p,q = both[k][i],both[k][j]
                    rails.append([round(v,2) for v in ((p[0]+q[0])/2,(p[1]+q[1])/2,(p[2]+q[2])/2,math.degrees(math.atan2(q[1]-p[1],q[0]-p[0])),math.degrees(math.atan2(q[2]-p[2],math.dist(p[:2],q[:2]))),math.dist(p,q))])
        for i in range(2,len(line)-1,round(T['wires_every_m']/STEP)):
            x,y,h,m = line[i]
            if m < HALF:
                continue
            d = math.atan2(line[i+1][1]-line[i-1][1],line[i+1][0]-line[i-1][0])
            for side in (1,-1):
                n = -math.sin(d)*side,math.cos(d)*side
                yaw = math.degrees(math.atan2(n[1],n[0]))
                k = next((k for k in range(1,round(T['wires_reach_m'])) if any(solid.hits(Box((x+n[0]*(k+.5),y+n[1]*(k+.5),h+T['wire_up_m']),(.5,.1,.1),yaw)))),None)
                # In its slot it hangs on the building
                if k and k > 4:
                    wires.append([round(v,2) for v in (x,y,h+T['wire_up_m'],yaw,0,k+1)])
        print(f'Line {one} to {two}: {len(line)*STEP} m')
    # The Star hangs on ropes to the buildings around it: from its six posts, and from the hangers of each level
    hung = [(16,60*i+30,STAR['levels_m'][-1]+7.4,30) for i in range(6)]
    hung += [(math.hypot(36,4.94),60*i+half+s*math.degrees(math.atan2(4.94,36)),up+14,24) for i,up in enumerate(STAR['levels_m']) for half in (0,180) for s in (1,-1)]
    for r,deg,up,steep in hung:
        a = math.radians(at[2]+deg)
        x,y,h = at[0]+r*math.cos(a),at[1]+r*math.sin(a),base+up
        best = None
        for turn in range(-60,61,10):
            for rise in (steep,45,60):
                b,e = a+math.radians(turn),math.radians(rise)
                k = next((k for k in range(4,160) if any(solid.hits(Box((x+math.cos(b)*math.cos(e)*k,y+math.sin(b)*math.cos(e)*k,h+math.sin(e)*k),(.5,.5,.5),0)))),None)
                if k and (not best or k+abs(turn)/3 < best[0]):
                    best = k+abs(turn)/3,b,rise,k
        if best:
            wires.append([round(v,2) for v in (x,y,h,math.degrees(best[1]),best[2],best[3]+1)])
        else:
            print('One rope of the Star finds no building')
    print(f'{len(rails)} pieces of rail, {len(wires)} wires')
    out = {'star':[round(v,2) for v in (*at[:2],base,at[2])],'step_m':STEP}
    text = json.dumps(out)[:-1]+''.join(f',\n"{k}":[\n'+',\n'.join(json.dumps(r,separators=(',',':')) for r in rows)+'\n]' for k,rows in (('lines',lines),('rails',rails),('wires',wires)))+'}\n'
    (build.HERE.parents[1]/'game'/'Grey'/'trams.json').write_text(text)

    line_9(solid)


def line_9(solid=None):
    """What is left of Line 9: a stretch of rail that hangs from the buildings, with the torn end at the place where it broke. It changes nothing else."""
    solid = solid or Grid(standing_there()[0])
    points = {p['id']:p for p in build.read('map/routes.json')['points']}
    (ax,ay,z),(bx,by,_) = (build.position(points[i]) for i in ('tram_cross','line9_break'))
    z += T['rail_up_m']
    long = math.dist((ax,ay),(bx,by))
    dx,dy,yaw = (bx-ax)/long,(by-ay)/long,math.degrees(math.atan2(by-ay,bx-ax))
    start,end = T['line_9']['from_m'],T['line_9']['broken_m']
    at = lambda m: (ax+dx*m,ay+dy*m)
    n = round((end-10-start)/20)
    each = (end-10-start)/n
    rails = [[round(v,2) for v in (*at(start+each*(i+.5)),z,yaw,0,each)] for i in range(n)]
    wires = []
    for m in range(start+5,end+1,15):
        x,y = at(m)
        for side in (1,-1):
            best = None
            for turn in range(-60,61,15):
                for rise in (15,30,45,60):
                    a,e = math.radians(yaw+90*side+turn),math.radians(rise)
                    k = next((k for k in range(2,110) if any(solid.hits(Box((x+math.cos(a)*math.cos(e)*k,y+math.sin(a)*math.cos(e)*k,z+T['wire_up_m']+math.sin(e)*k),(.5,.5,.5),0)))),None)
                    if k and (not best or k+abs(turn)/3 < best[0]):
                        best = k+abs(turn)/3,math.degrees(a),rise,k
            if best:
                wires.append([round(v,2) for v in (x,y,z+T['wire_up_m'],*best[1:3],best[3]+1)])
    path = build.HERE.parents[1]/'game'/'Grey'/'trams.json'
    lines = path.read_text().rstrip().removesuffix('}').split(',\n"line_9":')[0]
    path.write_text(lines+',\n"line_9":'+json.dumps({'rails':rails,'wires':wires,'end':[round(v,2) for v in (*at(end),z,yaw)]})+'}\n')
    print(f'Line 9: {end-start} m of rail, {len(wires)} wires')


if __name__ == '__main__':
    line_9() if 'line_9' in sys.argv[1:] else main()
