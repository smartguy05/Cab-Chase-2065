"""Nothing in the city floats: towers with openings where something flies through, and buildings under whatever hangs in the air."""
import math
from collections import defaultdict

from geometry import Box, Grid

FLOOR = 3.5
CELL = 8.       # Metres across one cell of a tower
AIR = 7.        # Metres more above and below whatever flies through an opening
CARRY = .15     # The share of a tower that must be left to carry what is above
TOUCH = .3      # Metres. Whatever is this near stands on or against the other
REACH = 160.    # The longest bridge, in metres
EVERY = 45.     # Metres of loose wall for each building behind it


def cells_of(half):
    return max(2, round(2*half/CELL))


def tower(x, y, a, b, yaw, high, hits, back=None, source='city'):
    """The boxes of a tower from the ground, with openings for `hits`. Above `back` it is one cell narrower on each side.

    It ends where too little of it is left to stand on.
    """
    nx,ny = cells_of(a),cells_of(b)
    t = math.radians(yaw)
    c,s = math.cos(t),math.sin(t)
    da,db = a/nx,b/ny
    whole = {(i,j) for i in range(nx) for j in range(ny)}
    inner = {(i,j) for i,j in whole if 0 < i < nx-1 and 0 < j < ny-1} or whole
    back = high if back is None else round(back/FLOOR)*FLOOR
    # What each thing that flies through takes away, in whole floors
    taken,cuts = [],{0.,high,min(back,high)}
    for h in hits:
        z0 = math.floor((h.centre[2]-h.half[2]-AIR)/FLOOR)*FLOOR
        z1 = math.ceil((h.centre[2]+h.half[2]+AIR)/FLOOR)*FLOOR
        if z1 <= 0 or z0 >= high:
            continue
        gone = set()
        for i,j in whole:
            u,v = (2*i+1)*da-a,(2*j+1)*db-b
            if Box((x+u*c-v*s,y+u*s+v*c,h.centre[2]),(da,db,1),yaw).overlaps(h):
                gone.add((i,j))
        if gone:
            taken.append((z0,z1,gone))
            cuts |= {max(0.,z0),min(high,z1)}
    cuts = sorted(cuts)
    levels = []
    for z0,z1 in zip(cuts,cuts[1:]):
        free = set(whole if z1 <= back else inner)
        for l,h,gone in taken:
            if l < z1 and h > z0:
                free -= gone
        if levels:
            under = levels[-1][2]
            # Only what stands on something, or is joined to what does, stays
            on = free & under
            if len(on) < CARRY*len(whole if z1 <= back else inner):
                break
            free = joined(free,on)
        elif len(free) < CARRY*len(whole):
            break
        if levels and levels[-1][2] == free:
            levels[-1][1] = z1
        else:
            levels.append([z0,z1,free])
    tall = min((outlines(levels,far) for far in (True,False)),key=len) if levels else []
    boxes = []
    for (i0,i1,j0,j1),z0,z1 in sorted(tall,key=lambda t:(t[1],t[0])):
        u,v = (i0+i1)*da-a,(j0+j1)*db-b
        boxes.append(Box((x+u*c-v*s,y+u*s+v*c,(z0+z1)/2),((i1-i0)*da,(j1-j0)*db,(z1-z0)/2),yaw,'tower',source))
    return boxes


def outlines(levels, far):
    """The levels of a tower as upright boxes. `far` first carries on whatever goes straight up from below."""
    tall,going = [],{}
    for z0,_,free in levels:
        now = {}
        if not far:
            whole = {r:None for r in rectangles(free)}
        for r in sorted(going,key=lambda r:-(r[1]-r[0])*(r[3]-r[2])):
            mine = {(i,j) for i in range(r[0],r[1]) for j in range(r[2],r[3])}
            if (mine <= free) if far else (r in whole):
                now[r] = going[r]
                free = free-mine
        tall += [(r,going[r],z0) for r in going.keys()-now.keys()]
        now |= {r:z0 for r in (rectangles(free) if far else whole.keys()-now.keys())}
        going = now
    return tall+[(r,z,levels[-1][1]) for r,z in going.items()]


