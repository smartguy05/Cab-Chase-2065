"""Makes lines.json for the four script review pages from content/: Act 1 here, the others in act-2/, act-3/ and act-4/. Run: python3 review-site/script/build.py"""
import csv, json, pathlib, re
R = pathlib.Path(__file__).resolve().parents[2]; C = R / 'content'
rows = lambda n: list(csv.DictReader((C / f'script/{n}.csv').open(newline='', encoding='utf-8')))
load = lambda n: json.loads((C / n).read_text(encoding='utf-8'))
fares = load('fares.json'); names = {}
for f in fares['fares'] + fares['help'] + fares['ordinary_passengers']:
    for v in f.get('voices', [f['id']]): names[v] = f['name']
names.update(fares['subtitle_names'])  # the same names the game shows
names.update(tramline_host='Tramline host', understory_host='Radio Understory host', ledger_news='Ledger FM', adstream='Adstream', dj_moth='DJ Moth', old_world_auto='Old World Radio', hermit='The hermit',
    ad_ascendant='Ascendant advert', ad_halo_heights='Halo Heights advert', ad_gleam='Gleam advert', ad_lather_light='Lather and Light advert', ad_soft_landing='Soft Landing advert', ad_upward_academy='Upward Academy advert')
names.update({f'gps_{v}': f"{v.replace('_', ' ').title()} GPS" for v in ('standard', 'executive', 'night_shift', 'old_hand', 'budget')})
districts = {d['id']: d['name'] for d in load('map/districts.json')['districts']}
places = {a['id']: a['name'] for a in load('map/places.json')['places'] if a.get('name')}
parts = {a['id']: a['name'] for a in csv.DictReader((C / 'accessories.csv').open(encoding='utf-8'))}
WHEN = dict(start='At the start', end='At the end', leaves_lane='You leave the lane', police_near='Police are near', heat_clear='Heat reaches zero', hard_drop='During a hard drop', busted='You get caught', wrecked='The cab is wrecked',
    crash='You crash', crowd='You hide in a crowd', missed_chute='You miss the chute', chute_missed='You miss the chute', collect='You pick up a bag', assist='You use the passenger’s help', alongside='Police pull alongside', clean='Never identified',
    gate_blocked='A truck hides you at the gate', gate_seen='The gate scans you', flagged='Police want to check you', check_ok='You pass the check', song_done='The song finishes', each='At each stop', last='At the last stop', half_time='Halfway through',
    too_late='You run out of time', cargo_low='The cargo is badly shaken', cargo_perfect='The cargo is perfect', ping='The tracker goes off', battery_dead='The tracker’s battery dies', any='Any time', always='Station name', morning='In the morning', night='At night',
    rain='In the rain', fog='In fog', after_chase='After you are chased', no_lights='Flying without lights (never while hiding)', leave_lane='Leaving the lane', speeding='Speeding', against_traffic='Flying against traffic', hit_vehicle='Hitting a vehicle', hit_property='Hitting a building', restricted_airspace='Entering private airspace',
    ignore_stop='Ignoring an order to stop', hit_police='Hitting a police vehicle', gate='Scanned at a gate', drone='Seen by a drone', camera='Seen by a camera', police_alongside='Police look inside', tip_off='A bystander tips off the police', made='Passenger identified',
    near_miss='A near miss', paid='You get paid', clean_ride='A perfect ride', burned='Police know this cab', light_on='Roof light on', light_off='Roof light off', free_flight='Flying with nobody aboard', escaped='You get away', memorial='Near the Line 9 memorial', high_view='Looking down from high up',
    compactor_shuts='The compactor shuts', compactor_opens='The compactor opens', shade_first='First time in the Shade', search='Police lose sight of you', search_lights='Searchlights come on', same_hiding_kind='You hide the same way again', search_end='The search ends', roadblock='A roadblock goes up', check_order='Ordering a police check', caught='You get caught',
    ordinary_done='After an ordinary passenger', offer_waiting='A job is waiting', board_open='You open the job board', low_money='You are short of money', rank_up='You gain a rank', bad_streak='Several bad jobs in a row', greet='Hello', repair_light='A small repair', repair_heavy='A big repair',
    repair_free='A free repair', upgrade='Fitting an upgrade', paint='New paint', new_cab='Buying a cab', chase='Being chased', mood_low='Unhappy passenger', mood_high='Happy passenger', arrived='Arriving', hail='Getting in', quirk='Their habit',
    off_route='You leave the route', woken='Benny wakes up, only if he fainted', check_stop='You stop at the check', dead_zone_near='A dead zone is ahead', refused='You fly on without helping', shaken_off='You shake the metal off', exploded='The crate explodes', race_lost='You lose the race', missed_ring='You miss a ring', rival_ahead='Tolliver is far ahead', rival_behind='Tolliver falls behind', rival_dead_zone='Tolliver hits the dead zone', fainted='Benny faints',
    dead_zone='You enter a dead zone', dead_zone_end='You leave the dead zone', water='You touch the water', seen='A drone sees you', check_run='You fly past the check', check_avoided='You go round the check', lift_doors='The lift doors shut', paused='The work is interrupted', sag='The lift sags', in_time='If you get there in time', late='If you are late', offer='A side job is offered', offer_help='A job for one of the help is offered', job_done='A side job is finished', climb_to='Climb to (a floor)', descend_to='Descend to (a floor)', u_turn='Turn round')
