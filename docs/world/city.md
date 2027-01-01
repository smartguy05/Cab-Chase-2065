# The city

## Plumb

Plumb is one continuous city of towers, bridges and shafts. People measure it in floors, from 0 at the old ground to 1,000 at the top. Every building stands on the old ground or on another building, and none floats. Nothing this tall could stand unaided. The **lift grid** carries much of the towers' weight and keeps every vehicle in the air. It was switched on in 2078 and designed to last fifty years. It is now 87 years old, the company that runs it guards its records, and it is failing.

Two rules hold everywhere:

- **Higher means more law, more light, more money and stronger lift.**
- **Lower means more cover, more hazards, less money and weaker lift.**

```
 1000  ┌─────────────────────────────┐
       │  THE HALO        sun, glass │  police: everywhere   cover: almost none
  850  ├─────────────────────────────┤
       │  THE GLASSLINE   corporate  │  police: heavy        cover: traffic
  600  ├─────────────────────────────┤
       │  THE MIDDLES     home       │  police: moderate     cover: plenty
  350  ├─────────────────────────────┤
       │  THE SHADE       neon, pipe │  police: light        cover: excellent
  120  ├─────────────────────────────┤
       │  THE SUMP        smog, wet  │  police: rare         cover: total, dangerous
    0  └─────────────────────────────┘
```

## The five layers

### The Halo, floors 850–1,000
*White stone, hanging gardens, real sunlight, birdsong that may be a recording.*