def joined(free, start):
    found,todo = set(start),list(start)
    while todo:
        i,j = todo.pop()
        for n in ((i+1,j),(i-1,j),(i,j+1),(i,j-1)):
            if n in free and n not in found:
                found.add(n)
                todo.append(n)
    return found


def rectangles(cells):
    """The same cells as few rectangles, the largest first."""
    left = set(cells)
    while left:
        best = None
        for i,j in left:
            wide = math.inf
            k = i
            while (k,j) in left:
                n = 0
                while n < wide and (k,j+n) in left:
                    n += 1
                wide = n
                k += 1
                size = (k-i)*wide
                if not best or size > best[0] or (size == best[0] and (i,k,j,j+wide) < best[1:]):
                    best = size,i,k,j,j+wide
        _,i0,i1,j0,j1 = best
        yield i0,i1,j0,j1
        left -= {(i,j) for i in range(i0,i1) for j in range(j0,j1)}


def near(box):
    return Box(box.centre,tuple(v+TOUCH for v in box.half),box.yaw,box.kind,box.source)


class Standing:
    """Everything that stands on the ground, or on something that does."""

    def __init__(self, blocks):
        self.blocks = []
        self.where = defaultdict(list)
        self.up = set()
        for b in blocks:
            self.put(b)
        self.spread([i for i,b in enumerate(self.blocks) if b.kind == 'ground'])

    def put(self, box):
        i = len(self.blocks)
        self.blocks.append(box)
        for key in Grid.keys(near(box)):
            self.where[key].append(i)
        return i

    def beside(self, box):
        wide,seen = near(box),set()
        for key in Grid.keys(wide):
            for i in self.where.get(key,()):
                if i not in seen:
                    seen.add(i)
                    if wide.overlaps(self.blocks[i]):
                        yield i

    def spread(self, todo):
        self.up.update(todo)
        while todo:
            for i in self.beside(self.blocks[todo.pop()]):
                if i not in self.up:
                    self.up.add(i)
                    todo.append(i)

    def add(self, boxes):
        self.spread([self.put(b) for b in boxes])

    def loose(self):
        return [i for i in range(len(self.blocks)) if i not in self.up]


def places_for(b):
    """Where a building could stand to carry a box: behind any of its sides, or a thin one right under it."""
    x,y,_ = b.centre
    t = math.radians(b.yaw)
    c,s = math.cos(t),math.sin(t)
    for r in (12.,8.,5.,3.):
        for away in (r*.9,r*.5):
            for u,v in ((0,b.half[1]+away),(0,-b.half[1]-away),(b.half[0]+away,0),(-b.half[0]-away,0)):
                yield x+u*c-v*s,y+u*s+v*c,r,r
    yield x,y,2.,2.


def carry(blocks, clear):
    """Adds a building or a bridge wherever something hangs in the air. Gives back the city and the numbers of what still does."""
    city = Standing(blocks)
    helped = defaultdict(list)
    for i in city.loose():
        b = city.blocks[i]
        # A long wall gets several, even when the first already holds it
        if any(math.dist(b.centre,q) < EVERY for q in helped[b.source]):
            continue
        made = building(b,clear)
        if made or i not in city.up:
            helped[b.source].append(b.centre)
            city.add(made or bridge(city,b,clear))
    # Whatever is still loose has something else near it by now
    for _ in range(3):
        for i in city.loose():
            if i not in city.up:
                city.add(bridge(city,city.blocks[i],clear) or masts(city.blocks[i],clear))
    return city,city.loose()


def own(b, clear):
    """What a box is allowed to touch: the free space of its own place, and that of a junction it already stands in."""
    return {b.source}|{h.source for h in clear.hits(b) if h.source == 'junction'}


def allowed(boxes, may):
    for b in boxes:
        b.may = may
    return boxes


