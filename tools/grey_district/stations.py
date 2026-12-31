"""Stations of the metro lines: a platform on each side of the tracks, and the ways from them to the buildings.

Where they are stands with the lines, in content/map/train_ways.json, and their sizes in content/tuning.json, under trains.stations.
"""
import math

import build
from garages import reached
from geometry import Box, Grid


def places():
    """Each station with the point on its line, the way of the line there and how long the straight piece is before and after it."""
    for w in build.read('map/train_ways.json')['ways']:
        for s in w.get('stations',()):
            i = s['after_bend']-1
            a,b = w['bends'][i],w['bends'][(i+1)%len(w['bends'])]
            run = math.dist((a['x'],a['y']),(b['x'],b['y']))
            ux,uy = (b['x']-a['x'])/run,(b['y']-a['y'])/run
            m = (s['x']-a['x'])*ux+(s['y']-a['y'])*uy
            yield w,s,(a['x']+ux*m,a['y']+uy*m,w['floor']*build.FLOOR),(ux,uy),(m,run-m)


def stations(blocks, routes, mouths):
    """[x, y, z, the way out in degrees, how far to the left the way to the building is, how long it is or 0, station, name, line] for each platform:
    the middle of its outer edge, on top of the deck. With them, the air that they need."""
    t = build.read('tuning.json')['trains']
    k = t['stations']
    long,deep,out = k['modules']*k['module_m'][0]/2,k['module_m'][1],t['tracks_m']/2+k['edge_m']
    solid,ways = Grid(blocks),Grid()
    for leg in build.legs(e for e in routes if 'column' not in e and e['kind'] != 'train'):
        leg.reserve(ways)
    holes = Grid(Box(m[:3],(14,14,8)) for m in mouths)
    rows,keep,decks = [],[],[]
    for w,s,(x,y,z),(ux,uy),_ in places():
        mine = 0
        for side in (-1,1):
            nx,ny = -uy*side,ux*side
            yaw = math.degrees(math.atan2(ny,nx))
            def at(far, along, up=0):
                """Metres out from the middle of the tracks, and to the left as you look out."""
                return x+nx*far-ny*along,y+ny*far+nx*along,z+up
            deck = Box(at(out-deep/2,0,2),(deep/2-.2,long+1,5),yaw)
            for grid,what in ((solid,'a building'),(ways,'a road')):
                if any(grid.hits(deck)):
                    raise SystemExit(f"The station {s['name']} stands in {what}: {next(iter(grid.hits(deck))).source}")
            best = None
            for along in sorted(range(-int(long)+5,int(long)-4,5),key=abs):
                d = next((d for d in range(math.ceil(out)+1,math.ceil(out+k['longest_m'])) if any(solid.hits(Box(at(d,along),(.5,1.6,1.2),yaw)))),None)
                if d is None or (best and d-out >= best[1]-3):
                    continue
                walk = Box(at((out+d)/2,along,.5),((d-out)/2-.6,1.6,2.5),yaw)
                if any(ways.hits(walk)) or any(solid.hits(walk)) or any(holes.hits(Box(at(d,along),(1,2,3),yaw))):
                    continue
                best = along,d-out,walk
            decks.append(Box(at(out-deep/2,0,1),(deep/2,long,3),yaw))
            keep.append(Box(at(out+k['free_m']/2-deep/2,0,1),((k['free_m']+deep)/2,long+2,7),yaw,'clear',s['id']))
            along,walk = 0,0
            if best:
                along,walk = best[:2]
                keep.append(Box(best[2].centre,(best[2].half[0]+1,4,5),yaw,'clear',s['id']))
                decks.append(best[2])
                mine += 1
            rows.append([round(v,2) for v in (*at(out,0,-k['deck_below_m']),yaw,along,walk)]+[s['id'],s['name'],w['name']])
        if not mine:
            raise SystemExit(f"No building is near enough to the station {s['name']}")
    with_decks = Grid(blocks+decks)
    for p in build.AT_STATIONS:
        at = build.position(p)
        if any(with_decks.hits(Box(at,(2.2,2.2,1.2)))) or not reached(at,routes,with_decks):
            raise SystemExit(f"The GPS finds no way to {p['id']} ({p['name']})")
    return rows,keep
