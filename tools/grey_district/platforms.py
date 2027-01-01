"""Platforms where the trams wait, at the end of each of the six lines: a deck beside each tram, a shelter, and people. And the west platform of Tramway Cross, where a cab stops.

They hang on ropes from the buildings and keep out of every lane. Run it after trams.py. It is quick and changes nothing else.
The trams stand where trams.together, apart_m and the length of a tram put them, so run it again if one of those changes.
"""
import json
import math
import random

import build
from finds import grey, standing_there
from geometry import Box, Grid, legs

T = build.read('tuning.json')['trams']
TRAM = 18            # Metres, the length of the model
FROM_RAIL = 8.79     # From the rail to the front edge of the deck, as tools/middles/stops/README.md has it
UNDER_RAIL = 3.54
WHOLE = (-10.3,10.3,-1.3,7.1,-.6,7.4)
ROPE = 130
WEST = (50,600)      # Where the map first had the west platform


def turned(at, yaw, x, y, z=0):
    c,s = math.cos(math.radians(yaw)),math.sin(math.radians(yaw))
    return at[0]+x*c-y*s,at[1]+x*s+y*c,at[2]+z


def part(at, yaw, box, more=0):
    a,b,c,d,e,f = box
    return Box(turned(at,yaw,(a+b)/2,(c+d)/2,(e+f)/2),((b-a)/2+more,(d-c)/2+more,(f-e)/2+more),yaw)


def rope(p, yaw, solid, others):
    """The nicest way from here up to a building."""
    best = None
    for turn in range(-75,76,15):
        for rise in (12,25,40,55):
            a,e = math.radians(yaw+turn),math.radians(rise)
            way = math.cos(a)*math.cos(e),math.sin(a)*math.cos(e),math.sin(e)
            for k in range(2,ROPE):
                q = Box(tuple(p[i]+way[i]*(k+.5) for i in range(3)),(.6,.6,.6),0)
                if any(True for _ in solid.hits(q)):
                    if not best or k+abs(turn)/3 < best[0]:
                        best = k+abs(turn)/3,math.degrees(a)%360,rise,k+1
                    break
                if any(True for g in others for _ in g.hits(q)):
                    break
    return best and best[1:]


def west(out, solid, flown, rng):
    """The west platform has a name and a stop of its own. It stands where the track passes nearest to its place on the map, and scenes.py puts the stop before it."""
    place = next(p for p in build.read('map/places.json')['places'] if p['id'] == 'tram_platform_west')
    x,y,z = min((q for line in grey('trams')['lines'] for q in line['right']),key=lambda q: math.dist(q[:2],WEST))
    way = next(line['right'] for line in grey('trams')['lines'] if [x,y,z] in line['right'])
    i = way.index([x,y,z])
    yaw = math.degrees(math.atan2(way[i+1][1]-way[i-1][1],way[i+1][0]-way[i-1][0]))
    # Of its two sides, the one that looks at the place
    if math.dist(turned((x,y,0),yaw,0,-FROM_RAIL)[:2],WEST) > math.dist(turned((x,y,0),yaw+180,0,-FROM_RAIL)[:2],WEST):
        yaw = (yaw+180)%360
    at = turned((x,y,z-UNDER_RAIL),yaw,0,-FROM_RAIL)
    assert not any(True for g in (solid,flown) for _ in g.hits(part(at,yaw,WHOLE,.5))), 'The west platform has no room'
    r = lambda *v: [round(q,2) for q in v]
    out['pieces'].append(['stop_west',*r(*at,yaw)])
    out['boxes'].append(['felt',*r(*turned(at,yaw,0,3,-.3),yaw,20,8,.55)])
    for a in (-9.5,9.5):
        for b,turn in ((-.7,-90),(6.7,90)):
            p = turned(at,yaw,a,b,6.9)
            t = rope(p,yaw+turn,solid,(flown,))
            if t:
                out['ropes'].append(r(*p,*t))
    # Nobody where the passengers of the cab walk, or where a machine or a bench stands
    for a,b in ((-3.5,1.8),(5.5,1.9),(7.2,1.4),(-6.6,3.6),(3.4,1.6),(8.2,5.6),(-8.2,5.8)):
        look = rng.choice((180,0))+rng.uniform(-40,40)
        out['pieces'].append(['person_'+rng.choice(('office','student','courier','rain','shopper','tourist','reader','listen')),*r(*turned(at,yaw,a,b),(yaw+look)%360)])
    print(f"{place['name']}: turned {yaw:.0f}, at {r(*at)}")


