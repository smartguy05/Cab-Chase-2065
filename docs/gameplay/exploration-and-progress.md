# Exploration and progress

Numbers are untested starting points.

## GPS

Every trip has a GPS that shows the "correct" way to go. It behaves like a real one: it gives directions, and when you ignore them it works out a new route.

**The official route is not the clever route.** It uses legal lanes, which means it passes scanner gates and cameras. Following it keeps Heat low and lets ID creep up. Knowing when to leave it is the skill the game teaches.

| Part | How it works |
|---|---|
| **Route ribbon** | A soft line in the air ahead, following legal lanes, with arrows at turns |
| **Height** | A floor counter with your floor and the target floor. The ribbon tilts to show climbs and drops |
| **Mini-map** | Always in the bottom left corner. Shows nearby lanes, the route and known police, with traffic above and below drawn differently. A strip beside it shows your height |
| **Voice** | Reads directions: "In 300 metres, descend to floor 420." Choose from the list below |
| **Arrival time** | Updates as you fly |

**When you leave the route:**

1. You are off route after 3 seconds away from the ribbon. The voice says so once.
2. A new official route appears within 1 second, starting from where you are and the way you are facing.
3. It asks for a U-turn only if there is no reasonable way forward.
4. If you turn off again before you have settled on the new route for 20 seconds, the voice stays quiet and just updates the line. After five times in a row it also stops giving directions until you settle.

**Unofficial routes:**

