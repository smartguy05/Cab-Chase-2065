# Grey district

Builds a plain grey 3D version of one district from the map data, so you can fly it before any real building is made. Use it to see whether alleys, turns and heights work.

It needs only Python 3. It does not use Unreal or Blender.

## How to run it

```
python3 tools/grey_district/build.py noodle_heights
```

Then open `tools/grey_district/out/noodle_heights/fly.html` in a browser. Any of the 13 district ids works. The ids are in `content/map/districts.json`.

| Do this | Keys | Gamepad |
|---|---|---|
| Speed up, brake | W, S | Right and left trigger |
| Turn | A, D | Left stick |
| Climb, dive | Space, Left Ctrl | Left stick up, down |
| Fly on your side, for slots | T | |
| Change between Hackney and Wasp size | C | |
| Start again, view from above, route lines | R, M, L | |

The list in the corner jumps to the start of any named route.

## Check it

```
python3 tools/grey_district/check.py
python3 -m unittest discover -s tools/grey_district/tests
```

The check prints two kinds of line:

- **BLOCK** means this tool built something wrong, such as a wall in a route.
- **MAP** is something to look at in the map data, such as a bend that is too tight at 80 km/h. Many are meant to be there: a scanner gate stands in its lane, and a chimney is too steep to fly up at speed. Nothing is changed for you.

## What it does not show

- **The towers are made up.** Routes, places, widths and heights come from the map. Everything between them is only filling.
- **Alley walls are whole upright buildings.** Where a wide road passes and none can stand, the alley is open. Low pieces that followed a slope looked like stairs, so there are none.
- **The handling is simple.** Speeds come from `content/`, but the feel is not the game's. Judge the space, not the flying.
- **Nothing moves:** no traffic, police, trams or closing gaps.

## Real models

A landmark with a finished model stands in the grey district as itself. In `content/map/places.json`, `model` is its name, `size_m` its size, and `middle_m` where its middle is from its own origin. The tool finds the nearest free spot to its place on the map, turns it towards the district's hub and puts a grey roof under it. `models` in `blocks.json` says where it ended up.

A place that cabs fly into, such as the garage, has `models` with one or more names. `low_m` and `high_m` are its corners and `door_m` the middle of its open side, all from its own origin. The tool puts it on a tower behind its place, with the door towards the place and the hub. What cabs bump into is `solids.json` beside the model, in `tools/middles/ID/`, because a plain copy of the model could close the door.

To add one, bring the model in with `game/tools/import_vehicles.sh NAME`, and list it with the others in `import_vehicles.py`. Cabs fly between its parts. The GPS and the lanes see a plain box.

## The whole city

```
python3 tools/grey_district/city.py
```

This writes `game/Grey/city.json`: every block of the city except those of Noodle Heights, which keeps its own file. Run it again after the map changes.