def building(b, clear):
    x,y,z = b.centre
    foot = z-b.half[2]
    def hits(at, half, high, may=()):
        around = Box((*at,high/2),(*half,high/2),b.yaw)
        return list({id(h):h for h in clear.hits(around) if h.source not in may}.values())
    if b.kind != 'wall' and min(b.half[:2]) > 1.9 and foot > 1:
        # Right under it, with the same outline, or wide enough to stand on both sides of a road
        may = own(b,clear)
        for more in (0,20,40):
            half = b.half[0]+more,b.half[1]+more
            made = tower(x,y,*half,b.yaw,foot,hits((x,y),half,foot,may))
            if any(near(b).overlaps(m) for m in made):
                return allowed(made,may)
    top = math.ceil((z+b.half[2]+FLOOR)/FLOOR)*FLOOR
    for x,y,a,e in places_for(b):
        # Look near its top first, because most places fail there
        if any(clear.hits(Box((x,y,z),(a/4,e/4,1),b.yaw))):
            continue
        made = tower(x,y,a,e,b.yaw,top,hits((x,y),(a,e),top))
        if any(near(b).overlaps(m) for m in made):
            return made
    return []


def masts(b, clear):
    """Up to three slim towers round something that hangs over a wide junction with nothing near, each with a beam to it."""
    x,y,z = b.centre
    top = math.ceil((z+b.half[2])/FLOOR)*FLOOR
    may,made,used = own(b,clear),[],[]
    for away in range(30,int(REACH),10):
        for turn in range(0,360,15):
            if len(used) == 3 or any(abs((turn-u+180)%360-180) < 90 for u in used):
                continue
            c,s = math.cos(math.radians(turn)),math.sin(math.radians(turn))
            px,py = x+away*c,y+away*s
            beam = Box((x+away/2*c,y+away/2*s,z),(away/2,2,2),turn,'wall','city')
            if any(h.source not in may for h in clear.hits(beam)):
                continue
            mast = tower(px,py,9,9,turn,top,list({id(h):h for h in clear.hits(Box((px,py,top/2),(9,9,top/2),turn))}.values()))
            if any(near(beam).overlaps(m) for m in mast):
                made += allowed([beam],may)+mast
                used.append(turn)
    return made


def bridge(city, b, clear):
    """A beam from a box to the nearest thing that stands and that can be reached in a straight, level line."""
    x,y,z = b.centre
    t = math.radians(b.yaw)
    c,s = math.cos(t),math.sin(t)
    ends = [(x+u*c-v*s,y+u*s+v*c) for u,v in ((0,b.half[1]),(0,-b.half[1]),(b.half[0],0),(-b.half[0],0))]
    level = min(b.half[2],1.5)
    n = max(1,math.ceil((b.half[2]-level)/6))
    heights = [z+(b.half[2]-level)*k/n for k in range(-n,n+1)]
    may = own(b,clear)
    tried = set()
    for reach in (40.,90.,REACH):
        found = {i for key in Grid.keys(Box(b.centre,(reach,reach,1))) for i in city.where.get(key,()) if i in city.up}-tried
        tried |= found
        ways = []
        for i in found:
            o = city.blocks[i]
            if o.half[2] < 1.5:
                continue
            for h in heights:
                if abs(o.centre[2]-h) > o.half[2]-1:
                    continue
                for px,py in ends:
                    # The nearest place on it, a little inside
                    dx,dy = px-o.centre[0],py-o.centre[1]
                    (ux,uy),(vx,vy) = o.axes
                    u = max(-o.half[0]*.8,min(o.half[0]*.8,dx*ux+dy*uy))
                    v = max(-o.half[1]*.8,min(o.half[1]*.8,dx*vx+dy*vy))
                    q = o.centre[0]+u*ux+v*vx,o.centre[1]+u*uy+v*vy
                    ways.append((math.dist(q,(px,py)),px,py,*q,h))
        for long,px,py,qx,qy,h in sorted(ways)[:400]:
            if long > REACH:
                break
            if long < .1:
                continue
            for r in (1.5,.4):
                beam = Box(((px+qx)/2,(py+qy)/2,h),(long/2,r,min(r,level)),math.degrees(math.atan2(qy-py,qx-px)),'wall','city')
                if all(h.source in may for h in clear.hits(beam)):
                    return allowed([beam],may)
    return []
