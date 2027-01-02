# Traffic, police and GPS

How the moving city works. All three systems share one map of routes.

## The route network

The city has a hidden network of points joined by lines. Traffic flies along it, the GPS searches it and the police plan with it.

Each line stores:

| Item | Example |
|---|---|
| Unique ID | `MID_NH_L014` |
| Start and end points, with a curve | |
| Kind | Lane, ramp, shaft, alley, chute, lift, tunnel |
| **Official** | Yes or no. The GPS uses only official lines |
| Direction | One way or both |
| Speed limit | 110 km/h |
| Width and height | 12 m × 8 m. With [two lanes each way](#two-lanes-each-way), 22 m |
| Layer and district | Middles, Noodle Heights |
| Watched by | IDs of cameras and scanner gates |
| Open or closed | Can change during play |

**Rules:** official lines form one connected network, so the GPS can always find a way between any two open places. Every unofficial line starts and ends at an official one or another unofficial one. Nothing official enters the Sump.

## Traffic

| Distance from the player | What exists | Your computer | Steam Deck |
|---|---|---|---|
| Up to 150 m | Full vehicles that avoid you and can be hit | 230 | 70 |
| 150–800 m | Simple vehicles that follow lines | 2,600 | 700 |
| Up to 550 m | [Outside the lanes](#outside-the-lanes) | 200 | 45 |
| Beyond 800 m | Streams of lights only | As many as look good | Fewer |

**Jams:** traffic stays dense but keeps moving by itself. Only players cause jams. The rules since 1 January 2027, with their numbers under `traffic` in `content/tuning.json`:

- Where ways meet, people take turns like a zip: the nearer goes first, and each second of waiting counts as 2 m (`waiting_ms`). Until 1 January 2027 the waiting of whoever stopped a little too early did not count, so at Commerce Ramp they stood for minutes while others came out of the lift. A test now measures the longest wait at three busy places. Measured on 2 January 2027 at 98 places where ways meet, for three minutes each and twice: the longest wait was 6 seconds on average, and 38 at the worst.
- Whoever comes out of a lane straight up or down, or is on a roundabout or another lane shorter than 250 m, goes before the others. Otherwise a full roundabout locks.
- People choose a way with fewer others on it (`queue_s`).
- Whoever stands still for 5 seconds on a road takes another way or the other lane if there is room. First in line for 15 seconds before a full way, they take any exit that is free.
- Nobody new appears in a lane that is slower than 60% of its limit (`crawl_share`), and new ones start at a speed that suits whoever is ahead.

In split screen, each player gets half.

**Behaviour:**

- Keeps to its line and its speed, with small differences between drivers.
- **Two rows each way** in every layer but the Halo. Each has [its own lane](#two-lanes-each-way).
- Leaves a gap of 0.9 seconds, always enough to stop in, and brakes for anything ahead on its way, also round a bend.
- **It never goes through you.** If it cannot stop in time it hits the cab and pushes it along, also when the cab stands still. A garbage truck once drove straight through the developer.
- Whoever waits behind your cab stops 14 m away, so that it does not fill the picture.
- Swerves and sounds its horn if you are within 1.5 seconds of hitting it.
- After being hit, it [flies off](#knocking-vehicles-about) wobbling, stops with hazard lights on, and is removed once out of sight.
- Pulls aside for sirens.
- **Minds your horn.** See [below](#your-horn).
- Appears and disappears only out of view or beyond 800 m.
- One vehicle in ten in the Middles is another cab, and one in twenty elsewhere above the Sump.

**Who flies where:** the developer decided this on 30 December 2026. The city has hundreds of millions of people, perhaps a billion, and the traffic must look like it. The numbers are under `traffic` in `content/tuning.json`.

| Layer | How full | Who |
|---|---|---|
| **Halo** | A fifth of the Middles | A few very expensive cars. Nearly all are out for pleasure |
| **Glassline** | Half | Good cars and tidy vans. More leisure than work |
| **Middles** | The most | Ordinary people in ordinary cars. Seven outings in ten are for work |
| **Shade** | Three quarters | Buses, trucks, cranes and refuse. Nobody higher up wants them past their window, so they go through here |
| **Sump** | Thin, on [the Underroad](../world/city-map.md#more-levels-of-road) only | Trucks, scrap and old family cars. Most of the lights are dead |

- **Everybody has a home,** or a depot, and a reason to fly. They go out to work or for pleasure, and then home again. One trip in ten is something else in between.
- **They take the quickest way there** by the official lanes, so the main roads carry more than the side ones in the long run.
- **A kind of vehicle stays in the layers it belongs to,** unless there is no other way.
- **Streams of lights** go on along every lane beyond the real traffic: white coming, red going. None in the lanes straight up and down. They have no drivers and hit nobody, because they are drawn only where no player is near. They are what makes the city look so large.

### Two lanes each way

The developer asked for the second lane on 30 December 2026, once traffic flew in two rows.

- **Every road below the Halo has two lanes each way,** 5.2 m apart. The Halo, ramps and the ways between levels have one.
- **Lights show them:** long ones along the outer edge, short ones between the two lanes, and arrows in each.
- **Lane assist holds the one that you are in.** Push towards the other lane for a moment, or swing the mouse a little that way, and the cab [changes to it](flight-feel.md#lane-assist) and stays there.
- **Both are road for the police,** with the same speed limit, and a scanner gate reaches across all of them.

The numbers are `traffic.rows` and `traffic.row_m` in `content/tuning.json`.

### Parking garages

The developer asked for them on 30 December 2026: in most buildings, with lots of traffic between them and the lanes.

- **About 3,000 mouths** in the walls along every road and level, up to six in one building. Each has a frame that stands 5 m out, lamps, a P above it, a green line where vehicles go in and a red one where they come out. In the Shade and the Sump many of the lamps are dead.
- **Vehicles come out about every four seconds** and join the lane on that side when there is a gap. Three of four who leave a lane go into a garage, if one is near on their right.
- **About 490 are open,** and a **blue line** over the opening marks them. That line always works, in the Sump too. The room behind is 15 m wide, 7 m high and 24 m deep, with lamps and a parked car or two. They are at least 130 m apart, at every height.
- **Standing still inside is hiding,** by the rule for a [parking tower](gameplay-systems.md#escaping-and-hiding). There is one way out.
- **Passengers wait in eight of them** (`in_garage` in `places.json`): three layers, all within reach of the GPS. The names are suggestions.
- **Traffic uses only the closed ones,** because it vanishes behind the dark opening.
- **They are placed by `tools/grey_district/garages.py`,** which keeps free air in front of each and cuts the rooms into the buildings. The numbers are `traffic.garages` in `content/tuning.json`.

### Drop-off places

From the developer's design note: most buildings have places to get in and out, at several heights.

- **About 2,750 ledges** on the walls along every road, up to six on one building. Each is 10 m wide and 4 m deep, with a CAB sign, a call post, plants and a lit door. Down in the Shade and the Sump they are dirty, and many lights are dead.
- **People wait on them,** 16 different ones, standing or on the bench. Most are in the Middles and fewest in the Sump. Most stay where they are, and nothing happens if you honk at them.
- **Cars stop there.** Four of five that fly [outside the lanes](#outside-the-lanes) stop beside a ledge instead of a wall, one car at each.
- **40 of 77 stops have a pier,** and 30 have a [place of their own](#drop-off-places). The other seven lie on a lane or right beside one, so they have neither. A pier's deck ends 3.2 m from where the cab hovers, and a walkway leads to the building. Traffic leaves the piers to you.
- **28 named stops have a place of their own** instead of a pier since 1 January 2027, and the two of Tangle Market. The party terrace with its guests, Posy's door behind a board and the Middles Mutual Bank are finished models. Another 22, from the noodle plaza to Hask's hideout, have a front 16 m wide with their own door, sign and things: a round vault door at Ledger Row, caged cabs at the police pound, a row of bingo balls. Each hangs on the house behind it, and your passenger walks to its real door. They moved 8 to 24 m on the map for that. `tools/grey_district/scenes.py` puts them there, and `tools/rooms/stops.py` makes the fronts. The two stops of Tangle Market are landings between its stalls, placed by `tools/grey_district/market.py`. The Pell residence moved 31 m and two floors down, to a wall with room for it.
- **Three have a floor that was there already.** The cab stops at the West Platform of Tramway Cross, 9 m from the track where the trams pass. At the Line 9 memorial it hovers right before the deck, with all 212 lamps in front of you. Roe's terrace hangs in the air on four engines, with a glass lift, two chairs, two glasses and nothing below.
- **Your passenger is there.** They wait beside the call post, or in the garage, get in while the cab hangs still, and walk away into the building after the ride. Until each has a model of their own they borrow one of the 16 people: `stand_ins` in `content/fares.json`. Only those who stand: the four who sit (`reader`, `lunch`, `listen`, `rest`) would walk away sitting.
- **They are placed by `tools/grey_district/dropoffs.py`,** which keeps clear of roads, garages and the way of the GPS. The numbers are `dropoffs` in `content/tuning.json`.

### People on their way

Some people walk, so that the city looks lived in. They only decorate: they never become a fare, and a cab cannot hit them.

- **At a drop-off place** somebody comes out of the lit door, down the steps if there are any, looks around at the edge for a while and goes back in. Most are in the Middles, as with those who wait. Piers stay free for your own passengers.
- **On each platform** ten walk up and down, some of them in from the building.
- **Only those within 150 m of a player move.** Where they are depends on the clock alone, so all players see the same. The numbers are `strollers` in `content/tuning.json`.

### Respray booths

All 13 shops of the [districts](../world/districts/README.md) stand in the city, each with its own sign, on a wall near its place on the map. The rule is in [lowering ID](gameplay-systems.md#lowering-id).

- **Fly in and stop.** Below 10 km/h the sprayers go along the cab and back, which takes 3 seconds. Leave early and nothing happened.
- **It says why it does nothing:** the police see you, it was used in this job, nobody in the back is wanted, or they do not know your passenger yet. The last one saves your only go.
- **The police need to see you, not only hunt you.** Its walls block their view, so a booth also works in the middle of a chase.
- A check that was on its way is called off, because the face no longer fits.
- **On the [city map](screens.md#city-map)** from mission 2 on, when the police learn to look for faces.

Numbers are `booths` and `id.respray` in `content/tuning.json`.

### Outside the lanes

The developer asked for this on 30 December 2026: people going home, to work or to the shops. The numbers are `traffic.local` in `content/tuning.json`.

- **They fly in curves between the lanes and the buildings,** at up to 65 km/h, and stop beside a wall for 3 to 14 seconds.
- **From there** four in ten go to a lane, wait for a gap and join it. The others fly to another building.
- **Now and then somebody leaves a lane** for a building near it.
- **Only small ones,** up to 8 m long. Few in the Sump.
- **They brake for you and for each other,** and can be hit like the rest. They appear only where no player sees it.

### Ramps

The developer asked for these: flying cars do not turn on the spot, so roads do not either.

- **Roads never cross on the level,** because there are no traffic lights. Every direction has [its own height at a junction](../world/city-map.md#road-heights-at-junctions).
- **Where roads meet, a curve joins each pair of them,** 60 to 80 m wide where the buildings leave room and tighter where they do not, climbing or sinking to the height of the other road. Traffic, the GPS and lane assist all follow the same curves, and lights mark both edges.
- **No curve for a turn sharper than 110°.** Traffic takes such a turn only when there is no other exit, at 25 km/h. The GPS counts it as 25 seconds lost.
- **Traffic slows down for a curve** as much as its width needs.
- **Where two ways become one,** whoever is nearer goes first, and the other falls in behind.
- **Cutting a corner along its curve is not leaving the lane,** so the police do not mind.
- **Between two levels** there are [five pairs of lanes](../world/city-map.md#official-ways-between-layers), one straight up and one straight down. Up has level rings of violet light, down rings of red. Big arrows on all four sides move the way that it goes. There are no upright bars of light: they looked like a fault in the picture. Traffic uses them too, at 80 km/h, with its nose level, and turns round on the way to face the exit.

The numbers are `ramps` in `content/tuning.json`.

### Your horn

First draft. The developer asked for an effect on 29 December 2026.

- **Whoever is in your way changes to the other lane,** if there is one with a gap of 8 m before and behind them, and stays there. Everybody else within 70 m ahead moves 3 m aside, for 2.5 seconds or as long as you hold it.
- **They slide over with the nose straight ahead,** at up to 4 m/s, also when they stand still. Nobody turns across the lane, however long they are. Those going your way also speed up by a quarter. Oncoming ones slow down.
- **About one in three honks back.**
- **Whoever is about to meet you head-on swerves,** to their own right and at most half a lane, never into the lane of the other way.
- **Giants and police ignore it,** and it costs no Heat. Whether it should give you away while you hide is not decided.
- **The sound is a stand-in,** two plain notes made by the game, until the horns are recorded in step 2.E.

## Giants

First draft, not tested. Enormous slow freighters that supply the city: container carriers, tankers, transporters and flying depots. They are to ordinary traffic what a container ship is to a rowing boat.

| | Ordinary traffic | Giants |
|---|---|---|
| **Length** | Up to 14 m | 28 to 56 m |
| **Width and height** | Up to 3.5 × 4 m | 7–14 × 6–16 m |
| **Speed** | The lane's limit | 40 km/h |
| **Within 800 m of you** | Hundreds | 16 at most, 18 near the locks. 7 and 8 on the Steam Deck |

- **Freight ways.** Giants never use lanes, because they do not fit. They have their own wide [routes on the map](../world/city-map.md#freight-ways), at least 40 m above the lanes of the Glassline, Middles and Shade: round the ring road, and inwards along main canyons at least 60 m wide. In the Middles they fly 87 m above, to clear the tram wires, and a second way 46 m higher goes the other way round. Amber lights mark both edges of each way. The developer asked for much more freight on 30 December 2026.
- **Freight locks** take them from one level to another. See [below](#freight-locks).
- **They never swerve, and stop only in a lock,** not for you, and not for sirens. A deep horn sounds when you are 5 seconds from hitting one.
- **Hitting one is like hitting a building.** It does not notice.
- **Delivery drones** stream off the depots to nearby windows and back, 12 around each one. They dodge you, and hitting one only scratches the cab: half a percent, and never its last. The drone falls, and the depot sends another. They fly within 500 m of a player. Built on 30 December 2026, numbers in `giants.drones`, and the debug command `go_to_depot` puts you behind the nearest depot.
- **You see them coming.** Rows of slow red lights show through fog long before the shape does.
- **Hiding underneath** works as it does for any [hauler](gameplay-systems.md#escaping-and-hiding), with room for more than one cab.
- **A moving wall.** They block sight, searchlights and scanners, so putting one between you and the police is a real escape.
- **Gaps between the cargo** are wide enough to fly through on some of them, for those who dare.
- **In split screen** both players see the same giants.

### Trains

First draft. The developer asked for them on 30 December 2026: long trains like a subway, on lines of their own, so that the sky is less empty.

- **Two kinds.** *Metro* trains carry people: eight cars, 180 m long, lit windows full of commuters. *Goods* trains have an engine and thirteen container cars, 316 m long.
- **Four [lines](../world/city-map.md#train-lines),** closed loops with two tracks each. Trains keep right, so two of them pass each other with 5 m of air between.
- **Blue lights** run under each track. Nothing else uses the lines, and they cross no lane, lift or freight way at the same height.
- **Metro trains stop** at every [station](#stations) of their line, for 10 seconds. Goods trains never do.
- **They never swerve.** A train sounds its horn 4 seconds before it would hit you. Hitting one is like hitting a building that moves.
- **They fly by the clock,** as giants do, so in split screen both players see the same ones.
- **They are heard** as they pass, up to 220 m away, by a stand-in that the game makes itself.

### Trams

In the game since 31 December 2026. First draft, not tested by playing. The numbers are `trams` in `content/tuning.json`.

- The six tram lines of the [map](../world/city-map.md) hang from the Star at Tramway Cross. Lines 3 and 7 are joined through it, and so are 2 and 6, and 4 and 8.
- **One track, two at the Star.** The slots through the towers are 6 by 6 metres, which is room for one tram. So trams from both ends always meet in the Star, where the rails are double. Trams go in pairs, 12 of them in all, and each line meets about every 3 to 4 minutes.
- They go 70 km/h, slow down for bends, and pass the Star at 25 km/h. At the end of a line they wait and go back.
- Trams, rails and the Star are solid. Overhead wires are not. The gap between two passing trams is 4 metres: that is the [Daredevil Gap](../world/districts/middles.md#tramway-cross) there.
- Flying in a slot is allowed, and nobody can pass a tram in it.
- `tools/grey_district/trams.py` lays the tracks. Run it again if the city changes.
- **Bell, brakes and sparks.** A tram rings twice as it sets off and 110 metres before the Star, and four times when a cab hangs in its way less than 4 seconds ahead. When it brakes, the wheels squeal and throw sparks off the rail. The sounds are stand-ins made by the game.
- **Line 9** is 110 metres of dead rail on wires. Its torn end points at the hole in the tower where the tram went, with the memorial beside it. That stretch is `trams.py line_9`.
- **Platforms** hang at all six ends: a deck beside each tram, with a shelter and people. Nobody gets on or off yet, and no job begins there. `tools/grey_district/platforms.py` places them.
- **The timed gap of *Between the Trams*** has [a tram of its own](systems-reference.md#rules-added-for-act-2), which belongs to no line.

The numbers are `trains` in `content/tuning.json`.

### Stations

First draft, from the developer's design note that buildings should have public transit. The names are suggestions.

- **Nine stations:** Cross East, Northwall, Uphill West, Broom Street and Market South on the Kettle Line, and Ledger Row, Blank Wall, Aviary Gate and Ascendant South on the Garland Line.
- **A platform on each side of the tracks,** 120 m long, with roofs, the name in big letters, about 14 people, a bridge over the trains, and a walkway to the nearest building on at least one side.
- **Cabs stop on the outside,** trains on the inside. A fare can wait at each of the nine (`at_station` in `places.json`), and the GPS finds all of them.
- **Lifts to the trains:** about 370 [drop-off places](#drop-off-places) within 1 km of a station have a sign above the door that says which station it is and how far. They are only for show.
- **They are placed by `tools/grey_district/stations.py`,** from `stations` in `content/map/train_ways.json`. A station needs a straight piece of line. The numbers are `trains.stations` and `dropoffs.lobbies` in `content/tuning.json`.

### Freight locks

First draft. The developer's idea: giants are too big for a ramp, so they change level as ships do in a canal.

- **Two locks** beside the ring road, south-west of Noodle Heights: Low Lock between the Shade and the Middles, and High Lock between the Middles and the Glassline.
- **Two shafts each,** one for ships going up and one for ships going down, marked by level frames of amber lights, with big amber arrows that move the way it goes. They carry only ships, not cabs.
- **A ship slows down, stops for 8 seconds, rises or sinks about 800 m in 75 seconds, waits 8 seconds more, and flies on.** A ring of green lights goes with it.
- **Nothing shuts you in.** You can fly into the frame, beside or under the ship, and ride along. The usual rules for hiding under a giant count there too.
- **Two ships share the loop,** one on the Steam Deck, and never two in one shaft.

The numbers are `giants.locks` in `content/tuning.json`, and the places are on the [map](../world/city-map.md#freight-ways). **Since 1 January 2027 they are built of steel:** four masts round each shaft with the wheels of the cables on top, a ring of girders every 50 m, and a gate with its name and the lock keeper's house where ships come in and go out. Masts and girders are solid. They stand outside the frames of light, so the room inside is as it was. **A deep horn sounds 3 seconds before a ship rises or sinks,** for whoever is within 500 metres, so there is time to get out of the shaft.

## Lane markers

First draft, not tested. Holograms floating in the air show where the lanes are and which way they go. The city puts them there, so everyone sees them, unlike the GPS ribbon, which is only yours.

| Marker | What it looks like | Where |
|---|---|---|
| **Edge lights** | A thin dashed line of light along each side of the lane | Every 15 m |
| **Direction arrows** | Chevrons in the middle of the lane, pulsing the way traffic flows | Every 60 m |
| **Gates** | A floating frame you fly through, with the speed limit and the lane's destination | At the start of a lane and after each junction |
| **Junction signs** | Floating boards with arrows and district names | 150 m before a junction |

- **Two-way lanes** have a dividing line. You keep right, and the arrows on your own side point away from you. Coming at you the wrong way, they turn into a red cross, a shape as well as a colour.
- **Leaving a lane** makes the edge light flicker as you cross it. That is the same moment it becomes an offence.
- **Closed lanes** show crosses instead of arrows, and roadblocks do the same.
- **They fade in** from about 900 m, so that you can see where the roads are from far off, and never hide traffic or walls. They glow in fog and rain, which is when you need them most.
- **The GPS ribbon stays different:** one solid line in the player's own colour, drawn over the lane markers.

| Layer | What the markers are like |
|---|---|
| **Halo** | Fine, pale and tasteful. Almost apologetic |
| **Glassline** | Crisp, complete and perfectly aligned |
| **Middles** | Bright, some flickering, some knocked crooked, with a few home-made signs |
| **Shade** | Four in ten are dead. Some of the others have been moved, and some of them lie |
| **Sump** | Amber, on the Underroad only. A third of them work |

- **Only official lanes have them.** An alley, chute or shortcut never does, so no markers means nobody will help you and nobody is counting.
- **A lying sign in the Shade** sends you to a dead end or a gang toll. The GPS is never fooled, and each one can be recognised by its hand-painted arrow.
- **Settings:** full, light (edges and arrows only) or off.

**Junction signs are built** since 31 December 2026, about 330 of them. First draft, not tested by playing. The numbers are `lane_markers.junction_sign` in `content/tuning.json`.

- **Each is a see-through board** just above the lane, with up to four ways from left to right. It leaves out turns that are too sharp to fly.
- **A way has the name of the first district on it,** within 1.8 km. If there is none, or another row has it already, it has the name of the next ramp or ring. A lift says "Floor 530" beside two arrowheads up or down.
- **Never in a wall:** 11 signs stand up to 45 m nearer or further, because a building stands at the usual one. `tools/grey_district/signs.py` finds them.
- **No sign** stands where there is only one way to go on, or before the end of a very short lane.
- **In the lower layers** as many are dead as other markers are, and some hang crooked.
- **A lying sign** has the right names, but the arrows are swapped and painted in thick orange strokes. It leads the wrong way, not yet to a gang toll. There are 6 now, all in the Shade.

## Police numbers

**On patrol, within 1 km of the player, when nothing is wrong**

| Halo | Glassline | Middles | Shade | Sump |
|---|---|---|---|---|
| 5 | 4 | 3 | 1 | 0 |

**The most units chasing at once**

| Level | Wrench | Snake | Drip | Stopper | Plunger | Extra |
|---|---|---|---|---|---|---|
| 1 | 1, following | | | | | |
| 2 | 2 | | | | | |
| 3 | 2 | 1 | 2 | | | |
| 4 | 2 | 2 | 3 | 2 | | |
| 5 | 2 | 2 | 4 | 2 | 1 | Varga or Tolliver |

**Time for new units to arrive, in seconds**

| Halo | Glassline | Middles | Shade | Sump |
|---|---|---|---|---|
| 5 | 7 | 10 | 18 | 35 |

First drafts were about twice as long. The developer got away with one boost before anybody came.

In the Sump, only drones come below level 5. Missions can replace any of these numbers.

## Knocking vehicles about

First draft. The developer asked for it on 29 December 2026.

- **Size counts as weight.** Two of the same size share the speed. A Wasp hardly moves a truck, and a Brick throws a Pip a long way.
- **A vehicle that you ram** flies off 40% faster than you go on, and comes to rest within about four seconds. It can hit others, which are thrown in turn.
- **Into a building at 45 km/h or more,** traffic is wrecked: it blows up, falls, and is gone after 6 seconds. The blast hurts nobody. Slower, it only crumples.
- **A police unit** that is knocked into a building at 45 km/h or more takes 2 hits, on top of the one for ramming it. So one good shove into a wall puts a Wrench out.
- **It is still an [offence](gameplay-systems.md#two-meters-heat-and-id)** to hit traffic, and [worse](gameplay-systems.md#flying-into-the-police) to hit the police.

The numbers are `damage.vehicle_share`, `traffic.hit` and `police.knock` in `content/tuning.json`.

## Police units

| Unit | Top speed | Turning rate | Size, m | Hits to disable |
|---|---|---|---|---|
| **Wrench** | 240 km/h | 80°/s | 2.4 × 2.0 × 5.2 | 3 |
| **Snake** | 320 km/h | 68°/s | 2.2 × 1.7 × 6.0 | 2 |
| **Drip** | 140 km/h | 180°/s | 0.8 × 0.5 × 0.8 | 1 |
| **Stopper** | 60 km/h | 20°/s | 12 × 6 × 20 | Cannot be disabled |
| **Plunger** | 200 km/h, dives at 110 m/s | 45°/s | 5 × 3 × 7 | 5 |

A "hit" is a crash into something solid at over 80 km/h, or a passenger's assist. Disabled units drift down and stop.

### What each one does

**Wrench**
1. *Patrol:* follows lanes, watches. It waits behind a cab, and moves aside for one that comes towards it.
2. *Follow* (level 1): stays 40 m behind for up to 20 seconds, then leaves if you behave.
3. *Chase:* aims for where you will be in 1 second. Tries to get alongside, scan and nudge. If you are more than 60 m ahead it boosts to 330 km/h for up to 4 seconds, then needs 6 to refill. New ones come from ahead or the side.
4. *Box:* if another unit is within 50 m, one goes ahead and one stays behind.
5. *Lost:* goes to where it last saw you, then searches outwards.

**Snake**
1. Joins from the side or ahead, never from directly behind.
2. Builds speed on straights and tries one hard pass every 6 to 8 seconds.
3. Overshoots corners tighter than its turn and needs 3 seconds to recover. This is its built-in weakness.
4. Will not enter spaces under 6 m wide.

**Drip**
1. Used mostly during searches. Each takes a hiding place or side route near where you were last *seen*, not near where you are.
2. Checks each for 4 seconds, then moves on.
3. On finding you, it follows and calls the others, who need their arrival time to reach you.
4. A [bug zapper](cabs-and-garage.md#accessories) switches it off for 8 seconds: it hangs there, dark and blind.

**Stopper**
1. Placed at least 400 m ahead on your likely route, and visible from 200 m.
2. Its net covers most of the opening. There is always at least one gap a Brick can fit through.
3. Touching the net cuts your speed to 20 km/h for 2 seconds.

**Plunger**
1. Hovers 80 m above. Its shadow and a rising tone warn you for 2 seconds.
2. Dives at where you were heading when the warning started. A boost or sharp turn escapes it.
3. If it hits, you are pinned for 1.5 seconds. It then needs 8 seconds before trying again.

**Varga** flies a Wrench with 260 km/h speed and always takes the exit you used last. **Tolliver** flies a Snake that recovers in 1.5 seconds, but shows off with a roll before each pass, which is your warning.

## Cameras and gates

What they cost is in [what raises ID](gameplay-systems.md#what-raises-id-0-to-100). First draft of how they show it:

- **A street camera** looks to and fro with a blue eye. While it sees a cab the eye is red and follows it. It is three times its real size, or nobody would notice it from a flying cab, and hangs on a bar from the nearest building.
- **A scanner gate** is a frame with a sheet of light across the whole road. It is green, turns amber when a cab is within 120 m and on its way through, and red for 3 seconds after it has read one. The signs above change too, so colour is not the only one.
- **You can go round a gate,** above, below or beside its frame. The frame is solid. That is leaving the lane, with the usual Heat if somebody sees it.
- **A gate always stands on its road.** Between two levels, one stands before the lane up and one after the lane down. If the two ways of a road are at different heights there, each has its own frame.

The numbers are `senses.camera.look` and `senses.gate_look` in `content/tuning.json`.

## Searchlights

First draft. All police units except the Stopper carry one. Built on 31 December 2026 for the smog of the Sump. Night, rain, steam and smog banks higher up follow with the weather.

- **When:** switched on in smog, steam or rain, and at night in the Shade and the Sump. Units on patrol use them too.
- **What it does:** in smog or steam, a unit sees 120 m along its beam instead of 60 m. The beam is 20° wide. It never sees further than the unit's normal range, and it does not reach into hiding places or through walls. In rain or darkness on their own it changes nothing about range. It is there for you to see.
- **How it moves:** it sweeps slowly from side to side on patrol and in a search, and stays on you in a chase. It swings 35° to each side and back in 7 seconds. In a search it sweeps round the place that the unit is going to look at. It turns at 90° a second at most, and no further round than the unit can look itself, so a quick turn past its side gets you out of the beam.
- **Why it is fair:** you see the beam glowing in the fog from [300 m](systems-reference.md#smog), much further away than it can see you. In the Sump that glow is often your first warning, and slipping between beams is the game.

## The Foreman

Directs the units, one decision every second:

- Shares sightings: what one unit sees, all know after 1 second.
- Knows where you went for 3 seconds after the last unit loses sight of you. After that they only have the place.
- Guesses your route by comparing your direction with nearby lines. Shortcuts you have used in this chase are more likely guesses.
- Remembers each *kind* of hiding place you use in a job. The second time, drones go there first, and hiding no longer speeds up the search timer.

## Playing fair

- Units never appear within 250 m or in view.
- Units further than 200 m away may fly up to 5% faster to catch up. None ever cheats beyond that. A Wrench's boost is no cheat: it runs out and refills like yours.
- At least one escape route is always open in every direction the police can chase you.
- No more than two units attack in the same second.
- Police obey the same collisions as you, and crash if you lead them into things. They look ahead, steer round walls and brake for corners. The Snake looks ahead the least.
- **A boost buys a gap, not an escape.** Corners and hiding places finish the job. A test flies 16 escapes through the real blocks: boosting alone may work in half of them at most, and boosting and then hiding must work in some.

## GPS routes

- Finds the quickest route on official, open lines, using speed limits and a 3 second cost for each turn.
- **Off route** means more than 25 m from the ribbon for 3 seconds. The voice says so once, and asks for a U-turn at most once, until you have been back on the ribbon for 20 seconds. A new route starts on an official line ahead of you, within 90 degrees of the way you are facing if possible.
- **Away from the lanes,** the route goes round buildings: from the cab to its first lane, and from the last lane to the place itself. It never goes through a wall. At a stop the cab is closer to the wall than the search allows, so the route first leads a few metres away from it. Until 1 January 2027 it began at the lane instead, often 30 m below. It also goes round the stalls and galleries of the alleys. Until 2 January 2027 it led through the stalls of Tangle Market, and it ended at the lane for stops far above or below it, such as Council Hall and two stops in the Sump. The debug command `check_ways` tries every stop of the city and writes the result into the log. A place within 200 m is reached without a lane, if there is a short way.
- **What you have passed is gone** from the air and the small map, even if you fly beside the route.
- **No road data:** you are on an unofficial line that is not part of the route, or more than 400 m from any official one.
- **Directions** are spoken 8 seconds before a turn, and again 3 seconds before.
- **Each has a symbol** beside its words: left, right, up, down. It stays until the turn is done, with the metres left.
- **A way that leads back** gets a large bent arrow above the cab, the shorter way round, and "Turn round". It comes after 0.7 seconds and stays until the way is ahead again. On 1 January 2027 the new route started behind the cab, so the ribbon was out of sight and the GPS seemed to have gone. The numbers are `gps.turn_round`.
- Closed roads are avoided only if the Police radio is fitted or the traffic report has been heard.
- **Going into the Sump:** routes end at the last official point above it, then switch to the compass.

## Filled in while building step 2.4

First drafts, not tested by playing. The numbers are under `traffic` and `gps` in `content/tuning.json`.

- **The GPS leads to where the job goes next,** and shows nothing without a job. D-pad up or G switches it off and on, and it keeps the destination.
- **You start in a lane,** facing along it, because the first thing the developer saw was a blank tower with the route behind it.
- **The first version felt as if it led nowhere.** The developer said so on 29 December 2026. Lanes are about 1 km long and half the stops are over 100 m from one, so the route ran straight through towers at both ends, and went blank near most stops. Its first lane was the nearest one, even behind you. All three are changed, and each new destination is named on the screen.
- **Between buildings** another way is no mistake: the GPS finds it without a word, and it does not count as a wrong turn.
- **What the GPS says** is shown at the top of the screen on a dark plate. Below, it was lost against the cab.
- **How much traffic:** in the Middles as much as the gaps allow, and less in [the other layers](#traffic), up to the numbers in the [traffic table](#traffic). Drivers differ by up to 8% in speed.
- **Which vehicles** fly in each layer is the `mix` block.
- **Keeping right:** each way uses its own half of the lane, a quarter of the width from the middle.
- **At a junction** they take the exit that gets them there soonest, of those that have a [curve](#ramps) and are not closed. In a dead end they turn back.
- **Swerving** is only for something that moves. Traffic stops behind a cab that is parked in the lane.
- **A turn** is a bend of 35 degrees or more. A climb or descent is said if the next line ends at least 3 floors higher or lower.
- **Setting off backwards** counts as 20 extra seconds, so the GPS turns you round only if every other way is much longer.
- **Five wrong turns in a row** silence the voice. It speaks again after 20 seconds on the route.
- **Arriving** is said within 300 m, and arrived within 15 m.
- **Lane assist with the mouse** first held only a cab that was already in its lane, and any move of the mouse let go. The developer hardly noticed it, so it now works as in [lane assist](flight-feel.md#lane-assist). Not tested yet.
- **Lane markers** are amber in the Middles, blue in the Glassline, pale in the Halo and green in the Shade, where 4 in 10 are dead. The first version was hard to see away from the big junctions, so on 30 December 2026 they became bigger, brighter and closer together.

Gates have been in the game since 31 December 2026: 522 frames, 60 metres after each junction, with the disc of the limit and the next district or place, or the floor on a level without districts. Their lamps have the colour of the layer, and die in the Shade and the Sump like the lane lights. They are only light, so nobody can crash into one. The numbers are `lane_markers.gate`. First draft, not tested by playing.

Not built yet: sounds of the lanes, crosses on closed lanes (no official lane is closed so far, so they come with the first mission that closes one), the GPS voices (their words are shown instead), and the settings for all of these.

## Filled in while building step 2.5

First drafts, not tested by playing. The numbers are under `heat.noticed`, `id.check`, `escape` and `police` in `content/tuning.json`.

- **Speeding** starts at 1.25 times the limit, and only while you fly along a lane. Crossing one fast is nothing.
- **Leaving a lane** counts once, after 2 seconds more than 10 m outside it. Coming back resets it.
- **Against traffic** counts after 1.5 seconds on the wrong side, so you can overtake.
- **Pull over:** you have 5 seconds to slow below 15 km/h.
- **Hitting police** counts only if the front of your cab hit them. A nudge from behind is their fault.
- **Closing in:** police brake as they come near, so a nudge is about 6 m/s and a Snake's pass 14 m/s faster than you.
- **Giving up:** below 40 km/h, or while you brake hard from up to 250 km/h, nobody nudges or passes. They brake behind you and let you stop, so you can be taken if you want to be. Before 1 January 2027 a nudge pushed the cab on each time. The numbers are `police.stops` in `content/tuning.json`.
- **Hiding places** work within 15 m, below 5 km/h. A steam vent needs 10 m. Under a giant works at any speed, up to 20 m below it. Going dark on any ledge works, listed or not.
- **Hiding places have their shape** since 31 December 2026: 35 shelters and decks on pillars, five vents with rising steam, eight parking towers, six cab ranks and four crowds. `tools/grey_district/hides.py` finds room for each, and the numbers are `hides`.
- **A parking tower hides you anywhere inside it,** below 5 km/h, lights on or off. Fly in at the bottom, climb in the court and back into a free bay of its eight levels. About half of the bays are taken.
- **A cab rank has ten bays,** most with a cab like yours. Bay 06 is always free, and it is in the middle of the hiding place. Ranks hang about 12 metres below their road, as lanes go past at the height of the road.
- **A crowd stands on a square with a parapet,** about 170 people. They make room for a cab that comes slowly. When one comes [too fast](systems-reference.md#hiding-in-a-crowd) they run to the edge, and come back after 20 seconds. The numbers are `crowds`. Nobody in a crowd can be hit.
- **Five hidden garages belong to the factions** (`hiding: garage` in `places.json`). Each looks like something ordinary: a concert hall, a painting, a plumber, a tea house and a wreck yard. From [60 reputation](systems-reference.md#reputation) they are on your city map. Come slower than 30 km/h, unseen, and the door slides open. Inside it takes 100 marks and shuts behind you. Once it is shut you are hidden below 5 km/h, and nothing follows you in. Fly towards the door from inside and it opens. One payment lasts until you are 16 metres away. The numbers are `dens`, the rooms come from `tools/rooms/dens.py`. First draft.
- **A smog bank is a patch of thicker smog,** about 24 metres across, at each place on the map that has one. Most are in the Sump. It lies still.
- **Nothing of these stands in front of a garage, a drop-off deck, a pier, a platform or a respray booth.** `fittings` in `landmarks.py` keeps the air there free, also for the rooms of the alleys.
- **Behind the curtain is a small brick vault** in the wall of the alley Behind the Falls, at the height of its mark and 5 m from it. Half of the green lights over its arch have failed. From inside you look out through the water. It stands by itself, from `tools/grey_district/curtain.py`.
- **Found places** show on your mini-map once you have been within 40 m of them.
- **A unit that is stuck** for 4 seconds is taken away, once nobody can see it.
- **On the mini-map** a Wrench is a square, a Snake a triangle and a Drip a small diamond. Red ones are after you, blue ones are not.
- **When you are caught** the job fails after 4 seconds, you pay the [fine](systems-reference.md#money), and you start again at the start.

Not built yet: Stopper and Plunger (milestone 3), Varga and Tolliver, headlights and their offence, night and rain, private gardens, voices. The Wrench, Snake and Drip have their models since 28 December 2026. A unit shows its dented model from the first hard hit.

## Lines each GPS voice needs

Turn left, turn right, continue, climb to floor, descend to floor, slow down, arriving, arrived, new route, make a U-turn, no road data, no coverage, coverage restored, and off route (6 versions). Distances and floor numbers are recorded as separate pieces: 50, 100, 200, 300, 500 metres, 1 kilometre, and floors in tens.