- The GPS never suggests a shaft, chute, alley or freight lift, even one you have used many times.
- If you take one, it adapts. While you are inside it shows "No road data", then finds a new route when you come out.
- Once [discovered](screens.md#city-map), shortcuts are drawn on the **city map** for you to study, but never in the directions.

**During a chase** the GPS keeps going. It does not know about roadblocks unless you fit the Police radio accessory.

**In the Sump** there is no coverage. You get a compass arrow, a distance and a floor difference.

**Voices.** None are story characters. Each has its own way of saying the same few lines:

| Voice | Character | When you ignore it |
|---|---|---|
| **Standard** | Calm and neutral. The default | "Finding a new route." |
| **Executive** | Expensive, slightly disappointed | "As you wish." |
| **Night Shift** | Tired, friendly, on a third coffee | "Sure. That works too." |
| **Old Hand** | A retired cabbie who knows better ways and is not allowed to say so | "I didn't see that." |
| **Budget** | A cheap robot with terrible pronunciation | "Re. Cal. Cue. Late. Ing." |

Tick still explains Heat and ID, but leaves directions to the GPS.

**Settings:** voice choice and volume, ribbon on, faint or off, and mini-map size.

## Free flight

Switch off the roof light and you are off duty. No fare, no timer, the whole city.

- Available from the end of mission 1, any time you are not on a job, in every layer you have opened. See [opening the layers](../world/city.md#opening-the-layers).
- **A story mission never starts by itself.** It waits on the job board until you take it, so there is free flight between every two missions, for as long as you like. No mission may run straight into the next.
- **Heat works as normal.** Fly badly in view of the police and they chase you. ID is hidden, because there is nobody in the back.
- Being caught costs a fine. If the cab is wrecked it explodes, and you are [back where you were](flight-feel.md#filled-in-while-building-step-23) with a repair bill.
- Set your own markers, and the GPS will guide you to them.
- Switch the light on to go back to work from wherever you are.

### Job offers

1. Nana calls on the radio with one line about the job. A small card appears beside the mini-map.
2. **Press the review button** (D-pad down, or E) and the whole world pauses, so reading cannot cause a crash.
3. The review screen shows the fare and their quirk, pickup, drop-off, layers crossed, pay, and expected police interest.
4. **Accept, decline or save for later.** Then the world goes on at once, exactly as it was. The developer took out a 3-second countdown on 30 December 2026.

- An offer you do not review waits 30 seconds, then moves to the job board. Nothing is lost by ignoring it.
- Declining has no penalty.
- No offers arrive during a chase.

## Route lessons

Each important route appears in the story, then opens a short optional lesson of 2 or 3 minutes. The teacher says why it matters as well as how it works.

| Route | First seen | Teacher | Why it matters |
|---|---|---|---|
| **Rubbish chutes** | Mission 3 | Astrid Lindqvist | The quickest way out of the Middles. Interceptors will not follow |
| **Freight lifts** | Mission 5 | Sixpence | Changes your floor while you are hidden |
| **The Overflow** | Mission 7 | Dr. Sorrel | Falling water blocks scans, so it protects a high ID. There is room for a cab behind it, all the way down |
| **The Drop** | Mission 9 | Ozzie Fen | Four layers in seconds, but the top is watched |
| **Gate Nine** | Mission 12 | Father Grin | The only legal way into the Halo, and how to bluff it |
| **Service spine** | Mission 18 | Tobias Hask | Bottom to top with no police at all |

**How a lesson works.** First draft, not tested. The teacher rings you, once the route has been in the story, and you can take it whenever you like. There is no fare, no Heat and no ID. If you wreck the cab you can start it again. A lesson is not offered while its route is shut. All six are in `content/lessons.json`, with their lines in `content/script/lessons.csv`.

**After the ending nobody guards Gate Nine,** so Father Grin's lesson changes there. The practice stays the same, and **The Knowledge** can still be earned.

Finishing a lesson gives experience and marks the route on the city map.

## Hidden things

There are 109, in seven sets. Each set tells a small story, and finishing one gives a unique reward.

| Set | Number | Where | Finish the set to earn |
|---|---|---|---|
| **Missing Nodding Dogs** | 25 | Five in each layer. They fell off dashboards all over the city | A nodding dog that reacts to your driving |
| **Line 9 Records** | 20 | Along the path the tram fell, and in Ascendant's offices | An extra scene at the memorial, and a tram paint job. See below |
| **Missing Cats** | 15 | Ledges and balconies. Hover gently and they jump in | A cat asleep on the back shelf |
| **Old Street Signs** | 12 | The Sump and lower Shade | A map of the city that was there before |
| **Pirate Boosters** | 10 | Rooftops and masts, one for each radio station | Each one lets you hear its station everywhere |
| **Murals by Brolly** | 9 | Walls of the Sump, beside its routes. [See below](#murals-by-brolly) | Not decided |
| **Daredevil Gaps** | 18 | Tight flying challenges, everywhere | Stunt trails for your boost |

**Finding them:** a faint sound and a glint when close, hints from passengers and radio hosts, and a count for each district on the map. Things in a layer you have not opened are listed as "not yet". Exact locations are never shown on the map at first. A rank reward adds search areas for the last few.

### Murals by Brolly

Added on 30 December 2026, because the developer wants graffiti to be one of the treasures. The name, the number and the subjects are a first draft.

- **One street artist painted nine large murals** in the Sump, 12 m wide. Nobody knows who Brolly is. **Every mural has a small turquoise umbrella hidden in it,** so you can tell them from the ordinary graffiti around them.
- **They are** The Star Sweeper, King Rat, The Moth Tram, High Water, The Eye That Weeps, Moon Cat, Dressed for Dinner, Eight Umbrellas and Something Grows.
- **To find one, look at it:** from within `achievements.finds_within_m`, in front of it, with nothing in the way. You need not stop. The paint glows a little.
- **Each gives experience** like every hidden thing, and the last one the achievement **Wet Paint**. Progress shows how many you have.
- **Idea for the reward, not decided:** Brolly paints your cab.
- They are in `content/map/places.json`, with the way they face and their number on the picture sheet. A test checks that each is on a real wall that can be seen.

### Dogs, cats, signs and boosters

These four sets are in the city since 30 December 2026: 62 things. The numbers are `finds` in `content/tuning.json`. A test flight collected every one of them on 1 January 2027. Until then the five on landmarks, such as the dog on the tiger's nose, could not be taken, because the game counted the plain box round a landmark as a wall.

- **Until the real districts are built, each is on the nearest wall or roof** to its place on the map that a cab can get to. The dog and the cat sit on a small shelf, and a booster is a mast with a red lamp.
- **A turquoise glint every 2.6 seconds** from up to 140 m, with a small bell when you are nearer than about 85 m.
- **To take one, fly up to it,** within 12 to 14 m. Dogs, signs and boosters allow a fair speed. **Cats want less than 25 km/h.** Dogs and cats jump into the cab. Signs and masts stay where they are.
- **Each player finds their own,** and sees only what they have not found yet.
- **Progress lists each set.** The rewards for a whole set are not built yet. Each booster works by itself: from then on its [station](../audio/radio-voice-and-sound.md#radio-stations) is clear at every height. With two players, what one has found counts for both, as they share a radio.

**Still to come:** Line 9 Records, which wait for the story.

### Daredevil Gaps

All eighteen are in the game since 1 January 2027. First draft, not tested by playing. The numbers are `gaps` in `content/tuning.json`.

- **Over the pan, under the beam:** through the left pan of the Big Scale, between its rods.
- **Through the Big Wheel:** between two spokes, with at least 1.1 metres to each.
- **Between two passing trams:** in the Star, at the moment when one is on each side. Waiting there for them counts.
- **Through the hole Line 9 left:** 80% of the Line 9 Gap at one go, without dropping below 80 km/h.
- **Vault Alley at full speed:** the same there, without dropping below 120 km/h. For both, up to 18 metres above or below the way still counts.
- **Down the throat of the Organ:** between its two banks of pipes, which are 5.5 metres apart.
- **Under the tiger:** between the front and back legs of the Paper Tiger.
- **Chute 7 into the Big Pipe:** the last 60 metres of the chute and the first 60 of the pipe, without dropping below 40 km/h. The cab is [carried](flight-feel.md#help-from-the-cab) through both, so just do not brake.
- **Between the washing poles:** 80% of the Laundry Line at one go, without touching a sheet and without dropping below 40 km/h. Flying more than 4.5 metres above or below the way does not count.
- **Through the Steam Stacks, in and out:** through the row of twelve chimneys from side to side, from one end to the other. Begin in one of the first three openings, finish in one of the last three, and leave out at most two at a time. No slower than 20 km/h.
- **In and out of the Louvres:** in at one window and out at the other before they shut, at 40 km/h or more.
- **Through both light smiles:** the last 50 metres before the Three Smiles and the first 50 after them, from the west, without dropping below 40 km/h. Not through the one with the gold tooth.
- **Straight through the store:** 80% of the Revolving Door at one go, without dropping below 50 km/h. That is through the loading dock and the revolving door, in either direction.
- **Under the tail of the Whale:** between the raised tail and the lawn, from side to side.
- **Under the Balance bridge:** within about 10 metres under it, with the cab tipped right onto its side. The plan said upside down, but a cab only tips to 90°.
- **Through the turning Wheel:** between two of its six spokes, with at least 1.1 metres to each.
- **Past the chandelier:** under the middle one in the Tilted Ballroom.
- **Through the Kiss:** under the place where the two towers touch.
- **All that are a single opening need 40 km/h or more.** Nobody is daring who creeps through.
- **Each gives experience** like every hidden thing. Progress shows how many you have.
- **The reward for the whole set** is three trails for the boost. You choose one under Looks in the garage. See [Looks](cabs-and-garage.md#looks).
- **A small mark** hangs at each one until you have done it: two orange arrows, one over the other. You see it from 180 metres, and only you do. It says that something is possible here, and not what.

### Line 9 Records

Twenty pieces of evidence about the tram crash. They add to the main story for players who look, and nothing essential is locked behind them. There are five groups of four. A group appears only once the story has reached that point, so nothing is spoiled.

| Group | Appears after | What you find | What it reveals |
|---|---|---|---|
| **The passengers** | Mission 1 | A lunchbox, a child's drawing, a work badge, a last message home | Who was on board. The crash stops being a number |
| **The night** | Mission 4 | The cab recorder, a lift gauge log, a platform camera still, a witness note | The lift failed four seconds *before* Dell touched the brakes |
| **The inquiry** | Mission 8 | A page missing from the report, two versions of one graph, a payment, Varga's own doubts in a margin | Somebody changed the evidence before Varga saw it |
| **The test** | Mission 10 | A test order, a schedule, an invoice for key 73 and its access codes, with the name torn off, an evacuation plan nobody used | Ascendant chose Line 9 because it was the cheapest route to lose |
| **The warning** | Mission 15 | Three memos from Hask and one reply from Roe | They were told exactly what would happen |

- Each can be read again from the garage. Dell says a line about each one. The words on the records are only read, never spoken.
- **Dell's line waits until they are alone** and nobody is chasing. Then everything else stays quiet for 8 seconds, so that Tick does not joke over it.
- **The game never stops for a record.** It shows on that player's half of the screen, and goes into their case file.
- **Dell does not work it out.** The times on “The night” records give it away to a player who compares them, and nobody in the game says so. Dell explains each one away until mission 8. **Between missions 8 and 10 Dell reads it and says nothing,** because the excuses have stopped working. The 8 seconds of quiet still happen. If you find one after mission 10, Dell has a different line, because they know.
- They are in `content/records.json`. First draft, not read aloud.
- **“The warning” waits until Hask has spoken.** In mission 15 he tells Dell that he wrote three times, and nobody should have read the letters before that.
- Any record you find gives the next one in its group, so the order always makes sense.
- **Finding all 20** opens a scene at the Tramway Cross memorial. Alone, Dell takes back the lunchbox, the drawing, the badge and the telephone. It can be done at any time, before or after the ending.
- **There are two chances to find “The warning” before mission 18:** after mission 15, and after mission 17. Two of the four are in the Halo, which is [shut in between](systems-reference.md#rules-added-for-act-4). Mission 17 leaves you there with the doors open, right beside one of them. `content/check_data.py` checks that every record has two chances.
- **If you have all 20 before mission 18,** each [ending](../story/characters-and-story.md#the-two-endings) gains one line. In the council hall Dell puts Hask's letters on the table. After the quiet deal, Dell burns their own papers too. Neither changes the vote or the offer.

## Experience and driver rank

Everything you do earns **experience**, which raises your driver rank from 1 to 20.

| Source | Experience |
|---|---|
| Story mission | 1,500 |
| Side job | 500 |
| Route lesson | 500 |
| Hidden thing | 200 |
| Ordinary passenger | 100 |
| Finishing a set | 1,000 |

Going up from rank *n* costs 400 × *n*, so reaching 20 takes 76,000 in total. The story, lessons and every hidden thing add up to 56,000, and about 40 side jobs cover the rest.

Rank unlocks special accessories and one special cab, along with looks and conveniences. The accessories are described in the [garage doc](cabs-and-garage.md#rank-rewards).

| Rank | Reward |
|---|---|
| 3 | Custom roof sign text |
| 4 | **Ghost lights** accessory |
| 5 | [Second paint slot](cabs-and-garage.md#looks) on each cab |
| 8 | Garage discount, 5% |
| 9 | **Wall clamp** accessory |
| 10 | [Search areas](screens.md#search-areas) for hidden things on the map |
| 12 | Choose where you start free flight, in any open layer |
| 13 | **Echo map** accessory |
| 15 | Garage discount, 10% |
| 17 | **Second wind** accessory |
| 20 | **The Niner** cab, and the "Legend of Last Call" gold meter and paint |

Other ranks give [paint and horns](cabs-and-garage.md#looks).

**The discount** is on everything sold in the garage: cabs, upgrades, slots, accessories and paint. Repairs cost the same for everybody.

**Built so far:** side jobs earn experience, and jobs done before it counted were added. The discounts, the second paint slot, the search areas, the [free choice of where to start](screens.md#city-map), The Niner, the roof sign and the looks of the ranks work, but not the gold meter. The four accessories are yours at their rank, but the garage does not show them until they do something. The other rewards are not built. *How you're doing* on the pause screen shows rank, jobs, districts, reputation and achievements.

## Achievements

Thirty-one, stored in the game itself and copied to Steam when it is running there. The game works fully without Steam. None can be missed permanently: missions can be replayed, including both endings.

**Built so far,** in `CabDeeds`: eighteen of them. They are Long Way Down, Threading It, Wrong Way, Rust Bucket, Smooth Operator, the six for the police, Local, and one for each whole set of hidden things except the Line 9 records. The others wait for the story, the records, the route lessons and flats. Up to 2 seconds away from the oncoming lane do not end Wrong Way. A crash begins it again. Numbers are in `achievements` in `content/tuning.json`.

| Group | Achievement | How to earn it |
|---|---|---|
| Story | **First Fare** | Finish mission 1 |
| Story | **Regulars** | Finish Act 2 |
| Story | **Load-Shedding** | Finish Act 3 |
| Story | **All the Way Up** | Finish the story |
| Story | **On the Air** | See the broadcast ending |
| Story | **Name Cleared** | See the quiet ending |
| Story | **Strange Company** | Drive Inspector Varga |
| Story | **Everybody Rides** | Carry all 12 fares |
| Driving | **Showboat** | Beat Tolliver down the Drop |
| Driving | **Not a Scratch** | Finish a story mission with no damage |
| Driving | **Long Way Down** | Go from the Halo to the Sump without stopping |
| Driving | **Threading It** | Get 25 near misses in one job |
| Driving | **Wrong Way** | Fly against traffic for 30 seconds without a crash |
| Driving | **Rust Bucket** | Finish a job with under 10% health |
| Driving | **Smooth Operator** | Earn the full tip from Madame Oriel |
| Driving | **Excuse Me** | Fly through somebody's flat |
| Police | **Just Another Cab** | Finish a job without reaching Heat level 1 |
| Police | **Ghost** | Finish 10 jobs in a row without being Made |
| Police | **Everything They've Got** | Escape from Heat level 5 |
| Police | **Hard to Find** | Use every kind of hiding place |
| Police | **Nothing to See Here** | Pass a police check and leave with 90 ID or more |
| Police | **New Coat** | Go from Made to under 50 ID in one job |
| Exploring | **Good Dogs** | Find every Nodding Dog |
| Exploring | **Line 9 Remembered** | Find every Line 9 record |
| Exploring | **Cat Bus** | Find every missing cat |
| Exploring | **Street Smart** | Find every old street sign |
| Exploring | **Full Dial** | Find every pirate booster |
| Exploring | **Mind the Gap** | Clear every Daredevil Gap |
| Exploring | **Wet Paint** | Find every mural by Brolly |
| Exploring | **The Knowledge** | Finish all six route lessons |
| Exploring | **Local** | Visit all 13 districts |
