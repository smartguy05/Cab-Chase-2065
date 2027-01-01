# Milestone 1 asset list

Everything to make for Act 1. First draft: 329 rows, in `content/assets.csv`. The rows marked `started` have a first draft. The rows marked `done` are approved.

**To use it,** open the asset list page, kept in `review-site/assets/`. It has filters, ticks and notes. After changing the list, run `python3 review-site/assets/build.py` and publish the page again. Notes stay with their rows.

All of it is made on your computer, except songs, which may come from an online service ahead of time.

| Kind | Rows | Pieces |
|---|---|---|
| Models | 165 | 478 |
| Pictures, icons, fonts and paint | 56 | 350 |
| Effects, made in the engine | 15 | 23 |
| Sounds | 41 | 179 |
| Songs and music | 14 | 59 |
| Voices | 38 | 1356 recordings |

Counts for the building kits, shop signs, materials and menu icons are guesses until the art test. The rest come from the docs and the game data, or are first ideas.

## Order of work

1. **Tests first:** the art test and guide (2.A), the voice audition (2.B) and the music test (2.C). Nothing final before these.
2. **The Hackney,** then the Wrench and four kinds of traffic. Enough to replace the grey boxes in a chase.
3. **The Middles kit,** then everything in Noodle Heights. One finished district shows whether the rest is possible.
4. **People, props and pictures** for missions 1 to 4.
5. **The other districts,** one at a time, in step 3.5. Landmarks and special rooms belong here, because grey boxes do until then.
6. **Sounds** can be made at any time. Do the Hackney's engine and the three sirens first.

## Not needed yet

21 rows are marked "can wait": seven easter egg billboards, giants, dashboard ornaments and seat covers, impounded cars, wall clamp, echo map and second wind, lift stabiliser, Stopper and Plunger, small clutter, achievement icons, caller portraits, game logo and title screen, faction badges and paint, door slogans, underglow.

- **Left off completely:** the other four cabs, the Halo, the Sump, Tolliver, Roe, and everyone first met after mission 4. Varga is only a voice in Act 1.
- **The garage must show the other four cabs as not available yet.** Somebody who plays side jobs for long enough could reach the rank or reputation for the Niner or the Longboat before there is a model for them.

## Music

The prompts for all 51 tracks are in `content/music.json`, with 27 more marked `later` that Act 1 does not need: every song, jingle and loop, plus one Halo Classical song for the music test. Use the music prompt page, kept in `review-site/music/`, which words each prompt for the tool you choose. After changing a prompt, run `python3 review-site/music/build.py` and publish the page again. The finished ones are brought into the game with [the radio](../audio/radio-voice-and-sound.md#radio-stations).

## Traffic: the twelve kinds

The docs asked for twelve and did not name them. This is a first suggestion: city car, family saloon, executive car, delivery van, delivery bike, box truck, freight hauler, other cabs, air bus, tram, rubbish barge and delivery drones. Sports cars, civic vehicles and [giants](../gameplay/traffic-police-and-gps.md#giants) have been added since. See [making vehicles](making-vehicles.md).

## How a row works

| Column | Meaning |
|---|---|
| `id` | The start of the file name, as `type_name_part`. Add the version when you save it, such as `cab_hackney_v02` |
| `kind` | `model`, `picture`, `effect`, `sound`, `song` or `voice` |
| `step` | The [build step](../overview/build-guide.md) it belongs to |
| `need` | `must`, `can wait` or `decide` |
| `count` | How many pieces, or how many recordings for a voice |
| `covers` | What in the game data this row is for. The checker reads it |
| `tool`, `licence` | How it is made, and whether you may sell it. Replace "Check" with the real licence and its source before using the file |
| `status` | `to make`, `started` or `done` |

`python3 content/check_data.py` fails if a cab, police unit, landmark, stop, hiding place, kind of alley, speaker, station, advertiser, passenger or cargo in Act 1 has no row, or if the number of recordings no longer matches the script. It cannot tell whether a sound or a background prop has been forgotten. That needs your eye.