TRAFFIC = dict(roadblock='Roadblock', jam='Traffic jam', fog='Fog', your_chase='Your own chase')
def when(t):
    k, _, v = t.partition(':')
    if k in FOUND: return f'If you find it after mission {int(v[-2:])}' if v else 'When you find it' + (', until mission 8. From then until mission 10, Dell says nothing' if k in HUSHED else '')
    if not v: return WHEN.get(k) or k.replace('_', ' ').capitalize()
    if k == 'clock': return f'At {v}, once a day'
    if k == 'after_s': return 'After 1 second' if v == '1' else f'After {v} seconds'
    if t in ('start:if:broadcast', 'start:if:trade'): return when(v)
    if k == 'start' and v == 'stage:4': return 'At the start, after the ending'
    if k == 'start' and v: return 'At the start, once, ' + {'if:records_20': 'if you found all 20 records', 'if:plate_posted': 'if you posted the plate', 'unless:plate_posted': 'if you kept the plate'}[v]
    if k == 'smooth': return f'After {v} seconds of smooth flying'
    if k == 'heat_level': return f'Heat level {v}'
    if t == 'memorial:until:M10': return 'Passing the memorial, until you finish mission 10'
    if t == 'memorial:since:M10': return 'Passing the memorial, after mission 10'
    if k == 'health': return f'Cab at {v}% health'
    if k == 'metal': return f'Piece of metal number {v} sticks'
    if k == 'shake': return f'Shake meter at {v}'
    if k == 'fall': return f'Fall number {v}'
    if k == 'after_stop': return f'After stop number {v}'
    if k == 'at': return f'Stop: {places[v]}'
    if k == 'via': return dict(line9_break='Passing the place where Line 9 fell', overflow_pool='You take the waterfall', drop_landing='You take the Drop')[v]
    if v == 'linen_chute': return 'You take the linen chute'
    if k == 'if': return {'trade:records_20': 'If you trade quietly, and found all 20 records', 'broadcast': 'If you broadcast it', 'trade': 'If you trade quietly'}[v]
    if k in ('ally_in', 'ally_job', 'ally_done', 'not_chosen'): return dict(ally_in='Getting in', ally_job='Doing the job', ally_done='Job done', not_chosen='If you did not choose them in mission 17')[k]
    if k == 'enters': return f'Entering the {v.title()}'
    if k == 'after':
        m, _, c = v.partition(':'); return f'After mission {int(m[1:])}' + {'': '', 'if:help_2': ', if you helped him', 'unless:help_2': ', if you flew past him', 'if:broadcast': ', if you broadcast it', 'if:trade': ', if you trade quietly'}[c]
    if k == 'event': return 'Later, only if you post the plate'
    if k == 'offer': return f"The offer for “{next(t['title'] for t in jobs['templates'] if t['id'] == v)}”"
    if k == 'quiet': return 'Between missions 13 and 14'
    if ':stage:4' in t: a, _, b = t.partition(':stage:4'); return f"{when('stage:4' + b)}. {when(a)}"
    if t == 'stage:3': return 'After mission 14, until the ending'
    if t.startswith('stage:4'): return {'': 'After either ending', 'if:broadcast': 'After the ending, if you broadcast it', 'if:trade': 'After the ending, if you trade quietly'}[v[2:]]
    if k == 'stage': return {'1': 'Missions 1 to 4', '2': 'After mission 4, until mission 14'}[v]
    if k == 'since': return f'After mission {int(v[1:])}, until mission 14'
    if k == 'buy': return f'Buying: {parts[v]}'
    if k == 'tip': return f'Tip about: {v}'
    return f'{TRAFFIC[k]}, {districts[v]}'
