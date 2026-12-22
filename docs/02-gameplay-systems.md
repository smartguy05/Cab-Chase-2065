# 02 Gameplay systems

All numbers are untested starting points.

## Flying

Arcade handling, third-person camera behind the cab. The cab hovers and levels itself, so players think about routes instead of staying in the air.

| Action | Gamepad (proposed) | Notes |
|---|---|---|
| Steer and climb/dive | Left stick | Gentle altitude changes |
| Look around | Right stick | |
| Accelerate / brake | Right / left trigger | Full brake becomes a hover |
| Boost | A | 3 seconds from a full tank |
| Hard drop | B | Fast fall, the signature escape move |
| Drift | X | Tight turns around tower corners |
| Go dark | Y, held | Engine and lights off. Glide or perch |
| Accessories 1 and 2 | Shoulder buttons | |
| Look behind | Press right stick | |

**Boost** refills in 10 seconds. Near misses refill it faster, which rewards risky flying.

**Lanes** are visible streams of traffic at set heights. Staying in one at lane speed counts as lawful driving. Leaving one is what gets noticed.

**Lift** is the city-wide field that everything hovers on. It is strong at the top and patchy at the bottom, so the cab feels crisp in the Halo and loose in the Sump. Dead zones make the cab fall until you clear them.

## Two meters: Heat and ID

The police care about two separate things.

- **Heat** is how badly they want to stop you. It comes from how you drive.
- **ID** is how sure they are about who is in the back. It comes from being scanned, seen or given away.

You can have one without the other. Wild flying with an unknown passenger is a traffic chase. Perfect driving with an identified passenger still brings everyone down on you.

**On screen:** Heat is a ring of police lights around the meter. ID is a wanted poster of your passenger that starts as a blur and sharpens as they get closer.

### What raises Heat (0 to 100)

Driving offences count only when **witnessed** by a police unit with a clear view within 300 m, or by a camera.

| Trigger | Heat |
|---|---|
| Leaving a lane | +5 |
| Speeding, per second | +2 |
| Flying against traffic, per second | +4 |
| Hitting another vehicle | +10 |
| Damaging property | +10 |
| Entering restricted airspace | +20 |
| Ignoring an order to stop | +20 |
| Hitting a police unit | +25 |

### Heat levels

| Level | Heat | Response |
|---|---|---|
| Clear | 0–19 | None |
| 1 Watched | 20–39 | A patrol follows at a distance. Drive lawfully and it leaves |
| 2 Pursuit | 40–59 | Patrols chase and order you to stop |
| 3 Hunted | 60–79 | Interceptors join, drones search |
| 4 Locked down | 80–99 | Roadblocks close major routes |
| 5 Everything | 100 | Attacks from above, and named officers take part |

Below level 2, Heat falls by 2 per second while you drive lawfully or are unseen.

### What raises ID (0 to 100)

| Trigger | ID |
|---|---|
| Passing a scanner gate in the open | +25 |
| Drone scan, per second | +8 |
| Street camera, per pass | +5 |
| Police unit alongside, per second | +5 |
| Bystander tip-off at a messy pickup | +15 |
| Passenger acting up (see each fare) | varies |

Larger vehicles, smog and steam block scans. A line of trucks is moving cover.

**At 50, Flagged.** A patrol orders you to pull over for a check.
- *Comply:* you wait 8 seconds and gain 30 ID. If you are still under 100 they let you go and leave you alone for 60 seconds.
- *Run:* +20 Heat for ignoring the order, and the patrol gives chase.

**At 100, Made.** The poster snaps into focus. Heat jumps to at least 60. Even after you escape, any police unit that sees you restarts the chase at 60 until you lower your ID.

### Lowering ID

| Method | Effect |
|---|---|
| Back-alley respray booth | −60, once per job. Must be unseen when you enter |
| Plate flipper accessory | −40, once per job |
| Certain passengers | See their quirks |

**Burned cab:** finishing a job while Made marks the cab. It starts each job at 25 ID until you repaint it.

## Police behaviour

The police are formally the Plumb Airspace Constabulary. Everyone calls them **the Plumbers**, and their units have nicknames to match.

```mermaid
stateDiagram-v2
    [*] --> Clear
    Clear --> Watched: Heat 20
    Watched --> Clear: Lawful driving
    Clear --> Pursuit: Made, or ran from a check
    Watched --> Pursuit: Heat 40
    Pursuit --> Search: Out of sight for 5 seconds
    Search --> Pursuit: Spotted
    Search --> Clear: Search timer ends
    Pursuit --> Busted: Boxed in for 4 seconds
```

| Unit | From | Job | How to beat it |
|---|---|---|---|
| **Wrench** patrol skiff | Level 1 | Follows, scans, bumps | Corners and traffic |
| **Snake** interceptor | Level 3 | Fast in straight lines | Tight alleys and sudden drops |
| **Drip** drone | Level 3 | Searches small spaces, sees heat | Steam, crowds, going dark |
| **Stopper** barge | Level 4 | Blocks a route with a net | Go over, under or through a building |
| **Plunger** heavy | Level 5 | Dives from above to pin you | Watch its shadow and boost clear |

**The Foreman** is the police dispatch AI. It remembers. Hide in the same type of place twice in one job and it sends drones there first. That pushes players to vary their escapes.

## Escaping and hiding

1. **Break the line of sight** for 5 seconds. The chase becomes a search.
2. **Survive the search.** The timer runs from 20 seconds at level 1 to 60 at level 5, adding 10 per level. Hiding makes it run twice as fast.
3. **Heat drops to zero.** If you were Made, you still need to lower your ID.

| Hiding place | Where | Catch |
|---|---|---|
| Join a cab rank | Middles, Glassline | Fails if you are Made |
| Parking tower | Middles, Glassline | One exit |
| Ledge or gantry, going dark | Everywhere below the Halo | Drones can see engine heat for the first 5 seconds |
| Steam vent | Shade | Slowly damages the cab |
| Smog bank | Sump | You cannot see either |
| Underneath a freight hauler | Glassline, Middles | You go where it goes |
| Friendly garage | Unlocked through faction reputation | Costs marks |

## Fares

Each fare brings a **quirk** (a rule for this ride), a **mood** (which sets the tip) and sometimes an **assist** (help you can call on once).

Job types:

- **Getaway:** pickup is already hot.
- **Quiet ride:** pays only if never Made.
- **Errands:** several stops.
- **Package:** fragile, heavy or trackable cargo.
- **Decoy:** get chased on purpose, for a set time.
- **Rush:** against the clock.

## Failing

A job ends if you are boxed in for 4 seconds, the cab is wrecked, or the fare gives up and bails out. You lose the pay, cover repairs or a fine, and can retry at once. Cabs and upgrades are never taken away.

## Money

Currency is **marks**.

| Part of the pay | Amount |
|---|---|
| Base fare | 400 to 3,000, higher for upper layers and tougher clients |
| Clean ride: never Made | +25% of base |
| Quick ride: beat the target time | +15% of base |
| Unscratched: under 10% damage | +10% of base |
| Mood tip | Up to +20% of base |
| Repairs | Subtracted, based on damage |

*Example:* an 800-mark fare, clean, quick and unscratched, pays 800 + 200 + 120 + 80 = **1,200 marks** before the tip.

**Intent:** a player finishing the story with a normal number of side jobs should be able to fully upgrade one favourite cab and partly upgrade another, not own everything. Prices are in the [garage doc](05-cabs-and-garage.md) and need a proper balance pass.

**Reputation** is tracked for each crime faction. It unlocks jobs, safe garages and special parts.
