"""Finds the places of the landmarks of the Halo, the Glassline and the Slant, whose models are in tools/rooms/sights.py.

Some stand on a roof, or on a pedestal where there is none. Some hang on a wall, and two reach from house to house. Each is as near to its place on the map as it can be.
Writes game/Grey/sights.json. Run it after market.py and locks.py, and streets.py after it. Takes the grey cubes that stood for them out of city.json.
Sizes are in metres, as the models are made: x to the right, y into the picture, z up. What is solid is given as plain boxes: middle, half sizes, turn.
"""
import json
import math
import multiprocessing
import time

import build
from finds import grey, standing_there
from geometry import Box, Grid
from hides import OUT, take_away, turned, write_city
from landmarks import all_ways, without_cubes

TARGET = OUT/'sights.json'


def ring(n, R, z0, z1, thick=.5):
    """A round wall, or a round slab when it is as thick as it is wide."""
    wide = R*math.tan(math.pi/n)
    return [((R-thick/2)*math.sin(k*math.tau/n), -(R-thick/2)*math.cos(k*math.tau/n), (z0+z1)/2, wide, thick/2, (z1-z0)/2, k*360/n) for k in range(n)]


def slab(R, z0, z1, n=4):
    """A round floor or roof, from a few boxes laid over each other."""
    c, s = math.cos(math.pi/4/n), math.sin(math.pi/4/n)
    return [(0, 0, (z0+z1)/2, R*(c-s), R*(c-s), (z1-z0)/2, k*90/n) for k in range(n)]


def whale():
    return [(0, 0, .05, 20, 7.5, .1, 0), (-7, 0, 4, 8.6, 3.9, 3.9, 0), (3.2, 0, 3.3, 3.6, 2.9, 2.9, 0), (7.6, 0, 4.9, 2, 1.7, 1.9, 0), (10.6, 0, 7, 1.6, 1.1, 1.3, 0), (13, 0, 9.2, 1.4, .9, .9, 0), (15.3, 0, 10.9, 1.9, 5, .6, 0)]


def sundial():
    return slab(14, 0, .6)+[(0, -5.5+2.6*k, .6+.85*(k+.5)*1.7, .25, 1.3, .85*(k+.5)*1.7, 0) for k in range(5)]


def council():
    return slab(21, 0, 1.5)+slab(17.2, 1.5, 10.6)+slab(13, 10.6, 13.5)+slab(8, 13.5, 15.8, 2)+[(0, 0, 17.5, 1.6, 1.6, 2, 0)]


def dome():
    """Open between its ribs as far down as a cab fits, so the lowest rows of bars are solid and everything above the height of a door too."""
    R, H, out = 30, 38, slab(32, 0, .55, 6)
    for k in range(24):
        a = k*math.tau/24
        for j in range(12):
            if k % 6 == 0 and j < 2:
                continue
            t, u = (q*math.pi/2*.93/12 for q in (j, j+1))
            p = [((R*math.cos(v)+.1)*math.cos(a), (R*math.cos(v)+.1)*math.sin(a), 4.5+(H-4.5)*math.sin(v)) for v in (t, u)]
            m = [(c+d)/2 for c, d in zip(*p)]
            out.append((*m, math.dist(p[0][:2], p[1][:2])/2+.25, .3, (p[1][2]-p[0][2])/2+.1, k*15))
        if k % 6:
            out.append((R*math.cos(a), R*math.sin(a), 2.5, .4, .4, 2.1, k*15))
    for j in range(10):
        t = j/9*math.pi/2*.93
        r, z = R*math.cos(t), 4.5+(H-4.5)*math.sin(t)
        for k in range(48):
            if j < 2 and k % 12 in (0, 1, 10, 11):
                continue
            a = (k+.5)*math.tau/48
            out.append((r*math.cos(a), r*math.sin(a), z, .2, r*math.tan(math.pi/48)+.05, .2, math.degrees(a)))
    return out+slab(7, .5, 1.1, 2)+[(0, 0, 3, 1, 1, 2.6, 0)]