- **Who:** old money, council members, the owners of everything below.
- **Traffic:** sparse and slow. A scruffy cab stands out.
- **Police:** more patrols than anywhere else, and scanner gates. No street cameras, because nobody up here would stand for it.
- **Hazards:** [private gardens](districts/halo.md#private-gardens), garden domes, wind.
- **Sound and colour:** strings, quiet engines. White, gold, pale blue.

| District | Description | Good for |
|---|---|---|
| **Crown Terrace** | Mansions on lawns, each on top of its own tower, around the council hall | Final mission, high-society pickups |
| **The Aviary** | A giant glass garden dome with traffic routed through it | A chase among trees and startled birds |

### The Glassline, floors 600–850
*Mirrored canyons, kept tastefully free of adverts. Except one.*

- **Who:** office workers, executives, corporate security.
- **Traffic:** fast, dense and orderly. The best lanes to blend into.
- **Police:** scanner gates on main routes, quick response.
- **Hazards:** reflections that hide turns, delivery drone swarms, window-cleaning rigs.
- **Sound and colour:** clean electronic music, ad jingles. Steel, cyan, magenta.

| District | Description | Good for |
|---|---|---|
| **Ledger Row** | Bank canyon with strict lanes | Quiet rides, bank jobs |
| **Billboard Gorge** | Where "the help" lives, behind the only adverts allowed up here. Some you can fly through, and some hide real walls | Losing pursuers |
| **Ascendant Plaza** | Headquarters of the company that runs the lift grid | Story missions |

### The Middles, floors 350–600
*Balconies, markets, transit trams and a thousand kitchens.*

- **Who:** most of the city. Dell lives here.
- **Traffic:** chaotic but forgiving. Other cabs everywhere.
- **Police:** regular patrols, cameras at junctions.
- **Hazards:** trams, market canopies, laundry, kids' kites.
- **Sound and colour:** funk, radio chatter, horns. Orange, brick, green.

| District | Description | Good for |
|---|---|---|
| **Noodle Heights** | Home base. Last Call Cabs works from behind a noodle shop | Tutorial, garage |
| **Tangle Market** | A market hung on cables across eight floors | Tight weaving |
| **Tramway Cross** | Where six tram lines meet, with a memorial to Line 9 | Story, dodging trams |

### The Shade, floors 120–350
*No sun reaches this far. Everything drips and everything glows.*

- **Who:** gangs, smugglers, people priced out of the Middles.
- **Traffic:** thin, unlit, unregistered.
- **Police:** few patrols, but they arrive in groups.
- **Hazards:** steam vents, dangling cables, dead ends, gang tolls.
- **Sound and colour:** heavy bass through walls. Violet, acid green, black.

| District | Description | Good for |
|---|---|---|
| **Pipeworks** | A maze of pipes, some wide enough to fly inside | Alley chases |
| **Lantern Row** | Nightclubs and gang headquarters | Faction jobs |
| **The Slant** | A tower that fell against its neighbour. You fly through tilted rooms | Set-piece escape |

### The Sump, floors 0–120
*The original streets, drowned and forgotten.*

Filthy, smoggy and gross. Nobody stays by choice. Shady people do business here because nobody can see them, and it is the best place in the city to hide.

- **Who:** scavengers, hermits, people who officially do not exist.
- **Traffic:** none that should be there.
- **Police:** drones only, unless you are at Heat 5.
- **Hazards:** lift dead zones, thick smog that slows you down, falling rubbish, collapsing roads, something large in the water. That is the [Sweeper](../story/missions/act-4.md#15-the-witness).
- **Sound and colour:** low drones, dripping, distant metal. Rust, brown, sickly yellow.

| District | Description | Good for |
|---|---|---|
| **Old Street** | Flooded roads, shopfronts and ground cars | Exploration, story secrets |
| **The Outfall** | Where the whole city's waste water lands, with a waterfall 300 floors high | Hiding behind the falls |

For positions, sizes and routes, see the [city map](city-map.md).

### How each layer looks

Built as a first version on 30 December 2026, for the whole city. It dresses the grey blocks with walls, windows and parts from the finished models. Real buildings replace it district by district. The numbers are under `city_look` in `content/tuning.json`.

| Layer | Walls and windows | What hangs on them |
|---|---|---|
| **Halo** | Pale stone, few and tall windows, clean | Marble, ferns |
| **Glassline** | Dark glass, whole floors lit | Ribs, sun fins, offices |
| **Middles** | Painted concrete in warm colours, a lit window for every flat | Balconies, washing, herbs, awnings, aerials |
| **Shade** | Grey and stained, half the windows dark, green and violet light | Signs on signs, pipes, machines |
| **Sump** | Black with wet dirt, rust, a tide line, plaster gone. Hardly a window lit | Dead signs, old machines |

- **Six districts have walls of their own** since 1 January 2027, made of Codex's [city kit](../../tools/city_kit/README.md): pipes, gauges and green tubes in Pipeworks, club doors and lanterns in Lantern Row, struts, ladders and flats in the Slant, and their own glass, ribs and name plates in Ledger Row, Ascendant Plaza and behind the boards of the Gorge. About six walls in ten have such a pattern, in the Gorge one in three. The rest looks like its layer. The patterns are `city_look.districts` in `content/tuning.json`, by floor and bay. Cabs fly through the outer metre or so of all that hangs on a wall. Landings are left out for that reason, and so are the kit's distant towers, because nothing stands outside the city.
- **Cheap to draw:** all pieces of the kit share 26 paints, only glass and polished stone mirror anything, and few pieces cast a shadow. So the graphics card needs 1 to 2 ms more there than without the patterns.
- **The Sump is a foundation, no longer a place.** The developer decided this on 30 December 2026. Everything above stands on it, nobody repairs it, and it shows: broken walls, rust, litter in heaps along the walls, and wrecks.
- **Lights and billboards there work only partly.** Most are dead, some flicker, a few still work.
- **Graffiti** comes in groups on the walls of the Sump, with bare walls between them, and thins out through the Shade. There is none higher up. No piece comes twice in one group: there are 54 of them. Nine large [murals](../gameplay/exploration-and-progress.md#murals-by-brolly) by one artist are a set to find.
- **Things grow where people can pay for it.** Most roofs of the Halo are gardens, and a third of those in the Glassline. In the Middles it is a roof here and there, and flowers on balconies. In the Shade and the Sump nothing grows.
- **Alleys run between upright buildings.** Walls that follow them in small steps looked like stairs to nowhere.
- **Walls that touch have one colour,** or a stack of thin ones looks striped. Window frames, planters and ivy on the white towers cast no shadow: under that sun they left long dark smears (`city_look.no_shadow`).
- **Parks** hang between the buildings: decks with lawns, trees, paths, benches and a fountain or a bandstand. In the Glassline and the Middles at least three towers hold each one, in the Halo at least two, because so few towers reach that high. There are 25 in the Halo, 22 in the Glassline and 30 in the Middles, and none has a name yet. [A script](../../tools/grey_district/README.md#parks) finds the places. Their trees are [cover from the police](../gameplay/gameplay-systems.md#escaping-and-hiding). The numbers are `greenery` in `content/tuning.json`. The developer asked for greenery on 30 December 2026.
- **The same place always looks the same,** because its position decides everything about it.

## Ways between layers

The best escapes change layer, so these are landmarks players should learn.

| Route | Connects | Trick |
|---|---|---|
| **The Drop** | Glassline to Sump | An open shaft down the middle of the city. Fastest way down, watched at the top |
| **Freight lifts** | Glassline, Middles, Shade | Hide inside a moving lift |
| **Rubbish chutes** | Middles to Shade | One way, tight, compactors at timed intervals. Eight, all in the game. Each has its number on its lower mouth |
| **The Overflow** | Shade to Sump | Dive with the waterfall. Water blocks scans |
| **Gate Nine** | Glassline to Halo | Official checkpoint. Bluff, sneak or smash |
| **Service spine** | Sump to Halo | Sealed maintenance shaft, opened late in the story |

Each route is taught in the story and has a short optional lesson that explains why it is worth knowing. See [route lessons](../gameplay/exploration-and-progress.md#route-lessons). The GPS never suggests an unofficial route.

## Opening the layers

Layers open one at a time as the story goes on. The city is still one seamless place with no loading screens. What stops you is the cab.

**The altitude licence.** Every cab has a limiter that keeps it inside its licensed floors. As you reach the edge, the lift cuts back and the cab settles gently into its own range again. Each new layer means Ozzie "adjusting" the limiter, with more or less paperwork each time.

| Layer | Opens during | How |
|---|---|---|
| **Middles** | Mission 1 | A standard cab licence |
| **Glassline** | Mission 2 | Madame Oriel arranges a permit. It has somebody else's name on it |
| **Shade** | Mission 3 | Astrid breaks the lower limit on the way down |
| **Sump** | Mission 7 | Ozzie fits a stronger lift unit so you survive the dead zones |
| **Halo** | Mission 12 | Councillor Pell signs a pass, under pressure |
| **Service spine** | Mission 18 | Nana has the key, and Tobias Hask knows the code |

You can see into closed layers from the start, which is half the fun of finally getting there.

## The edge of the city

The developer's idea of 31 December 2026, and built that night. It ends the world in a way that belongs to it, with nothing invisible to fly into. The numbers are `edge` in `content/tuning.json`.

- **The lift grid ends where the city ends.** All of the lift is there up to 2,560 m from the middle of the city, towards any side. From there it fades, and at 2,680 m there is none. The engine still drives the cab, so it can turn round, but nothing holds it up. A lift stabiliser does not help.
- **Large signs of light hang in the air** along that line, at every height, and open when you are 300 m away: *Turn back. The lift grid ends here.* From outside they say *This way home*. On the screen a red line counts the metres, and then says that you lose lift. An alarm sounds.
- **Turning back works.** A cab at the top speed of a boost that turns at the sign hardly feels the edge. One that turns only when the lift fades drops a little and is caught.
- **A wall goes round the city,** 2,750 m out and 171 floors high, with 400 huge fans. They blow the gas away, the same as in the Sump, so it does not come in. Outside it lies nearly as high as the wall.
- **Wrecks are piled up along the wall,** at its foot and on a shelf at floor 123: everybody who tried to fly out. A few still have their lamps on.
- **If you go on, the cab is lost:** when it touches anything out there, sinks into the gas, or has been without lift for 8 seconds. Then it is like any explosion: you are back inside, facing the city, with a bill.
- **The police stop at the edge.** They still see you.
- **Intercity dirigibles are the only way out.** They carry passengers and freight between cities and other destinations. Three to seven can dock at once at a terminal atop one of the tallest buildings, [The Long Goodbye](districts/halo.md#the-long-goodbye). Whoever clamps a cab to one is let go at the edge. See the [ships and rooftop layout](../../tools/harbor/README.md).

The models are in [tools/edge](../../tools/edge/README.md).

**Still open:** what lies outside, and whether the airships can be used in a job or for hiding.

## Alley types

A reusable set of building blocks for level design:

- **Slot:** barely one cab wide, turn sideways to fit. A lit frame at each end says how wide.
- **Zigzag:** repeated drift corners, beats interceptors.
- **Laundry run:** soft obstacles that hide you and block the view.
- **Fork:** three exits, with one a dead end that is marked if you know the sign. Two have their lamps.
- **Through-room:** in one window of an occupied flat and out of another.
- **Chimney:** a vertical climb in a tight space: 5 metres wide and 10 long, so turn the cab the long way.
- **Closing gap:** shutters, trams or lift doors on a timer. [How they work](../gameplay/systems-reference.md#rules-added-for-act-2).

## How it is divided up

**Decided:** the city is one seamless open world with no loading screens between districts or layers. Missions, side jobs and free flight all happen in the same city.

- **Size:** 5 km across each way and about 3.5 km tall. At 200 km/h that is 90 seconds to cross. It could grow later, but 5 km is the target to plan for.
- **How that space gets filled.** If each district is about 1 km across, two or three of them cover only around a tenth of their layer. The rest is everyday city made from building kits, with its own traffic, alleys, passengers and hidden things, but no story missions. Districts sit close together around the Drop, and the city thins out towards the edges.
- **Built in district blocks.** Each of the 13 districts is designed and finished as its own block, then joined to its neighbours. Generic towers and lanes fill the space between them.
- **Only what is nearby is fully loaded.** Distant towers use simple versions. The view straight down the Drop is the hardest case, so it is tested first.
- **Missions borrow the city.** A mission can close a route, add traffic or change the weather, then puts everything back afterwards.

## Video billboards

Huge moving adverts for businesses that do not exist, from van-sized up to thirty floors high.

- **They share their advertisers with the radio,** so you fly past the toothpaste you have just heard about. The list is in `content/radio.json`, and the jokes are in the [radio doc](../audio/radio-voice-and-sound.md#news-traffic-and-adverts).
- **They change with the story,** silly at first and sinister later, in the same three stages as the radio adverts.
- **The lower you go, the more there are,** of billboards, small adverts and neon alike. Rich people do not want them outside their windows, and can keep them away. Everyone else gets the light.

| Layer | How much | What it looks like |
|---|---|---|
| **Halo** | None | The absence is the luxury. Plain stone and real sky |
| **Glassline** | Very little | Small, polite, expensive signs. **Billboard Gorge is the exception:** the one canyon where adverts are allowed, because only "the help" lives there |
| **Middles** | A lot | Shop neon, menus, cheap video boards bolted to balconies |
| **Shade** | Packed | Signs on top of signs, neon in every gap, half of it broken. The main source of light |
| **Sump** | The most, and the oldest | Generations of signs that fell or were dumped. Most are dead, but enough still flicker to fill the smog with colour |

You can tell how far down you are by how much is being sold to you.

**Why the Gorge?** The rich need cleaners, cooks, nannies and drivers within reach, but not within view. So the people who keep the Glassline and the Halo running live in one canyon, in small flats behind the boards. The adverts hide the homes from the towers, and the rent is cheap because the light never goes off.

- **No two look alike.** Each business has its own medium, colours and layout: pop art, photographs, woodcut, clay, plain shapes. At most a third of them are built round a person's face, and neighbouring boards never show the same business.
- **Fifteen businesses so far.** Nine also advertise on the [radio](../audio/radio-voice-and-sound.md). Six appear only on billboards, with their slogans in `content/billboards.json`: Krill! Krill! Krill!, Gently Used Limbs, Second Sky, Big Drop Lotto, Madame Static, and Windup and Sons Pets. First draft.
- **Seven more are easter eggs,** listed under `easter_eggs` in the same file with the layer each hangs in. First draft. Each is a joke for players who have been paying attention, and nobody ever points one out.
  - **Two follow the story.** `after` means the board hangs only once that mission is finished: Eyes Down Bingo, after mission 8. `changes` gives new words from then on: Tolly's Hair Cream, after mission 9.
  - **The open day says what Roe wrote to Hask** before Line 9. It must look like any other advert, with no marker or remark, even after the letter is found.
- **They light the city.** Their colours spill onto towers, wet metal and the cab, and glow through fog.
- **Words are kept separate from the pictures,** so they stay sharp and can be translated.
- **Along the [lanes straight up and down](city-map.md#official-ways-between-layers)** there should be adverts, or something like them, to look at on the ride. The developer asked for it on 30 December 2026. They hover at the corners of the open square round each shaft, with one advert facing it and another on the back. How many follows the table above: `lift_every_m` in `city_look.layers` is the distance between two at the same corner, and there are none in the Halo.
- **Built so far:** all fifteen businesses and the easter eggs that need no mission, hung through the whole city by the table above. None follows the story yet.
- **They move** since 31 December 2026. Each board is made of slats that turn over one after another, every 13 to 22 seconds, to another advert of the same shape on their backs. The picture also comes slowly closer and goes away again. On a half-broken board some slats are stuck on the wrong side, or halfway. An easter egg is never on somebody else's back, because it belongs to one layer. Nothing flashes.

### Wanted pictures

First draft. When things get bad enough, the police take over the billboards near you. Built on 31 December 2026, except for the passenger's face, which waits for the pictures of the story's people.

| When | What the billboards show |
|---|---|
| **Heat level 3** | About one in three nearby cuts from its advert to your cab, in its real colours, with its roof sign and number plate |
| **Heat level 4 and 5** | All of them, one after another as you fly past |
| **ID at 100, Made** | Your passenger's face joins the cab, thirty floors high, using the same picture as the wanted poster |

- **They follow you.** The adverts flicker, glitch and switch about 400 m ahead of you, and switch back once you are 800 m away. When Heat drops to zero, the adverts return as if nothing had happened.
- **What they show** is taken from the cab itself at that moment, so paint, dents and accessories are right. It stands before the lines of a police photograph, with WANTED under it. The adverts turn into it panel by panel, without a flash. Only boards within 50° of the way that you fly are taken over, and dead ones stay dead.
- **It is for show.** They add no Heat or ID and do not help the police find you. You already know you are in trouble. This is the city knowing it too.
- An ordinary passenger never appears, because they are not wanted. Only the cab does.
- In mission 1 the passenger never appears, because ID has not started.
- They are not used in two-player modes, where they would give away which cab is the real one.
- In the Halo there is nothing to show you on, and little in the Glassline outside the Gorge. The rich do not want to look at you either.
- In the Shade half the screens are too broken to show you properly, and in the Sump nearly all of them are.

## Day, night and weather

- **In free flight,** a full day lasts 48 minutes: about 30 of day and 18 of night. Weather changes with it.
- **Story missions** set their own time and weather, so each one looks the way it should.
- **Height changes what you see.** The Halo gets dramatic sunrises. The Middles get a few minutes of direct sun around noon. The Shade and Sump never see it, but the crowds, signs and work shifts still follow the clock.
- **Weather falls.** Clean rain in the Halo is grey by the Middles and acid by the Sump. Fog fills the city from the bottom up.
- **Fog always hides the ground from high up,** at any time and in any weather. From the Middles and above, the city fades away below you with its lights glowing through. It makes the city feel bottomless, and distant streets do not have to be drawn.
- **The fog does not clear when you get down there.** It thickens through the Shade, and in the Sump it is permanent smog. You see the ground only when you are nearly on it.
- **Fog shortens the view, it does not just brighten the air.** You should feel the city closing in all the way down, not only near the bottom. It also gets darker as it thickens, so that signs, headlights and searchlights stand out. First draft, not tested:

| Layer | How far you can see, from its top to its bottom |
|---|---|
| **Halo** | 30 km: no smog at all, which the developer asked for on 30 December 2026 |
| **Glassline** | 30 km down to 5 km |
| **Middles** | 5 km down to 850 m |
| **Shade** | 850 m down to 165 m |
| **Sump** | 60 m, closing in quickly as you drop through its top |

The game does this since 30 December 2026, from `view_distance_m` in `content/tuning.json`: haze that thickens evenly on the way down, the smog of the Sump on top of it, and less light and browner colours in the Shade and the Sump. Swirls and drifting banks are not built yet. Since 31 December 2026 the smog [slows the cab and keeps its trail](../gameplay/systems-reference.md#smog).

Bright lights show further than this, as a glow without a shape. The [smog rules](../gameplay/systems-reference.md#smog) say how far.

- **It affects play.** Night hides you better and brings out riskier fares. Rain shortens scanner range and makes slides longer. Smog cuts everyone's view, slows every vehicle, and swirls behind anything that moves fast. It never damages the cab. See the [exact rules](../gameplay/systems-reference.md#smog).

**Variations for replay:** smog night, ad blackout, tram strike, festival, acid rain, lift brownout.
