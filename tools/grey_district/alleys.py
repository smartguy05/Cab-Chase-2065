"""Furnishes the alleys of the city: doors that open and shut, frames at the slots, lamps at the forks, washing and awnings.

Writes game/Grey/alleys.json, and puts a house over each door into game/Grey/city.json, so that nobody just flies over it.
Run it after landmarks.py, because city.py takes those houses away. A second run takes its own away first.
"""
import json
import math

import build
import city
from finds import grey
from geometry import Box, Grid, legs
from landmarks import all_ways, standing_there, without_cubes, write_city
from rooms import take_away

OUT = build.HERE.parents[1]/'game'/'Grey'
# The doors of each alley: the model, the leg it is in, and how far from the middle of that. A leg with a door is nearly level and
# has walls on both sides. Between the Trams has trams instead
DOORS = {'GLA_LR_A03':[('deposit',1,0)],'GLA_AP_A01':[('loading',1,0)],'SHA_LN_A04':[('velvet',1,0)],'SHA_SL_A04':[('loading',1,0)],
         'SUM_OF_A03':[('strainer',1,0)],
         'SUM_OS_A05':[('velvet',1,0),('loading',0,28)],           # The department store, and its loading dock
         'MID_TC_A01':[('tram',1,-92.5)],                           # A tram from shed to shed, right across
         'HAL_AV_A04':[('loading',1,-28),('loading',1,28)]}         # In at one window and out at the next
HALF_WIDE = {'strainer':4.62}       # Half of a frame. The others are 4.12
DEEP = 5.                           # From the front of a house over a door to its back
OVER,LEAST = 30.,4.                 # How far a house goes up and down, and the least that is worth it
SHED = (6.,8.2,7.)                  # Half of a tram shed: along the alley, away from it, and up
FORKS = {'MID_TM_A05':('fish','Ice blue'),'MID_TM_A06':('fish','Washed white'),'SHA_PW_A04':('boiler','Go'),'SHA_PW_A05':('boiler','Hold')}
FORK_IN = 13.                       # From the fork to its lamps
LINER = 8.
# The Three Smiles: how far along its way each stands. Twice as large they would reach into the lanes
SMILES = {'GLA_BG_A01':('smile',86),'GLA_BG_A02':('smile',40),'GLA_BG_A03':('smile_gold',50)}
SMILE_SIZE = .5
# The walls of the chimneys, and which leg of each has them: the steepest. They stand in pieces of this height, and not in the bends
CHIMNEYS = {'MID_NH_A03':('stairs',1),'MID_TC_A04':('signal',1),'GLA_BG_A06':('fins',1),'GLA_AP_A02':('fins',1),'HAL_CT_A04':('signal',1)}
STOREY = 17.5
# Zigzags with walls of their own, made for exactly these bends
ZIGZAGS = {'MID_TM_A02':'rope','GLA_LR_A01':'vault','SHA_LN_A03':'drum'}
RAIL = (6.35,.35,5.)                # The middle of such a wall from the middle of the way, and half of its thickness and height
BEND = 9.
TOOTH = (14.5,7)                    # The middle of the tooth that the way goes through, on the model
WASHING = {'MID_NH_A01':8.5,'HAL_CT_A01':11,'HAL_CT_A09':11,'SUM_OS_A06':12}    # Metres from one line to the next
HIGH = (1.1,4.6,-1.4,3.2,4.8,.2)    # Over the middle of the way, one after another. A sheet hangs 2.3 m below its line
AWNINGS = {'MID_TM_A01':7.5}
ENDS = 14.                          # Nothing soft hangs nearer to a bend than this


def place(leg, along, side=0, up=0):
    x,y,z = leg.point(along/leg.length)
    a = math.radians(leg.yaw)
    return x-side*math.sin(a),y+side*math.cos(a),z+up


def wall_at(solid, leg, along, side, up, most):
    """How far it is from the middle of the way to the wall on one side, at this height, or nothing."""
    off = 1.5
    while off < most:
        if any(True for _ in solid.hits(Box(place(leg,along,side*off,up),(.3,.05,.3),leg.yaw))):
            return off
        off += .1


def house(leg, along, wide, flown, kind):
    """What stands over and under a door, as far as nothing else flies there."""
    for sign in (1,-1):
        for far in range(int(OVER),int(LEAST)-1,-2):
            z = leg.point(along/leg.length)[2]+sign*(6.2+far/2)
            if z-far/2 < 0:
                continue
            x,y,_ = place(leg,along+DEEP/2)
            box = Box((x,y,z),(DEEP/2-.1,wide/2+1.5,far/2),leg.yaw)
            if not any(h.source != leg.id for h in flown.hits(box)):
                yield [*(round(v,2) for v in (x,y,z,*box.half,leg.yaw)),city.KINDS.index(kind)]
                break
        else:
            print(f'{leg.route["name"]}: no room {"over" if sign > 0 else "under"} its door')


