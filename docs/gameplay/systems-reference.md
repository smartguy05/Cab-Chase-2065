# Systems reference

The exact rules and numbers behind the other docs, for whoever writes the code. If this doc and an earlier one disagree, this one wins. All numbers are first tuning values and live in data files, never in code.

## Being seen

**Low profile** changes how far away police, cameras and scanners can notice the cab:

> Range multiplier = 1.25 − 0.05 × Low profile

A 5 gives normal range. The Comet (1) is noticed from 20% further away, and a 10 from 25% closer.

| Watcher | Range | Angle | Notes |
|---|---|---|---|
| Police unit, eyes | 300 m | 120° ahead | Needs a clear line of sight |
| Police unit, scan | 30 m | All round | +5 ID a second while alongside |
| Drone, eyes and heat | 120 m | 90° ahead | +8 ID a second. Sees engine heat for 5 seconds after going dark |
| Street camera | 80 m | 90° | +5 ID once, then ignores you for 10 seconds |
| Scanner gate | Width of the lane | Crossing it | +25 ID. Blocked if a vehicle is between you and the emitter |

| Condition | Effect on range |
|---|---|
| Night, below the Halo | −15% |
| Rain | −25% for scanners and drones |
| Smog or steam | Nothing sees past 60 m, except along a [searchlight](traffic-police-and-gps.md#searchlights). The Sump is always in smog |
| Searchlight, in smog or steam | 120 m inside the beam, 20° wide |
| Headlights off, in the dark | −20% for eyes |
| Headlights off, in smog or steam | Eyes see 45 m instead of 60 m. A searchlight still sees its full 120 m |
| Going dark | 40 m for eyes. No limit change for heat until 5 seconds pass |
| In the traffic, once they have lost you | −60%. In a lane, at 60% of its limit or more and not speeding, with 2 others within 150 m, for 2 seconds. A gap of up to 2 seconds in the traffic does not matter. Not if you are Made |
| In a hiding place | Not seen unless a unit comes within 15 m |

**Witnessed** means at least one watcher can see the cab at the moment of the offence.

**Order of effects:** add up all bonuses and penalties to range, apply them once, then check line of sight. The same order is used for Heat and ID gains.

## Heat and ID details

- Both are 0 to 100, with decimals kept and whole numbers shown.
- **One crash is one offence.** Hits on the same object within 1 second count once.
- **Pressure:** while police can see you during a pursuit, Heat rises by 10 every 30 seconds, so a chase cannot stay easy forever.
- **Search:** starts after 5 seconds unseen. Heat is frozen during the search and drops to 0 when it ends. Being seen again returns to pursuit at the same Heat.
- **Made:** set when ID reaches 100, cleared when it falls below 100. While Made, any sighting starts a pursuit at 60 Heat or higher.
- **Flagged:** happens once each time ID reaches 50 or more. Falling below 50 resets it. In a lift, chute or pipe you cannot pull over, so your 5 seconds only start once you are out.
- **Nobody:** changing face sets ID to 0 and clears Made.
- **Traffic cannot be blamed on you** unless you touched it.
- **Free flight and ordinary passengers:** ID is not tracked at all.

## Hiding in steam

A steam vent costs 1% health every 4 seconds while you hide in it. It never takes the cab below 10%.

## Headlights

First draft. The player can switch them at any time, and the engine keeps running. Built, except for the offence, which waits for night and weather.

- **On:** they light up walls, gaps and signs about 100 m ahead, or 40 m in smog. The glow makes you easier to notice.
- **Off:** you are harder to see in the dark and in smog, as in [being seen](#being-seen), but you have only signs, windows and other vehicles to steer by.
- **"The dark"** means night below the Halo, and any time of day in the Shade and the Sump.
- In daylight above the Shade, they change nothing about being seen.
- They do not affect scanners, cameras or engine heat.
- **Flying without lights is an offence** in the lanes of the Middles, Glassline and Halo, at night or in rain, fog or smog. It adds 1 Heat a second while witnessed, after 3 seconds' grace. Going dark in a lane counts too.
- It is not an offence in clear daylight, outside the lanes, or in the Shade and the Sump, where half the traffic has no lights anyway.
- **Going dark** turns them off with the engine. When the engine comes back, the lights return to how you had them.
- The dashboard always shows whether they are on, because it is easy to forget.
- **They dip by themselves in front of a wall,** within `headlights.dip_within_m`, so that it does not turn white. In a room, with a floor and a ceiling close by, they are almost out.

## Smog

First draft. Smog never damages the cab. It slows you down, and it gives you away if you rush. Built on 31 December 2026 for the whole Sump, the only smog so far. The lit landmarks show through it since the same day. Race rings and a rival's lights come with the races.

**Slowing**

- Smog clogs the cab. After 5 seconds in it, top speed and acceleration are down to 70%. A Hackney does 182 km/h instead of 260.
- When you leave, the effect wears off evenly over 8 seconds. Going back in builds it up again from where it was.
- It affects every vehicle the same way, police included.

**Disturbing it**

| Your speed | What the smog does | Police notice it from |
|---|---|---|
| Under 40 km/h, or gliding with the engine off | Barely stirs | Never |
| 40 km/h | Curls behind you | 60 m |
| 150 km/h or more | Tears open in a swirling trail | 150 m |

- Between 40 and 150 km/h, both grow evenly. A trail lasts 4 seconds, then closes.
- **Noticing a trail is not seeing you.** It adds no Heat or ID and does not end a search. The unit goes to look where the trail was, and turns its [searchlight](traffic-police-and-gps.md#searchlights) that way.
- It needs a clear line, like any sighting, but smog does not shorten it.
- Police and traffic leave trails too, so you can read theirs. The eight nearest within 90 m of a player show, thinner than your own.

**Lights that show through it**

In the Sump you can see 60 m. Some lights show further, as a glow without a shape:

| Light | Seen from |
|---|---|
| **Searchlights** | 300 m |
| **Race rings** | 300 m, about 6 seconds away at a Hackney's speed there |
| **Lit landmarks** in the [Sump](../world/districts/sump.md#finding-your-way-in-the-smog) | 300 m |
| **A rival's lights** | 150 m |

A glow only shows you something is there. It never makes police see further.

## Hiding in a crowd

Shade only. Drop in within 20 m of the crowd's middle, below 40 km/h, with engine and lights off. Drones cannot pick you out, not even by engine heat. A patrol within 15 m still sees you, as in any hiding place.

Arrive faster and the crowd scatters. It gives no cover for the next 20 seconds.

## Hiding among trees

- **The crown of a tree blocks sight** for police units, cameras and gates. You can fly through it.
- **Stand still with at least 2 crowns within 6 m** and you are in a hiding place. A patrol within 15 m sees you there only if no crown is between you.

The numbers are `greenery.cover` in `content/tuning.json`.

## When ID starts

ID is not tracked until mission 2, which teaches it. In mission 1 the wanted poster is hidden and gates do nothing.

## Rules added for Act 2

First draft, not tested. They come from the [Act 2 missions](../story/missions/act-2.md), and apply everywhere once that mission has been played. Numbers are in `content/tuning.json`.

**Dead zones** (Sump)

- Patches 40 to 80 m across and 60 m tall where lift falls to a fifth, as in the flicker in mission 4. The cab is pulled down at 8 m/s², while steering and boost still work.
- **The faster you cross, the less you fall:** a 60 m zone costs 11 m of height at 130 km/h, and 29 m at 80 km/h. Lift returns at the far side and the cab catches itself. You can also fly over the top.
- **You can see one from 60 m,** which is as far as you can see anything in the Sump. In mission 7 Dr. Sorrel warns you from 250 m. Everywhere else, dust and drops hang in the air. Here they fall.
- They pull police down too. The Lift stabiliser cuts the pull by 80%, and climbing works nearly as usual with it. Without one, climbing takes only a fifth off the pull.
- **Built** on 30 December 2026: the four on the map, with dust that glows faintly as it falls, and the prompt. Each reaches from 30 m under its floor on the map to 30 m over it. No lane goes through any of them, so no traffic sinks. Not built: dust that hangs in the air elsewhere.
- **Water** counts as something solid. Only your downward speed does damage.

**Freight lifts**

- It comes when you are within 120 m of a stop, in 10 seconds at most. The doors open at 30 m.
- **It draws you in** once your nose is through the doors, below 30 km/h. The developer stopped with the tail in the doorway, and the doors waited for ever. Backing out lets you go.
- The doors shut 3 seconds after you are in. It moves at 45 km/h: 67 seconds from the Glassline to the Middles, 62 from there to the Shade.
- Meanwhile it turns your cab to face the doors. At the stop they stay open for 8 seconds, then it goes on with you.
- **Honk on board to choose:** at a middle stop it turns round, and on the way it rides through the next stop, if there is one behind it.
- **With the doors shut it is a hiding place,** and nothing can follow you in. Police stay out even while they are open.
- **If a unit within 100 m saw you go in,** one patrol waits at the next doors, and the search lasts until you get there. You are told so. Ride through and they have lost you.
- **Built** on 1 January 2027. The calling distance, the 8 seconds, the turning and the honk are first suggestions.

**Shutters** open by timetable, or when Sixpence opens one. In a lockdown they stay shut. One that Sixpence opened drops again behind you.

**Police checks at a gate**

- Officers stop everyone, and the scanner there is switched off. Stopping costs 8 seconds and 30 ID, like any [check](gameplay-systems.md#what-raises-id-0-to-100).
- Any check leaves you alone for 60 seconds, so a second one in that time waves you on. A check never leads straight to another.
- Flying past is ignoring an order: +20 Heat, and a chase. Going round, out of sight, costs nothing.

**People in trouble** (Father Grin)

- Hover within 6 m for 6 seconds to help. Fly more than 150 m past, and that is a refusal.

**Races**

- No Heat, no ID, and no other police. You must pass every ring, 40 m wide. A missed ring waits for you.
- **Rings are lit,** and so is the rival. Both [glow through smog](#smog).
- The rival's top speed is 8% above yours, whatever you fly. When 150 m ahead they slow to 85% to show off.
- When more than 1 second behind, they use their vehicle's real top speed if that is higher. For Tolliver that is 320 km/h. This replaces the usual [catching up](traffic-police-and-gps.md#playing-fair).
- Nobody can bail out. At 0 mood the passenger faints, and there is no tip. They wake after the race with 25 mood.

## Rules added for Act 3

First draft, not tested. They come from the [Act 3 missions](../story/missions/act-3.md). Numbers are in `content/tuning.json` and `content/fares.json`.

**Steady work** (Wren)

- A bar fills while you fly below the layer's lane speed and turn less than 30 degrees a second, within 500 m of the target. Hovering counts.
- Breaking either rule pauses it. It never empties.
- Scanner gates cost the usual ID with Wren aboard. They cannot name her, and that is what worries them.

**Changing destination** (Nobody)

- The GPS moves to the new place by itself. ID returns to 0 and Made is cleared, but a chase already going carries on.

**Gate Nine**

- Officers check every cab. With a pass it costs 8 seconds and no ID. Pell's pass lasts for the rest of the game.
- Without one, or if you fly past, it is ignoring an order: +20 Heat, and a chase.

**The linen chute** is a [rubbish chute](#fares-in-numbers) without compactors: 5 m wide, one way, and interceptors will not follow.

**Blackout** (mission 13, the Shade only)

- No Heat, no ID and no fines. Police do not chase.
- **The lamps are off, and the lift is only turned down.** A vehicle standing still stays up, and one that was moving falls. Only a cab with the stronger lift unit from mission 7 can fly.
- Climbing is 40% slower. Every 40 seconds the hum drops, and 2 seconds later lift falls to a fifth for 2 seconds: about 16 m. Hanging vehicles drop by the same and stop again.
- Lamps, signs and lane edges are off.
- A full cab handles as if Big Lull were aboard.
- A place that has waited too long is rescued by somebody else, always on foot. You lose only the bonus.

**After the blackout,** until mission 14 starts, the radio plays no adverts, jokes or station names. Adstream and Lantern Bass play no songs either.

**Losing the base** (from mission 14)

- The garage at Last Call shuts. The dock in the Sump does everything it did, and free flight starts there. Last Call reopens in the ending.
- Nothing you own is lost.

## Rules added for Act 4

First draft, not tested. They come from the [Act 4 missions](../story/missions/act-4.md). Numbers are in `content/tuning.json`.

**When the Halo is shut**

| After mission | The Halo in free flight |
|---|---|
| **15** | Open |
| **16** | Shut. No job goes there or starts there |
| **17** | Open again. Free flight begins where you left Pell, outside the house |

Mission 18 waits until you take it, like every story mission. Its card on the job board says that it is the last one, and how many records you have found.

**The Sweeper** (Drowned Mile, from mission 15)

- 60 m long, 40 km/h, once every 90 seconds. It stops 10 seconds at its red light.
- Within 20 m in front of it, and lower than 15 m above the water, you are pulled down at 6 m/s².
- For 40 m behind it, spray blocks scans. It counts as a moving hiding place. Drones that fly in front of it are lost.

**The Foreman's habits** (missions 16 to 18)

- It shuts the three unofficial routes you have used most in this save, counting only those within reach. With too little history it shuts the busiest.
- Drones check your most used kind of hiding place first.
- It never shuts every way out, and the map shows what is shut.
- **Paperwork:** when Tick sends its list, units keep doing what they were last told. Nothing new is shared or shut for 40 seconds, or 60 in mission 18.

**Choosing allies** (mission 17)

- Three of ten, each given a job. Each rides with their own quirk and has one assist. Every ally can do every job.

**The service spine** (from mission 18)

- No police. Heat does not rise or fall inside. The GPS does not know it.
- In mission 18 Ascendant switches the shaft off: lift falls to a fifth for 8 seconds, until its own safety brings it back. Boost still works.

**The first tram** (quiet ending)

- It flies itself at 45 km/h for about 720 m, and the player has only the brakes. If you never brake, it stops itself at the end of the platform. You cannot fail, and there is no pay, Heat or damage.

**After the ending**

- Last Call reopens and the dock stays. The Halo stays open to you, with no patrols, roadblocks, checks or gates (`after_ending` in `content/tuning.json`). A chase that starts lower down can still follow you in. Heat and ID work as before in both endings.
- After the credits, and not before, you can return to the last checkpoint and choose the other ending.
- In the quiet ending Nana's old lines come back after three more jobs.

## Being caught

You are boxed in when your speed is under 15 km/h and either two units are within 6 m, or one unit is pressing you against something solid. A ring fills over 4 seconds and empties twice as fast if you break free.

## Passenger mood

Every fare starts at 70 out of 100.

| Event | Mood |
|---|---|
| Crash | −1 for every 1% of damage, at least −3 |
| Hard drop | −4 |
| Being chased, per 10 seconds | −2 |
| Near miss | +1 |
| Smooth lawful flying in a lane, per 10 seconds | +2 |
| Escaping a pursuit | +10 |
| Arriving inside the target time | +10 |

- **Tip** = mood ÷ 100 × 20% of base pay.
- **At 0** the fare bails out and the job fails. A warning line plays at 20.
- Each fare has their own multipliers. Benny hates hard drops (× 3). Oriel hates crashes (× 2). The Twins enjoy being chased (it adds mood instead).

## Money

**Side job base pay** = (200 + 60 for each km of the official route + layer bonus) × job type, up to 3,000.

| Highest or lowest layer | Bonus | | Job type | Multiplier |
|---|---|---|---|---|
| Shade or Middles | 0 | | Quiet ride, or 1.25 for a **straight ride** | 1.0 |
| Glassline | 100 | | Decoy | 1.1 |
| Sump | 100 | | Package, Rush | 1.2 |
| Halo | 250 | | Getaway | 1.3 |
| | | | Errands | 1.4 |

*Example:* a 4 km getaway in the Glassline pays (200 + 240 + 100) × 1.3 = 702, rounded to 700.

**Story mission base pay**

| 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 |
|---|---|---|---|---|---|---|---|---|
| 400 | 600 | 800 | 800 | 900 | 1,000 | 1,100 | 1,000 | 1,200 |

| 10 | 11 | 12 | 13 | 14 | 15 | 16 | 17 | 18 |
|---|---|---|---|---|---|---|---|---|
| 1,300 | 1,400 | 2,000 | 0 | 0 | 1,200 | 1,500 | 1,800 | 3,000 |

That is 20,000 across the story. Missions 13 and 14 pay in reputation. With bonuses and about 40 side jobs, a player earns roughly 65,000 before repairs. One cab fully upgraded with an extra slot costs 38,500, which leaves enough for a second cab and some parts.

**Repairs,** in marks for each 1% of damage:

| Hackney | Wasp | Brick | Longboat | Comet | Plumber's Special | The Niner |
|---|---|---|---|---|---|---|
| 4 | 6 | 8 | 10 | 14 | 10 | 8 |

**Being caught:** a fine of 150 × Heat level, but never more than a quarter of what you have. **Being wrecked:** the repair bill only.

**Never stuck:** if you cannot afford repairs, Ozzie patches the cab to 60% for free.

## Reputation

Each faction runs from 0 to 100. Story missions for them add 15, side jobs add 5, and a failed job takes 3.

| Reputation | Unlocks |
|---|---|
| 20 | Their better side jobs |
| 40 | Their cab goes on sale, or for the Lowtide, the Lift stabiliser |
| 60 | Their hidden garages, usable as hiding places for 100 marks |
| 80 | Their paint, pattern and horn |

Everyone can buy other accessories from the start. A job that you leave costs no reputation.

**Built so far:** side jobs change it, their better jobs come at 20, and their cab goes on sale at 40. The Lift stabiliser can be bought at 40 with the Lowtide. The [hidden garages](traffic-police-and-gps.md#filled-in-while-building-step-25) open at 60, and the [looks](cabs-and-garage.md#looks) come at 80.

## Job rules

- **Pickup:** hover within 15 m of the marker, under 10 km/h, for 1 second.
- **Drop-off:** the same. Not possible during a pursuit, unless the mission says so.
- **Passenger assist:** once per job. It is not spent where it would do nothing: the game says "Not now". [How the first ones work](#fares-in-numbers).
- **Target time** for side jobs: official route at lane speed, plus 10%. Rush jobs have their own limit.
- **Types, cargo and what gets offered** are in the [side jobs doc](../story/side-jobs.md).
- **The job board** holds six offers and refreshes when you finish one or after 10 minutes. Nana does not call with a job that you have just taken.
- **A stop comes near** at 40 m. From there the goal says to stop.
- **The cab helps you stop.** From 80 m, once you stop pushing forward, it brakes in time. From 40 m it is also drawn to the place, up or down too, at up to 12 m/s. Pushing forward, boosting, a hard drop or going dark switches the help off, and so does a pursuit with somebody aboard, or a building in between. Holding the brake there does not back out. The developer found stopping fiddly. `jobs.stop_help`.
- **A hot passenger** is chased from 130 m away, so you can get moving first.
- **A decoy** has to be noticed. While nobody is after you, the goal says to break a rule where the police can see it, and the GPS leads to a piece of road that a camera on the same layer can see. After 30 seconds without a chase, Nana rings the police herself: Heat 40, and a patrol from 130 m away. The same happens if you lose them too soon. The developer once flew for 4 minutes and nobody came. `jobs.decoy_help`.
- **Errands:** the GPS shows one stop, and the button for reading a job shows another. Every stop that is left is on the mini-map, and hovering at any of them counts.
- **Smooth lawful flying** is 10 seconds in a row in a lane, or anywhere in the Sump, with no offence, crash, hard drop or chase. Standing still does not count.
- **Repairs** are taken off the pay when a job is done, and the cab is whole again.

**Until the story opens jobs one by one** (`jobs.trial` in `content/tuning.json`), the game acts as if missions 1 to 11 were done. It was 1 and 2 until the developer found too little variety, on 31 December 2026. So it offers 25 jobs, and four more with 20 reputation: J01 to J26 without J23, Posy's J28, and J38 to J40. The other jobs of the help wait until their passengers are built. Four factions can be got to know. Nana calls 8 seconds after the start and 12 seconds after each job, so that ten can be played in a row.

## Cover

**Straight rides only.** The developer asked for jobs that give the roads a purpose. The police look for this passenger, and nobody looks twice at a cab that flies like all the others. `jobs.cover`.

- **The cover bar** is full at the pickup. It empties in 12 seconds away from the road, or faster than 1.25 times the limit, where the speedometer is red. So a short cut is possible, but it must be short. The GPS keeps to the roads on these jobs, even with Cousin Vik fitted.
- **On the road** it fills in 20 seconds. Waiting there changes nothing, and neither does flying to or from the door: as far as the road is from it, plus 60 m.
- **While at least half is left,** nobody who looks at you adds ID: gates, cameras, drones, patrols beside you and the car that follows. Otherwise the road itself would give the passenger away.
- **An unmarked car,** an ordinary Hearth, comes from behind after 15 seconds and follows for 45, a little to the right and above, so that you can find it with a look behind. While it sees you, the bar empties twice as fast. In a chase its lights go on.
- **When it is empty,** they know who is aboard: Heat 40, a patrol from 130 m away, and no clean bonus. The job goes on. Once you have escaped, half the cover is back, and it does not drop for 30 seconds, so that you can find the road. Without that the next chase began 6 seconds later (played on 1 January 2027).

## Private gardens

First draft, not tested. Numbers are in `content/tuning.json` under `private_gardens`. The five gardens are in the [Halo's sheet](../world/districts/halo.md#private-gardens). They are the only [restricted airspace](gameplay-systems.md#what-raises-heat-0-to-100) placed so far, so Tick's three lines about it can first play in mission 12.

- **Flying into one adds 20 Heat, once,** if a police unit sees it. It counts again only after you have been out for 10 seconds.
- **It reaches 60 m up,** and 5 m below the grass. Further under the lawn is nobody's.
- **You can see the edge** from 150 m: a low line of gold light, never a wall.
- **It does not count during a chase or a search.** Nobody needs to add trespassing by then. In mission 12 you are already at 80.
- **It is off for all of mission 18.**
- **Official lanes are never private.**
- **It does not count where you have been sent.** If your job picks up, stops or drops off inside a garden, that garden is yours until the job ends.
- **A Halo pass does not help.** It gets you through Gate Nine, not over the roses. [Ada's favour](#favours-from-the-help) does.

## Favours from the help

First draft, not tested. Numbers are in `content/tuning.json` under `help`. These are called favours because "tip" already means the passenger's cash.

**Earning one:** give one of [the help](../story/characters-and-story.md#the-help) a lift.

- They pay half the base fare. Bonuses and the cash tip are worked out on the full fare, and experience is unchanged. A perfect 800-mark job would pay 400 + 400, plus the tip.

**Using one:**

- **You choose when.** Switch it on at the job board, and it covers the next job you start, story missions included.
- **The board says when it would not help,** such as Posy's trucks on a journey with no gates.
- **It is spent only when that job is finished.** If the job fails or you leave it, you keep the favour.
- **You hold one at a time.** Before a job that would replace it, the game says so. With two players, each cab holds its own.

| From | Favour |
|---|---|
| **Posy** | The GPS marks trucks within 400 m that would hide you at a gate |
| **Hettie** | One freight lift is waiting and open when you come within 100 m |
| **Teddy** | Roadblocks and police checks within 1 km show on the GPS |
| **Colm** | Street cameras are blind in the Glassline district where you collect your passenger or cargo |
| **Bram** | The passenger loses mood at half the usual rate |
| **Ada** | Private airspace in the Halo is not an offence |

**What blind means:** a blind camera adds no ID and cannot witness an offence. Police, drones and scanner gates still can. The Halo has no street cameras, so Colm's favour does nothing there.

**Ada's favour**, so that it gets used:

- **Taking the Rubbish Out** is the first job offered after mission 13.
- **The Other Duchess** stays on the board for as long as you hold the favour, whatever the Velvet Table think of you. From the council hall, the [Croquet Lawn](../world/districts/halo.md#crown-terrace) gets you out of Crown Terrace without passing a gate.
- **[While the Halo is shut](#rules-added-for-act-4)** you keep the favour, and The Other Duchess leaves the board. Both are back after mission 17, with as much free flight as you want before mission 18.
- **After the ending** there is nobody left to see you, so Ada's jobs earn any one of the other five favours instead. You choose.

**Built since 31 December 2026:** Posy's rides at half the base fare, and her favour. First drafts, not played yet:

- **Where to switch it on:** on the card of a job, on the board or from the radio. The card says whether the favour would help. Posy's helps if the official way passes a gate.
- **Which trucks she marks:** those at least 7 m long and 2.6 m high that will reach a gate on their own lane within 600 m. They are little green trucks on the mini-map.

**No overlap with passengers:** Colm's favour cannot be used with Wren aboard. Her trick also blinds gates and works anywhere, but only while you hold steady.

## Checkpoints

A checkpoint stores position, Heat, ID, mood, health, accessory uses and passenger state. Restarting puts all of that back, with health raised to at least 60%.

## Accessories and damage

- Limited uses refill at the start of each job, and in free flight each time you visit a garage.
- Changes to stats are added together and applied before the formulas in the [flight feel doc](flight-feel.md). No stat goes below 1 or above 10.
- Changes to boost time add up. Boost is never shorter than 1.5 seconds.
- Percentages of the same kind add up, then apply once. Comet's extra second of boost is added before the Long-burn tank's 50%.

### Exact values

Earlier docs described these only in words. All are first guesses.

| Accessory | Value |
|---|---|
| **Grip fins** | Drift turns 1.8 times tighter instead of 1.6, and costs 5% speed instead of 10% |
| **Police radio** | Shows every unit within 1 km, seen or not. Drones notice you from 25% further away |
| **Lift stabiliser** | Dead zones pull 80% less |
| **Decoy sign** | Police chase the fake for 15 seconds |
| **Grapple line** | Reaches 60 m, ready again after 8 seconds. A miss costs 20% of your speed |
| **Pulse horn** | Reaches 40 m |
| **Ejector cushion** | 16 m/s for 0.9 seconds, up or else down. Police within 12 m are thrown away from you as fast |
| **Bug zapper** | Reaches 80 m, through walls too. Bought and fitted in the garage, like the others |
| **Echo map** | Outlines openings within 80 m |

Accessories that cost health never take the cab below 1%.

## Fares in numbers

**Built since 31 December 2026:** Benny, Oriel, the Twins and Big Lull, with everything in the table. First drafts, not played yet:

- **Oriel's jewel** needs a unit that sees the cab. The nearest one flies down after it and sees nobody for those 10 seconds. If it was the only one, the chase becomes a search.
- **The Twins' smoke** hides from behind only, like the Smoke pot.
- **Anders** counts his 45 seconds only during a chase from Heat level 2, then waits for a clear shot at a unit within 120 m. The first shot comes after 45 seconds too.
- **Big Lull's shove** throws the unit away at 30 m/s, and it needs 2 seconds to steady itself. A wall behind it hurts it, as after a ramming.

| Fare | Quirk | Assist |
|---|---|---|
| **Benny** | +5 ID for each hard drop with police within 300 m | None |
| **Oriel** | Scanner gates give double ID | One patrol distracted for 10 seconds |
| **The Twins** | From Heat level 2, Anders disables one unit every 45 seconds, +10 Heat each time | Smoke blocks sight for 4 seconds |
| **Big Lull** | Climbs 30% slower, turns 20% wider, rams 30% harder | Shoves away one unit within 6 m |
| **Sixpence** | A piece of metal sticks every 20 seconds near vehicles. Each costs 3% speed, up to five | Opens one shutter within 100 m |
| **Father Grin** | Two people need help. Refusing costs 15 mood, helping gives 10 | Passes one police check with no ID |
| **Dr. Sorrel** | Shake meter, below | Cloud blocks scans for 8 seconds |
| **Marguerite** | Heat starts at 15 after the first stop, 30 after the second | One unit backs off for 15 seconds |
| **Wren** | Needs 60 seconds of work: below lane speed, turning less than 30 degrees a second | Cameras and gates within 300 m go blind while you hold steady, up to 20 seconds |
| **Nobody** | Destination changes twice | ID returns to 0 each time |
| **Pell** | Double ID in the Halo and Glassline | Lifts one roadblock |
| **Hask** | Heat never below 40 above the Shade | Shows dead zones within 300 m for 15 seconds |

**Compactors** in every rubbish chute open for 5 seconds and shut for 3. Hitting a shut one is an ordinary crash. In the game since 31 December 2026 in all eight, 40 m below the opening, each in its own time: a frame of lamps is green while it is open, and red from a second before it shuts. The jaws never close on a cab that is already between them. A cab that is [carried](flight-feel.md#help-from-the-cab) waits above it, so only a hard drop can hit it. The numbers are `compactor` in `content/tuning.json`.

**Rubbish falls down each chute about once a minute while a cab is near,** in the game since 31 December 2026. The green frame and arrows turn yellow 5 seconds before, and it rattles. Then about 34 crates, cones, pails and bins fall past, at up to 144 km/h, faster than a carried cab, so they overtake it. They are light: being hit costs 1% once, however many hit you, and never wrecks the cab. They only go when the compactor will be open for them. Whoever comes within 140 m of the mouth sets it off, or 15 seconds after the last one. With nobody there it waits, so nobody misses it: the developer did twice on 31 December 2026. The numbers are `rubbish` in `content/tuning.json`. First draft, not tested by the developer.

**The way into a chute is lit:** a green frame around the opening, and on two sides three green arrows that light up one after another, downward. The developer could not find Chute 7 without them. The numbers are `chute_sign`.

**Doors in the alleys** open and shut by themselves, in the game since 31 December 2026. First draft, not tested by playing.

- **All eight closing gaps have one:** Night Deposit, Loading Bay, the Velvet Rope, Swinging Doors, the Revolving Door, the Strainer and the Louvres. How long each is open and shut is `cycle_s` on the map. Between the Trams has no door but a tram, which crosses from one shed to the other. It rings its bell, and waits while somebody is in its way.
- **Lamps on both sides say when:** green while it is open, yellow for the last 1.5 seconds, red while it is shut.
- **Shut, it stops everybody,** also the police behind you. Hitting it is an ordinary crash. It never shuts on a cab or a police car that is in it.
- **A wall reaches about 30 metres over and under each,** so that nobody just flies over it.
- **The Louvres have two windows and the Revolving Door a loading dock,** which open and shut together. Each other alley has its own time. The numbers are `doors` in `content/tuning.json`.

**Washing and awnings** hang across the Laundry Line, the Stall Run, the Tradesmen's Entrance and Under the Flyover. They cost nothing: a cab flies through, they swing and flap. Nobody sees through them, so they hide you from the police as [trees](traffic-police-and-gps.md) do. The numbers are `washing`.

**Side streets** have fronts of their own since 1 January 2027: galleries, pipes and lamps in the style of their layer, and signs with the name of the street. They are solid, and at least 18 m stay free between them. The zigzags and the Sideways Lift have walls of their own in the same way, with 12 m free in a zigzag and about 8 m in the Lift.

**Rooms to fly through** stand in seven alleys, in the game since 31 December 2026: Mrs. Okafor's Kitchen, the Ticket Hall, the Staff Canteen, the Paper Tiger Kitchens, the Tilted Ballroom, the Arcade and the Lily House. First draft, not tested by playing.

- **Each has a house of its own** in the open part of its alley, and its name over both openings. Only Mrs. Okafor has none: it is her home.
- **People look at you,** from 24 metres on. Cooks and dancers step 90 centimetres towards the wall before you get there. Nobody in a room can be hit.
- **Walls, counters, tables and columns are solid.** The clear way is 3.5 to 6 metres wide, as the map says.
- **The hiding place "Kitchen extractor"** is in the Paper Tiger Kitchens. The numbers are `rooms`.
- **The Maze** is no room but a garden on a deck, with hedges 7 metres high. They are solid. A cab can fly over them.

**Shake meter:** 0 to 100, and it explodes at 100, which wrecks the cab. Each 1% of crash damage adds 5, a hard drop 20, drifting 8 a second and boosting 4 a second. It falls by 5 a second.

**Ordinary passengers:** there are eight, and a ninth who waits in the [Sump](../world/districts/sump.md#who-waits-here) after the ending. On that ride Nana, Tick and Dell say nothing at all, from the hail until 10 seconds after the drop-off: no remark on the fare, the pay or the flying, and no job offers. Those lines are dropped, not saved for later. The GPS, the radio and the police carry on. The Nervous flyer calls the police if mood falls below 30. The Chatterbox gives a hint if mood reaches 80.

- **Pay** rises evenly with the distance, from 60 marks at 1 km to 250 at 10 km, plus the tip for mood. The Student always pays 60. There is no bonus for a clean, quick or unscratched ride, and no repairs are taken off.
- **Only the Commuter has a clock.** Being on time adds to the mood, and so to the tip.
- **The Shopper's bags** make the cab climb 15% slower. **The Off-duty officer** makes every offence count as seen, in every place.
- **The Student** forgets the address once, when half of the way is done, and wants to go to another stop. The pay stays.
- **The Tourist's photos** add their 5 ID when the next criminal fare gets in.
- **If they get out, or you are caught or wrecked,** they pay nothing. The usual fine and repairs apply.

**Mood multipliers** for every fare are in `content/fares.json`.

**Crash damage** rises evenly inside each speed band, and reaches the 25% limit at 250 km/h. Hitting a vehicle that gives way does 40% of it.
