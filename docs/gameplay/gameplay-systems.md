# Gameplay systems

All numbers are untested starting points.

## Flying

Weighty but forgiving, with a third-person camera behind the cab. The [flight feel doc](flight-feel.md) has the details. The cab hovers and levels itself, so players think about routes instead of staying in the air.

| Action | Gamepad | Keyboard and mouse |
|---|---|---|
| Steer | Right stick, or left stick to the sides | Mouse, or A and D |
| Climb and dive | Right stick, or right and left trigger | Mouse, or Space and Left Ctrl |
| Look around | Hold right stick in, and push it | Hold right click and move the mouse |
| Accelerate / brake (full brake hovers) | Left stick up / down | W / S |
| Boost, while held, 3 seconds from a full tank | Press left stick | Left Shift |
| Hard drop, the signature escape move | B | F |
| Drift around tight corners | X | Q |
| Headlights on or off | Tap Y | L |
| Go dark: engine and lights off, glide or perch | Hold Y | Hold C |
| Tilt the cab onto its left or right side | Hold a shoulder button | Hold V or B |
| Accessories 1 and 2 | Hold D-pad left or right | 1 and 2 |
| Ask the passenger for their assist, or review a job offer when the cab is empty | D-pad down | E |
| Change radio station | Tap D-pad left or right | Z and X |
| GPS on or off | D-pad up | G |
| Roof light: on duty or free flight | Hold D-pad up | T |
| Horn | A | H |
| Look behind | Hold right stick in | Hold R |
| [City map](screens.md#city-map), and from there the job board | View | M |
| Pause | Menu | Esc |

**Every control can be remapped**, on both controller and keyboard. The remapping screen warns about clashes, saves separate layouts for each device, and can reset to these defaults. Vertical controls can be inverted, and holds can be changed to toggles. If going dark is made a toggle, headlights move to a double tap of Y. On-screen prompts always show the player's own buttons.

**Main test controller: Manba One.** It has four programmable back buttons and Hall effect sticks and triggers. The back buttons are set up on the controller itself, so the game should see them as whichever standard button they copy (to confirm on the real controller). Suggested setup: boost, hard drop, drift and passenger assist, so your thumbs never leave the sticks. The game must never *require* back buttons, because most controllers have none.

### Flying with the mouse

Agreed on 27 December 2026 (D103). The developer flew it on 27 December 2026, steep dives and Space alone too, and liked it. **You point, and the cab follows.**

- **Moving the mouse** turns the view. The cab turns, climbs or dives until it faces the way you point, then flies straight.
- **It is no faster than a stick.** The cab turns, climbs and dives at its usual speeds, however fast the mouse moves. The mouse is only more exact.
- **A small mark** shows where you are pointing. It can be at most 60 degrees to the side, 45 degrees up and 80 degrees down from the cab, so the view never loses the cab.
- **Pointing up or down needs forward speed.** At a hover, the mouse only turns the cab. Space and Left Ctrl go straight up and down at any speed.
- **Steep dives:** point more than 45 degrees down and the cab slows its forward speed to match, until it goes almost straight down. It falls no faster than any other dive.
- **Space alone goes straight up.** Without W, the cab brakes to a stop and only rises. With W, it goes forward and up. The right trigger does the same.
- **Keys win.** While you hold A, D, Space or Left Ctrl, that key flies the cab and the mark moves with it. Let go, and the cab carries on the way it faces, and level after Space or Left Ctrl, because those lift the cab without tilting it. One key leaves the other direction to the mouse.
- **Hold right click** to look around without turning. Let go, and the view returns to where you were pointing.
- **Drift and hard drop** work as they do now. In a hard drop, the mouse only steers left and right, and the cab comes out of it level.
- **Settings,** for each player: fly with the mouse or with keys only, mouse speed, and up and down swapped. It starts with the mouse. With keys only, the mouse looks around, as it did before. Mouse speed goes from 10% to 300%. "Upside down" is one switch for the mouse and the keys.
- **Numbers** are in `content/tuning.json`, under `flight.mouse` and `controls`. The mouse turns the view 0.12 degrees for each pixel. The cab turns fully until about a fifth of a second before it faces your way, then eases in.
- **Touching a gamepad** switches to it at once, and moving the mouse switches back.
- **In split screen** one player at most has the mouse.

### Flying with a gamepad

Asked for by the developer on 28 December 2026: the left stick goes forward, back, left and right, and the right stick is like the mouse. They flew it the same day, and called it much better once the view stayed behind the cab.

- **The left stick is W, A, S and D.** Up accelerates, by how far you push. Down brakes, and flies backwards after half a second at a standstill. To the sides it steers, and the mark moves with the cab. The first 20% of a push each way does nothing, so that steering does not also brake.
- **The right stick turns the view, and the cab follows,** like the mouse. Let go, and it keeps the way it has. But a mouse stops with the hand and a stick goes on pushing. When it moved the view as freely as the mouse, the developer could not see where they were going. So it turns the view only as fast as the cab can turn, at most 20 degrees ahead of the nose, and 30 degrees up or 45 down at 40 degrees a second.
- **It forgives a thumb:** it starts over a tenth of a second, ignores a push that is less than 30% of the other way, and levels itself when left within 5 degrees of level.
- **The right trigger goes straight up and the left one straight down,** like Space and Left Ctrl. Without the left stick, the cab stops and only rises.
- **Up and down are swapped on the right stick,** as the developer asked after flying it: push it up to point down, and pull it back to point up. Each player can swap it back on the Remap screen. New players start with `controls.gamepad_upside_down`. The triggers, the left stick and the mouse are not swapped.
- **The shoulder buttons tilt the cab,** left and right, up to 90 degrees. The developer asked for it on 28 December 2026, to squeeze between vehicles and buildings. See [tilting](flight-feel.md#help-from-the-cab). The accessories had those buttons, and are now a hold of D-pad left or right. A tap there still changes the station.
- **Looking around without turning:** hold the right stick in. It looks behind, and pushing it more than halfway while it is held in looks that way instead: left, right or ahead. The cab carries on as it was, and the left stick still flies it. Let go, and the view is back at once. First draft of 31 December 2026, not tested by playing. It took no new button, because none is left.
- **Numbers** are under `flight.stick` in `content/tuning.json`. A half push gives a third of the speed.

### Changing the buttons

First draft, not tested. The screen is described in [screens](screens.md#remap-controls). Numbers are in `content/tuning.json` under `controls`.

- **Every player has their own choices,** and each choice is for one device: buttons, inverted climbing, toggles and the dead zone. They are kept on the computer, apart from the saves.
- **Holding or tapping:** a press of 0.3 seconds or longer is a hold. The second press of a double tap comes within 0.3 seconds.
- **A thumb that slips on the D-pad** presses two ways at once. Then only the one held longest counts, so changing the radio no longer switches the GPS off. A tap there works 0.1 seconds after letting go (`controls.slip_s`).
- **With going dark as a toggle on a shared button,** one tap goes dark 0.3 seconds later, because the game must first see that it is not a double tap.
- **These can be toggles:** accelerate, brake, drift, go dark, look behind and, on the keyboard, looking without turning. The roof light is a switch already.
- **A clash swaps everything on the two buttons.** So headlights and go dark stay together, and so do GPS and the roof light.
- **Esc always pauses,** and cannot be given to anything else, so nobody can lock themselves out. Mouse movement is only for [flying](#flying-with-the-mouse) and looking around.
- **Steering** follows the square of the push: two thirds of the way gives 44% of the turn. The dead zone can be set from 0% to 50%.
- **If an update or a [pack](../production/technical-plan.md#packs-mods-and-extra-content) changes the controls,** everybody keeps the choices that still fit. An action that lost its button gets its default, or a free one. If there are too few, that device goes back to its default buttons.
- **If a controller is unplugged,** the cab lets go of everything, toggles too, and the game pauses. Nothing happens to a player who is using keys and mouse.
- **If the file of choices is damaged,** everybody goes back to the defaults and the game says so.
- **Only buttons that every gamepad has can be chosen,** and keys with a name in `content/text.csv`. Letters that only some countries' keyboards have, such as ö, cannot be used yet.

**Boost** burns only while you hold the button. Let go, and the rest stays in the tank. A full tank lasts 3 seconds and refills in 10. It needs half a second's worth to start, and an empty one needs a new press. In the settings, the hold can be a toggle. Its bar is at the bottom right: orange while it burns, grey with "Recharging" while there is too little for another, blue when there is enough. Near misses refill it faster, which rewards risky flying.

**Lanes** are visible streams of traffic at set heights, marked by [floating lights, arrows and signs](traffic-police-and-gps.md#lane-markers). Staying in one at lane speed counts as lawful driving. Leaving one is what gets noticed.

**Why use a lane?** The developer asked, and the answer was too thin. A lane is for charging, comfort and hiding. Open air is for speed, shortcuts and getting away.

- **Boost refills twice as fast** in a lane, because Lift is strongest there. Charge up on the road, then leave it to spend the boost.
- **Passengers relax.** Only calm flying in a lane cheers them up, so that is where the best tips are.
- **You blend in.** Once the police have lost you, fly with the traffic at its speed and they notice you from much closer only.
- **Some jobs need it.** On a [straight ride](systems-reference.md#cover) the police check whoever does not fly like everybody else.
- **Outside the lanes is not lawful.** It adds no Heat by itself, but Heat does not fall while somebody sees you there. Hovering is fine, and so is the Sump, which has no lanes.

**Lift** is the city-wide field that everything hovers on. It is strong at the top and patchy at the bottom, so the cab feels crisp in the Halo and loose in the Sump. Dead zones make the cab fall until you clear them.

## Visible damage

The cab starts each job with full health, unless you skipped repairs. Damage shows where the hit landed, and it stays until repaired.

| Health | What you see and hear | Effect |
|---|---|---|
| 90–100% | Clean, perhaps a scuff | None. Counts as unscratched |
| 75–89% | Scratched paint, a cracked light | None |
| 50–74% | Dented panels, a crooked bumper, flickering roof sign | None |
| 25–49% | A hanging door, cracked windscreen, sparks, a rattle | Low profile −1, because people notice |
| 10–24% | Smoke, missing panels, one coughing thruster | Low profile −2, and a slight pull to one side |
| 1–9% | Flames, alarms, bare frame | As above, and boost refills at half speed |
| 0% | Wrecked | The job ends |

- **Location matters.** Clip the left side of a tower and the left side crumples. Each cab needs front, rear, left, right, roof and underside damage.
- **Paint is damaged too.** Scratches show bare metal through whatever colour you chose.
- **People react.** Passengers comment, Tick itemises it and Ozzie sighs.
- **Repairs** happen in the garage. You can choose to keep flying a battered cab and save the marks.

## GPS

Every job and every map marker has a turn-by-turn GPS with a choice of voices, and a mini-map stays in the corner of the screen. The [exploration doc](exploration-and-progress.md#gps) covers it in full.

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
| Flying in a lane without lights in the dark, per second. Middles and above | +1 |
| Flying against traffic, per second | +4 |
| Hitting another vehicle | +10 |
| Damaging property | +10 |
| Entering [restricted airspace](systems-reference.md#private-gardens) | +20 |
| Ignoring an order to stop | +20 |
| Hitting a police unit | +25, and [more](#flying-into-the-police) |

### Flying into the police

First draft. The developer asked for higher consequences on 29 December 2026, after a head-on crash that the police forgot within three seconds.

- **It is never only a warning.** Heat goes to at least 40, so the chase starts at once.
- **From 80 km/h,** Heat goes to at least 60: interceptors and drones come too.
- **In a chase** the usual +25 always means at least one level more.
- **They get a good look at you,** so ID rises by 10 while a criminal is on board.
- Only whoever flew into the other is to blame. A nudge from behind is theirs.

The numbers are `heat.police_crash` in `content/tuning.json`.

### Heat levels

| Level | Heat | Response |
|---|---|---|
| Clear | 0–19 | None |
| 1 Watched | 20–39 | A patrol follows at a distance. Drive lawfully and it leaves |
| 2 Pursuit | 40–59 | Patrols chase and order you to stop |
| 3 Hunted | 60–79 | Interceptors join, drones search |
| 4 Locked down | 80–99 | Roadblocks close major routes |
| 5 Everything | 100 | Attacks from above, and named officers take part |

Below level 2, Heat falls by 2 per second while you drive lawfully, which means in a lane or hovering, or are unseen.

### What raises ID (0 to 100)

| Trigger | ID |
|---|---|
| Passing a scanner gate in the open | +25 |
| Drone scan, per second | +8 |
| Street camera, per pass | +5 |
| Police unit alongside, per second | +5 |
| Bystander tip-off at a messy pickup | +15 |
| Passenger acting up (see each fare) | varies |

Larger vehicles, trees, smog and steam block scans. Nobody sees through the crown of a tree, but you fly straight through it. A line of trucks is moving cover.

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
| In the traffic of a lane, at its speed | Where there are lanes | Does not hurry the search. Fails if you are Made or fly fast |
| Join a cab rank | Middles, Glassline | Fails if you are Made |
| Parking tower, or an [open parking garage](traffic-police-and-gps.md#parking-garages) | Middles, Glassline, Halo. Garages everywhere | One exit |
| Ledge or gantry, going dark | Everywhere | Drones can see engine heat for the first 5 seconds |
| Steam vent | Shade | Slowly damages the cab |
| Crowd, going dark | Shade | Scatters if you arrive too fast |
| Smog bank | Sump | You cannot see either, it slows you, and flying fast leaves a trail |
| Underneath a freight hauler | Glassline, Middles | You go where it goes |
| Among trees, standing still | Parks and roof gardens, mostly high up | None in the Shade and the Sump |
| [Hidden garage](traffic-police-and-gps.md#filled-in-while-building-step-25) of a faction | 60 reputation, and nobody may see you go in | Costs 100 marks |

## Fares

Each fare brings a **quirk** (a rule for this ride), a **mood** (which sets the tip) and sometimes an **assist** (help you can call on once).

Job types:

- **Getaway:** pickup is already hot.
- **Quiet ride:** pays only if never Made.
- **Straight ride:** stay on the road, or your cover runs out.
- **Errands:** several stops.
- **Package:** fragile, heavy or trackable cargo.
- **Decoy:** get chased on purpose, for a set time.
- **Rush:** against the clock.

### Ordinary passengers

With the roof light on, ordinary people wave you down from balconies, platforms and cab ranks. They have no idea what sort of cab this is.

| Passenger | What they want | Complication |
|---|---|---|
| **Commuter** | To get to work on time | Quotes the legal route at you |
| **Tourist** | To see the sights, slowly | Takes photos, which add 5 ID to your next criminal fare |
| **Newlyweds** | A smooth ride | Any bump ruins the mood |
| **Shopper** | Home with far too many bags | Heavy cab |
| **Student** | Anywhere, very late, very cheap | Falls asleep, then forgets the address |
| **Nervous flyer** | To be on the ground | Calls the police if you frighten them: +20 Heat |
| **Off-duty officer** | A quiet trip home | Every offence counts as witnessed |
| **Chatterbox** | Somebody to listen | Gives away the location of a hidden thing if you fly well |

- **Pay:** 60 to 250 marks and 100 experience. Quick, low-stakes work between bigger jobs.
- **ID stays hidden**, because they are not wanted. Heat works as normal.
- **They react.** A chase with an ordinary passenger on board is terrifying for them, and a few love it.
- **None of them wait in the Sump.** After the ending, [one person does](../world/districts/sump.md#who-waits-here).
- **Picking one up is optional.** Fly past and nothing happens.
- Some come back. A regular commuter slowly works out what you do for a living. Not built yet.

**How it works in the game,** built on 30 December 2026, with the numbers in `jobs.hail` of `content/tuning.json`:

- **One person at a time waves,** at a [drop-off place](traffic-police-and-gps.md#drop-off-places) or a station that you can see ahead, 90 to 260 m away. An amber arrow hangs above them, and a small one is on your map. Only you see it.
- **Nobody waves** while the roof light is off, during a job, or while the police are after you.
- **Stop beside them** and they get in. They go to a stop, 1 to 10 km away by road. What Nana had just offered goes to the job board.
- **Paid at the door:** a notice, and no page of results. What they pay and what goes wrong is in the [systems reference](systems-reference.md#fares-in-numbers).
- **The Chatterbox's secret** is a question mark on the city map until you find the thing.

### The rival cab company

**Lost Call Cabs.** An idea from the developer on 29 December 2026. Not built, and not all decided.

What was asked for:

- A second cab company that also takes the shady fares. It is the less well known and less popular one.
- Its drivers sometimes turn combative when both cabs want the same fare.
- Its name is annoyingly close to Last Call Cabs, because it rides on the better company's coattails. One letter is different, so its roof sign and its radio calls fool people for a second.
- You keep running into the same few drivers, who have names and grudges.
- When you go to pick up a random fare, there is a small chance that one of them is there. That can lead to a competition, a fight or something like it.

**Suggested, to be agreed before it is built:**

| Part | Suggestion |
|---|---|
| **When** | Ordinary passengers and random side jobs only. Never a story mission, and never during a chase |
| **How often** | About 1 pickup in 12, and never two in a row |
| **Race** | The usual one. Both cabs head for the same fare, and whoever lands first gets it |
| **Bidding** | You both arrive together. The passenger picks the cab with the better reputation, or the lower price |
| **Fight** | The rare one. The rival rams and blocks you, and may chase you after the pickup to scare the fare away. No guns, because [nobody in the cab shoots](../overview/plan-and-decisions.md#settled-decisions) (D8). You bump back, squeeze through a gap, use a gadget or lead them to the police |
| **Winning** | The fare, a small tip and some reputation. Beat the same driver often enough and they leave you alone |
| **Losing** | You lose that fare and nothing else. Another one is never far away |
| **Police** | Ramming in view of the police raises Heat for whoever did it, so a fight can turn into a chase for either of you |

**Its look, a first draft:** a cheap copy of the Hackney. The yellow is a little too green, the squares of the checkered stripe are too big, and the roof sign says LOST CALL in nearly the same letters. The slogan is "You called. Probably." A passenger sometimes gets into the wrong one by mistake.

**The people, a first draft:**

| Who | What they are like | What they usually do | The grudge |
|---|---|---|---|
| **Dale Morrow** | Driver. Tells anyone who asks for Dell Marrow that they have the right cab, more or less | Race | Has been getting your parking fines for years |
| **Penny Under** | Driver. Asks what you charge, then says one mark less | Bidding | You once made her pay full price for something, and she brings it up |
| **Biscuit** | Driver. Enormous, softly spoken and sorry about all of this | Fight | You dented the cab. It was already dented |
| **Granny Quince** | Runs the company by radio, and is nobody's granny | Shouts at the other three | Applied for Nana's job once |

**Not in the main story.** The developer decided this on 29 December 2026: they are there for fun, at random pickups. A story of their own may come later as [extra content](../overview/plan-and-decisions.md#reach-goals).

**Still open:** voices for the four, who each need [one of their own](../audio/voice-casting.md).

## Failing

A job ends if you are boxed in for 4 seconds, the cab is wrecked, or the fare gives up and bails out. You lose the pay, cover repairs or a fine, and can retry at once. Cabs and upgrades are never taken away.

## Difficulty

| | Easy ride | Standard | Hard fare |
|---|---|---|---|
| Heat and ID gain | −25% | Normal | +25% |
| Search time | −30% | Normal | +30% |
| Damage taken | −30% | Normal | +20% |
| Time to be boxed in | 6 seconds | 4 seconds | 3 seconds |

It can be changed at any time, and does not affect pay, rewards or achievements.

**Checkpoints:** each story mission saves one when its main chase begins. After a failure you choose to restart there or from the beginning. Longer missions, such as 17 and 18, have more than one. Side jobs have none.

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

**Intent:** a player finishing the story with a normal number of side jobs should be able to fully upgrade one favourite cab and partly upgrade another, not own everything. Prices are in the [garage doc](cabs-and-garage.md) and need a proper balance pass.

**Reputation** is tracked for each crime faction. It unlocks jobs, safe garages and special parts.