AFTER = {v: f['first_mission'] for f in fares['fares'] + fares['help'] for v in f['voices']}
SUMP = {s['host'] for s in load('radio.json')['stations'] if s['layer'] == 'sump'}
HALO = {s['host'] for s in load('radio.json')['stations'] if s['layer'] == 'halo'}
late = lambda r: 'stage:4' in r['trigger'] or r['speaker'] in SUMP | HALO or r['step'] == 'office_after' or r['trigger'][:6] in ('stage:', 'quiet:') and r['trigger'] != 'stage:1' or r['trigger'].startswith('since:') or r['step'] == 'news' and r['trigger'][6:] > 'M04' or r['step'] == 'fare' and AFTER[r['speaker']] > 'M04'  # belongs to Act 2
act4 = lambda r: 'stage:4' in r['trigger'] or r['step'] == 'news' and r['trigger'].startswith('after:') and r['trigger'][6:9] > 'M14'
act3 = lambda r: not act4(r) and (r['speaker'] in HALO or r['step'] == 'office_after' or r['trigger'].startswith(('after:M1', 'since:M1', 'stage:3', 'quiet:')) or r['step'] == 'fare' and AFTER[r['speaker']] > 'M09')
FOUND = {r['id'] for r in load('records.json')['records']}
HUSHED = {r['id'] for r in load('records.json')['records'] for g in load('records.json')['groups'] if g['id'] == r['group'] and 'silent_after' in g}
used = set(); scenes = []
CHANGED = json.loads((R / 'review-site/script/changes.json').read_text(encoding='utf-8'))  # line ID: the wording last reviewed, empty if new
SHOWN = {p.stem: json.loads(p.read_text(encoding='utf-8')).get('shown_as', {}) for p in (C / 'missions').glob('*.json')}  # subtitles hide some names for a whole mission
STOPS = json.loads((C / 'radio.json').read_text(encoding='utf-8'))['stops_playing']
def line(r):
    used.add(r['id']); return [r['id'], SHOWN.get(r['id'][:3], {}).get(r['speaker'], names[r['speaker']]), when(r['trigger']) + {None: '', 'stage:4': '. Stops at the ending', 'stage:4:if:broadcast': '. Stops at the ending, if you broadcast it', 'stage:4:if:trade': '. Stops at the ending, if you trade quietly'}[STOPS.get(r['id'])], r['text'], r['direction']] + ([CHANGED[r['id']]] if r['id'] in CHANGED else [])
def scene(id, group, title, blurb, blocks): scenes.append(dict(id=id, group=group, title=title, blurb=blurb, blocks=[dict(head=h, note=n, lines=[line(r) for r in rs]) for h, n, rs in blocks if rs]))
STEPS = {
 'M01': ('Benny Two-Coats has forty-one stolen watches. Teaches flying, lanes, Heat and hiding.', dict(stills='Story pictures: Nana hires Dell', to_benny='Flying the empty cab to Tramway Cross', pickup='Benny gets in, ticking', to_market='To the market, with a patrol sharing the lane', stall='Hovering while Benny sells a watch', trouble='The stallholder recognises his own watch', hide='Break out of sight, then hide', to_flat='On the way to Benny’s flat', dropoff='Drop-off')),
 'M02': ('Madame Oriel has a stolen necklace. Teaches ID, scanner gates and cover.', dict(to_oriel='Up into the Glassline for the first time', pickup='Oriel gets in as if leaving the opera', brief='Tick explains ID', cover='The scanner gate: go under a truck, straight through, or round', alarm='The theft is discovered', tail='A patrol comes alongside to look', to_marguerite='Down to the Middles', dropoff='An old lady’s flat')),
 'M03': ('The Twins have robbed a bank. A full chase, a fall, and hiding in the Shade.', dict(pickup='Outside the bank, with the alarm ringing', quiet='A patrol follows. Fly nicely and it leaves', bag='The money bag bursts over the traffic', chase='Through Tangle Market', chute='Down the rubbish chute into the Shade', hide='Hiding in the Pipeworks', to_club='To the Paper Tiger', dropoff='Counting the pay')),
 'M04': ('Big Lull is moving a stolen lift machine. Then the lift flickers, and a voice comes on the radio.', dict(pickup='Big Lull sits down and the cab sinks', to_hall='To rehearsal. Fly smoothly and he sings', load='Loading the machine', flicker='The lift fails for four seconds', tracker='The machine has a tracker, and Varga calls', chase='25 seconds in the alleys, heavy', hide='Hiding', to_shelter='To the shelter', dropoff='The shelter stops creaking'))}
def by(rs, key):
    out = {}
    for r in rs: out.setdefault(r[key], []).append(r)
    return out
for m, (blurb, steps) in STEPS.items():
    b = by(rows(m), 'step'); order = [*steps, 'bonus', 'fail', 'any']; extra = dict(bonus='If you earn the bonus', fail='If it goes wrong', any='At any time')
    assert set(b) <= set(order), set(b) - set(order)
    scene(m.lower(), 'Missions', f"{int(m[1:])}. {load(f'missions/{m}.json')['title']}", blurb, [({**steps, **extra}[s], '', b[s]) for s in order if s in b])
jobs = load('jobs.json'); jl = {}
for r in rows('jobs'): jl.setdefault(r['id'][:3], []).append(r)
STEP = dict(offer='Nana offers it', pickup='Pickup', escape='Escape', drive='On the way', dropoff='Drop-off', stops='Stops', load='Loading', deliver='Delivery', be_seen='Being chased', fail='Failed')
fare = {f['id']: f['name'] for f in fares['fares'] + fares['help']}
def job(t):
    kind = jobs['types'][t['type']]['name']; who = fare.get(t['fare']) or ('cargo, no passenger' if t['type'] == 'package' else 'empty cab')
    return (t['title'], f'{kind}, {who}' + (', one of the help' if t['fare'] in {f['id'] for f in fares['help']} else ''), jl[t['id']])
