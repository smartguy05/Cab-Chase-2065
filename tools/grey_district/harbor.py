"""Stands the tower of the airship terminal near the edge of the city, and writes game/Grey/harbor.json for the terminal and its gates.

It looks for a place where nothing flies and nothing hangs on a wall, and takes the ordinary towers there away. Run it after
landmarks.py, because city.py puts those towers back. A second run finds its own tower and only writes where it is.
"""
import json
import math
import random

import build
import city
from finds import grey
from geometry import Box, Grid
from landmarks import write_city

OUT = build.HERE.parents[1]/'game'/'Grey'
HALF = 41.        # Half of each of the two squares that make the tower. Turned 45 degrees to each other they fit under the neck
ROOM = 62.        # Half of the square that the tower needs for itself
ATTACHED = 80.    # Nothing that hangs on a wall is nearer than this
TOP_FLOOR = 1006  # Over every other roof, so that the ships pass over the city
GATES = 6
PEOPLE = 46


def points(thing):
    """Every place in a file of the grey city: rows that begin with x, y and z, or with a name and then those."""
    if isinstance(thing,dict):
        for v in thing.values():
            yield from points(v)
    elif isinstance(thing,list):
        row = thing[1:] if thing and isinstance(thing[0],str) else thing
        if len(row) >= 3 and all(isinstance(v,(int,float)) for v in row[:3]):
            yield tuple(row[:3])
        else:
            for v in row:
                yield from points(v)


def find(clear, attached, near):
    spots = [(x,y) for x in range(-2260,2261,20) for y in range(-2260,2261,20) if 2000 <= max(abs(x),abs(y))]
    for x,y in sorted(spots,key=lambda p: math.dist(p,near)):
        if any(math.dist((x,y),p[:2]) < ATTACHED for p in attached):
            continue
        hits = [h for h in clear.hits(Box((x,y,1755),(ROOM,ROOM,1750))) if h.source != 'landmark_halo_07']
        if not hits:
            return x,y
    raise SystemExit('There is no room for the terminal')


def without(rows, x, y):
    """The rows without what stands there, and without what only those held."""
    mine = Box((x,y,1755),(ROOM,ROOM,1760))
    near = [r for r in rows if math.dist(r[:2],(x,y)) < 260 and r[7] != city.KINDS.index('ground')]
    boxes = {id(r):Box(tuple(r[:3]),tuple(r[3:6]),r[6]) for r in near}
    gone = {id(r) for r in near if boxes[id(r)].overlaps(mine)}
    left = [r for r in near if id(r) not in gone]
    # What still stands on the ground, or reaches the far side of what was looked at, and everything that touches it
    stood = [r for r in left if r[2]-r[5] < 1 or math.dist(r[:2],(x,y)) > 200]
    held = {id(r) for r in stood}
    while stood:
        r = stood.pop()
        b = Box(tuple(r[:3]),tuple(v+.4 for v in r[3:6]),r[6])
        for q in left:
            if id(q) not in held and b.overlaps(boxes[id(q)]):
                held.add(id(q))
                stood.append(q)
    loose = {id(r) for r in left if id(r) not in held}
    print(f'{len(gone)} blocks made room, and {len(loose)} that they held went with them')
    return [r for r in rows if id(r) not in gone|loose]


def dress(x, y, top, yaw):
    """The terminal among the other landmarks, and people on its forecourt and its roof. What an earlier run put there goes first."""
    path = OUT/'landmarks.json'
    data = grey('landmarks')
    data['models'] = [m for m in data['models'] if m[0] != 'terminal']+[['terminal',x,y,top,yaw,1]]
    data['pieces'] = [p for p in data['pieces'] if math.dist(p[1:3],(x,y)) > 90 or abs(p[3]-top) > 30]
    rng = random.Random('harbor')
    step = 360/GATES
    for i in range(PEOPLE):
        roof = i%4 == 0
        # Between two piers, in small groups by the doors, or at the railing of the roof
        a = rng.randrange(GATES)*step+step/2+rng.choice((-9,-3,4,10))+rng.uniform(-1.4,1.4)
        r,up = (60.5+rng.uniform(-1,1),15.8) if roof else (63.5+rng.uniform(-1.2,1.8),.05)
        t = math.radians(yaw+a)
        look = yaw+a+(0 if roof or rng.random() < .5 else 180)+rng.uniform(-50,50)
        data['pieces'].append(['person_'+rng.choice(('office','tourist','tourist','shopper','stroll','hail')),round(x+r*math.cos(t),2),round(y+r*math.sin(t),2),round(top+up,2),round((look+90)%360,2)])
    path.write_text('{'+',\n'.join(f'"{k}":[\n'+',\n'.join(json.dumps(q,separators=(',',':')) for q in rows)+'\n]' for k,rows in data.items())+'}\n')


def main():
    data = grey('city')
    path = OUT/'harbor.json'
    top = TOP_FLOOR*build.FLOOR
    tower = data['kinds'].index('tower')
    place = next(p for p in build.read('map/places.json')['places'] if p['id'] == 'landmark_halo_07')
    want = place['x'],place['y']
    there = [r for r in data['blocks'] if r[7] == tower and abs(r[2]+r[5]-top) < .01 and r[3] == r[4] == HALF]
    if there:
        x,y = there[0][:2]
    else:
        attached = [p for name in ('garages','ledges','finds','glows','platforms','trams','landmarks') for p in points(grey(name)) if p[2] < top-5]
        x,y = find(city.keep_clear()[0],attached,want)
        rows = without(data['blocks'],x,y)
        # No block is longer than city.MOST
        n = math.ceil(top/city.MOST)
        for yaw in (0,45):
            rows += [[x,y,round(top*(i+.5)/n,2),HALF,HALF,round(top/n/2,2),yaw,tower] for i in range(n)]
        write_city(OUT/'city.json',data,rows)
    if math.dist((x,y),want) > 1:
        print(f'Put "x": {x}, "y": {y} into places.json for {place["id"]}')
    # The first gate looks to the edge of the city, half a step aside so that two ships see it from both sides
    out = math.degrees(math.atan2(y,x))
    path.write_text(json.dumps({'terminal':[x,y,top],'yaw':round(out/5)*5,'gates':GATES})+'\n')
    dress(x,y,top,round(out/5)*5)
    print('The terminal is at',x,y,top)


if __name__ == '__main__':
    main()
