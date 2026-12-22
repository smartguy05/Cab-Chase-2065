# 23 Milestone 1 asset list

Everything to make for Act 1. First draft: 314 rows, in `content/assets.csv`. The rows marked `started` have a first draft, and nothing is final.

**To use it,** open the asset list page, kept in `review-site/assets/`. It has filters, ticks and notes. After changing the list, run `python3 review-site/assets/build.py` and publish the page again. Notes stay with their rows.

All of it is made on your computer, except songs, which may come from an online service ahead of time.

| Kind | Rows | Pieces |
|---|---|---|
| Models | 162 | 466 |
| Pictures, icons, fonts and paint | 46 | 321 |
| Effects, made in the engine | 15 | 23 |
| Sounds | 41 | 179 |
| Songs and music | 12 | 55 |
| Voices | 38 | 1305 recordings |

Counts for the building kits, shop signs, materials and menu icons are guesses until the art test. The rest come from the docs and the game data, or are first ideas.

## Order of work

1. **Tests first:** the art test and guide (2.A), the voice audition (2.B) and the music test (2.C). Nothing final before these.
2. **The Hackney,** then the Wrench and four kinds of traffic. Enough to replace the grey boxes in a chase.
3. **The Middles kit,** then everything in Noodle Heights. One finished district shows whether the rest is possible.
4. **People, props and pictures** for missions 1 to 4.
5. **The other districts,** one at a time, in step 3.5. Landmarks and special rooms belong here, because grey boxes do until then.
6. **Sounds** can be made at any time. Do the Hackney's engine and the three sirens first.

## Not needed yet

13 rows are marked "can wait": dashboard ornaments and seat covers, impounded cars, wall clamp, echo map and second wind, lift stabiliser, Stopper and Plunger, small clutter, achievement icons, caller portraits, game logo and title screen, faction badges and paint, door slogans, underglow.

- **Left off completely:** the other four cabs, the Halo, the Sump, Tolliver, Roe, and everyone first met after mission 4. Varga is only a voice in Act 1.
- **The garage must show the other four cabs as not available yet.** Somebody who plays side jobs for long enough could reach the rank or reputation for the Niner or the Longboat before there is a model for them.

## Still to decide

| Question | Why it matters |
|---|---|
| **How many looks can Dell have, and where do you see them?** | The docs say the player chooses Dell's look. In Act 1 nothing shows more than Dell's back and hands |
| **Is there music on the title screen and in the garage?** | The docs mention only the radio and the chase score |

## Traffic: the twelve kinds

The docs asked for twelve and did not name them. This is a first suggestion: city car, family saloon, executive car, delivery van, delivery bike, box truck, freight hauler, other cabs, air bus, tram, rubbish barge and delivery drones. Two sports cars for the Glassline have been added since. See [making vehicles](24-making-vehicles.md).

## How a row works

| Column | Meaning |
|---|---|
| `id` | The start of the file name, as `type_name_part`. Add the version when you save it, such as `cab_hackney_v02` |
| `kind` | `model`, `picture`, `effect`, `sound`, `song` or `voice` |
| `step` | The [build step](17-build-guide.md) it belongs to |
| `need` | `must`, `can wait` or `decide` |
| `count` | How many pieces, or how many recordings for a voice |
| `covers` | What in the game data this row is for. The checker reads it |
| `tool`, `licence` | How it is made, and whether you may sell it. Replace "Check" with the real licence and its source before using the file |
| `status` | `to make`, `started` or `done` |

`python3 content/check_data.py` fails if a cab, police unit, landmark, stop, hiding place, kind of alley, speaker, station, advertiser, passenger or cargo in Act 1 has no row, or if the number of recordings no longer matches the script. It cannot tell whether a sound or a background prop has been forgotten. That needs your eye.