for n in range(1, 5): scene(f'jobs-{n}', 'Side jobs', f'After mission {n}', 'Nana has more than one way to offer each job, and the game picks one.', [job(t) for t in jobs['templates'] if t['opens_after'] == f'M{n:02d}'])
scene('jobs-later', 'Side jobs', 'Later acts', 'Not needed for Act 1. Read these last, or not yet.', [job(t) for t in jobs['templates'] if 'M04' < t['opens_after'] < 'M18'])
radio, common, riders, gps = [r for r in rows('radio') if not late(r)], [r for r in rows('common') if not late(r)], [r for r in rows('passengers') if r['speaker'] != 'bus_stop'], rows('gps')
RH = dict(ident='Station name', host='Between songs', news='News', traffic='Traffic')
for s in load('radio.json')['stations']:
    rs = [r for r in radio if r['speaker'] == s['host'] and r['step'] != 'advert']
    if rs: scene('radio-' + s['id'].replace('_', '-'), 'Radio', s['name'], f"Heard on floors {s['floors'][0]} to {s['floors'][1]}.", [(RH[k], '', v) for k, v in by(rs, 'step').items()])
scene('adverts', 'Radio', 'Adverts', 'Silly for now. They turn darker from Act 2.', [(names[k], '', v) for k, v in by([r for r in radio if r['step'] == 'advert'], 'speaker').items()])
pick = lambda who, *steps: [r for r in common if r['speaker'] == who and (not steps or r['step'] in steps)]
def cab(rs, *a): return [r for r in rs if r['trigger'] in a]
scene('tick-heat', 'Everyday lines', 'Tick on Heat', 'What the meter says when you break the law. You will hear these most.', [(when(k), '', v) for k, v in by(pick('tick', 'heat'), 'trigger').items()])
scene('tick-id', 'Everyday lines', 'Tick on ID', 'When police find out who is in the back.', [(when(k), '', v) for k, v in by(pick('tick', 'id'), 'trigger').items()])
scene('tick-cab', 'Everyday lines', 'Tick on the cab', 'Damage, near misses and money.', [('In the cab', '', pick('tick', 'cab'))])
scene('dell', 'Everyday lines', 'Dell alone', 'Things Dell says to themself.', [('In the cab', '', pick('dell', 'cab'))])
book = load('records.json'); RECS = []
def records(id, title, blurb, *groups):
    mine = [r for r in book['records'] if r['group'] in groups]
    scene(id, 'Hidden things', title, blurb, [(r['name'], '', [x for x in rows('common') if x['step'] == 'record' and x['trigger'].split(':')[0] == r['id']]) for r in mine])
    for r, b in zip(mine, scenes[-1]['blocks']):
        i = f"REC_{r['id'].upper()}"; RECS.append(i); used.add(i); b['lines'].insert(0, [i, 'What it says', 'You find it', r['text'], r['looks']] + ([CHANGED[i]] if i in CHANGED else []))
PART = dict(call='The call', pickup='Pickup', watch='Hovering over chute 7', chute='Going down', to_club='To the Paper Tiger', doors='Outside the lift', ride='Inside the lift', to_top='To the waterfall', water='In the waterfall', to_clinic='At the bottom', edge='At the edge', falling='Falling', to_dock='To the dock', practice='Practising, before the gate', gate='Gate Nine', to_door='Old Street', shaft='In the shaft', dropoff='Drop-off', any='At any time', fail='If it goes wrong')
def lesson(code, blurb):
    t = next(t for t in load('lessons.json')['lessons'] if t['code'] == code); b = by([r for r in rows('lessons') if r['id'].startswith(code)], 'step')
    scene('lesson-' + t['id'].replace('_', '-'), 'Side jobs', 'Lesson: ' + t['title'], blurb + f" Optional, after mission {int(t['opens_after'][1:])}.", [(PART[k], '', v) for k, v in b.items()])
