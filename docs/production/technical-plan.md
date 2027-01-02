# Technical plan

How the game is put together. Written so that it holds for Unreal, with notes for Godot if the [engine test](art-production-and-steam.md#the-engine) fails.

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
| **Screens** | Everything in the [screens doc](../gameplay/screens.md) | All |

**Who talks when several want to:** mission lines, then police warnings, passenger, Tick, GPS, radio. A lower one waits or is dropped. GPS turns are never delayed by more than 2 seconds.

## Shared measurements

- 1 unit in data files is 1 metre. Code converts if the engine uses something else (Unreal uses centimetres).
- Position is **x** (east), **y** (north), **z** (up), in metres. Zero is the centre of the city at the original ground. The city runs from −2,500 to 2,500 across, and 0 to 3,500 up.
- **In Unreal,** X is east, **Y is south**, and Z is up. Unreal's Y points to the right of X, so sending north straight to Y would build a mirror image of the city, with every left turn on the right. Decided, but not flown yet. The engine test sent it straight, so do not copy its positions.
- Floor = z ÷ 3.5, rounded down.
- The city is divided into blocks of 125 × 125 × 87.5 m (25 floors), named by position, such as `B_+03_-02_08`.

## City loading

- Blocks load by distance in **all three directions**. We do this ourselves, in `Source/CabLoading`, because Unreal's standard tools are designed mainly for flat worlds. The numbers are in `content/tuning.json` under `city_loading`.
- A cab in a hard drop covers a block in about a second. Blocks on the way load first, 4 seconds ahead, in whatever direction the cab flies.
- **What you can bump into is always there,** as plain shapes, for the whole city. The GPS and the police look for ways far from any player, and a cab can never fall into a building that has not loaded.
- **What you see** comes in three levels: the outline of everything large is always there, small parts appear within 1.5 km, and full detail within 180 m. Billboards are always there.
- Loading takes at most about 2 ms of a frame. Whatever is missing within 75 m of a cab counts as late, and the log says so.
- Everything solid, 81,000 bodies, is sorted before the city opens, in about 2 seconds. Unreal would do it afterwards and stand still for half a second.
- Each split-screen player loads their own surroundings, inside the smaller play area. Two players have only been tested by the rules, not in the running game.

**Measured** in grey blocks on 29 December 2026, falling from the Glassline to the Shade at 1280 × 720 on the developer's computer: 16.7 ms a frame, 19.0 at worst, nothing late. The packaged game is the same, except that its very first run had one pause of 96 ms. The graphics card's cache was still empty, and that was the cause: measured again on 1 January 2027 with an empty one, the picture stuttered for the first six seconds. The title now waits for it, 8 seconds the first time on the developer's computer.

**One frame of half a second** comes about 2 seconds after the first picture, on every start. Unreal's physics then goes through everything solid in the city once. The title stays dark until it is over, about 3 seconds, and 5 at most. `FPhysScene::Flush`, before or after the first frame, and larger slices (`p.Chaos.AccelerationStructureTimeSlicingMaxBytesCopy`, `p.IterationsPerTimeSlice`) did not prevent it.

**Measured with real walls, details and billboards** on 30 December 2026, in nine places and all five layers at 1280 × 720: 16.7 to 17.6 ms a frame, and at most 2.7 ms of loading in one. Moving at once to somewhere far away stops the picture for up to 630 ms, so that needs a dark screen. A long fall has not been filmed since.

Grey boxes are quick to make. Real buildings also have to come from the disk, so measure again with the first real ones: `tools/films/drop.txt`.

## Speed budget

| | Your computer | Steam Deck |
|---|---|---|
| Target | 60 frames a second, 16.6 ms each | Goal of 60 frames a second, 16.6 ms each. 30 is acceptable, 33.3 ms each |
| Drawing | 10 ms | 22 ms at most, 10 ms for the goal |
| Game logic | 5 ms | 9 ms at most, 5 ms for the goal |
| Graphics memory | 6 GB, leaving room for the system | 4 GB of shared memory |
| Game memory | 8 GB | 6 GB |
| Size on disk | Under 40 GB | Under 40 GB |

Memory must stay level during play. Moving a solid body with `ETeleportType::TeleportPhysics` loses memory in every picture (see `CabMoving.h`), so moves are always plain ones.

**Measured in the packaged game** on 30 December 2026, at 1920 × 1080 on the developer's computer, with `game/tools/measure_speed.sh`:

| Layer | Before | After | Worst |
|---|---|---|---|
| Middles | 35.3 ms | 15.9 ms | 21.0 ms |
| Glassline | 30.7 ms | 13.1 ms | 15.8 ms |
| Halo | 13.8 ms | 9.2 ms | 11.3 ms |
| Shade | 22.7 ms | 14.3 ms | 19.4 ms |
| Sump | 23.9 ms | 13.0 ms | 19.8 ms |

- Earlier measurements were at 1280 × 720, so they missed that the graphics card was too slow for a full window.
- **What moves does not bounce light.** Unreal took new pictures of every vehicle's sides in every frame, which cost 12 ms. Anything new that moves must call `CabMoves`.
- **The picture is drawn at 810 lines** and enlarged by Unreal's own upscaling. Bounced light is one level lower than Unreal's best, and shadows are a little softer. Side by side it is hard to tell. "Best" and more lines are in the [settings](../gameplay/screens.md#settings).
- Coarser shapes far away would save half a millisecond more, but curtains then turn into bottles.

**The same flight at the end of each build step,** with `game/tools/measure_speed.sh path` at 1920 × 1080 and at most 60 frames a second. Average and worst frame in ms:

| Date | Traffic | Climb | Halo | Fall through all layers | Shade | Sump | Chase |
|---|---|---|---|---|---|---|---|
| 1 January 2027, step 2.8 | 16.9, 36.6 | 16.7, 20.7 | 16.7, 23.2 | 16.7, 21.0 | 16.7, 23.4 | 16.7, 31.5 | 16.9, 25.2 |
| 2 January 2027, step 2.8 | 16.9, 36.2 | 16.7, 20.7 | 16.7, 20.3 | 16.7, 21.0 | 16.7, 26.6 | 16.7, 34.4 | 17.0, 25.8 |

**The Steam Deck** is recognised by `CabMachine` since 2 January 2027: by what Steam says, or by its board. It then has the [smaller traffic](../gameplay/traffic-police-and-gps.md#traffic) and [lighter settings](../gameplay/screens.md#settings). `-CabDeck` plays one on any computer. Measured that way on the developer's computer, without a frame limit, High in a window of 1280 × 800 and the Deck's start at full screen:

| | Graphics card | Game | Whole frame |
|---|---|---|---|
| High, 810 lines, in the Middles and the Shade | 12.6 to 12.9 ms | 7.2 to 8.4 ms | 13.5 to 13.8 ms |
| As a Deck starts, in four places | 5.0 to 6.3 ms | 6.5 to 7.9 ms | 8.1 to 8.5 ms |

The Deck's graphics are four to six times as slow as that card, so this should give about 30 pictures a second there. Only a Deck can say. Below 540 lines hardly anything is gained.

**The game's own work** was measured part by part on 2 January 2027, flying in the Middles. Showing the traffic looked a model up by name for every vehicle in every picture. Without that:

| | Before | After | Of that, traffic |
|---|---|---|---|
| Your computer, 2,800 vehicles | 11.1 ms | 8.3 ms | 2.8 ms |
| As a Steam Deck, 800 vehicles | 7.3 ms | 5.8 ms | 1.1 ms |

To measure it again: `stat dumpave -root=STAT_FrameTime -ms=0.08 -num=120` in the console writes every part into the log. The parts of the city are marked `STAT_Cab…`. Looking up an asset by name belongs in the start, never in what runs for each picture.

Flight runs at a fixed 60 steps a second whatever the frame rate, so the cab handles the same everywhere. Since 1 January 2027 the cab and the camera are shown between two steps, so the picture moves evenly at any frame rate. What the cab bumps into is always where the last step left it.

## Data files

Everything below is made in phase 1 and read by the game. Plain JSON or CSV text.

| File | Holds |
|---|---|
| `content/cabs.csv` | Stats, slots, prices, sizes, repair cost |
| `content/accessories.csv` | Type, effects, uses, price or rank |
| `content/tuning.json` | Every number in the [systems reference](../gameplay/systems-reference.md) and [police doc](../gameplay/traffic-police-and-gps.md) |
| `content/fares.json` | Quirk, assist, mood multipliers, voice. Fares, the help and ordinary passengers |
| `content/missions/M03.json` | One for each mission |
| `content/jobs.json` | Side job templates |
| `content/lessons.json` | Route lessons, with steps like a mission |
| `content/records.json` | Line 9 Records: what each looks like, and the words on it |
| `content/script/*.csv` | Every spoken line |
| `content/radio.json` | Stations, ranges, playlists, when each news piece plays, and host lines that play only `before` or `after` one song (`beside_songs`). `song_times` holds a song back to some story `stages`, or keeps it out of some missions |
| `content/dell.json` | The looks and voices a player can choose for Dell |
| `content/music.json` | Every piece of music and the prompt that makes it |
| `content/map/districts.json` | Position and size of each district |
| `content/map/routes.json` | The route network |
| `content/map/freight_ways.json` | [Freight ways](../world/city-map.md#freight-ways): loops for giants. The GPS never uses them |
| `content/map/mission_trips.json` | Provisional mission stops, only for checking the map |
| `content/map/places.json` | Pickups, hiding places, cameras, gates, garages, hidden things |
| `content/stills.json` | [Story pictures](../story/story-pictures.md): what each shows, how the camera moves, and which lines play over it |
| `content/text.csv` | Every word on the screens: goals, menus, buttons, warnings. See [words on the screen](../gameplay/screens.md#words-on-the-screen) |
| `content/prompts.json` | What the game teaches, and when. See [prompts](../gameplay/screens.md#prompts) |
| `content/controls.csv` | Every action, with its default buttons |
| `content/achievements.csv` | ID, name, text, rule |

**Freight ways:** `bends` is a closed loop, flown in the order written, at `floor`. `ships` is how many giants share the loop, evenly spaced, and `order` is which ones, repeated until all are placed. Round each bend with the `turn_radius_m` in `tuning.json`. A giant's place depends only on the game clock, so every player sees the same one.

**Places with a real model:** `model`, `size_m` and `middle_m`. A place that cabs fly into has `models`, `low_m`, `high_m` and `door_m` instead. See the [grey district](../../tools/grey_district/README.md#real-models).

**Freight locks:** `locks` lists where the ships of a way go straight up or down. Each stands on the straight after bend number `after_bend`, counted from 1, and leads `to_floor`. The last one must lead back to the way's own `floor`.

**Road heights:** `rise_m` and `closed_turns` are written by `content/map/roads.py`. See [road heights at junctions](../world/city-map.md#road-heights-at-junctions).

**Alleys:** `via` lists the bends between the two ends. A pipe with round bends has its real corners in `corners` and how wide it turns in `bend_m`. `tools/pipeworks/bends.py` works out its `via` and `length_m` from them, so never change those two by hand. `min_width_m` is the narrowest point, `type` is the kind of alley, `cycle_s` is how long a closing gap stays open and shut, and `dead_end` marks a way that stops. A point with `joins` is an opening partway along that lane. Openings are not junctions, so traffic and GPS ignore them.

**Hidden things:** `set` names the set. Records have a `group`, boosters a `station`, and gaps a `gap` describing the challenge. A hiding place of kind `hauler` moves along its `line`.

**Free routes:** a line with a speed limit of 0 has no legal speed. An `open` of false means closed until the story or a mission opens it. Line positions are the middle of the route, and curves are added when the area is built.

**Rules:** IDs never change once used. Text is UTF-8. A checking script runs on every change and reports missing IDs, broken links between files and numbers out of range.

**Mission files:** missions 1 to 18 are in `content/missions/`. Steps run in order. Each finishes, then the next begins.

| Step type | Finishes when |
|---|---|
| `scene` | The pictures end or are skipped |
| `pickup`, `dropoff` | You hover as in the [job rules](../gameplay/systems-reference.md#job-rules) |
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
| `police_check` | You are waved through the check at `gate`, or went round it, or ran and lost the chase |
| `help` | You help the person at `place`, or fly past. The next steps do not wait for it if it is `optional` |
| `race` | Someone passes `finish`. `course` lists laps, falls and the finish in order. If `rival` wins, the mission fails with `race_lost` |
| `steady` | The [steady work](../gameplay/systems-reference.md#rules-added-for-act-3) bar has filled for `seconds`, within `within_m` of `place` if there is one |
| `change_destination` | You have flown `after_m` towards `said`. The GPS then moves to `place` |
| `choose` | You have picked `count` people from `from`, one for each of `jobs`, or flown to one of the `options` |
| `keep_tail`, `collect`, `protect` | Not used by any mission yet |

| Field | Meaning |
|---|---|
| `police` | The most units during this step and until the next step that sets it. It replaces the normal numbers for the current Heat |
| `police_mode` | `patrol` minds its business, `follow` tails you, `scan` tries to get alongside. Without it, they chase. `talk` flies beside you and does nothing else |
| `officer` | Makes one of the units Varga or Tolliver |
| `police_at` | The units stay at this place |
| `waits_for_calm` | The step does not start during a chase or a search |
| `quiet` | Only this mission's own lines play during this step. The radio, music, GPS voice, Tick, the Foreman and everyday lines are all silent |
| `mutes` | Everyday triggers that stay silent for the whole mission, such as `memorial`. `tick_jokes` is all of Tick's remarks about crashes, damage and near misses: `hit_vehicle`, `hit_property`, `hit_police`, `health:…` and `near_miss` |
| `landed`, `unloads` | The cab is set down, so it cannot fall. The cargo comes off, and its meter with it |
| `afterwards` | Something optional to do once the mission is over. The save remembers it, and `event:ID` lines can play from then on |
| `until` in `afterwards` | From that mission on it can no longer be done, and side job lines that ask about it stop |
| `checks_at`, `show_checks` | Gates where police stop everyone, and whether the GPS shows them |
| `lift_held` | A freight lift that waits open, and shuts behind you |
| `heat_after_each` | The least Heat after the first stop, the second, and so on |
| `spawn_m` | How far away they appear |
| `spawn` | Traffic to add, such as trucks to hide behind. `lockdown` instead shuts the routes and lifts it lists |
| `lift` | A temporary change to lift strength |
| `suggest`, `suggest_after_s` | Hiding places marked if the player has not found one in time. If they are far apart, only the nearest is marked |
| `approach` | At `at_s`, the nearest `unit` is sent to within `to_m` of the cab. If none is left, a new one arrives, never closer than police may appear |
| `people` | Named characters standing at `place`, by voice ID. They are seen, but do not get in. `people_at` does the same for a step with no `place` |
| `after_stills` | Story pictures after the drop-off. Their lines use the step `after` |
| `shown_as` | A name to show in subtitles instead of the real one, by voice ID, for people who are not known yet |
| `must_play` | Lines the step waits for. It does not end until they have finished, and nothing may drop them |
| `teaches` | Prompts to show if the player has not done this before |
| `target_time_s` | Counted from the first pickup |

Fields added for Act 3:

| Field | Meaning |
|---|---|
| `said` | Where the passenger first asked to go. The GPS shows it until the destination changes |
| `blind_cameras` | Street cameras that see nothing for the whole mission |
| `lights_out` | Layers whose glow goes dark for `seconds`, seen from above. It does not touch your lift |
| `passenger_leaves`, `passenger_returns` | The passenger gets out during this stop, or gets back in |
| `pass` | This check costs no ID |
| `passengers` | Who rides when `fare` is empty. There is no mood meter or assist |
| `full_load` | The cab handles as if Big Lull were aboard |
| `holds_until_s` | Seconds from the start of the mission until somebody else gets there first |
| `no_heat`, `no_id` | Neither is tracked in this mission |
| `blackout`, `ends_blackout` | The layer that is blacked out from the start, and the step where it ends |
| `guide_sound` | A sound at `place`, loud enough to fly towards |
| `reputation`, `reward_reputation` | Reputation instead of the usual 15 for the fare's faction, and as a bonus |
| `closes`, `reopens` | What shuts, or opens again, when the mission ends. `layer:` means a whole layer, for free flight and jobs |
| `board_note` | Small text under the mission's card, by its ID in `text.csv` |
| `free_flight_from` | Where the cab is when free flight begins afterwards |
| `clock`, `set_clock` | The dashboard clock runs at real speed and waits at `waits_at`. A step with `set_clock` moves it on |
| `radio` | The radio plays this station from here until the escape begins, whatever its floors and even if it was off |
| `plays` | One line from `radio.csv`, before the step's own lines. If it is a daily line, it counts as played that day |
| `fade_s`, with `set_clock` | On a drop-off: the screen fades, the clock moves on, and the lines play afterwards. The target time has already stopped |
| `after_in_cab` | A scene after the drop-off, with the cab parked at `place`. Its lines use the step `after`, and no job is offered until it ends |
| `painted_cabs` in `spawn` | Cabs that look like yours. All but one police unit follow them for `police_follow_them_s` |

Fields added for Act 4:

| Field | Meaning |
|---|---|
| `only_if` | The step happens only if that option was chosen |
| `rides` | Who gets in at this pickup. `$ally_1` is the first person chosen |
| `allies` | `not_chosen` brings in everyone you did not pick |
| `sweeper` | The [Sweeper](../gameplay/systems-reference.md#rules-added-for-act-4) is placed ahead of you, whatever its round |
| `foreman_habits`, `foreman_busy_s` | The Foreman shuts your favourite routes, or stops giving orders for so long |
| `lid`, `ends_lid` | Every way into the Halo is shut, until the step that ends it |
| `private_gardens_off` | [Private gardens](../gameplay/systems-reference.md#private-gardens) do not count in this mission |
| `lamp_lane` | A lane of lamps through these places, shown even though the real lanes are shut |
| `lift_drop_s` | The lift falls to a fifth for this long |
| `after_ride` | A ride after the last pictures, through `stops`, with only the brakes. Its lines use its `id` as their step |
| `id` in `after_in_cab` | The step its lines use, when `after` is already taken by pictures |
| Triggers `ally_in`, `ally_job`, `ally_done`, `not_chosen` | A line for one ally, by whether they were chosen in mission 17 |
| Trigger `if:` | A line for one ending |
| `after_credits` | What the game offers only once the credits have ended |
| `after_stills` with options | A different set of pictures for each ending |

A mission can stop at a junction from `routes.json` as well as at a place.

**Side jobs:** `content/jobs.json` has the steps for each type once, and each template fills in the parts that start with `$`. `stops:middles` means every passenger stop in that layer. The game picks a journey that is open and between 1 and 10 km.

`first_offer` means it is the first job offered once it opens. `closes_after` stops a job when that mission ends, `once` means that it is never offered again after it is finished, and `ending` means that it needs that ending.

`keeps_on_board` in a favour keeps that job on the board while you hold it, and drops its `min_reputation`.

**Ordinary passengers** with `pays_least` in their `values` always pay the lowest amount. They can have `opens_after`, the mission after which they appear, and `waits_at`, the only stops where they wait. `nobody_remarks` turns off the automatic lines of everyone listed in `dialogue.nobody_remarks` in `content/tuning.json`.

**The help** are in `content/fares.json` under `help`, in the same form as fares, so a job can carry them. Their favours and `base_share` are in `content/tuning.json`. The favour a player holds is part of the save.

**Script files:** one CSV for each mission in `content/script/`. `step` says when, with `any`, `fail` and `bonus` for lines not tied to one step. `trigger` says what sets it off: `start` and `end` play in order, and the others play if that thing happens. No line repeats in one attempt.

Triggers added for Act 2:

| Trigger | When |
|---|---|
| `metal:2`, `shaken_off` | The second piece of metal sticks to the cab, or a drift shakes them off |
| `lift_doors` | The doors of a freight lift shut with you inside |
| `check_stop`, `check_run`, `check_avoided` | You stop at a police check, fly past it, or go round it unseen |
| `refused` | You fly on past someone in trouble |
| `shake:50`, `exploded` | The shake meter reaches 50, or fills |
| `via:PLACE` | You take that way, in a step with `any_of` |
| `at:PLACE`, `after_stop:1` | At the end of that stop, or as you leave the first one, in a step with `places` |
| `paused` | Steady work was interrupted |
| `sag` | The lift sags in the blackout |
| `in_time`, `late` | You reach a place before or after its `holds_until_s` |
| `dead_zone_near`, `dead_zone`, `dead_zone_end`, `water` | A dead zone is 250 m ahead, you enter it, leave it, or touch the water |
| `seen` | Any police unit in this step sees you |
| `fall:1`, `missed_ring`, `fainted` | The first fall of a race, a ring you missed, or a passenger at 0 mood |
| `woken` | A passenger who fainted comes round. Plays before the step's `start` lines |
| `rival_ahead`, `rival_behind`, `rival_dead_zone`, `race_lost` | The rival is far enough ahead to show off, falls behind, enters a dead zone, or finishes first |

**Lessons:** lines are in `script/lessons.csv`, and `code` in `lessons.json` starts their IDs. `compactor_shuts` and `compactor_opens` wait until the `start` lines have finished, then play the next time it happens. `start:stage:4` lines replace a step's `start` lines after the ending, and `after_ending` is what the step becomes.

**Records:** Dell's lines are in `common.csv` with the step `record`. The trigger is the record's ID, and `:since:M10` replaces it after that mission. `known_after` in `records.json` says which groups, or single records, need both. After `silent_after`, and until `known_after`, no line plays at all, and the quiet still does. `all_found` is the scene for finding all 20, and `records_20` is true in a mission if they were all found before it.

**Lines used anywhere** are in `radio.csv`, `common.csv`, `passengers.csv`, `gps.csv` and `gps_numbers.csv`, with the same columns. Here `step` is the part of the game, such as `heat` or `news`. News can depend on what the player did: `after:M06:if:help_2`, `after:M06:unless:help_2`, or `event:plate_posted` for the first break after it happens. Adverts and host lines can wait for the story: `stage:2` plays during that stage of `advert_stages`, and `since:M09` plays from the end of that mission until the stage changes. `quiet:M13` plays only during `quiet_period` in `content/radio.json`, when nothing else but its `plays` list may be heard. Nana's `office_after` lines replace her `office` lines and everything she says in side jobs, from the mission in `nana_after` in `content/tuning.json`. A station with `on_air_from` cannot be heard before that mission. In side jobs, `start:if:plate_posted` and `start:unless:plate_posted` depend on what the player has done, and each plays once in a save. `start:if:broadcast` and `start:if:trade` depend on the ending, and can play again. `stage:4` is after the ending, and `stage:4:if:broadcast` or `stage:4:if:trade` needs that ending. On the end of another trigger, as in `jam:slant:stage:4` or `free_flight:stage:4:if:trade`, it means the same thing. `stops_playing` in `content/radio.json` lists the older lines, on the radio or anywhere else, that would no longer be true, and when each one stops. A new stage's adverts replace the old ones, but its host lines are added to those marked `any`. Names in subtitles come from `subtitle_names` in `content/fares.json`. `content/radio.json` lists stations, advertisers and breaks. Priorities are in the [Act 1 script doc](../story/act-1-script/README.md#who-may-speak-and-when).

## Packs: mods and extra content

The game loads its content as packs. Its own content is the first pack, and mods and any later DLC use the same system. If our own game needs it, modders get it for free.

- **A pack is a folder** with a small `pack.json` (ID, name, version, author, game version, other packs it needs) and files in the same layout as `content/`.
- **A pack can add or change** anything in the data files: missions, fares, cabs, accessories, radio, script, adverts, map places and tuning numbers. A change names an existing ID and gives only what is different.
- **IDs begin with the pack's ID,** such as `mypack:red_cab`, so two packs never clash. The game's own IDs need no prefix.
- **Order matters** when two packs change the same thing. The player sets the order, the last one wins, and the game shows what was overridden.
- **Every pack goes through the same checks** as our own content. A broken pack is switched off with a plain message, and never stops the game from starting.
- **Saves list the packs they used.** If one is missing, the save still loads. Its cabs and missions are set aside, not deleted, and come back with the pack.
- **Data only, no code.** A pack cannot run programs, so installing a stranger's mod is safe. New kinds of rule need a change to the game.
- **With mods on,** saves are marked, and Steam achievements are switched off. Online play later needs both players to have the same packs.

**How changes are read.** First draft, not tested with real packs:

- **Items** in a list are found by ID, and the fields given replace ours. Values inside `{ }` are merged the same way. Lists inside an item are replaced whole. An empty CSV cell changes nothing.
- **Other values,** as in `tuning.json`, are found by their path. A new name there needs the pack's ID too.
- **Tuning numbers** are at most a million, and keep their sign. Lists of them keep their length. Names that end in `per_second`, `every_s` or `_minutes` cannot be 0.
- **A new mission** `mypack:night_run` is in `missions/night_run.json`, and its lines are in `script/night_run.csv`, because Windows does not allow a colon in a file name.
- **Words that need code,** such as kinds of step, traits, effects and actions, cannot be added. A pack uses ours.
- **`game_version`** is the oldest game that the pack works with. `needs` is a list of pack IDs. Those packs are loaded first, whatever the player's order.
- **Limits:** 4 MB for a file, 32 MB for a pack, 1,000 data files, 10,000 files and folders of any kind, and 32 levels of brackets. Links inside a pack are refused. The pack's own folder may be a link, because the player made it.
- **Files the game does not know** are listed and not read. Goals or lines that a pack forgets do not switch it off.
- **Two packs with one ID:** the first stays on. The ID `game` is ours.

Everything else that is wrong switches off the whole pack, not a part of it. The checks are in `game/Source/CabContent/Private/CabContentRules.cpp`. Change them together with `content/check_data.py`.

**In stages:**

| Stage | What modders can do | When |
|---|---|---|
| 1 | Text and numbers: missions, dialogue, prices, handling | Step 2.1, as part of data loading |
| 2 | Pictures and sounds: adverts, paint, radio songs, voices | With the systems that use them |
| 3 | New 3D models: cabs, buildings, districts | After milestone 1. Hardest in Unreal, so it needs a trial first |
| 4 | Sharing through Steam Workshop | Only if the game is released |

**Vehicles** have their own [guide](making-vehicles.md) and checker, which can be used before stage 3 is ready.

**For Unreal:** its packaged games lock their files away, so our data files are kept as ordinary readable files beside the game, in [`Data/`](../../game/README.md#data-files). Modders may need Unreal itself to make models, so check what Epic's licence allows us to share. **For Godot:** loading extra packs is built in, which makes stage 3 easier.

## Saves

Three slots, plus an automatic save after every job, purchase and checkpoint. Since 2 January 2027 also once a minute, and 10 seconds after a find, so that a power cut costs a minute at most. Numbers in `saves`.

A save holds: format version, Dell's look and voice, story progress, marks, experience, reputation, cabs with upgrades, paint and damage, accessories, open layers, discovered routes and hiding places, hidden things found, bulletins heard, achievements, statistics, clock and weather, and the current checkpoint. Settings and controls are stored separately for each computer. The players' buttons are in `controls.json`, beside the folder of the saves.

Each save keeps the previous copy in case one is damaged. Older formats are upgraded when loaded.

**Built so far,** in `Source/CabProgress`: three slots, each with marks, jobs done, time played, the cabs with their upgrades, fitted parts, paint and damage, and the accessories. Also experience, reputation, achievements, what counts towards them, the places found and the stops of the GPS. A slot is chosen on the [title screen](../gameplay/screens.md#title), and written after every job, fine and bill, and on leaving.

- **Where:** `CabChase2165/Saves/slot1.json` to `slot3.json` in the computer's folder for settings (`~/.config/Epic` on Linux). It is outside the game's folder, because packaging a new version empties that.
- **A damaged file** is put aside, never deleted, and the copy before it is used. A save from a newer version is left alone, and nothing is saved over it.
- **What the game does not know** stays in the file, such as the cab of a pack that was removed.
- **Only the first player** is saved. A second player starts afresh each time.
- **Films, tests and anything unattended** save nothing. `-CabSaves=FOLDER` uses another folder, also in a film.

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
  art/        pictures, in Git LFS
  game/       the engine project
  tools/      checking and import scripts
```

- Engine files that are not text, exported models, pictures in `art/` and final audio go in **Git LFS**. Check your GitHub storage limit before the first large upload.
- Blender originals and raw recordings stay on the hard drive with their own backup. The first drafts of the seven cabs and their parts, in `tools/vehicles/cabs/`, are the exception: they are in Git LFS with their Blender files.
- Lock the engine version once the test passes, and use the same one in Ubuntu and Windows.
- Save working versions often, with a tag for each finished step.

## Testing

- **Automatic checks** for everything with rules: Heat, ID, pay, mood, GPS routes, saves, data files.
- **A debug menu** from the first week: teleport, set Heat and ID, show routes and police sight, change time, add marks, skip mission steps. It also shows where a number came from, the packs, the player's buttons and the frame time, and reads the data again. It is never in the version players get. See [how to use it](../../game/README.md#debug-menu).
- **A speed recording** on the same flight path at the end of each build step.
- **Real play,** by you, with the Manba One, at the end of every step.
