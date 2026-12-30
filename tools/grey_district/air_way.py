"""The way that the GPS finds between buildings from a road to a stop. CabFindAirWay in the game does the same."""
import heapq
import math

from geometry import Box

CELL,CLOSE,CLEAR,MOST = 12,18,5,2500


def air_way(start, stop, buildings):
    """Points from `start` to `stop`, or nothing if the GPS would give up."""
    def free(p, half=(CLEAR,)*3):
        return not any(buildings.hits(Box(p,half)))
    def at(c):
        return tuple(a+CELL*i for a,i in zip(start,c))
    zero = 0,0,0
    known,cost,before,done,todo = {zero:True},{zero:0},{},set(),[(0,zero)]
    for _ in range(MOST):
        if not todo:
            return []
        _,c = heapq.heappop(todo)
        if c in done:
            continue
        done.add(c)
        if math.dist(at(c),stop) <= CLOSE:
            way = [stop,at(c)]
            while c in before:
                c = before[c]
                way.append(at(c))
            return way[::-1]
        for d in ((x,y,z) for x in (-1,0,1) for y in (-1,0,1) for z in (-1,0,1) if x or y or z):
            n = tuple(a+b for a,b in zip(c,d))
            if n in done:
                continue
            if n not in known:
                known[n] = free(at(n))
            whole = cost[c]+CELL*math.hypot(d[0],d[1],1.5*d[2])
            if known[n] and whole < cost.get(n,math.inf):
                cost[n],before[n] = whole,c
                heapq.heappush(todo,(whole+1.3*math.dist(at(n),stop),n))
    return []