It also writes `game/Grey/garages.json`: the mouths of the [parking garages](../../docs/gameplay/traffic-police-and-gps.md#parking-garages), as x, y, z and the direction out of the wall, with a 1 behind those that are open. It cuts the rooms of those into the buildings, and so it writes the file of Noodle Heights again too. `garages.py` finds the places for them.

- **All 13 districts,** as this tool builds them one at a time.
- **Nothing floats.** Every tower goes down to the old ground at floor 0, in the Halo too. A tower from a higher district may run through a lower one. The tool stops if anything stands on nothing.
- **A road leads through an opening in a tower.** It is 7 m higher and lower than the road needs. At least 15% of the tower must be left beside it. If less is left, the tower ends below the road.
- **Alley walls and other loose pieces** get a building behind or under them, or else a beam to the nearest building. A chip of wall that nothing can reach is left out.
- **Ordinary towers** between the districts, every 75 m, of any height from the Shade to the Halo.
- **Nothing stands in** a route, a junction, a column between two levels, a freight way or its locks, the Drop, or the straight way from a stop to its nearest lane. The ways that the GPS finds to the stops of Noodle Heights stay free too.
- **The game dresses these blocks** with walls, windows and parts, as in [how each layer looks](../../docs/world/city.md#how-each-layer-looks). This file knows nothing of that.
- **No block is longer than 800 m.** Unreal looks at anything over a kilometre each time that something is tested, and then the GPS takes ten times as long.

### Parks

`trams.py` lays the tram tracks and hangs up the Star, and writes `game/Grey/trams.json`. Run it after `city.py`, if the city has changed.

`landmarks.py` puts the landmarks that have a real model on decks and ropes near their places on the map, takes away the grey cubes that stood for them, and writes `game/Grey/landmarks.json`. Run it last, after `city.py` and `trams.py`, because `city.py` puts the cubes back. It takes 4 minutes. It also moves the hidden things that belong on one of them, such as the dog on the pan of the Big Scale. To add a landmark, import its model with `game/tools/import_vehicles.sh` and give it a line in `LANDMARKS`.

`platforms.py` hangs the platforms at the six ends of the tram lines, and the west platform where a track passes nearest to its stop, and writes `game/Grey/platforms.json`. Run it after `trams.py`. It takes a few seconds. `trams.py line_9` lays only what is left of Line 9.

`landmarks.py` also lays the eight rubbish chutes, which are in `map.chutes` of `content/tuning.json`, and the Big Pipe exactly along their ways on the map. It takes away what stands in the mouths and over the openings. Seven share one mouth without a number, from `tools/pipeworks/mouth.py`, and the game writes the number on it. The pieces of the chute lean, so their rows (`pipes`) say where their own x and z point to. A cab meets four smooth `walls` in there, because the joints between the pieces would catch it. The tool stops if the map moves a chute, as the mouth is made for this slope.

The Dead Letter Drain is one piece along its whole way: `tools/pipeworks/bends.py SUM_OF_A06` rounds its corners on the map, then `tools/pipeworks/drain.py` makes `drain`, which is solid, and `drain_mail`, which is not. `tubes.mouths` and `tubes.pipes` in `content/tuning.json` say how many metres it begins after the start of its way and ends before the end, so that there is room to turn. `tools/pipeworks/overflow.py` makes the Overflow Culvert, which is straight, in the same way, and the `weir` that the water of the Overflow comes from. The linen chute is made the same way by `tools/pipeworks/linen.py`, but its four walls come from `linen()` in `landmarks.py`, a little outside of what you see.

`drop.py` hangs the rings of [`tools/rooms/drop.py`](../rooms/drop.py) in the Drop and lays the landing under them. Run it before `streets.py`.

`lifts.py` puts up the rails and stops of the freight lifts, from [`tools/rooms/lifts.py`](../rooms/lifts.py), and writes `game/Grey/lifts.json`. Run it before `streets.py`. It stops if anything is in the way.

`curtain.py` puts the vault of [`tools/rooms/curtain.py`](../rooms/curtain.py) into the gap in the wall of the alley Behind the Falls, and writes `game/Grey/curtain.json`. Run it after `hides.py` and before `streets.py`.

`shafts.py` puts the frames of [`tools/rooms/shafts.py`](../rooms/shafts.py) round the lanes straight up and down, in the same way, and writes `game/Grey/shafts.json`.

**Laying the city out again moves things.** One changed point in `content/map/routes.json` and a run of `city.py` shifted towers, rooms and hidden things far away from it, and `scenes.py` and its like then moved stops on the map. If the new way is free as the city stands, leave `city.py` out.

`alleys.py` furnishes the alleys with the [shortcut models](../middles/alleys/README.md): doors, frames at the slots, lamps at the forks, the Three Smiles, the walls of the chimneys, washing and awnings. It writes `game/Grey/alleys.json` and puts a wall over and under each door. Run it after `landmarks.py`, every time. It takes a second, and a second run gives the same.

`rooms.py` comes after it. It finds the places of the [rooms](../rooms/README.md) that alleys go through, gives each a house, takes away the thin walls that stood there and writes `game/Grey/rooms.json`. A second run gives the same here too. `harbor.py` still comes last.

[`falls.py`](falls.py) is part of it: it takes the houses away on one side of the alley Behind the Falls, where the water comes down.

`hides.py` comes after that. It puts the [shelters, vents and parking towers](../middles/alleys/README.md#pipeworks-and-hiding-places) at the hiding places, each on a pillar down to a roof or to the ground, and writes `game/Grey/hides.json`. Run all three again after any one of them, in this order, and `harbor.py` last.

`lanes.py` keeps buildings out of the traffic. It walks along every lane as the traffic flies it, with the second lane beside it and the slope before each junction, and cuts back whatever stands there, if nothing floats afterwards. Run it after `hides.py`, and `lanes.py --check` after any change to the city, the map or the lanes: it takes six seconds and must find nothing. A hiding place in a lane is not cut but moved: `hides.py` does that, and leaves all others where they are. The developer flew into one on 1 January 2027.

`signs.py` finds another place for each sign before a junction that would stand in a building, and writes `game/Grey/signs.json`. It changes nothing else and takes three seconds. Run it after `lanes.py`. `signs.py --check` says whether the file is up to date.

`streets.py` dresses the 17 side streets with [fronts](../middles/alleys/README.md#chimneys-zigzags-closing-gaps-and-side-streets) of 20 × 20 m wherever 20 m of wall are flat, nothing else hangs there and 9.2 m stay free to the middle of the street. Every third one carries the name of its street from the map. It hangs smaller pieces from `tools/rooms/zigzags.py` in the zigzags and the Sideways Lift in the same way. It writes `game/Grey/streets.json`. Run it after `hides.py`. `streets.py --models` first makes the 23 fronts in Blender, in about a minute.

`harbor.py` stands the tower of [the airship terminal](../harbor/README.md) near the edge of the city, takes the ordinary towers there away and writes `game/Grey/harbor.json`. Run it after `landmarks.py`, every time. It takes a second.

`scenes.py` puts three finished models and the fronts of `tools/rooms/stops.py` where the piers of the named stops were, and moves the stops on the map with them, at most 24 m. A stop that has its place keeps it. Three stops have their floor already, such as the deck of the memorial: see `FIXED`. Run it after `hides.py`, then `glows.py` and `streets.py`. It changes rows of `ledges.json`, so run it again after `dropoffs.py`.

`market.py` hangs Tangle Market at its two stops: tiers of the stalls in `tools/middles/market`, with a landing from `tools/rooms/market.py`. Run it after `scenes.py`. Without `market.json` it looks for new places.

`sights.py` places the landmarks of the Halo, the Glassline and the Slant, from `tools/rooms/sights.py`: on a roof, on a pedestal, on a wall or from house to house, each as near to its place on the map as it fits. It takes the grey cubes that stood for them away. Run it after `locks.py`, then `streets.py` and `harbor.py`.

`locks.py` builds the steel round the shafts of the freight locks, from the pieces of `tools/rooms/locks.py`. Run `streets.py` after it.

`glows.py` finds walls for the lit landmarks of the Sump, with their fronts from `tools/rooms/sump.py`, and writes `game/Grey/glows.json`. Run it after `hides.py`, and then `streets.py`, which takes the fronts into its own list.

`parks.py` hangs parks between the towers. From a point beside a lane it lets a deck grow until towers hold it on enough sides, and leaves it out if anything flies there. Murals, lanes, lifts and freight ways stay clear. How many, how large and how far apart they are is `greenery.parks` in `content/tuning.json`. The Halo asks for 50 and finds 25, because few towers reach that high.

## For the Unreal step

The game flies in Noodle Heights from its own file in `game/Grey/`. `city.py` writes it, with the open parking garages cut into it. Do not copy `blocks.json` there, because it has no garages.

The same run writes `ledges.json`, with [`dropoffs.py`](dropoffs.py): the drop-off places on the walls as x, y, z and the way out, and the piers at the stops, with their length, whose they are, and a 1 for one that floats. [`stations.py`](stations.py) adds the platforms of the metro lines. It stops with a message if one stands in a building or the GPS cannot reach it. [`booths.py`](booths.py) finds a wall for each respray booth, with free air before it. [`finds.py`](finds.py) writes `finds.json`: a wall or roof for each small hidden thing.

`blocks.json` lists every block: centre, half sizes and turn (`yaw`), in metres, with x east, y north and z up. Unreal uses centimetres, and north is minus Y. So multiply by 100, then change the sign of y and of the turn. The `.glb` file holds the same blocks for other programs.