records('records', 'Line 9 Records', 'Two groups of four, found in this order. “The passengers” can be found from the start of Act 1, and “The night” after mission 4. Dell must not work it out before mission 10, so read the times yourself.', 'passengers', 'night')
lesson('L01', 'Astrid teaches the rubbish chutes.')
scene('foreman', 'Everyday lines', 'The Foreman', 'Police radio. Always polite.', [('Police radio', '', pick('foreman'))])
scene('nana', 'Everyday lines', 'Nana at the office', '', [('Between jobs', '', pick('nana'))])
scene('ozzie', 'Everyday lines', 'Ozzie’s garage', '', [('Chat and repairs', '', [r for r in pick('ozzie') if ':' not in r['trigger']]), ('Selling accessories', '', [r for r in pick('ozzie') if r['trigger'].startswith('buy')]), ('Tips about the police', '', [r for r in pick('ozzie') if r['trigger'].startswith('tip')])])
scene('fares', 'Everyday lines', 'Fares on side jobs', 'Act 1 fares, on any job.', [(names[k], '', v) for k, v in by([r for r in common if r['step'] == 'fare'], 'speaker').items()])
scene('passengers', 'Everyday lines', 'Ordinary passengers', 'People who only wanted a cab.', [(names[k], '', v) for k, v in by(riders, 'speaker').items()])
for v, rs in by(gps, 'speaker').items(): scene(v.replace('_', '-'), 'GPS voices', names[v].removesuffix(' GPS'), 'Directions are built from pieces, such as “In two hundred metres,” and “turn left.”', [('Directions', '', [r for r in rs if r['trigger'] != 'off_route']), ('When you leave the route', '', [r for r in rs if r['trigger'] == 'off_route'])])
act1, scenes = scenes, []
ACT2 = {
 'M05': ('Sixpence robs a vault. Teaches freight lifts, shutters and shaking off metal. Subtitles say “Customer” all through: this is Nobody, unnamed until mission 11.', dict(pickup='On a toy stall, with a price tag', to_vault='To the vault, collecting cutlery', vault='Hovering at the hatch', tune='The proud song sets off the alarm', chase='Escape, with Hettie holding a lift', papers='In the lift: what was in the box', to_cafe='To the cafe', dropoff='The customer nobody can describe')),
 'M06': ('Father Grin has a full collection plate. Teaches police checks. Subtitles say “Stranger” all through: he is Councillor Pell, unnamed until mission 12.', dict(pickup='Leaving the chapel', check_1='The first police check', help_1='A waiter in trouble', to_door='To the service door, where Teddy is waiting', stranger='A man in a hood gets in', confession='The confession, in three short parts', help_2='A man in a dressing gown', check_2='The second police check', to_ledge='To the ledge', dropoff='Drop-off')),
 'M07': ('Dr. Sorrel has medicine that explodes. First time in the Sump. Subtitles say “Old man” all through: he is Tobias Hask, unnamed until Act 3.', dict(fitting='Story pictures: Ozzie fits a lift unit', pickup='The clinic', to_shelter='To the shelter', shelter='The shelter, a week later', down='The way down', sump='First sight of the bottom', beams='Searchlights on Old Street', to_clinic='To the clinic', unload='The crate comes off', flicker='Five seconds. The lamps dim and the cab sags, one beat before he speaks', dropoff='The old man listening to the wall')),
 'M08': ('Marguerite has three errands. Then Varga pulls up beside you.', dict(pickup='Her flat', errands='Three stops, in any order', varga='A police cab slides in beside you', window='The window', head_start='Fifteen seconds later', hide='Getting away from Varga', to_memorial='One more stop', wreath='The memorial. No music, and Tick is silent', to_flat='The way home', dropoff='Drop-off')),
 'M09': ('Benny is selling your autograph, and Tolliver wants a race.', dict(pickup='Benny gets in', challenge='Tolliver’s challenge', to_line='To the start line', race='The race', splash='Tolliver keeps his word', everyone='Everyone else saw you', hide='Into the smog', to_dock='To the dock', dropoff='Drop-off', after='Story pictures: the end of the act'))}
NOTES = {('M09', 'after'): 'Pictures: the cab on every billboard. Children playing cabs. Nana counting money. Ada emptying the bin in Roe’s office, neither of them named. Then the advert.',
    ('M07', 'dropoff'): 'A tomato plant under a bright lamp is right beside him, in plain view of the cab.', ('M08', 'wreath'): 'Nothing else may speak here, not even Dell’s usual lines near the memorial.'}
for m, (blurb, steps) in ACT2.items():
    b = by(rows(m), 'step'); extra = dict(bonus='If you earn the bonus', fail='If it goes wrong', any='At any time'); order = [*steps, 'any', 'bonus', 'fail']
    assert set(b) <= set(order), set(b) - set(order)
    scene(m.lower(), 'Missions', f"{int(m[1:])}. {load(f'missions/{m}.json')['title']}", blurb, [({**steps, **extra}[s], NOTES.get((m, s), ''), b[s]) for s in order if s in b])
scene('news-2', 'Radio', 'News after each mission', 'Three stations, one bulletin each.', [(when(k), '', v) for k, v in by([r for r in rows('radio') if late(r) and not act3(r) and not act4(r) and r['step'] == 'news'], 'trigger').items()])
new = [r for r in rows('radio') if late(r) and not act3(r) and not act4(r) and r['step'] != 'news']
scene('adverts-2', 'Radio', 'Darker adverts', 'These replace the Act 1 adverts after mission 4. Some wait for a mission.', [(names[k], '', v) for k, v in by([r for r in new if r['step'] == 'advert'], 'speaker').items()])
for s in load('radio.json')['stations']:
    rs = [r for r in new if r['speaker'] == s['host'] and r['step'] != 'advert']
    if rs: scene('radio-2-' + s['id'].replace('_', '-'), 'Radio', s['name'], 'First heard in the Sump, from mission 7.' if s['layer'] == 'sump' else 'New lines, added to the Act 1 ones.', [(RH[k], '', v) for k, v in by(rs, 'step').items()])