def stairs():
    return [(-15+(k+.5)*3, 0, max(.3, (k+.5)*1.7-.5), 1.5, 2.3, 1.2, 0) for k in range(10)]+[(16.2, 0, 16.7, 1.3, 2.3, .4, 0), (16.5, 0, 18.6, .8, 2.3, 1.6, 0)]+[(x, 0, h/2, .45, 2.1, h/2, 0) for x, h in ((-4, 5), (3, 9), (10, 13), (17.4, 16.5))]


def orangery():
    return [(0, 0, 3.4, 17.2, 6.2, 3.4, 0), (0, 0, 8.2, 17.2, 5, 1.5, 0), (0, 0, 10.5, 17.2, 2.8, 1, 0)]


def needle():
    out = [(0, 0, -.6, 7.6, 7.6, 2.4, 0), (0, 0, -.6, 7.6, 7.6, 2.4, 45)]
    for k in range(10):
        z = 1.8+7.5*k
        w = 6*(1-k/10)**1.25+.6
        out.append((0, 0, z+3.7, w*.85, w*.85, 3.8, 22.5))
    return out


def door():
    return [(0, 0, 18, 11, .15, 20, 0), (-7.7, -1.2, 7, 2.8, .8, .7, 0)]


def blank_board():
    return [(0, -.75, 10, 17, .8, 10, 0), (0, -2.4, -.3, 17, 1, .7, 0)]


def promise():
    return [(0, -1.2, 232, 14.5, 1.3, 233, 0)]


def wheel():
    """The rim is solid and the spokes, which turn, are not."""
    out, n = [(0, 0, .5, 10, 5.5, .5, 0)], 28
    for k in range(n):
        a, h = (k+.5)*math.tau/n, 14*math.sin(math.pi/n)+.3
        out.append((14*math.cos(a), 0, 17+14*math.sin(a), max(.5, h*abs(math.sin(a))), 1.3, max(.5, h*abs(math.cos(a))), 0))
    for s in (-1, 1):
        out += [(s*(7-k*1.4), q*3, 2.6+k*3.2, .9, .5, 1.7, 0) for k in range(5) for q in (-1, 1)]
    return out+[(0, 0, 17, 1.2, 3, 1.2, 0)]


def soap():
    return [(0, -8.5, z, 2, 8.5, .4, 0) for z in (-12.4, 12.4)]


def balance():
    return [(0, 0, 2.4, 20, 3.5, 3, 0), (0, 0, -1.6, 17, 2.9, 1.1, 0), (0, 0, -3, 9, 2.9, .8, 0), (0, 0, 8.3, .4, .4, 3, 0)]


def kiss():
    return [(38*(k+.5)/18-19, 0, 54*(k+.5)/18-27, 6.1, 5.7, 1.8, 0) for k in range(18)]


def plumb():
    return [(0, -9, 3, 1.3, 1.3, 3.2, 0), (0, -9, -1, 4.2, 4.2, .2, 0), (0, -9, 70, .6, .8, .8, 0), (0, -.2, 2.6, 3.1, .15, 1.3, 0)]


