# District sheets

All thirteen districts, one page for each layer.

First draft. Everything here has a real position in `content/map/`, and [the map checker](../city-map.md) confirms it fits together. Nobody has flown it.

![Plans of the thirteen districts](../district-plans.svg)

Numbers on the plan match the route numbers in each table.

**To fly a district in plain grey,** run `python3 tools/grey_district/build.py noodle_heights` and open the page it makes in a browser. Its own guide, `tools/grey_district/README.md`, says what it can and cannot show.

## The sheets

| Layer | Districts |
|---|---|
| [The Middles](middles.md) | Noodle Heights, Tangle Market, Tramway Cross |
| [The Glassline](glassline.md) | Ledger Row, Billboard Gorge, Ascendant Plaza |
| [The Shade](shade.md) | Pipeworks, Lantern Row, The Slant |
| [The Sump](sump.md) | Old Street, The Outfall |
| [The Halo](halo.md) | Crown Terrace, The Aviary |

## Mood pictures

One for each district, in `art/mood/`, named `mood_<district>_v01.png`. Made with Codex image generation. All approved.

- **They show how a place feels:** its light, colours, materials and weather.
- **They do not show where things are.** The map data does that. Where a picture and a sheet disagree, the sheet wins.
- **They are for whoever builds the district,** and are not used in the game.
- **In the two Sump pictures you can see much further than 75 metres,** so that the place can be shown at all. In the game the smog closes in.

## Rules every district follows

The checker enforces these:

- at least three landmarks, four routes, a respray booth and three passenger stops
- at least five hiding places of two or more kinds, because the Foreman remembers which kind you used
- a hiding place within 350 metres of one end of every alley
- at least 40 metres between bends, so you can see the next one coming
- no route number hidden on its plan
- nothing further than 300 metres from a route, unless it is high above the lanes
- in the Sump, every named route in reach of a landmark's [glow or sound](sump.md#finding-your-way-in-the-smog), and no cameras
- in the Halo, every route over a [private garden](halo.md#private-gardens) marked, no lane or stop inside one, no other route near one unless it runs underneath, and no cameras
- all 100 hidden things placed, with the right number in every set

And these are for whoever builds them:

- **One landmark can be seen from every lane.** Players should find their way without the map. The smog makes that impossible in the Sump, which has [its own rule](sump.md#finding-your-way-in-the-smog).
- **Dead ends are always marked,** and the sign is the same every time in that district.
- **Streets are fast and exposed. Alleys are slow and safe.** That is the choice in every chase.
- **The Brick and the Niner cannot use slots,** so every slot has another way out nearby.

## Hidden things

| Set | Middles | Glassline | Shade | Sump | Halo |
|---|---|---|---|---|---|
| Nodding Dogs | 5 | 5 | 5 | 5 | 5 |
| Line 9 Records | 6 | 8 | 3 | 1 | 2 |
| Missing Cats | 5 | 3 | 4 | 1 | 2 |
| Old Street Signs | 0 | 0 | 4 | 8 | 0 |
| Pirate Boosters | 2 | 2 | 2 | 2 | 2 |
| Daredevil Gaps | 5 | 4 | 5 | 2 | 2 |

- Three records are between districts in the Shade: two at the police pound, and one in the tram safety net below the break.
- **Records belong to a group, not to a place.** The game gives the next record in that group wherever you find one, so the order always makes sense.
- No hidden thing needs a particular cab.
- **Dell never leaves the cab,** so everything has to be collected by hovering beside it. Nothing may be deep inside a room.

## What still needs work

- **Things bunch up near the middle of each district.** The outer parts are emptier. That is good for speed, but may feel bare, so look at it once it can be flown.
- **Some older hidden things sound as if they are indoors:** the ticket office drawer, behind the Golden Door, the security desk, Varga's old desk, the Test control room, the Scheduling office, the Accounts chair and the Safety office. Each moves to a window, a ledge or a yard when its district is built, and not before. The agreed spots are in the [plan](../../overview/four-later-items.md#hidden-things-that-sound-indoors).
- **Everyday city between districts** has streets passing through, but no landmarks yet.

## Room for the roads

When a district is built for real, keep the space [round each junction](../city-map.md#road-heights-at-junctions) clear: 24 m above and below the roads within 90 m of it. Every direction flies at its own height there.
