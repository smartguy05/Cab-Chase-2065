# 13 Systems reference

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
| Smog or steam | Nothing sees past 60 m |
| Going dark | 40 m for eyes. No limit change for heat until 5 seconds pass |
| In a hiding place | Not seen unless a unit comes within 15 m |

**Witnessed** means at least one watcher can see the cab at the moment of the offence.

**Order of effects:** add up all bonuses and penalties to range, apply them once, then check line of sight. The same order is used for Heat and ID gains.

## Heat and ID details

- Both are 0 to 100, with decimals kept and whole numbers shown.
- **One crash is one offence.** Hits on the same object within 1 second count once.
- **Pressure:** while police can see you during a pursuit, Heat rises by 10 every 30 seconds, so a chase cannot stay easy forever.
- **Search:** starts after 5 seconds unseen. Heat is frozen during the search and drops to 0 when it ends. Being seen again returns to pursuit at the same Heat.
- **Made:** set when ID reaches 100, cleared when it falls below 100. While Made, any sighting starts a pursuit at 60 Heat or higher.
- **Flagged:** happens once each time ID rises past 50. Falling below 50 resets it.
- **Nobody:** changing face sets ID to 0 and clears Made.
- **Traffic cannot be blamed on you** unless you touched it.
- **Free flight and ordinary passengers:** ID is not tracked at all.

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
| Smooth lawful flying, per 10 seconds | +2 |
| Escaping a pursuit | +10 |
| Arriving inside the target time | +10 |

- **Tip** = mood ÷ 100 × 20% of base pay.
- **At 0** the fare bails out and the job fails. A warning line plays at 20.
- Each fare has their own multipliers. Benny hates hard drops (× 3). Oriel hates crashes (× 2). The Twins enjoy being chased (it adds mood instead).

## Money

**Side job base pay** = (400 + 100 for each km of the official route + layer bonus) × job type, up to 3,000.

| Highest or lowest layer | Bonus | | Job type | Multiplier |
|---|---|---|---|---|
| Shade or Middles | 0 | | Quiet ride | 1.0 |
| Glassline | 200 | | Decoy | 1.1 |
| Sump | 200 | | Package, Rush | 1.2 |
| Halo | 500 | | Getaway | 1.3 |
| | | | Errands | 1.4 |

*Example:* a 4 km getaway in the Glassline pays (400 + 400 + 200) × 1.3 = 1,300.

**Story mission base pay**

| 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 |
|---|---|---|---|---|---|---|---|---|
| 400 | 600 | 800 | 800 | 900 | 1,000 | 1,100 | 1,000 | 1,200 |

| 10 | 11 | 12 | 13 | 14 | 15 | 16 | 17 | 18 |
|---|---|---|---|---|---|---|---|---|
| 1,300 | 1,400 | 2,000 | 0 | 0 | 1,200 | 1,500 | 1,800 | 3,000 |

That is 20,000 across the story. Missions 13 and 14 pay in reputation. With bonuses and about 40 side jobs, a player earns roughly 60,000 before repairs. One cab fully upgraded with an extra slot costs 32,500, which leaves enough for a second cab and some parts.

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

Everyone can buy other accessories from the start.

## Job rules

- **Pickup:** hover within 6 m of the marker, under 10 km/h, for 1 second.
- **Drop-off:** the same. Not possible during a pursuit, unless the mission says so.
- **Passenger assist:** once per job.
- **Target time** for side jobs: official route at lane speed, plus 10%.
- **The job board** holds six offers and refreshes when you finish one or after 10 minutes.

## Checkpoints

A checkpoint stores position, Heat, ID, mood, health, accessory uses and passenger state. Restarting puts all of that back, with health raised to at least 60%.

## Accessories and damage

- Limited uses refill at the start of each job, and in free flight each time you visit a garage.
- Changes to stats are added together and applied before the formulas in the [flight feel doc](11-flight-feel.md). No stat goes below 1 or above 10.
- Changes to boost time add up. Boost is never shorter than 1.5 seconds.
- Percentages of the same kind add up, then apply once. Comet's extra second of boost is added before the Long-burn tank's 50%.
