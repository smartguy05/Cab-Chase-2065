# Act 1 script: radio and everyday lines

Everything said in Act 1 outside the missions and side jobs. **Done and approved by the developer on 1 January 2027:** 591 lines, in `content/script/`. That finishes [step 1.5](../../overview/build-guide.md#phase-1-story-and-world). From now on a line changes only if the developer asks.

**To review it,** use the script review page, kept in `review-site/script/`. After changing any line, run `python3 review-site/script/build.py` and publish the page again. Notes stay with their lines.

| File | What is in it | Lines |
|---|---|---|
| `radio.csv` | Six stations: hosts, news, traffic and adverts | 122, plus 104 for [Act 2](../act-2-script.md), 79 for [Act 3](../act-3-script.md) and 15 for [Act 4](../act-4-script.md) |
| `common.csv` | Tick, the Foreman, Nana, Ozzie, Dell, and Act 1 fares and Posy in side jobs | 202, plus 54 for [Act 2](../act-2-script.md) and 63 for [Act 3](../act-3-script.md) |
| `lessons.csv` | Astrid's lesson on the rubbish chutes | 25 |
| `passengers.csv` | The eight ordinary passengers | 40 |
| `gps.csv` | Five GPS voices, 19 lines each | 95 |
| `gps_numbers.csv` | Floors and distances, said by every GPS voice | 107, recorded five times |

`step` is the part of the game the line belongs to, and `trigger` is what sets it off. Stations, advertisers and how breaks work are in `content/radio.json`.

## Who may speak, and when

First draft, not tested. The numbers are in `content/tuning.json` under `dialogue`.

- **One voice at a time.** From most to least important: story lines, GPS directions, police orders, the passenger, Tick, Dell to themself, the radio. A more important line waits for the current one to finish, and pushes back the rest. A remark that has waited 3 seconds is dropped.
- **Tick** speaks at most every 6 seconds, and at most every 20 seconds about the same thing. The meter still shows every offence.
- **Passengers** remark at most every 12 seconds, and the Foreman at most every 15.
- **Tick does not joke about crashes, damage or near misses** in missions 13, 14 and 18. The meter and the damage outline still show them. Dell's own remarks still play.
- **`until:M10` and `since:M10`** on a line mean only before, or only after, that mission is finished.
- **Accessories you earn by rank are not bought,** so Ozzie's line plays the first time you see it in the garage.
- **Tick never mentions the lights while you are hiding:** in a hiding place, gone dark, or while police are searching. The offence still counts as in the [rules](../../gameplay/systems-reference.md#headlights).
- **Lines for a split-second moment,** such as a crash, drop or near miss, are kept to about 8 words for Madame Oriel, so they end before the moment has passed.
- **Nothing repeats** until every other line for that moment has been heard.
- **To settle with two players:** whose lines are heard when both cabs have something to say. That waits for milestone 2.

## Running jokes and clues

| Thread | Where it turns up |
|---|---|
| **"Under four seconds"** | Ledger FM calls the flicker minor. Uncle Bao stops joking about it. Radio Understory says it was three seconds last week. It matches the four seconds in the [Line 9 Records](../../gameplay/exploration-and-progress.md#line-9-records) |
| **Line 9** | Tramline goes quiet at fourteen minutes past eight each evening, the minute the clock at Tramway Cross stopped, and never plays the song about falling |
| **Rosie** | New: Line 9's tram had a name. The Tramline host says it, and Dell says it at the memorial. Nobody connects the two aloud |
| **Ascendant is nervous** | The Needle blinks, and all the staff leave early at once |
| **Mrs. Okafor's soup** | Uncle Bao fears her too |
| **Searchlights** | Radio Understory, the Foreman and Ozzie each explain them in their own way |

**The searchlight lines work only when the lights are on:** in fog, rain, or at night in the Shade. The [rules are here](../../gameplay/traffic-police-and-gps.md#searchlights).

## How they talk

Several characters are dry and formal, so each has their own habits. Keep to these when writing more.

| Character | Sentences | Habit |
|---|---|---|
| **Tick** | Short, like items on a bill | Counts, records and charges for things |
| **Astrid** | Short and exact | Corrects people. Never jokes on purpose |
| **Madame Oriel** | Long and winding in conversation, with a sting at the end. Short when something happens | "My dear", manners, and other people's jewellery |
| **Big Lull** | Very short and simple | States kind things as facts |
| **Posy** | Quick and plain, two or three facts at a time | Judges people by how they treat the staff |
| **The Foreman** | Polite announcements | Thanks people for things they have not done |

**No asterisks or other marks in lines,** because they would show in subtitles and be read out by voice tools. Emphasis goes in the direction, as in: Stress “other”.

## The lines

| File | What is in it |
|---|---|
| [Radio](radio.md) | Six stations: hosts, news, traffic and adverts |
| [Tick, Dell and the office](tick-dell-and-office.md) | Tick, the Foreman, Nana, Ozzie and Dell |
| [Passengers](passengers.md) | Act 1 fares, Posy and the eight ordinary passengers |
| [GPS](gps.md) | The five GPS voices |

## Story pictures for mission 1

`S01_hired`: four pictures, about 30 seconds. They are in `content/stills.json`, and follow the [rules for story pictures](../story-pictures.md).

## Line 9 Records and Astrid's lesson

First draft: eight [records](../../gameplay/exploration-and-progress.md#line-9-records) with twelve lines for Dell, and 25 lines for the [lesson](../../gameplay/exploration-and-progress.md#route-lessons). The words are in `content/records.json`, `common.csv` and `lessons.csv`.

- **“The passengers” are people Dell saw every night.** Dell remembers small things about them. Nobody's seat is mentioned, because “Row six. By the window” belongs to mission 9.
- **The four times on “The night” agree with the grid log:** lift off at 20:14:06, Dell's voice and the camera at 20:14:08, brakes at 20:14:10. Never write the word “four” on a record, or in Dell's lines about them.
- **Every one has an innocent excuse,** so Dell can look away: a broken gauge, a bad memory, a crowd not looking up. Their first real doubt is still in mission 8, and after it they stop making excuses and say nothing.
- **The note from the platform is not Marguerite's witness.** It is from somebody who was only waiting for the next tram, and it says so. Nobody ever asked them, or collected the note. Hask was in the control room.
- **Astrid learnt all eight chutes for Anders.** She tells Dell, and not him.
