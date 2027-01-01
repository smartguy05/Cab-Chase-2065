# City map

Where everything is. First draft: positions are real and checked by a script, but nobody has flown them yet.

![Plans of the five layers and a side view](city-map.svg)

**The data files are the real map.** This page explains them. If they disagree, the files win.

| File | Holds |
|---|---|
| `content/map/districts.json` | Layers, and the size and place of 13 districts |
| `content/map/routes.json` | 269 points joined by 459 lines: lanes, streets, alleys, ramps, shafts, lifts, chutes, trams |
| `content/map/roads.py` | Works out the [road heights](#road-heights-at-junctions) |
| `content/map/freight_ways.json` | Four loops for [giants](#freight-ways), one with locks |
| `content/map/places.json` | 384 places: stops, garages, scanner gates, landmarks, hiding places, dead zones, cameras, respray booths, passenger stops, private gardens and hidden things |
| `content/map/mission_trips.json` | Provisional stops for all 18 missions, used for checking |

After any change, run `python3 content/map/check_map.py`. It checks the map and redraws the picture above and the district plans.

## The idea behind it

- **The Drop is the centre of everything.** It is at 0, 0, and is 160 metres wide. Districts gather round it.
- **Every layer has a ring road** 1.9 km from the centre, with lanes running inwards to the districts. Lose your bearings and you soon meet the ring.
- **The Glassline, Middles and Shade also have a Drop Circle,** a small loop round the edge of the shaft. Traffic goes round. You can go in.
- **Official ways between layers are few and far out.** That is why shortcuts are worth learning.
- **The outer half-kilometre is only skyline and quiet towers,** for free flight.

Positions are metres east and north of the Drop. Heights are floors.

## Districts

| District | Layer | Centre | Size | Floors |
|---|---|---|---|---|
| **Crown Terrace** | Halo | 300, 400 | 1,000 × 900 m | 870–1000 |
| **The Aviary** | Halo | −900, −300 | 800 × 800 m | 860–950 |
| **Ledger Row** | Glassline | 700, 500 | 1,000 × 700 m | 640–800 |
| **Billboard Gorge** | Glassline | −700, 600 | 1,200 × 500 m | 620–820 |
| **Ascendant Plaza** | Glassline | 200, −800 | 900 × 900 m | 660–850 |
| **Noodle Heights** | Middles | −600, −500 | 1,000 × 900 m | 410–530 |
| **Tangle Market** | Middles | 550, −450 | 900 × 700 m | 420–520 |
| **Tramway Cross** | Middles | 300, 650 | 1,000 × 900 m | 430–570 |
| **Pipeworks** | Shade | 800, −550 | 1,000 × 900 m | 180–340 |
| **Lantern Row** | Shade | −350, −750 | 900 × 700 m | 200–320 |
| **The Slant** | Shade | −750, 450 | 800 × 800 m | 140–345 |
| **Old Street** | Sump | 400, 350 | 1,200 × 1,000 m | 0–45 |
| **The Outfall** | Sump | −1,200, −250 | 900 × 900 m | 0–115 |

**Stacked on purpose:** Crown Terrace is above Ledger Row, which is above Tramway Cross, which is above Old Street. Money sits directly on top of the disaster, and the disaster on top of the people it was hidden from. In the south, Ascendant Plaza sits over the busy crossing between Noodle Heights and Tangle Market.

## Official ways between layers

| Name | Connects | Where | Height |
|---|---|---|---|
| **Gate Nine** | Glassline to Halo | East | 700 m. The only official way in |
| **Commerce Ramp** | Middles to Glassline | East | 840 m |
| **Sunset Ramp** | Middles to Glassline | West | 840 m |
| **Cooper's Ramp** | Shade to Middles | North-east | 770 m |
| **Low Ramp** | Shade to Middles | South-west | 770 m |

**Each has a lane straight up and another straight down.** The developer asked for them on 30 December 2026 in place of the spirals: flying cars can go straight up, so they do. The old names stay, because people in the story use them.

- **A lane leads 150 m level out from the junction,** goes straight up or down, and leads level back to the junction right above or below. The up and down lanes stand on different sides, at least 100 m apart.
- **They are the fastest way up or down,** at 220 km/h, and `speed_kmh` in `column` says so.
- **They carry you by themselves,** if [lane assist](../gameplay/flight-feel.md#lane-assist) is on.
- **Each stands in a frame** since 1 January 2027: four posts 26 m apart with a ring every 40 m, violet on the way up and red on the way down. A board over the way in says which floor it goes to. Posts and rings are solid. The lowest and the highest 25 m are open on all sides, to fly in and out.
- **Keep an open square of 48 m round each one** free of buildings, all the way up.
- `column` in `routes.json` says which side each is on, how far out, how wide its two corners are and how fast it carries. `length_m` includes the level parts. The checker keeps them at least 25 m from everything else.

Nothing official goes into the Sump.

## More levels of road

The developer asked for them on 30 December 2026: more levels of traffic, mostly in the middle, and one low down where the lights are failing. First draft, and the names are suggestions.

| Level | Floor | What it is |
|---|---|---|
| **Upper Middles** | 530 | The streets of the Middles again, above the main ones |
| **The main level** | 460 | As before, and the only one with a Drop Circle |
| **Lower Middles** | 395 | The same streets, below |
| **The Underroad** | 80 | An old road in the Sump, under the streets of the Shade |

- **Eight junctions of the ring join the levels of the Middles,** with a lane straight up and one straight down each: Upper Middles at the four corners, Lower Middles at north, east, south and west.
- **Both new levels of the Middles are official.** The GPS uses them, and the law counts there as on any road.
- **The Underroad is not** (`old_road` in `routes.json`). It has traffic and lights, and lane assist holds it, but the GPS does not know it, no police rule for lanes counts, and no road leads out of the Sump. Two of three of its lights are dead.
- **They are made by `content/map/levels.py`** from the streets that they copy. After moving one of those, run it, then `roads.py`, then the checker.

## Road heights at junctions

**This is a rule for building the real city, not only for the grey one.** The developer decided it on 29 December 2026: there are no traffic lights, so two roads never cross on the level.

- **Every direction has its own height at a junction.** The two directions of one road differ too, or a left turn would cut through whoever comes the other way.
- **Heights are steps of 6 m,** at most 18 m above or below the floor on the map. Vehicles that pass over each other have at least 5.5 m between their middles.
- **A road keeps that height for 90 m from the junction,** and is back at the map's floor 200 m away. A road shorter than 400 m keeps one height for each direction all the way.
- **Straight on stays about level.** The curves between the roads climb or sink.
- **Some turns are closed to traffic,** where no height was free: 60 in the whole city, never straight on. They have no lights. A player may still take them, and the GPS uses one only when it saves time.

**Leave this much room in every district:**

| Where | Keep clear |
|---|---|
| Within 90 m of a junction | 24 m above and 24 m below the floor on the map, over the whole width of each road |
| From 90 to 200 m away | The same, narrowing to the usual 8 m high lane |
| Inside each corner | A curve with a radius of 60 to 80 m. With less room it gets tighter and steeper |
| Signs, bridges, cables, washing lines, balconies | Never in that space. Hang them above or below it |

A place that already stands near a junction, such as the Last Call roof sign, was kept clear when the heights were chosen.

**Where it is:** `rise_m` in `content/map/routes.json` gives the metres up or down for each direction (`with` the line and `against` it) at its first and its last point. `closed_turns` lists the turns. Never change them by hand. After moving a road, a junction or a place near one, run `python3 content/map/roads.py`, then the checker, which fails if anything meets. Then [build the grey district again](../../tools/grey_district/README.md#for-the-unreal-step).

## Shortcuts between layers

| Shortcut | How many | Notes |
|---|---|---|
| **The Drop** | 1 | Glassline to Sump. Enter from the north or south of any Drop Circle. Its name hangs over the lanes of the Glassline, and below that a ring with its number every 50 floors, in the light of its layer. At the bottom is a target |
| **Freight lifts** | 4 | Glassline, Middles and Shade. Each stands between two rails, with its name and floor over the doors. See [how they work](../gameplay/systems-reference.md#rules-added-for-act-2) |
| **Rubbish chutes** | 8 | Middles to Shade, one way. All have the same slope and length, as they share their pieces. Chute 7 is the one in mission 3, and comes out in Pipeworks |
| **Linen chute** | 1 | The Aviary to Billboard Gorge, one way, with no compactors. A padded tube with a square funnel below the park of the Aviary, in the game since 1 January 2027. See [mission 12](../story/missions/act-3.md#12-the-honourable-gentleman) |
| **The Overflow** | 1 | Shade to the Outfall, one way. The Overflow Culvert leads up to its top from the lanes at floor 240 |
| **Service spine** | 1 | Sump to Halo. Sealed until mission 18 |

Six tram lines meet at Tramway Cross: 2, 3, 4, 6, 7 and 8. A broken stub of Line 9 still points towards the memorial.

## Freight ways

First draft. Closed loops for [giants](../gameplay/traffic-police-and-gps.md#giants): one in the Glassline, two in the Middles, one in the Shade, and one that joins the layers. They are the wide blue lines on the map. The GPS never uses them, so journey times and pay are the same as before.

| Freight way | Layer | Floor | Length | Once round | One passes every | On the Steam Deck |
|---|---|---|---|---|---|---|
| **High Freight** | Glassline | 712 | 13.6 km | 20:27 | 1:01 | 2:33 |
| **Market Freight** | Middles | 485 | 12.6 km | 18:53 | 0:40 | 1:53 |
| **Return Freight** | Middles | 498 | 12.6 km | 18:53 | 0:40 | 1:53 |
| **Low Freight** | Shade | 252 | 11.3 km | 16:58 | 0:46 | 2:07 |
| **Lock Freight** | Shade to Glassline | 252 to 712 | 5.2 km | 10:12 | 5:06 | 10:12 |

- **Most of each loop is the ring road.** Then it turns inwards along main canyons. High Freight passes Ledger Row and Ascendant Plaza, Market Freight and Return Freight pass Tangle Market, and Low Freight passes Pipeworks.
- **One way only,** so two giants never meet. From above, High Freight and Low Freight go clockwise, and Market Freight goes the other way. Return Freight flies the same bends as Market Freight, higher up and in the opposite direction.
- **They stay clear** of the Drop by 300 m, ramps by 150 m, chutes by 100 m and freight lifts by 40 m. Lanes, alleys, trams and places are checked too.
- **How many there are** is set so that no spot in the city can have more than 16 within 800 m, or 7 on the Steam Deck. Near the locks it is 18, or 8 on the Steam Deck. That includes spots between two layers.
- **Lock Freight** is the loop with the [freight locks](../gameplay/traffic-police-and-gps.md#freight-locks), beside the ring road in the south-west. Its ships keep to it, and do not change over to the others.
- **When building a canyon,** keep a clear space 60 m wide along the loop, with nothing hanging across it.

## Train lines

First draft. Four closed loops for [trains](../gameplay/traffic-police-and-gps.md#trains), with two tracks each. They are the dashed violet lines on the map, and are in `content/map/train_ways.json`. The names are suggestions.

| Line | Kind | Layer | Floor | Length | Once round | One passes every | On the Steam Deck |
|---|---|---|---|---|---|---|---|
| **Garland Line** | Metro | Glassline | 726 | 8.5 km | 6:05 | 0:36 | 1:00 |
| **Long Haul** | Goods | Middles | 510 | 12.6 km | 10:47 | 1:04 | 2:41 |
| **Kettle Line** | Metro | Middles | 475 | 8.8 km | 7:14 | 0:36 | 1:12 |
| **Low Haul** | Goods | Shade | 266 | 6.2 km | 5:18 | 0:39 | 1:19 |

- **Kettle Line passes 65 m from the garage, high above its door.** Long Haul flies above the two freight ways of the Middles.
- **Metro trains stop** at nine [stations](../gameplay/traffic-police-and-gps.md#stations), and the times above count that.
- **They stay clear** of lanes, alleys, shafts, lifts, places and freight ways. The checker fails if anything meets.
- **The [grey city](../../tools/grey_district/README.md#the-whole-city)** keeps both tracks free of buildings. After changing a line, build it again.

## Does every mission work?

Each journey was traced using lane speeds on official routes, and rough flying speeds on shortcuts. Only layers already open at that point in the story are used.

| Mission | Journey | Official route | Quickest with shortcuts |
|---|---|---|---|
| 1. First Fare | Last Call Cabs, and the garage → Tramway west platform → Tangle Market, upper stalls → Benny's flat | 5.2 km, 3:33 | 4.8 km, 2:42 |
| 2. Smooth Ride | Last Call Cabs, and the garage → Party terrace → Marguerite's flat | 7.1 km, 4:00 | 7.1 km, 4:00 |
| 3. The Withdrawal | Middles Mutual Bank → Tangle Market, north gate → The Paper Tiger club | 5.7 km, 3:47 | 4.4 km, 2:32 |
| 4. Heavy Load | The Paper Tiger club → Brass Choir rehearsal hall → Shade shelter | 3.2 km, 2:30 | 3.2 km, 1:33 |
| 5. Carry-On | Tangle Market, upper stalls → Ledger Row vault → Corner cafe | 7.6 km, 4:05 | 6.4 km, 3:36 |
| 6. Sermon on the Move | Chapel of Calm → Ledger Row service door → Billboard ledge | 4.0 km, 2:18 | 3.7 km, 1:57 |
| 7. Do Not Shake | Dr. Sorrel's clinic → Shade shelter → Lowtide clinic | None. Includes the Sump | 4.2 km, 2:20 |
| 8. Errands | Marguerite's flat → Florist → Bingo hall → Brass Choir rehearsal hall → Line 9 memorial → Marguerite's flat | 15.9 km, 10:35 | 10.8 km, 6:51 |
| 9. Showboat | Ledger Row service door → Lowtide dock and backup garage | None. Includes the Sump | 4.2 km, 1:50 |
| 10. Blind Spot | Billboard ledge → Ascendant server roof → Ledger Row service door | 4.8 km, 2:50 | 4.6 km, 2:35 |
| 11. Somebody Else | Corner cafe → Ascendant lobby → Florist → Noodle plaza | 9.4 km, 5:13 | 8.7 km, 4:45 |
| 12. The Honourable Gentleman | Ledger Row service door → Pell residence → Aviary dome → Chapel of Calm | 9.3 km, 6:01 | 5.5 km, 3:25 |
| 13. Blackout | Refuge in the Slant → Shade shelter → The Paper Tiger club → Shade shelter → Brass Choir rehearsal hall → Shade shelter | 8.4 km, 6:47 | 8.6 km, 4:09 |
| 14. Nana's Fare | Last Call Cabs, and the garage → Line 9 memorial → Lowtide dock and backup garage | None. Includes the Sump | 5.0 km, 2:36 |
| 15. The Witness | Lowtide dock and backup garage → Hask's hideout → Refuge in the Slant | None. Includes the Sump | 5.6 km, 4:27 |
| 16. Inspector's Call | Police pound → Refuge in the Slant → Line 9 memorial | 6.5 km, 4:38 | 5.0 km, 3:37 |
| 17. Favours | Chapel of Calm → The Blank → Posy's door → Ledger Row vault → Ledger Row service door → Ascendant lobby → Visitor cab rank → Pell residence | 9.1 km, 5:20 | 8.7 km, 5:06 |
| 18. All the Way Up | Lowtide dock and backup garage → Service spine, bottom → Service spine → Line 9 memorial → Signal gantry → Service spine → Council hall | None. Includes the Sump | 6.4 km, 4:43 |

These are flying times only, with no chase, hiding or talking. Expect real missions to take two to three times as long.

**What this shows**

- **Shortcuts matter most when changing layers.** In mission 3 the chute saves a third of the official time.
- **Every Act 1 mission but the second has a quicker unofficial way.** In mission 2 the official road became as quick as any other when the lifts went straight up and down. Mission 4 saves about a minute by using streets the GPS will not mention.
- **Mission 9 is short,** so the race adds [two laps of each Drop Circle](../story/missions/act-2.md#9-showboat) on the way down.
- **Mission 8 depends on the order of its stops.** Shortcuts take between 5:38 and 8:03.
- **Mission 7 is longer than shown,** because the story sends you down the Overflow and not the Drop.
- **Mission 12 gains much from the linen chute.** With it, the six minutes of the official route become three and a half. On the way in, the [Tradesmen's Entrance](districts/halo.md#crown-terrace) saves a scanner gate more than it saves time.

## Not placed yet

Two-player play areas come with milestone 2. All five layers now have [district sheets](districts/README.md), and all 109 hidden things are placed.