def main():
    rng = random.Random('platforms')
    blocks,taken = standing_there()
    solid,flown,near = Grid(blocks),Grid(),Grid(taken)
    for leg in legs(e for e in build.DATA[1] if e['kind'] not in ('tram','air')):
        leg.reserve(flown)
    out = {'pieces':[],'boxes':[],'ropes':[]}
    r = lambda *v: [round(q,2) for q in v]
    for line in grey('trams')['lines']:
        for name,way in zip(line['lines'],(line['right'],line['right'][::-1])):
            (ax,ay,z),(bx,by,_) = way[0],way[12]
            long = math.dist((ax,ay),(bx,by))
            dx,dy = (bx-ax)/long,(by-ay)/long
            stands = [(TRAM+4)/2+i*T['apart_m'] for i in range(T['together'])]
            best = None
            for side in (1,-1):
                away = -dy*side,dx*side
                yaw = math.degrees(math.atan2(-away[1],-away[0]))-90
                found = []
                for m in stands:
                    at = ax+dx*m+away[0]*FROM_RAIL,ay+dy*m+away[1]*FROM_RAIL,z-UNDER_RAIL
                    if any(True for g in (solid,flown,near) for _ in g.hits(part(at,yaw,WHOLE,.5))):
                        continue
                    # Its hangers end 7 metres up, at both ends of the back and the front
                    ties = [(p,t) for x in (-9.5,9.5) for y,turn in ((-.7,-90),(6.7,90)) for p in [turned(at,yaw,x,y,6.9)] for t in [rope(p,yaw+turn,solid,(flown,))] if t]
                    if len(ties) > 1:
                        found.append((at,ties))
                if found and (not best or len(found) > len(best[1])):
                    best = yaw,found
            if not best:
                print(f'Line {name}: no room for a platform')
                continue
            yaw,found = best
            print(f'Line {name}: {len(found)} decks, {sum(len(t) for _,t in found)} ropes')
            for i,(at,ties) in enumerate(found):
                out['pieces'].append(['stop_tram_platform',*r(*at,yaw%360)])
                # Only to bump into
                out['boxes'].append(['felt',*r(*turned(at,yaw,0,3,-.3),yaw%360,20,8,.55)])
                sheltered = i == 0
                if sheltered:
                    out['pieces'].append(['stop_shelter',*r(*turned(at,yaw,0,3.52),yaw%360)])
                out['ropes'] += [r(*p,*t) for p,t in ties]
                for _ in range(rng.randint(3,7)):
                    x,y = rng.uniform(-9,9),rng.uniform(.8,5.9)
                    if sheltered and abs(x) < 5.4 and y > 1.5:
                        y = 1
                    # They look out for the tram, or at the cabs
                    look = rng.choice((180,180,0))+rng.uniform(-40,40)
                    out['pieces'].append(['person_'+rng.choice(('office','student','courier','rain','shopper','tourist','reader','listen')),*r(*turned(at,yaw,x,y),(yaw+look)%360)])
    west(out,solid,flown,rng)
    text = '{'+',\n'.join(f'"{k}":[\n'+',\n'.join(json.dumps(q,separators=(',',':')) for q in rows)+'\n]' for k,rows in out.items())+'}\n'
    (build.HERE.parents[1]/'game'/'Grey'/'platforms.json').write_text(text)


if __name__ == '__main__':
    main()