# id: the models, how it stands, the room it needs (x, y, z from and to), what is solid
SIGHTS = {
    'landmark_glassline_07': (('needle', 'needle_tip'), 'stand', (-9, 9, -9, 9, 0, 86), needle),
    'landmark_halo_04': (('dome',), 'stand', (-32, 32, -32, 32, 0, 39), dome),
    'landmark_halo_01': (('council',), 'stand', (-21, 21, -21, 21, 0, 22), council),
    'landmark_halo_02': (('whale',), 'stand', (-20, 20, -7.5, 7.5, 0, 13), whale),
    'landmark_halo_03': (('sundial',), 'stand', (-14, 14, -14, 14, 0, 10), sundial),
    'landmark_halo_05': (('stairs',), 'stand', (-16.6, 18, -4, 4, 0, 22), stairs),
    'landmark_halo_06': (('orangery',), 'stand', (-17.5, 17.5, -6.5, 6.5, 0, 12), orangery),
    'landmark_glassline_08': (('wheel_stand', 'wheel'), 'stand', (-15.5, 15.5, -6, 6, 0, 32.5), wheel),
    'landmark_glassline_09': (('promise',), 'wall', (-15, 15, -2.6, 0, -3, 469), promise),
    'landmark_glassline_05': (('soap_arm', 'soap'), 'wall', (-16.5, 16.5, -33.5, 0, -14, 14), soap),
    'landmark_glassline_03': (('golden_door',), 'wall', (-11.3, 11.3, -2.2, 0, -2.6, 41), door),
    'landmark_glassline_06': (('blank',), 'wall', (-17, 17, -4.5, 0, -1, 22), blank_board),
    'landmark_shade_09': (('plumb',), 'wall', (-4.5, 4.5, -13.5, 0, -3.5, 74.5), plumb),
    'landmark_glassline_01': (('balance',), 'span', (-20, 20, -4, 4, -4, 12), balance),
    'landmark_shade_07': (('kiss',), 'span', (-19, 19, -6, 6, -27, 29), kiss),
}
SCALES = {'landmark_halo_04': (1, .85, .7, .55), 'landmark_glassline_09': (1, .85, .7, .55, .45), 'landmark_halo_01': (1, .85), 'landmark_glassline_05': (1, .8)}
# What turns is made round its own middle: where that is in the whole
MIDDLES = {'wheel': (0, 0, 17), 'soap': (0, -17, 0)}
# What has to stay free besides, for the stunts under them
UNDER = {'landmark_glassline_01': (-20, 20, -9, 9, -16, -4), 'landmark_shade_07': (-19, 19, -8, 8, -24, 26), 'landmark_halo_02': (8, 20, -24, 24, .5, 9), 'landmark_glassline_08': (-13, 13, -34, 34, 4, 31)}