def main():
    without_cubes([p for p in build.read('map/places.json')['places'] if p['id'] == 'landmark_glassline_04'])
    path = OUT/'alleys.json'
    before = json.loads(path.read_text())['houses'] if path.exists() else []
    data = grey('city')
    if (OUT/'hides.json').exists():
        take_away(OUT/'city.json',data,grey('hides'))
    if (OUT/'rooms.json').exists():
        take_away(OUT/'city.json',data,grey('rooms'))      # rooms.py puts them back, and has to run next
    data['blocks'] = [b for b in data['blocks'] if b not in before]
    write_city(OUT/'city.json',data,data['blocks'])
    solid = Grid(b for b in standing_there()[0] if b.kind != 'ground')
    flown = all_ways()
    ways = {}
    for leg in legs(e for e in build.DATA[1] if e['kind'] in ('alley','tunnel','street')):
        ways.setdefault(leg.id,[]).append(leg)
    r = lambda *v: [round(q,2) for q in v]
    pitch = lambda leg: math.degrees(math.atan2(leg.rise,leg.run))
    out = {'doors':[],'models':[],'washing':[],'awnings':[],'smiles':[],'rails':[],'clear':[],'houses':[]}
    for id,those in DOORS.items():
        for model,which,off in those:
            leg = ways[id][which]
            # The narrowest place near there. A wall has niches
            wide = lambda along: max(wall_at(solid,leg,along,s,up,9) or 9 for s in (1,-1) for up in (-4,0,4))
            along = min((leg.length/2+off-DEEP/2+m for m in range(-12,13)),key=lambda v: (round(wide(v),1),abs(v-leg.length/2-off+DEEP/2)))
            half = wide(along)+.1
            if model == 'tram':                     # In the open, so it gets two sheds to wait in
                half,along = HALF_WIDE.get(model,4.12),leg.length/2+off-DEEP/2
                x,y,z = place(leg,along+DEEP/2)
                n = (-math.sin(math.radians(leg.yaw)),math.cos(math.radians(leg.yaw)))
                for s in (1,-1):
                    out_by = s*(half+.35+SHED[1])
                    at = (x+n[0]*out_by,y+n[1]*out_by)
                    shed = Box((*at,z),(SHED[0],SHED[1],SHED[2]),leg.yaw)
                    if any(h.source != id for h in flown.hits(shed)) or any(True for _ in solid.hits(shed)):
                        print(f'{leg.route["name"]}: no room for a shed')
                    foot = z-SHED[2]
                    below = lambda f: Box((*at,f-1.75),(SHED[0]-.5,SHED[1]-.5,1.7),leg.yaw)
                    while foot > 3.5 and not any(True for _ in flown.hits(below(foot))) and not any(True for _ in solid.hits(below(foot))):
                        foot -= 3.5
                    if any(True for _ in solid.hits(below(foot))):
                        foot -= 3.5                 # It stands in the roof, not just above it
                    out['houses'].append([*r(*at,(z+SHED[2]+foot)/2,SHED[0],SHED[1],(z+SHED[2]-foot)/2,leg.yaw),city.KINDS.index('tower')])
                    print(f'{leg.route["name"]}: a shed down to {foot:.0f} m')
            held = leg.route['cycle_s']
            out['doors'].append([model,id,*r(*place(leg,along),leg.yaw,half/HALF_WIDE.get(model,4.12)),held['open'],held['closed'],DEEP])
            out['houses'] += house(leg,along,leg.width,flown,'wall')
    for id,(model,lamp) in FORKS.items():
        leg = ways[id][0]
        out['models'].append([model,*r(*place(leg,FORK_IN),leg.yaw,0),lamp])
        if leg.route.get('dead_end'):
            out['models'].append(['shutter',*r(*place(leg,leg.length-4),leg.yaw,0),''])
            x,y,z = place(leg,leg.length-1.5)
            out['houses'].append([*r(x,y,z,1.9,leg.width/2+1.5,9,leg.yaw),city.KINDS.index('wall')])
    for id,(model,along) in SMILES.items():
        leg = ways[id][0]
        # The model's X is to the right of the way
        out['smiles'].append([model,*r(*place(leg,along,TOOTH[0]*SMILE_SIZE,-TOOTH[1]*SMILE_SIZE),leg.yaw,SMILE_SIZE)])
    # Each narrow place of a slot is a pair of blocks. Its frames stand at both ends, and its lining between them
    pinch = city.KINDS.index('pinch')
    narrow = [b for b in standing_there()[0] if b.kind == 'pinch']
    for id,own in ways.items():
        if own[0].route.get('type') != 'slot':
            continue
        for leg in own:
            n = (-math.sin(math.radians(leg.yaw)),math.cos(math.radians(leg.yaw)))
            d = (n[1],-n[0])
            mine = [b for b in narrow if abs((b.centre[0]-leg.a[0])*n[0]+(b.centre[1]-leg.a[1])*n[1]) < leg.width and abs(b.yaw-leg.yaw)%360 < 1
                    and 0 < (b.centre[0]-leg.a[0])*d[0]+(b.centre[1]-leg.a[1])*d[1] < leg.run
                    and abs(b.centre[2]-leg.a[2]-leg.rise*((b.centre[0]-leg.a[0])*d[0]+(b.centre[1]-leg.a[1])*d[1])/leg.run) < 3]
            if len(mine) != 2:
                continue
            at = ((mine[0].centre[0]-leg.a[0])*d[0]+(mine[0].centre[1]-leg.a[1])*d[1])/leg.run*leg.length
            long = mine[0].half[0]*2*leg.length/leg.run
            model = 'cat' if leg.minimum < 2 else 'slot'
            x,y,z = place(leg,at-long/2)
            out['models'].append([model,*r(x,y,z,leg.yaw,pitch(leg)),''])
            x,y,z = place(leg,at+long/2)
            out['models'].append([model,*r(x,y,z,leg.yaw+180,-pitch(leg)),''])
            out['models'].append([model+'_liner',*r(*place(leg,at-long/2),leg.yaw,pitch(leg)),round(long/LINER,3)])
    for id,(model,which) in CHIMNEYS.items():
        leg = ways[id][which]
        climbs = math.degrees(math.atan2(leg.rise,leg.run))
        many,room = int((leg.length-2*BEND)//STOREY),0
        for i in range(many):
            along = (leg.length-many*STOREY)/2+i*STOREY
            middle = Box(place(leg,along+STOREY/2),(5.9,4.5,STOREY/2),leg.yaw)
            inside = Box(middle.centre,(5,2.4,STOREY/2),leg.yaw)
            # Nothing but this way goes through it, and no building stands in it
            if any(h.source != id for h in flown.hits(middle)) or any(True for _ in solid.hits(inside)):
                continue
            room += 1
            out['models'].append([model,*r(*place(leg,along),leg.yaw,climbs-90),''])
        print(f'{leg.route["name"]}: {room} of {many} storeys')
    for id,model in ZIGZAGS.items():
        own = ways[id]
        for n,leg in enumerate(own):
            # How much longer or shorter a wall is at each end, where it meets the next
            turn = lambda a,b: math.tan(math.radians(((b.yaw-a.yaw+180)%360-180)/2)) if a and b else 0
            before,after = turn(own[n-1] if n else None,leg),turn(leg,own[n+1] if n+1 < len(own) else None)
            for side,name in ((-1,'right'),(1,'left')):
                low,high = side*RAIL[0]*before,leg.run-side*RAIL[0]*after
                t = (low+high)/2/leg.run
                x,y,z = leg.point(t)
                a = math.radians(leg.yaw)
                at = (x-side*RAIL[0]*math.sin(a),y+side*RAIL[0]*math.cos(a),z)
                steep = abs(leg.rise)/leg.run*(high-low)/2
                if any(h.source != id for h in flown.hits(Box(at,((high-low)/2,RAIL[1],RAIL[2]+steep),leg.yaw))):
                    continue
                out['rails'].append([f'{model}_{n+1}_{name}',*r(*leg.route['path'][0],*at,leg.yaw,pitch(leg),(high-low)/2*leg.length/leg.run,*RAIL[1:])])
                box = r(*leg.point(.5),leg.run/2,8,RAIL[2]+abs(leg.rise)/2,leg.yaw)
                if box not in out['clear']:
                    out['clear'].append(box)
    for where,rows in ((WASHING,'washing'),(AWNINGS,'awnings')):
        for id,each in where.items():
            n = 0
            for leg in ways[id]:
                along = ENDS
                while along < leg.length-ENDS:
                    up = HIGH[n%len(HIGH)] if rows == 'washing' else (1.2,.2,2)[n%3]
                    gap = [wall_at(solid,leg,along,s,up,7.5) for s in (1,-1)]
                    if all(gap):
                        # From wall to wall, wherever the middle of that is
                        out[rows].append(r(*place(leg,along,(gap[0]-gap[1])/2,up),leg.yaw,sum(gap)/2))
                    n += 1
                    along += each
    print(', '.join(f'{len(v)} {k}' for k,v in out.items()))
    for name in ('slot','cat'):
        print(name,sum(m[0] == name for m in out['models'])/2)
    write_city(OUT/'city.json',data,data['blocks']+out['houses'])
    path.write_text('{'+',\n'.join(f'"{k}":[\n'+',\n'.join(json.dumps(q,separators=(',',':')) for q in rows)+'\n]' for k,rows in out.items())+'}\n')


if __name__ == '__main__':
    main()
