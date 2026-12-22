# 16 Technical plan

How the game is put together. Written so that it holds for Unreal, with notes for Godot if the [engine test](09-art-production-and-steam.md#the-engine) fails.

## Principles

1. **Numbers and words live in data files, not code.** Story and map work can then continue separately while the game is being built.
2. **Text over clicking.** Game logic is written in code (C++ in Unreal, GDScript or C# in Godot), because it can be compared, reviewed and written by Claude. Visual scripting is only for effects and screen layouts.
3. **One system, one job.** Systems talk through events, such as "cab damaged" or "Heat level changed".
4. **Never assume one player.** Anything about a player belongs to that player, never to the game as a whole.
5. **Build for the Steam Deck from day one.**

## Systems

| System | Does | Needs |
|---|---|---|
| **Input** | Actions, remapping, device pictures | |
| **Flight** | Movement, lift, boost, drift, drop, going dark, tuck | Input |
| **Camera** | Following, comfort options, split screen | Flight |
| **Damage** | Crash strength, six areas, stages | Flight |
| **City loading** | Brings parts of the city in and out | |
| **Route network** | Lines, closures, searches | City loading |
| **Traffic** | Vehicles at three distances | Route network |
| **GPS** | Routes, directions, mini-map | Route network |
| **Senses** | Who can see whom | |
| **Heat and ID** | Both meters, Flagged, Made | Senses, Damage |
| **Police** | Units and the Foreman | Heat and ID, Route network |
| **Hiding** | Hiding places, search timer | Police |
| **Passengers** | Quirks, mood, assists | Flight, Heat and ID |
| **Jobs** | Offers, pickup, drop-off, pay | Passengers, GPS |
| **Missions** | Steps, triggers, checkpoints | Jobs, Dialogue |
| **Dialogue** | Lines, subtitles, priorities | |
| **Radio** | Stations, breaks, news choice, signal range | Dialogue |
| **Garage** | Cabs, upgrades, accessories, paint | Economy |
| **Economy and progress** | Marks, reputation, experience, unlocks | |
| **Hidden things** | Placement, sets, Line 9 Records | City loading |
| **Achievements** | Game events to achievements, then to Steam | |
| **Time and weather** | Clock, light, rain, smog | |
| **Saves** | Everything that must be remembered | All |
| **Screens** | Everything in the [screens doc](15-screens.md) | All |

**Who talks when several want to:** mission lines, then police warnings, passenger, Tick, GPS, radio. A lower one waits or is dropped. GPS turns are never delayed by more than 2 seconds.

## Shared measurements

- 1 unit in data files is 1 metre. Code converts if the engine uses something else (Unreal uses centimetres).
- Position is **x** (east), **y** (north), **z** (up), in metres. Zero is the centre of the city at the original ground. The city runs from −2,500 to 2,500 across, and 0 to 3,500 up.
- Floor = z ÷ 3.5, rounded down.
- The city is divided into blocks of 250 × 250 × 175 m (50 floors), named by position, such as `B_+03_-02_08`.

## City loading

- Blocks load by distance in **all three directions**. Unreal's standard tools are designed mainly for flat worlds, so check how they handle height during the engine test, and be ready to control loading ourselves.
- A cab in a hard drop covers a block in about 2 seconds. Blocks below load first when falling, at least 4 seconds ahead.
- Three levels of detail: full to 400 m, simple to 1.5 km, and outline shapes beyond that.
- Each split-screen player loads their own surroundings, inside the smaller play area.

## Speed budget

| | Your computer | Steam Deck |
|---|---|---|
| Target | 60 frames a second, 16.6 ms each | Goal of 60 frames a second, 16.6 ms each. 30 is acceptable, 33.3 ms each |
| Drawing | 10 ms | 22 ms at most, 10 ms for the goal |
| Game logic | 5 ms | 9 ms at most, 5 ms for the goal |
| Graphics memory | 6 GB, leaving room for the system | 4 GB of shared memory |
| Game memory | 8 GB | 6 GB |
| Size on disk | Under 40 GB | Under 40 GB |

Flight runs at a fixed 60 steps a second whatever the frame rate, so the cab handles the same everywhere.

## Data files

Everything below is made in phase 1 and read by the game. Plain JSON or CSV text.

| File | Holds |
|---|---|
| `content/cabs.csv` | Stats, slots, prices, sizes, repair cost |
| `content/accessories.csv` | Type, effects, uses, price or rank |
| `content/tuning.json` | Every number in the [systems reference](13-systems-reference.md) and [police doc](14-traffic-police-and-gps.md) |
| `content/fares.json` | Quirk, assist, mood multipliers, voice |
| `content/missions/M03.json` | One for each mission |
| `content/jobs.json` | Side job templates |
| `content/script/*.csv` | Every spoken line |
| `content/radio.json` | Stations, ranges, playlists, when each news piece plays |
| `content/map/districts.json` | Position and size of each district |
| `content/map/routes.json` | The route network |
| `content/map/mission_trips.json` | Provisional mission stops, only for checking the map |
| `content/map/places.json` | Pickups, hiding places, cameras, gates, garages, hidden things |
| `content/achievements.csv` | ID, name, text, rule |

**Alleys:** `via` lists the bends between the two ends. `min_width_m` is the narrowest point, `type` is the kind of alley, `cycle_s` is how long a closing gap stays open and shut, and `dead_end` marks a way that stops. A point with `joins` is an opening partway along that lane. Openings are not junctions, so traffic and GPS ignore them.

**Hidden things:** `set` names the set. Records have a `group`, boosters a `station`, and gaps a `gap` describing the challenge. A hiding place of kind `hauler` moves along its `line`.

**Free routes:** a line with a speed limit of 0 has no legal speed. An `open` of false means closed until the story or a mission opens it. Line positions are the middle of the route, and curves are added when the area is built.

**Rules:** IDs never change once used. Text is UTF-8. A checking script runs on every change and reports missing IDs, broken links between files and numbers out of range.

**Mission files:** missions 1 to 4 are in `content/missions/`. Steps run in order. Each finishes, then the next begins.

| Step type | Finishes when |
|---|---|
| `scene` | The pictures end or are skipped |
| `pickup`, `dropoff` | You hover as in the [job rules](13-systems-reference.md#job-rules) |
| `stop` | You hover for `hold_s` with the passenger on board |
| `reach` | You arrive at `place`, or at one of `any_of` |
| `follow_route` | The same, with the GPS route shown strongly. Leaving it is allowed |
| `pass_gate` | You are past `gate`, seen or not, or you went round it |
| `fall` | You come out of the bottom of the chute or shaft |
| `escape` | The search ends |
| `lose_tail` | You stay `beyond_m` away for `seconds`, or `ends_after_s` runs out |
| `survive` | `seconds` pass. With `while_heat_level`, the clock runs only at that level with police in sight |
| `visit_all` | You have hovered `hold_s` at every one of `places`, in any order |
| `load`, `deliver` | As `pickup` and `dropoff`, for cargo |
| `event` | At once. With `after_s` or `after_m`, it waits that long into the journey first |
| `keep_tail`, `collect`, `race`, `police_check`, `protect`, `choose`, `change_destination` | For later missions |

| Field | Meaning |
|---|---|
| `police` | The most units during this step and until the next step that sets it. It replaces the normal numbers for the current Heat |
| `police_mode` | `patrol` minds its business, `follow` tails you, `scan` tries to get alongside. Without it, they chase |
| `spawn_m` | How far away they appear |
| `spawn` | Traffic to add, such as trucks to hide behind |
| `lift` | A temporary change to lift strength |
| `suggest`, `suggest_after_s` | Hiding places marked if the player has not found one in time |
| `teaches` | Prompts to show if the player has not done this before |
| `target_time_s` | Counted from the first pickup |

**Side jobs:** `content/jobs.json` has the steps for each type once, and each template fills in the parts that start with `$`. `stops:middles` means every passenger stop in that layer. The game picks a journey that is open and between 1 and 10 km.

**Script files:** one CSV for each mission in `content/script/`. `step` says when, with `any`, `fail` and `bonus` for lines not tied to one step. `trigger` says what sets it off: `start` and `end` play in order, and the others play if that thing happens. No line repeats in one attempt.

**Lines used anywhere** are in `radio.csv`, `common.csv`, `passengers.csv`, `gps.csv` and `gps_numbers.csv`, with the same columns. Here `step` is the part of the game, such as `heat` or `news`. `content/radio.json` lists stations, advertisers and breaks. Priorities are in the [Act 1 script doc](22-act-1-script.md#who-may-speak-and-when).

## Saves

Three slots, plus an automatic save after every job, purchase and checkpoint.

A save holds: format version, story progress, marks, experience, reputation, cabs with upgrades, paint and damage, accessories, open layers, discovered routes and hiding places, hidden things found, bulletins heard, achievements, statistics, clock and weather, and the current checkpoint. Settings and controls are stored separately for each computer.

Each save keeps the previous copy in case one is damaged. Older formats are upgraded when loaded.

## Ready for online later

- One authority decides results: crashes, Heat, catches and pay. In single-player and split screen, that is the same computer.
- Players send what they press, not where they are.
- Random choices use a stored seed, so they can be repeated.
- No online code is written before milestone 5.

## Files and Git

```
Cab-Chase-2065/
  docs/       the spec
  content/    data files, script, map
  game/       the engine project
  tools/      checking and import scripts
```

- Engine files that are not text, exported models and final audio go in **Git LFS**. Check your GitHub storage limit before the first large upload.
- Blender originals and raw recordings stay on the hard drive with their own backup.
- Lock the engine version once the test passes, and use the same one in Ubuntu and Windows.
- Save working versions often, with a tag for each finished step.

## Testing

- **Automatic checks** for everything with rules: Heat, ID, pay, mood, GPS routes, saves, data files.
- **A debug menu** from the first week: teleport, set Heat and ID, show routes and police sight, change time, add marks, skip mission steps.
- **A speed recording** on the same flight path at the end of each build step.
- **Real play,** by you, with the Manba One, at the end of every step.