def main():
    places = {p['id']: p for p in build.read('map/places.json')['places']}
    without_cubes([places[i] for i in (*SIGHTS, 'landmark_shade_08', 'landmark_glassline_02')])
    path = OUT/'city.json'
    city = json.loads(path.read_text())
    if TARGET.exists():
        take_away(path, city, json.loads(TARGET.read_text()))
    blocks, taken = standing_there()
    solid, busy, flown = Grid(blocks), Grid(taken), all_ways()
    for name in ('hides', 'rooms', 'alleys', 'glows', 'scenes', 'market', 'locks'):
        for row in grey(name)['clear']:
            busy.add(Box(tuple(row[:3]), tuple(row[3:6]), row[6]))
    for row in grey('finds')['finds']:
        busy.add(Box(tuple(row[1:4]), (3, 3, 3)))
    hit = lambda grid, box: any(True for _ in grid.hits(box))
    r = lambda *v: [round(q, 2) for q in v]
    sights, clear, solids, plinths, houses, wrong = [], [], [], [], [], []

    def room(at, way, box, scale=1, less=0):
        a, b, c, d, e, f = (v*scale for v in box)
        return Box(turned(at, way, (a+b)/2, (c+d)/2, (e+f)/2), ((d-c)/2-less, (b-a)/2-less, (f-e)/2-less), way)

    def free(box):
        return not any(hit(g, box) for g in (solid, busy, flown))

    def stand(at, box, scale, name):
        """On a roof, if there is one as large. Else on a pedestal that goes down to the next roof."""
        best = None
        near = {id(b): b for b in solid.hits(Box((*at[:2], at[2]-10), (90, 90, 60)))}
        roofs = [b for b in near.values() if abs(b.centre[2]+b.half[2]-at[2]) < 50 and min(b.half[:2]) > 3]
        for far, x, y in sorted((math.hypot(x, y), x, y) for x in range(-80, 81, 8) for y in range(-80, 81, 8)):
            if best and far >= best[0]:
                break
            p = at[0]+x, at[1]+y
            tops = sorted({round(b.centre[2]+b.half[2], 2) for b in roofs if b.overlaps(Box((*p, b.centre[2]), (.5, .5, .5)))})
            for z in tops[-2:]+[at[2], at[2]+12, at[2]-12, at[2]+30]:
                a, b, c, d = (v*scale for v in box[:4])
                if hit(solid, Box((*p, z+box[5]*scale/2), (2, 2, box[5]*scale/2-.3))) or hit(flown, Box((*p, z+box[5]*scale/2), (2, 2, box[5]*scale/2-.3))):
                    continue
                for way in range(0, 360, 30):
                    spot = (*p, z)
                    body = room(spot, way, (*box[:4], box[4]+.15, box[5]), scale)
                    if not free(body):
                        continue
                    if name in UNDER and not free(room(spot, way, UNDER[name], scale)):
                        continue
                    held = sum(hit(solid, Box(turned(spot, way, a+(b-a)*(i+.5)/5, c+(d-c)*(j+.5)/5, -.6), (.5, .5, .5), way)) for i in range(5) for j in range(5))/25
                    score = far+abs(z-at[2])*.5+(1-held)*60
                    if best and score >= best[0]:
                        continue
                    foot = None
                    if held < .45:
                        for share in (.42, .25, .15):
                            half = share*min(b-a, d-c)
                            deep = next((n for n in range(4, 2400, 8) if hit(solid, Box((*p, z-1.5-n), (half*.7, half*.7, 4), way)) or hit(flown, Box((*p, z-1.5-n), (half*.7+2, half*.7+2, 4), way))), None)
                            if deep and not hit(flown, Box((*p, z-1.5-deep), (half*.7+2, half*.7+2, 4), way)) and not hit(busy, Box((*p, z-1.5-deep/2), (half*.7, half*.7, deep/2), way)):
                                foot = half, deep+4
                                break
                        if not foot:
                            continue
                        score += 20+foot[1]/20+(1-foot[0]/(.42*min(b-a, d-c)))*60
                        if best and score >= best[0]:
                            continue
                        best = score, spot, way, held, foot
        return best

    def wall(at, box, scale, name):
        a, b, c, d, e, f = (v*scale for v in box)
        half, tall, best = (b-a)/2, (f-e)/2, None
        near = {id(w): w for w in solid.hits(Box(at, (130, 130, 120)))}.values()
        for w in near:
            uv = [(at[0]-w.centre[0])*q[0]+(at[1]-w.centre[1])*q[1] for q in w.axes]
            for i, s in ((0, 1), (0, -1), (1, 1), (1, -1)):
                n, t = w.axes[i], w.axes[1-i]
                space = w.half[1-i]-half*.93
                # A high one may go over several stacked blocks
                if space < 0:
                    continue
                for more in (0, -8, 8, -18, 18):
                    k = max(-space, min(space, uv[1-i]+more))
                    for up in (0, 12, -12, 25, -25, 45, -45, 80, -80, 130, -130):
                        z = at[2]+up
                        spot = w.centre[0]+n[0]*s*w.half[i]+t[0]*k, w.centre[1]+n[1]*s*w.half[i]+t[1]*k, z-(tall if tall < 60 else 2*tall-60)-e
                        far = math.dist(spot[:2], at[:2])+abs(up)*.4
                        if best and far-30 >= best[0]:
                            continue
                        way = math.degrees(math.atan2(-n[1]*s, -n[0]*s))
                        if not free(room(spot, way, (*box[:3], box[3]-.15, *box[4:]), scale)):
                            continue
                        backs = [hit(solid, Box(turned(spot, way, a+(b-a)*(i2+.5)/3, .6, e+(f-e)*(j+.5)/9), (.5, .5, .5), way)) for i2 in range(3) for j in range(9)]
                        if sum(backs) < 24:
                            continue
                        air = next((v for v in range(10, 80, 10) if hit(solid, Box(turned(spot, way, 0, c-v, (e+f)/2), (5, half*.5, min(tall*.5, 20)), way))), 80)
                        score = far-.4*air
                        if best is None or score < best[0]:
                            best = score, spot, way, sum(backs)/27, None
        return best

    def span(at, box, _, name):
        long, best = box[1]-box[0], None
        solid = Grid([b for b in blocks if math.dist(b.centre[:2], at[:2]) < 260 and abs(b.centre[2]-at[2]) < b.half[2]+110])
        for far, x, y, up in sorted((math.hypot(x, y)+abs(up)*.5, x, y, up) for x in range(-120, 121, 8) for y in range(-120, 121, 8) for up in range(-60, 61, 20)):
            if best and far >= best[0]:
                break
            p = at[0]+x, at[1]+y, at[2]+up
            if hit(solid, Box(p, (3, 3, 3))):
                continue
            for way in range(0, 180, 15):
                ends = []
                for s in (-1, 1):           # Far strides first, then the exact place
                    v = next((v for v in range(4, 36, 4) if hit(solid, Box(turned(p, way, s*v, 0, 0), (1, 2, 1), way))), None)
                    ends.append(v and next((w/2 for w in range(2*v-4, 2*v+5) if hit(solid, Box(turned(p, way, s*w/2, 0, 0), (1, .25, 1), way))), None))
                    if not v:
                        break
                if None in ends or not (.5 if name == 'landmark_shade_07' else .68)*long < sum(ends) < 1.25*long:
                    continue
                wide = sum(ends)-1
                scale = (wide+1.6)/long
                spot = turned(p, way, (ends[1]-ends[0])/2, 0, 0)
                lows = (box[4], box[4]*.5, 0, box[5]*.5, box[5]) if box[4] < -20 else (-5/scale, 0, 5/scale)
                # Both houses are there along its whole height
                if sum(not hit(solid, Box(turned(spot, way, s*(wide/2+1.2), q, h*scale), (.5, 1.2, .5), way)) for s in (-1, 1) for q in (-3*scale, 3*scale) for h in lows) > (4 if name == 'landmark_shade_07' else 0):
                    continue
                inner = wide/2-.8
                if not free(Box(turned(spot, way, 0, 0, (box[4]+box[5])/2*scale), ((box[3]-box[2])/2*scale, inner, (box[5]-box[4])/2*scale), way)):
                    continue
                a, b, c, d, e, f = (v*scale for v in UNDER[name])
                if hit(solid, Box(turned(spot, way, 0, 0, (e+f)/2), (d, inner-1, (f-e)/2), way)):
                    continue
                score = far+abs(1-scale)*25
                if best is None or score < best[0]:
                    best = score, spot, way, scale, None
        return best

    def search(its):
        _, how, box, _ = SIGHTS[its]
        for scale in SCALES.get(its, (1,)):
            found = {'stand': stand, 'wall': wall, 'span': span}[how](build.position(places[its]), box, scale, its)
            if found:
                return scale, found
        return 1, None

    # Each on a core of its own. They are far apart, but that is checked below
    began = time.monotonic()

    def work(mine, pipe):
        for its in mine:
            pipe.put((its, search(its)))
            print(its, round(time.monotonic()-began), 's', flush=True)
    fork, answers, results = multiprocessing.get_context('fork'), None, {}
    answers = fork.Queue()
    rows = list(SIGHTS)
    hands = [fork.Process(target=work, args=([i], answers)) for i in rows]
    for k in range(0, len(hands), 8):
        for one in hands[k:k+8]:
            one.start()
        for _ in hands[k:k+8]:
            its, found = answers.get()
            results[its] = found
        for one in hands[k:k+8]:
            one.join()
    for its, (names, how, box, shape) in SIGHTS.items():
        at, (scale, found) = build.position(places[its]), results[its]
        if found and hit(busy, room(found[1], found[2], box, scale if how != 'span' else found[3])):
            scale, found = search(its)
        if not found:
            wrong.append(places[its]['name'])
            print('No room for', places[its]['name'])
            continue
        _, spot, way, held, foot = found
        if how == 'span':
            scale = held
        print(f"{places[its]['name']}: {math.dist(spot[:2], at[:2]):.0f} m aside, {spot[2]-at[2]:.0f} m up, turned {way:.0f}, {scale:.2f} of its size, held {held:.2f}, pedestal {foot}", flush=True)
        for name in names:
            sights.append([name, *r(*turned(spot, way, *(v*scale for v in MIDDLES.get(name, (0, 0, 0)))), way % 360), round(scale, 3)])
        body = room(spot, way, box, scale)
        clear.append(r(*body.centre, *body.half, way % 360))
        busy.add(body)
        if its in UNDER:
            under = room(spot, way, UNDER[its], scale)
            clear.append(r(*under.centre, *under.half, way % 360))
            busy.add(under)
        for x, y, z, hx, hy, hz, yaw in shape():
            solids.append(r(*turned(spot, way, x*scale, y*scale, z*scale), hy*scale, hx*scale, hz*scale, (way+yaw) % 360))
        if how == 'stand' and held < .97:
            a, b, c, d = (v*scale for v in box[:4])
            plinths.append([*r(*turned(spot, way, (a+b)/2, (c+d)/2, -.75), (d-c)/2, (b-a)/2, .74, way % 360), its.split('_')[1]])
            if foot:
                half, deep = foot
                pillar = r(*spot[:2], spot[2]-1.5-deep/2, half*.7, half*.7, deep/2, way % 360)
                if deep > 14:                   # As high as a house, so it is one
                    houses.append([*pillar, city['kinds'].index('tower')])
                else:
                    plinths.append([*pillar, its.split('_')[1]])
                plinths += [[*r(*spot[:2], spot[2]-1.5-3*k-1.5, half*(1.05-.1*k), half*(1.05-.1*k), 1.5, way % 360), its.split('_')[1]] for k in range(3)]
    # Share prices run round a whole block: the nearest tower with room for a band of 7 m on all its four sides
    at, best = build.position(places['landmark_glassline_02']), None
    for w in {id(w): w for w in solid.hits(Box(at, (160, 160, 60)))}.values():
        if min(w.half[:2]) < 10:
            continue
        for up in range(-60, 61, 6):
            z = at[2]+up
            if z+4 > w.centre[2]+w.half[2] or z-4 < w.centre[2]-w.half[2]:
                continue
            sides = [Box((w.centre[0]+w.axes[i][0]*s*(w.half[i]+.7), w.centre[1]+w.axes[i][1]*s*(w.half[i]+.7), z), ((.5, w.half[1]+1, 3.6) if i == 0 else (w.half[0]+1, .5, 3.6)), w.yaw) for i in (0, 1) for s in (-1, 1)]
            # It has to be seen: how much air there is before each side, up to 60 m, from the best two
            far = math.dist(w.centre[:2], at[:2])+abs(up)*.5-min(w.half[:2])
            if best and far-60 >= best[0] or not all(free(q) for q in sides):
                continue
            air = sorted(next((v for v in range(4, 60, 7) if hit(solid, Box((w.centre[0]+w.axes[i][0]*s*(w.half[i]+1.5+v), w.centre[1]+w.axes[i][1]*s*(w.half[i]+1.5+v), z), ((3.4, w.half[1]*.6, 3) if i == 0 else (w.half[0]*.6, 3.4, 3)), w.yaw))), 60) for i in (0, 1) for s in (-1, 1))
            score = far-.5*(air[2]+air[3])+(200 if air[2] < 25 else 0)
            if best is None or score < best[0]:
                print('Ticker', round(far), air)
                best = score, (*w.centre[:2], z), w.half[:2], w.yaw, sides
    if not best:
        wrong.append('The Ticker')
    else:
        _, spot, half, yaw, sides = best
        print(f'The Ticker: {math.dist(spot[:2], at[:2]):.0f} m aside, {spot[2]-at[2]:.0f} m up, {2*half[0]:.0f} by {2*half[1]:.0f} m')
        sights.append(['ticker', *r(*spot, yaw % 360), 1, *r(*half)])
        for q in sides:
            clear.append(r(*q.centre, *q.half, yaw % 360))
            solids.append(r(*q.centre, *q.half, yaw % 360))
    for row in plinths:
        clear.append(row[:7])
        solids.append(row[:7])
    write_city(path, city, city['blocks']+houses)
    line = lambda rows: '[\n'+',\n'.join(json.dumps(v, separators=(',', ':')) for v in rows)+'\n]'
    TARGET.write_text('{'+',\n'.join(f'"{n}":'+line(v) for n, v in (('sights', sights), ('plinths', plinths), ('clear', clear), ('solid', solids), ('houses', houses), ('cleared', [])))+'}\n')
    if wrong:
        raise SystemExit('There is no room for '+', '.join(wrong))


if __name__ == '__main__':
    main()
