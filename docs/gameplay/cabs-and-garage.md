# Cabs and garage

There are three separate layers of customisation:

1. **Upgrades** are permanent improvements to one cab.
2. **Accessories** are optional gadgets in limited slots, swapped freely between jobs.
3. **Looks** are paint and decoration.

## In the garage

- **Getting in:** hover within 15 m of the middle of a garage, under 10 km/h, with no job and no chase, then press the button for reading a job. The game stops while you look.
- **Finding it:** it is on the [city map](screens.md#city-map), where Y or G sets the GPS to it. "Guide me to the garage" under the jobs does the same.
- **Damage stays** when you quit. A damaged cab begins the next session with one short message that Ozzie can repair it in the garage. The developer chose this on 30 December 2026.
- **Only here:** nothing about the cab can be changed anywhere else. The developer asked for this on 29 December 2026.
- **Your cab is on show** beside the page. It is first shown from an angle where nothing stands before it. The right stick turns it, or drag with the mouse. The shoulder buttons, or Q and E, change the page: cabs, upgrades, accessories, paint and repair.
- **Before you buy,** the bars show what each choice would change: green for more, red for less, with both numbers. What you buy goes on at once if there is a slot for it.
- **Paint** goes on while you choose it, and comes off again if you leave the page without paying. Another cab is put on show while its row is chosen.
- **For sale so far:** all upgrades, the extra slot, and every accessory. Ghost lights, Wall clamp and Second wind come with driver rank.
- **Other cabs** are listed, with what they need. None can be bought until reputation, rank and the story count. Until then, only the debug menu can put you in one.

## Cabs

Stats run from 1 to 10. **Low profile** is how little attention the cab attracts. Higher means scans and witnesses work at shorter range.

| Cab | Speed | Accel. | Handling | Toughness | Low profile | Slots (start → max) | Price |
|---|---|---|---|---|---|---|---|
| **Hackney** | 5 | 5 | 5 | 5 | 6 | 2 → 3 | Starter |
| **Wasp** | 5 | 7 | 8 | 2 | 4 | 2 → 3 | 5,000 |
| **Brick** | 4 | 3 | 3 | 9 | 3 | 3 → 4 | 7,000 |
| **Longboat** | 6 | 4 | 3 | 6 | 7 | 2 → 3 | 10,000 |
| **Comet** | 9 | 8 | 6 | 2 | 1 | 2 → 3 | 14,000 |
| **Plumber's Special** | 7 | 6 | 5 | 6 | 2 | 2 → 3 | Story reward |
| **The Niner** | 6 | 5 | 5 | 7 | 3 | 2 → 3 | Driver rank 20 |

| Cab | Look and history | Special trait |
|---|---|---|
| **Hackney** | Streamlined and rounded like a 1940s sedan, with no wheels. Taxi yellow above, a skirt of scuffed metal with round lamps below, and a checkered stripe between. Tall chrome grille, big glowing roof sign, teal thrusters. Dented, with one panel in the wrong yellow and a few pipes showing. Thirty years old. Smells of soup | *Just another cab:* cameras add 25% less ID |
| **Wasp** | Narrow single-seater with a passenger pod bolted on behind | Fits through slots no other cab can |
| **Brick** | Former bank security van. Still has the bank's logo under the paint | Can smash through light barriers |
| **Longboat** | Stretched limousine cab, once hired for weddings | *Nobody stops a limousine:* gates, cameras, drones and patrols add 40% less ID, and none at all in the Halo until somebody is after you. *Soft ride:* passengers get in with 10 more mood, and lose 30% less to crashes and drops. Carries extra passengers |
| **Comet** | Illegal racer wearing a taxi sign as a joke | Boost lasts 1 second longer |
| **Plumber's Special** | Impounded police interceptor, poorly repainted | Patrols ignore it until Heat 20, and the siren clears traffic |
| **The Niner** | Built by Ozzie around the front of an old Line 9 tram. Dell needs a minute before getting in | Rides tram lines at full speed without counting as leaving a lane |

Wasp, Brick and Longboat also need reputation with a faction. The Comet goes on sale once you beat Tolliver in mission 9. The Special arrives with Varga in mission 16.

Every cab needs its own visible damage. See [visible damage](gameplay-systems.md#visible-damage).

## Upgrades

Six tracks, three tiers each. In the first five, each tier adds 1 to a stat, up to a maximum of 10.

| Track | Improves |
|---|---|
| Engine | Speed |
| Thrusters | Acceleration |
| Steering vanes | Handling |
| Hull plating | Toughness |
| Muffling | Low profile |
| Lane keeper | [Lane assist](flight-feel.md#lane-assist) at higher speeds |

| Tier 1 | Tier 2 | Tier 3 | Extra accessory slot |
|---|---|---|---|
| 500 | 1,500 | 4,000 | 2,500 |

One full track costs 6,000 marks, and maxing all six costs 36,000.

**Lane keeper:** the developer asked on 29 December 2026 for a lane assist that keeps you in the lane at higher speeds. While lane assist holds the cab, it turns 1.25, 1.5 and then 1.8 times as quickly, so it slows down less for curves. At the third tier it also holds on while you boost. It changes nothing when you steer yourself. On the tightest curves of the map a Hackney keeps 131 km/h on average without it, and 149, 162 and 176 km/h with each tier.

## Accessories

Rules:

- Each one uses one slot. Most cabs start with **two**.
- At most **two** can be button-activated, because there are two buttons.
- No duplicates.
- Every accessory has a catch, so leaving one off is a real choice.
- **You see what is fitted,** since 1 January 2027: all 18 that have a model sit on every cab, where `content/gear.json` has them. Two at the same place sit side by side. The garage shows one on the cab while you look at it, before you buy it. The decoy sign takes the place of the roof sign, carries its words, and is gone once it has flown off. Nothing shows for the Bug zapper, the Bubble and Cousin Vik.

### Always on

| Accessory | Benefit | Catch | Price |
|---|---|---|---|
| **Kickstart coil** | Acceleration +2 | Speed −1 | 800 |
| **Long-burn tank** | Boost lasts 50% longer (3 s becomes 4.5 s) | Refill takes 3 seconds longer | 900 |
| **Quick-charge cell** | Boost refills in 6 seconds, not 10 | Boost is 0.5 seconds shorter | 900 |
| **Grip fins** | Drifts are tighter and keep speed | Speed −1 | 1,000 |
| **Shock cradle** | Passengers and cargo feel 50% less shaking | Handling −1 | 1,000 |
| **Scanner lead** | ID from gates and drones −30% | Acceleration −1 | 1,500 |
| **Police radio** | Shows units and roadblocks on the map | Emits a signal: drones find you faster | 1,800 |
| **Lift stabiliser** | Dead zones barely affect you | Boost is 0.5 seconds shorter | 1,500 |
| **Cousin Vik's Shortcuts** | Leads straight through open air, and takes no notice of roads | Knows no speed limits, and is sometimes wrong | 2,400 |
| **Bubble** | Takes 60% of each hit until it bursts, back after 12 seconds without one | Drones and cameras see it from 30% further away | 3,200 |

**Cousin Vik's Shortcuts** is the developer's idea of a shady GPS. Its line is orange. It knows a way for the next 450 m and looks again as you fly, so it can lead into a dead end. One time in four it leads 90 m wrong, and only notices when you are there. While it leads, the speedometer shows no limit. The GPS button goes from his way to the ordinary one, then to none. Through chutes and the Sump it knows nothing. The ordinary GPS never suggests a shortcut. `gps.shortcut`. On a straight ride he waits, because a short cut costs the cover: the ordinary GPS leads along the roads until the job is over, then Vik takes over again. The GPS button still brings him back at once.

**Bubble** is the developer's idea of a force field: a skin of light that can take hits worth 20% of the cab's health. It flares when it is hit, and its bar is at the bottom right. Going dark hides it.

### Button-activated

| Accessory | Benefit | Catch | Price |
|---|---|---|---|
| **Plate flipper** | −40 ID, once per job | Only works when unseen | 2,000 |
| **Smoke pot** | Blocks sight behind you for 4 seconds, two uses | +10 Heat if witnessed | 1,200 |
| **Decoy sign** | Launches a fake cab for police to chase, one use | Your roof light is gone: cab ranks no longer hide you | 2,200 |
| **Grapple line** | Swing around a corner or hang from a hauler | Missing costs you speed | 2,500 |
| **Pulse horn** | Stalls nearby vehicles for 2 seconds, two uses | Stalls civilians too, +15 Heat if witnessed | 2,800 |
| **Bug zapper** | Switches off police drones nearby for 8 seconds, ready again after 25 | The flash gives you away for 3 seconds | 1,500 |
| **Ejector cushion** | Bounces you free when boxed in, one use | Costs 15% of the cab's health | 3,000 |

How they work:

- Hold left or right on the D-pad, or press 1 or 2. The names of both are at the bottom right, with what is left of them. Grey means that it would do nothing here, so nothing is used up. Bright blue means that this is the moment.
- What is used up is full again when a job starts and when you open the garage. After a crash or an arrest it is not.
- **Smoke pot** hides the cab from everybody behind it, cameras too. Whoever is ahead still sees it.
- **Decoy sign** needs a lane within 80 m, because the fake flies off along it. The police follow the fake, and you have those 15 seconds to get out of sight.
- **Pulse horn** stops traffic and police alike. Whoever comes from outside its reach goes on.
- **Ejector cushion** throws the cab about 15 m up, or down if there is a ceiling, and pushes the police away.
- **Second wind** and **Ejector cushion** never take the last of the cab's health.

- **Grapple line,** first draft: it catches the corner of a building on the side you steer to, and swings the cab round it into the side street without slowing it down. It lets go by itself where that street is open. Without steering it first tries something large ahead, a train, a freighter or a lorry, and then the nearest corner. What it hangs from pulls the cab along until you boost or press again. It catches only a corner with an open way behind it. The numbers are `flight.grapple` in `content/tuning.json`. The hook at its end is that of `tools/vehicles/cabs/cab_parts/gear/grapple_line.glb`, shown five times as large, or nobody would see it 60 m away. The reel does not show on the cab yet.
- **Echo map** draws frames of light within 80 m, which only its own player sees: light blue at both ends of every alley, street and tunnel that is on no GPS, amber round every garage to fly into, and green round hiding places. Walls still cover them. First draft.
- **Wall clamp** works within 4 m of a wall or a vehicle, no more than 40 km/h faster or slower than that. The cab hangs there dark, which counts as hiding on a ledge, and it goes along with a hauler. The button again lets go after 2 seconds, and so does flying on. First draft, `flight.clamp` in `content/tuning.json`.

### Rank rewards

These cannot be bought. They arrive free with [driver rank](exploration-and-progress.md#experience-and-driver-rank), and follow the same rules: one slot each, and always a catch. They do unusual things and are not stronger than the ones in the shop.

| Accessory | Rank | Type | Benefit | Catch |
|---|---|---|---|---|
| **Ghost lights** | 4 | Button | Drones see an ordinary vehicle for 6 seconds, two uses | Ends at once if you boost |
| **Wall clamp** | 9 | Button | Park on any wall or the side of a hauler, engine off | Takes 2 seconds to let go |
| **Echo map** | 13 | Always on | Outlines nearby alleys, openings and ledges | Boost refill takes 3 seconds longer |
| **Second wind** | 17 | Button | Refills boost instantly, one use | Costs 10% of the cab's health |

### Example loadouts

- **Ghost** (Hackney): Scanner lead and Plate flipper. Never get identified.
- **Bolt** (Comet): Long-burn tank and Grip fins. Never get caught.
- **Bruiser** (Brick): Kickstart coil, Ejector cushion and Pulse horn. Go through them.
- **Soft touch** (Longboat): Shock cradle and Police radio. Perfect tips.

## Looks

- **Paint:** base colour, second colour, finish (matte, gloss, chrome, rust, pearlescent, colour-shift).
- **Patterns:** checks, stripes, flames, circuit, faction patterns, rain streaks.
- **Extras:** roof sign, underglow, horn sound, dashboard ornament, seat covers, passenger-door slogan.

**How to get them:** buy them, earn them from fares (Oriel leaves pearl paint, Big Lull a horn that sings), or find them hidden in the city.

**Built so far:** main colour, second colour and finish, for every cab. 14 colours and 5 finishes are for sale. Pearlescent comes once Oriel has ridden with you. A repaint costs 150 marks, however much of it changes, and going back to how the cab came costs the same. The Hackney has no second colour of its own, so there it goes on the patched panel. Everything is in `paint` in `content/tuning.json`.

**Since 31 December 2026** also five patterns, an underglow and three horns, all under the same one price:

- **Patterns** are checks, stripes, flames, circuit and rain streaks. They go over the main colour, in the second colour. Without a second colour they are black on light paint and cream on dark.
- **Underglow** takes any of the 14 colours. It colours the thrusters, and lights what the cab flies over.
- **Horns** are Freighter, Tram bell and Duck, and you hear each one as you choose it. Singing comes once Big Lull has ridden with you. Traffic minds them all the same. They are stand-ins made by the game, like the usual horn.

**What friends give,** since 1 January 2027. At [80 reputation](systems-reference.md#reputation) a faction gives its paint, pattern and horn. They join the others in the garage, under the same price, and a line says so. What comes from where is `paint.from` in `content/tuning.json`. First draft:

| Faction | Paint | Pattern | Horn |
|---|---|---|---|
| The Velvet Table | House red | Diamonds | Doorbell |
| The Brass Choir | Old brass | Sheet music | Fanfare |
| The Understory | Undergrowth | Vines | Owl |
| The Lowtide | Deep water | Waves | Foghorn |

**Boost trails,** since 1 January 2027. They come with all 18 [Daredevil Gaps](exploration-and-progress.md), and are never for sale. First draft:

- **Twin lights:** two bands of light from the sides of the cab, in the colour of the underglow, or yellow without one.
- **Rainbow:** six bands side by side.
- **Confetti:** paper in five colours that flutters down.

A trail shows only while you boost, and it fades in one to two seconds. In the garage it streams behind the cab as you choose. It is for show: police and cameras do not see you any better. The numbers are `paint.trails` in `content/tuning.json`.

**The roof sign,** since 1 January 2027. Every cab comes with LAST CALL on its roof, readable from in front and behind. From driver rank 3 you choose one of twelve ready signs, such as TIPS PLEASE or ASK NANA, or write your own: up to 10 capitals, digits and a few marks. Type them on a keyboard, or pick each letter with left and right on a gamepad. It costs the same as paint. The signs and the size of each cab's board are `paint.signs` in `content/tuning.json`, and the words are `roof.` in `content/text.csv`.

**What ranks give,** first draft of 1 January 2027, for the ranks with no other reward. They join the others in the garage, and a line says so:

| Rank | 2 | 6 | 7 | 11 | 14 | 16 | 18 | 19 | 20 |
|---|---|---|---|---|---|---|---|---|---|
| Gives | Coral paint | Mint paint | Goose horn | Copper paint | Lift gong horn | Moonlight paint | Steam organ horn | Ink paint | Legend gold paint |

**The second paint slot,** from driver rank 5, since 1 January 2027. Each cab keeps two whole looks, and *Your other paint* on the paint page changes between them for nothing. The other one begins as the cab came. What you paint goes on the look you see. Changing does not clear a burned cab: only new paint does.

Looks do not change stats, so players can choose what they like. Repainting has one practical use: at 150 marks, it clears a **burned** cab so it stops starting jobs at 25 ID.