scene('fares-2', 'Everyday lines', 'Act 2 people on side jobs', 'Nine each, on any job.', [(names[k], '', v) for k, v in by([r for r in rows('common') if late(r) and not act3(r) and not act4(r)], 'speaker').items()])
records('records-2', 'Line 9 Records', '“The inquiry” can be found after mission 8. Dell notices, and does not say what it means.', 'inquiry')
lesson('L02', 'Sixpence teaches the freight lifts.'); lesson('L03', 'Dr. Sorrel teaches the waterfall.'); lesson('L04', 'Ozzie teaches the Drop.')
act2, scenes = scenes, []
ACT3 = {
 'M10': ('Wren steals the grid’s own logs. Teaches slow, steady flying. Dell learns the truth about Line 9.', dict(pickup='A passenger who is on no list', practice='A warm-up on somebody’s lunch', to_roof='To the Needle, where Colm has been busy', plug_in='Hovering at the server roof', work_1='The work, first half', below='The bottom of the city goes dark', work_2='The work, second half', the_log='The log', alarm='The alarm', hide='Hiding', to_door='To the service door', dropoff='Drop-off', after='Late that night, parked, engine off')),
 'M11': ('Nobody is looking for an engineer. Dell stays to find out why.', dict(pickup='Somebody Dell half remembers', to_lobby='To Ascendant', lobby='A banker gets out, a schoolteacher gets in', change_1='The first change', to_florist='Who they have lost', florist='The florist is shut', to_clinic='The trail', called_in='The florist rings the police', hide='Hiding', who_was_i='The quiet talk', change_2='The second change', to_plaza='To the noodle plaza', dropoff='Drop-off', after='Dell and Tick, alone')),
 'M12': ('Councillor Pell runs. First time in the Halo. Subtitles say “The parrot” when Cassian Roe’s voice is heard.', dict(pickup='The same hood as before', to_gate='The first gate, at double cost', gate_nine='Gate Nine', sunlight='Above the clouds', house='Pell’s house', bins='Round the back', to_dome='To the Aviary', the_bird='The witness', silence='The birds stop', hide='Getting out', three_fifty='What he signed', to_chapel='To the chapel', dropoff='Drop-off')),
 'M13': ('The lights go out in the Shade, and only your cab can fly. No Heat and no pay.', dict(counting='Counting in the dark', slant='Loading at the Refuge', run_1='First run', shelter_1='The shelter', to_club='To the Paper Tiger', club='The Paper Tiger', run_2='Second run', shelter_2='The shelter again', to_hall='Flying to the singing', hall='The rehearsal hall', last_landing='The last landing', light='The lights come back', varga='Varga at the window', dropoff='Going home')),
 'M14': ('Nana needs a cab. Subtitles say “Caller” for the voice on the telephone.', dict(fifteen='Story pictures: the telephone', pickup='Nana gets in', last_call='The last call', raid='The raid', stairs='Eleven cabs', hunt='The Back Stairs', hide='Hiding', to_memorial='To the memorial', confession='The memorial', dropoff='The dock', after='Story pictures: the end of the act'))}
NOTES3 = {('M10', 'the_log'): 'Tramline’s host speaks first: “It’s fourteen minutes past eight. We’ll take a minute now, for Line 9.” Then the radio is silent, and Wren reads this into the silence.',
    ('M10', 'after'): 'Radio Understory reads the log first. The words are in “News after each mission”.', ('M12', 'bins'): 'Nothing else may speak here.', ('M13', 'light'): 'The singing stops as you land. Four seconds of nothing. Then the hum, the lamps from the top down, and the singing.',
    ('M14', 'confession'): 'Nothing else may speak here. After it, nobody talks until the dock.', ('M14', 'after'): 'Pictures: boots in the noodle shop. The roof sign on Ozzie’s van. Nana by the water. The wall of keys, with two empty hooks.'}
for m, (blurb, steps) in ACT3.items():
    b = by(rows(m), 'step'); extra = dict(any='At any time', bonus='If you earn the bonus', fail='If it goes wrong'); order = [*steps, *extra]
    assert set(b) <= set(order), set(b) - set(order)
    scene(m.lower(), 'Missions', f"{int(m[1:])}. {load(f'missions/{m}.json')['title']}", blurb, [({**steps, **extra}[s], NOTES3.get((m, s), ''), b[s]) for s in order if s in b])
