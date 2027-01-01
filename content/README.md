# Game content

The numbers, words and places the game reads. Made in phase 1. How each file is used is in the [technical plan](../docs/production/technical-plan.md#data-files).

| File | State |
|---|---|
| `cabs.csv`, `accessories.csv`, `fares.json`, `tuning.json`, `achievements.csv` | First draft |
| `map/` | First draft. See the [city map](../docs/world/city-map.md), including the [freight ways](../docs/world/city-map.md#freight-ways) for giants and the [train lines](../docs/world/city-map.md#train-lines) |
| `missions/`, `script/` | Act 1's script is approved. The rest is a first draft of all 18 missions and their scripts. See [Act 1](../docs/story/missions/act-1.md), [Act 2](../docs/story/missions/act-2.md), [Act 3](../docs/story/missions/act-3.md) and [Act 4 missions](../docs/story/missions/act-4.md), and the [Act 2](../docs/story/act-2-script.md), [Act 3](../docs/story/act-3-script.md) and [Act 4 scripts](../docs/story/act-4-script.md) |
| `jobs.json`, `script/jobs.csv` | First draft. See [side jobs](../docs/story/side-jobs.md) |
| `lessons.json`, `script/lessons.csv` | First draft of all six lessons. See [route lessons](../docs/gameplay/exploration-and-progress.md#route-lessons) |
| `gear.json` | Where each [accessory](../docs/gameplay/cabs-and-garage.md#accessories) sits on each cab. Made by `tools/vehicles/cabs/cab_parts/places.py` |
| `records.json` | First draft of all twenty [Line 9 Records](../docs/gameplay/exploration-and-progress.md#line-9-records) |
| `billboards.json` | First draft. Businesses that advertise only on [billboards](../docs/world/city.md). The rest are in `radio.json` |
| `radio.json`, `script/radio.csv`, `common.csv`, `passengers.csv`, `gps.csv`, `gps_numbers.csv` | Approved for Act 1. The news for Act 2 is a first draft. See the [Act 1 script](../docs/story/act-1-script/README.md) |
| `dell.json` | First draft. Dell's looks and voices. See [new game](../docs/gameplay/screens.md#starting-a-new-game) |
| `text.csv`, `prompts.json`, `controls.csv` | Words and prompts agreed for all 18 missions, not tested in play. Default buttons are a first draft. See [words on the screen](../docs/gameplay/screens.md#words-on-the-screen) |
| `stills.json` | Agreed for Acts 3 and 4. Every [story picture](../docs/story/story-pictures.md), and the lines under it |
| `music.json` | First draft. Prompts for every track. `later` means Act 1 does not need it. See [making the music](../docs/audio/radio-voice-and-sound.md#making-the-music) |
| `assets.csv` | First draft for Act 1. See the [asset list](../docs/production/milestone-1-assets.md) |

After any change, run both:

```
python3 content/check_data.py
python3 content/map/check_map.py
```

`check_data.py` also compares cabs, prices and sizes with the docs, so change both together.

## How values are written

- Metres, seconds, km/h and degrees, as the name says (`_m`, `_s`, `_kmh`, `_deg`, and `_ms` for metres a second).
- In JSON, shares are decimals: `0.25` is 25%.
- In the CSV files, `+2` adds, `-30%` changes by a percentage, and a plain number sets a value.
- `unlock` is `start`, `shop`, `rank:4`, `mission:M09` or `reputation:understory:40`. Story and rank rewards have a price of 0.
- An empty `uses` means unlimited.

## Accessory effects

| Effect | Meaning |
|---|---|
| `stat_speed` | Change to that cab stat |
| `stat_acceleration` | Change to that cab stat |
| `stat_handling` | Change to that cab stat |
| `boost_seconds` | How long a full boost lasts |
| `boost_refill_seconds` | How long boost takes to refill |
| `boost_refill` | Fills boost at once |
| `drift_turn_multiplier` | Added to the normal 1.6 |
| `drift_speed_cost` | Speed lost while drifting |
| `passenger_shake` | Mood lost to crashes and drops, and Dr. Sorrel's shake meter |
| `gate_drone_id` | ID gained from gates and drones |
| `camera_id` | ID gained from cameras |
| `police_id` | ID gained from a patrol alongside |
| `halo_id` | ID gained from anybody in the Halo, unless there is a chase |
| `mood_start` | Added to the mood of a passenger who gets in |
| `show_police` | Units and roadblocks appear on the map |
| `drone_range` | How far away drones notice you |
| `dead_zone_effect` | How much lift dead zones pull you down |
| `shield_health` | How much damage the field round the cab can take, in percent of health |
| `shield_takes` | The share of each hit that it takes |
| `shield_back_s` | Seconds without a hit until it is whole again |
| `shield_seen` | How far away drones and cameras notice you while it is up |
| `shortcuts` | The GPS leads straight through the air, not by the roads |
| `id` | Added to ID |
| `needs_unseen` | Works only when nobody can see you |
| `block_sight_seconds` | Nobody behind can see through it for this long |
| `heat_if_witnessed` | Heat added if seen |
| `decoy_seconds` | How long police chase the fake cab |
| `cab_rank_hiding` | 0 means cab ranks stop hiding you for the rest of the job, once used |
| `grapple_range_m` | How far the line reaches |
| `miss_speed` | Speed lost if it hits nothing |
| `stall_radius_m` | Vehicles this close stop |
| `stall_seconds` | For this long |
| `break_box` | Throws you clear when boxed in |
| `bounce_ms` | How fast it throws you out, and whoever is around you away |
| `bounce_seconds` | For how long |
| `health` | Added to health. Never takes the cab below 1% |
| `stun_drones_m` | Police drones this close switch off |
| `stun_drones_seconds` | for this long |
| `lit_seconds` | Everybody can see you for this long, even with your engine off |
| `fool_drones_seconds` | Drones see an ordinary vehicle |
| `ends_on_boost` | Stops if you boost |
| `clamp` | Holds the cab to a wall or hauler, engine off |
| `release_seconds` | Time to let go |
| `show_openings_m` | Outlines openings and ledges this close |
