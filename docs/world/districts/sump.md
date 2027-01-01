# The Sump: district sheets

Part of the [district sheets](README.md).

## Finding your way in the smog

You can see [60 metres](../../gameplay/systems-reference.md#smog) down here, so the usual rule of seeing a landmark from every lane cannot work. Three things replace it:

- **Lit landmarks show as a coloured glow from 300 metres.** Every named route is in reach of one for its whole length, and the checker enforces it.
- **Every glow is different,** so one look tells you where you are.
- **You can hear the Falls from 500 metres.** They need no light.

**No landmark glows white, amber or red.** White is a searchlight, amber is the Sweeper, and red is the light it stops at. None of them may ever turn out to be a cinema.

**In the game since 31 December 2026, with their real fronts since 1 January 2027:** the Department Store with its last dummies and a revolving door that is stuck, the Picture House with its steps and ticket box, the Car Park, of which six floors with about twenty-five cars look out, ON AIR over a door with three locks, and the Sorting Office with letters nobody fetched and the hermit's window above. The Big Wheel turns once in 90 seconds. The fronts come from `tools/rooms/sump.py`, and are solid. `tools/grey_district/glows.py` puts each on the nearest free wall, at most 47 m from its place on the map and with at least 20 m of air before it, so that you can see it. The Falls come 370 metres down the back wall of the Overflow and land in its pool: two sheets of brown water with foam and spray, 57 m wide, with about 6 m of air behind them. You can fly through the water. The numbers are `smog.glows` in `content/tuning.json`. First draft, not tested by playing.

**The alley Behind the Falls has its own curtain of water** since 1 January 2027. It pours out of a broken sewer main 1,087 m up, 300 floors above, and falls into a basin with green lamps, beside the first 92 m of the alley. The houses on that side are gone. One pillar stands in the water, where the way is narrow. Cabs can fly through the water, and up behind it. **Nobody sees or scans through it,** neither police nor drones nor cameras. Police who follow you into the alley still see you. Hiding place *Behind the curtain* is the shelf in the wall opposite. First draft, not tested by playing.

**There are no cameras.** Nobody thought anything down here was worth watching. The gaps are [dead zones](../../gameplay/systems-reference.md#rules-added-for-act-2) instead, drawn as dark rings on the plan.

## Old Street

Shop signs over black water. Everything is shut, and some of it is still lit.

**Used by:** Missions 7 and 18. The Drop lands on its edge, and [Dr. Sorrel's](../../story/missions/act-2.md#7-do-not-shake) Lowtide clinic is here.

| Landmark | Floor | Glow | What it is |
|---|---|---|---|
| **The Department Store** | 18 | Violet | EVERYTHING MUST GO, in letters two floors high. It went |
| **The Picture House** | 14 | Turquoise | The Lowtide keep the sign lit. It has lost some letters, so it is showing nothing you have heard of |
| **The Car Park** | 16 | Green | Nine floors of ground cars, with a lamp on every floor. Nobody ever came back for them |
| **ON AIR** | 26 | Pink | A sign over a locked door. Old World Radio has been playing behind it since before lift |

| # | Route | Type | Narrowest | What it is like |
|---|---|---|---|---|
| 1 | **High Street** | Street | 20 m | Straight, fast, and a dead zone in the middle |
| 2 | **Shoe Lane** | Street | 20 m | Short and quiet. Most of the shops sold shoes |
| 3 | **Bus Lane** | Street | 20 m | The buses are still in it, and still in a queue |
| 4 | **The Arcade** | Through-room | 3.5 m | Under a glass roof, past forty small shops |
| 5 | **Back of the Pictures** | Slot | 2.2 m | On your side, behind the screen |
| 6 | **Up and Over** | Zigzag | 12 m | Up the car park ramps and down again |
| 7 | **The Revolving Door** | Closing gap | 4 m | Open 5 seconds, shut 3. It was built for one person at a time |
| 8 | **Under the Flyover** | Laundry run | 6 m | Between the legs of an old road, and what hangs from it |

**High Street or the Flyover** is the choice from the Drop. The street is quicker, and the way under the Flyover has no dead zone.

| Hiding place | Kind | Notes |
|---|---|---|
| **Shop window, Old Street** | Ledge | Among the dummies. From mission 7 |
| **Row C, the Picture House** | Ledge | The seats still fold down when you land |
| **Car Park, level four** | Ledge | One cab among two hundred cars. Nobody will count them |
| **Flyover smog bank** | Smog bank | It collects under the old road, and so do things that fall off cabs |
| **Bus shelter smog bank** | Smog bank | There is a timetable. It is not accurate |
| **Tidemark Motors** | Friendly garage (reputation 60) | The Lowtide's. They can mend anything that has already sunk once |

**Respray booth:** Wet Paint. **Passenger stops:** Last bus stop, Picture House steps, Department store awning. [Only one is ever used](#who-waits-here).

| Hidden thing | Where |
|---|---|
| **Nodding Dogs** | In a ground car, still nodding. Front row of the Picture House |
| **Old Street Signs** | Over the department store door. Under the wheels of a bus. Roof of the Picture House. Car Park pay booth. Holding open a door in the Arcade |
| **Murals by Brolly** | The Star Sweeper, High Street. The Moth Tram, Bus Lane. King Rat, Up and Over |
| **Pirate Boosters** | Old World Radio mast |
| **Daredevil Gaps** | Straight through the store: in at the revolving door and out at the loading dock, without braking |

## The Outfall

Where all the city's waste water lands. Brown foam, warm steam, and a noise you feel in your teeth.

**Used by:** Missions 7 and 15. The Overflow brings you down in the middle of it.

| Landmark | Floor | Glow | What it is |
|---|---|---|---|
| **The Falls** | 60 | None. Heard from 500 m | The whole city's waste water, landing. You hear it long before you see it |
| **The Big Wheel** | 28 | Many colours | A fairground wheel, turned by the falls. Its bulbs are every colour but white, amber and red, and light nothing but themselves |
| **The Sorting Office** | 20 | Blue | One lamp in an upstairs window. The Drip comes from here. Nobody answers the door |

| # | Route | Type | Narrowest | What it is like |
|---|---|---|---|---|
| 1 | **Behind the Falls** | Through-room | 6 m | Between the water and the wall. You cannot hear anything, and nothing can scan you |
| 2 | **The Weir** | Zigzag | 12 m | Three corners down the steps, with the water |
| 3 | **The Strainer** | Closing gap | 5 m | A rake that clears the filters. Open 6 seconds, shut 5 |
| 4 | **Tank Row** | Street | 20 m | Straight between the settling tanks. Do not settle |
| 5 | **Second Post** | Slot | 2.2 m | Where the post vans went in. They were narrower |
| 6 | **Dead Letter Drain** | Pipe | 12 m | Goes round the dead zone on the main way in. Everything in it was addressed to somebody. Letters stick to its walls and whirl up behind a cab, parcels lie in drifts, and each mouth looks like a post box |

| Hiding place | Kind | Notes |
|---|---|---|
| **Behind the curtain** | Ledge | A dry brick vault behind the water, where somebody keeps two chairs, a kettle and a fishing rod. Nothing can scan through it, and nobody can hear you shout |
| **Top of tank six** | Ledge | Tanks one to five are full |
| **Parcels bay** | Ledge | Collections only. The last one was some time ago |
| **Foam bank** | Smog bank | It looks like snow. Do not taste it |
| **Filter hall steam** | Smog bank | Warm, brown and very private |

**Respray booth:** The Dip Tank. **Passenger stops:** Under the Big Wheel, Tank workers' raft, Sorting Office step. [Nobody waits at them](#who-waits-here).

| Hidden thing | Where |
|---|---|
| **Nodding Dogs** | Riding the Big Wheel. In the post box outside the Sorting Office, waiting to be collected |
| **Line 9 Records** | On Hask's windowsill, where a plant pot stood. It belongs to “The warning”, so it waits until after mission 15 |
| **Missing Cats** | Asleep on the parcels |
| **Old Street Signs** | Used as a raft. Mending a hole in tank three |
| **Murals by Brolly** | Dressed for Dinner, the Weir. Eight Umbrellas, the Strainer |
| **Pirate Boosters** | The Drip mast |
| **Daredevil Gaps** | Through the Big Wheel: between two spokes, while it turns |

## Between them

- **The Drowned Mile** joins the two districts, and the [Sweeper](../../story/missions/act-4.md#15-the-witness) cleans it from mission 15. One Old Street Sign is still on its lamp-post there.
- **Four [murals](../../gameplay/exploration-and-progress.md#murals-by-brolly)** are beside the ways between the districts: High Water on the Drowned Mile, The Eye That Weeps towards the Sunken Station, and Moon Cat and Something Grows in the north.
- **The Sunken Station** is where mission 9's race ends. A Nodding Dog is waiting on a bench.
- Both have hiding places from the missions, listed in `content/map/places.json`.

## Notes for whoever builds them

- **Do not mark the way to mission 18's door.** Shoe Lane ends near it and has the right shop, and that is all. No sign, glint or remark until the mission.
- **The Big Wheel turns steadily and never stops,** so it cannot be taken for the lift failing. The hermit's lamp never flickers, for the same reason.
- **Nobody ever sees the hermit.** This one is never to be broken. Hovering at the window gets you a closed curtain.

## Who waits here

- **Until the ending, nobody.** Ordinary passengers do not come down here.
- **After either ending, one person waits at the Last bus stop.** The timetable is wrong and the street is drowned, and they are standing there anyway. It is always the same person, and they want an ordinary ride somewhere higher up.
- **Nobody remarks on it.** Not Dell, not Nana, not Tick, not the radio. Their automatic lines are off for the [whole ride](../../gameplay/systems-reference.md#fares-in-numbers), so nobody says "They got home, then" or "Fare complete". No marker points to them either.
- **They ask for the nine forty-one,** which is what Old World Radio always says the time is. Nobody explains that.
- The other five stops are only for side jobs.

Their five lines are in `content/script/passengers.csv`. Reviewed: keep them exactly as they are.