scene('news-3', 'Radio', 'News after each mission', 'Three stations each time. Tramline and the two Halo stations join in for some.', [(when(k), '', v) for k, v in by([r for r in rows('radio') if act3(r) and r['step'] == 'news'], 'trigger').items()])
new = [r for r in rows('radio') if act3(r) and r['step'] != 'news']; quiet = [r for r in new if r['trigger'].startswith('quiet:')]
scene('radio-quiet', 'Radio', 'The quiet after the blackout', 'From the end of mission 13 until mission 14 starts, stations play only the news and these. No jokes, adverts or station names.', [(names[k], '', v) for k, v in by(quiet, 'speaker').items()])
scene('adverts-3', 'Radio', 'Adverts', 'Some join in after the leak. The last set replaces everything after mission 14.', [(names[k], '', v) for k, v in by([r for r in new if r['step'] == 'advert'], 'speaker').items()])
for s in load('radio.json')['stations']:
    rs = [r for r in new if r['speaker'] == s['host'] and (r['step'] == 'host' or s['layer'] == 'halo') and r not in quiet]
    if s['layer'] == 'halo': scene('radio-3-' + s['id'].replace('_', '-'), 'Radio', s['name'], f"New in mission 12, when the Halo opens. Heard on floors {s['floors'][0]} to {s['floors'][1]}.", [(RH[k], '', v) for k, v in by(rs, 'step').items()])
    elif rs: scene('radio-3-' + s['id'].replace('_', '-'), 'Radio', s['name'], 'New lines, added to the ones from Acts 1 and 2.', [(when(k), '', v) for k, v in by(rs, 'trigger').items()])
scene('nana-after', 'Everyday lines', 'Nana after mission 14', 'These replace all her old everyday lines and side job lines. She is careful, and never says “dear”.', [('On the radio', '', [r for r in rows('common') if r['step'] == 'office_after' and not act4(r)])])
scene('fares-3', 'Everyday lines', 'Act 3 people on side jobs', 'Nine each, on any job.', [(names[k], '', v) for k, v in by([r for r in rows('common') if act3(r) and r['step'] == 'fare'], 'speaker').items()])
records('records-3', 'Line 9 Records', '“The test” can be found after mission 10.', 'test')
lesson('L05', 'Father Grin teaches Gate Nine. After the ending the gate is empty, so that part changes.')
act3_scenes, scenes = scenes, []
ACT4 = {
 'M15': ('Hask has to be moved before Ascendant finds him. Dell finds out what he has known all along.', dict(sorrel='Story pictures: Dr. Sorrel at the dock', to_hideout='Across the Drowned Mile', swell='Something in the water', pickup='He is already packed', the_room='“You knew”', nets='Drones', red_light='The thing in the water', hide='Behind it', to_slant='To the Slant', dropoff='The Refuge', after='Story pictures: that night')),
 'M16': ('Inspector Varga rings for a cab.', dict(call='Story pictures: the telephone', pickup='The police pound', habits='The Foreman knows you', hide='Hiding', to_slant='To the Slant', statement='The statement', second_net='Every unit they have', paperwork='Tick has an idea', hide_2='Hiding again', to_memorial='One more stop', dropoff='The memorial', after='Story pictures: the wall')),
 'M17': ('Ada has the plans. Three friends open the way up. Pell goes home.', dict(the_plan='Story pictures: Ada’s table', allies='Choosing three', the_blank='The Blank', the_vault='Ledger Row', the_lobby='Ascendant’s front desk', lid_off='The bolts open', hide='Hiding', the_queue='The cab rank', gate_nine='Gate Nine', dropoff='Pell’s house', after='Story pictures: the staff stairs')),
 'M18': ('One key, one shaft, the whole city, and a choice. Roe’s offer is the part to read first.', dict(goodbye='Story pictures: the dock', pickup='Hask gets in', net='Everything they have', to_door='Old Street', the_door='The door', shade='Up through the Shade', kitchen='Floor 460', everyone='Tramway Cross', lamps='The lane of lamps', paperwork='Every meter in the city', gantry='The signal box', glassline='Back in the shaft', eight='Eight seconds', the_offer='Roe’s offer', top='The top', choice='The choice', the_hall='Broadcast it: the council hall', the_terrace='Trade it quietly: the terrace', down='Trade: the way down', dropoff='Trade: 20:14', after='Story pictures, for each ending', tram='Trade: you fly the first tram', last_scene='The last scene, for each ending'))}
INTRO = ' '.join(re.findall(r'^   > (.+)$', (R / 'docs/story/act-4-script.md').read_text(encoding='utf-8'), re.M))  # what the listener is told
NOTES4 = {('M15', 'the_room'): 'Nothing else may speak here. The drones wait until it is over.', ('M16', 'statement'): 'Nothing else may speak here. After Nana’s confession Benny leaves, and nobody follows him.', ('M18', 'the_offer'): "To test it, tell your listener only this: “" + INTRO + "” Read Roe warmly, and go on to Tick’s “I cannot work out the council”. Then ask: which light, the council or his terrace? Which line decided it? How sure are you, out of ten?", ('M18', 'choice'): 'You choose by flying to one of two lights.',
    ('M18', 'the_hall'): 'Posy pours the water. Nobody looks at her.', ('M18', 'the_terrace'): 'Hask stays in the cab.', ('M18', 'tram'): 'The tram flies itself. You have only the brakes.', ('M18', 'last_scene'): 'Broadcast: Benny puts one of his coats round Nana. Trade: he sits down, wearing both.'}
