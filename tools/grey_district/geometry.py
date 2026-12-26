"""City metres. Box yaw turns east towards north."""
import math
from collections import defaultdict
from dataclasses import dataclass, field

EPS = 1e-7


def mix(a, b, t):
    return tuple(x + (y-x)*t for x, y in zip(a, b))


def clip(a, b, bounds, pad=(0, 0, 0)):
    """Line parameters inside an expanded district."""
    lo, hi = 0., 1.
    for x, y, (l, h), p in zip(a, b, bounds, pad):
        if x == y:
            if not l-p <= x <= h+p:
                return None
        else:
            u, v = (l-p-x)/(y-x), (h+p-x)/(y-x)
            lo, hi = max(lo, min(u, v)), min(hi, max(u, v))
    if hi > lo:
        return lo, hi


@dataclass
class Box:
    centre: tuple
    half: tuple
    yaw: float = 0
    kind: str = 'tower'
    source: str = ''
    segment: int = -1
    axes: tuple = field(init=False)

    def __post_init__(self):
        t = math.radians(self.yaw)
        c, s = math.cos(t), math.sin(t)
        self.axes = ((c, s), (-s, c))
        x, y, z = self.half
        self.rx = abs(c)*x + abs(s)*y
        self.ry = abs(s)*x + abs(c)*y

    def record(self):
        return {k: getattr(self, k) for k in ('centre','half','yaw','kind','source','segment')}

    def overlaps(self, other):
        """Separating axes for two upright, turned boxes. Touching is OK."""
        dx = self.centre[0]-other.centre[0]
        dy = self.centre[1]-other.centre[1]
        if (abs(dx)+EPS >= self.rx+other.rx or abs(dy)+EPS >= self.ry+other.ry or
                abs(self.centre[2]-other.centre[2])+EPS >= self.half[2]+other.half[2]):
            return False
        (u,v), (x,y) = self.axes[0], other.axes[0]
        c, s = abs(u*x+v*y), abs(u*y-v*x)
        a,b,_ = self.half
        d,e,_ = other.half
        return (abs(dx*u+dy*v)+EPS < a+c*d+s*e and abs(dy*u-dx*v)+EPS < b+s*d+c*e
                and abs(dx*x+dy*y)+EPS < d+c*a+s*b and abs(dy*x-dx*y)+EPS < e+s*a+c*b)


class Grid:
    def __init__(self, boxes=()):
        self.cells = defaultdict(list)
        for box in boxes:
            self.add(box)

    @staticmethod
    def keys(box):
        x,y,_ = box.centre
        for i in range(math.floor((x-box.rx)/40), math.floor((x+box.rx)/40)+1):
            for j in range(math.floor((y-box.ry)/40), math.floor((y+box.ry)/40)+1):
                yield i,j

    def add(self, box):
        for key in self.keys(box):
            self.cells[key].append(box)

    def hits(self, box):
        for key in self.keys(box):
            for other in self.cells.get(key, ()):
                if box.overlaps(other):
                    yield other


@dataclass
class Leg:
    route: dict
    index: int
    a: tuple
    b: tuple

    def __post_init__(self):
        self.id = self.route['id']
        self.width = self.route['width_m']
        self.height = self.route['height_m']
        self.minimum = self.route.get('min_width_m', self.width)
        self.length = math.dist(self.a, self.b)
        self.run = math.dist(self.a[:2], self.b[:2])
        self.rise = self.b[2]-self.a[2]
        self.yaw = math.degrees(math.atan2(self.b[1]-self.a[1], self.b[0]-self.a[0]))
        self.vertical = self.run < EPS
        self.stack = self.vertical or (self.route.get('type') == 'chimney' and
                                       abs(self.rise) > self.run)
        self.canyon = self.route['kind'] in ('lane','freight')

    def point(self, t):
        return mix(self.a, self.b, t)

    def box(self, lo, hi, half_width, half_height, extend=0, side=0, up=0,
            forward=0, kind='clear'):
        x,y,z = self.point((lo+hi)/2)
        angle = math.radians(self.yaw)
        c,s = math.cos(angle), math.sin(angle)
        half = (self.run*(hi-lo)/2+extend, half_width, abs(self.rise)*(hi-lo)/2+half_height)
        return Box((x-s*side+c*forward, y+c*side+s*forward, z+up),
                   half, self.yaw, kind, self.id, self.index)

    def intervals(self, lo, hi, step):
        n = max(1, math.ceil((hi-lo)*self.length/step))
        for i in range(n):
            yield lo+(hi-lo)*i/n, lo+(hi-lo)*(i+1)/n

    def reserve(self, grid):
        """Cover the continuous sweep, including end caps and cab overhang on slopes."""
        w = max(self.width, 60 if self.canyon else 0)/2
        h = self.height/2
        step = self.length if self.vertical else min(70, 3*self.length/max(.01,abs(self.rise)))
        for l,r in self.intervals(0,1,step):
            grid.add(self.box(l,r,w,h,max(w if self.stack else 0, 2.65)))
        for t in (0,1):
            end = self.index+t in (0,len(self.route['path'])-1)
            reach = 2.9 if end and not self.stack and not self.canyon else max(w,2.9)
            grid.add(self.box(t,t,w,h,reach,kind='bend'))


def legs(routes):
    for route in routes:
        for i,(a,b) in enumerate(zip(route['path'],route['path'][1:])):
            yield Leg(route,i,a,b)