who = {f['id']: f['name'] for f in fares['fares']}
for m, (blurb, steps) in ACT4.items():
    rs = rows(m); b = by([r for r in rs if ':' not in r['trigger'] or r['trigger'].split(':')[0] not in ('ally_in', 'ally_job', 'ally_done', 'not_chosen')], 'step'); extra = dict(any='At any time', bonus='If you earn the bonus', fail='If it goes wrong'); order = [*steps, *extra]
    assert set(b) <= set(order), set(b) - set(order)
    scene(m.lower(), 'Missions', f"{int(m[1:])}. {load(f'missions/{m}.json')['title']}", blurb, [({**steps, **extra}[s], NOTES4.get((m, s), ''), b[s]) for s in order if s in b])
    ally = [dict(r, ally=r['trigger'].split(':')[1]) for r in rs if r['trigger'].startswith(('ally_', 'not_chosen:'))]
    if ally: scene(m.lower() + '-allies', 'Missions', f'{int(m[1:])}. The ten allies', 'Three of the ten, whichever you choose. These lines fit any of the three jobs.' if m == 'M17' else 'The seven you did not choose, one moment each at Tramway Cross.', [(who[k], '', v) for k, v in by(ally, 'ally').items()])
scene('news-4', 'Radio', 'News after each mission', 'Three stations each time, and the Halo stations for some. After mission 18 it depends on the ending.', [(when(k), '', v) for k, v in by([r for r in rows('radio') if act4(r) and r['step'] == 'news'], 'trigger').items()])
END = [r for r in rows('radio') if 'stage:4' in r['trigger']]; END.sort(key=lambda r: ('if:broadcast' in r['trigger']) + 2 * ('if:trade' in r['trigger']))  # both endings first
scene('adverts-4', 'Radio', 'Adverts after the ending', 'One for either ending, then one for each. Last Call has two for each, and none that fit both.', [(names[k], '', v) for k, v in by([r for r in END if r['step'] == 'advert'], 'speaker').items()])
scene('hosts-4', 'Radio', 'Hosts after the ending', 'These play in free flight, for as long as you like. Old World Radio is a recording, so it has nothing new.', [(names[k], '', v) for k, v in by([r for r in END if r['step'] != 'advert'], 'speaker').items()])
scene('jobs-end', 'Everyday lines', 'Side jobs after the ending', 'The Other Duchess, The Minister and Taking the Rubbish Out stop, and these replace them.', [job(t) for t in jobs['templates'] if t['opens_after'] == 'M18'])
scene('everyday-4', 'Everyday lines', 'Dell and Nana after the ending', 'These replace older lines that would no longer be true.', [(names[k], '', v) for k, v in by([r for r in rows('common') if act4(r)], 'speaker').items()])
scene('bus-stop', 'Everyday lines', 'Somebody at the bus stop', 'After either ending, one person waits at the last bus stop in Old Street. Nobody remarks on it.', [('An ordinary fare', '', [r for r in rows('passengers') if r['speaker'] == 'bus_stop'])])
records('records-4', 'Line 9 Records', '“The warning” can be found after mission 15, once Hask has told Dell about the letters himself.', 'warning')
scene('returned', 'Hidden things', 'If you find all 20 records', 'Dell takes four things back to the memorial, alone. No music, and Tick is silent. Two more lines are in mission 18: one in the council hall, and one after the quiet deal.', [('At the memorial', '', [r for r in rows('common') if r['step'] == 'returned'])])
lesson('L06', 'Hask teaches the service spine.')
act4_scenes = scenes
every = {r['id'] for f in (C / 'script').glob('*.csv') if f.stem != 'gps_numbers' for r in rows(f.stem)} | set(RECS)
assert used == every and len(every) == sum(len(b['lines']) for s in act1 + act2 + act3_scenes + act4_scenes for b in s['blocks']), every ^ used
H = R / 'review-site/script'; [(H / d).mkdir(exist_ok=True) for d in ('act-2', 'act-3', 'act-4')]
for path, ss in ((H, act1), (H / 'act-2', act2), (H / 'act-3', act3_scenes), (H / 'act-4', act4_scenes)):
    (path / 'lines.json').write_text('[\n' + ',\n'.join(json.dumps(s, ensure_ascii=False) for s in ss) + '\n]\n', encoding='utf-8')
    print(len(ss), 'scenes,', sum(len(b['lines']) for s in ss for b in s['blocks']), 'lines')
page = (H / 'index.html').read_text(encoding='utf-8')  # the other pages are copies, with their own names and notes
for n in '234': (H / f'act-{n}/index.html').write_text(page.replace('Act 1', f'Act {n}').replace('cab-script-1', f'cab-script-act-{n}'), encoding='utf-8')
