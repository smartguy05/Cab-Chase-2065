# Act 1 script: radio and everyday lines

Everything said in Act 1 outside the missions and side jobs. Second draft: 554 lines, in `content/script/`. Nothing has been read aloud yet, and that is the test: [step 1.5](../../overview/build-guide.md#phase-1-story-and-world) is finished when you laugh in the right places.

**To review it,** use the script review page, kept in `review-site/script/`. After changing any line, run `python3 review-site/script/build.py` and publish the page again. Notes stay with their lines.

| File | What is in it | Lines |
|---|---|---|
| `radio.csv` | Six stations: hosts, news, traffic and adverts | 122, plus 104 for [Act 2](../act-2-script.md), 79 for [Act 3](../act-3-script.md) and 15 for [Act 4](../act-4-script.md) |
| `common.csv` | Tick, the Foreman, Nana, Ozzie, Dell, and Act 1 fares and Posy in side jobs | 190, plus 54 for [Act 2](../act-2-script.md) and 63 for [Act 3](../act-3-script.md) |
| `passengers.csv` | The eight ordinary passengers | 40 |
| `gps.csv` | Five GPS voices, 19 lines each | 95 |
| `gps_numbers.csv` | Floors and distances, said by every GPS voice | 107, recorded five times |

`step` is the part of the game the line belongs to, and `trigger` is what sets it off. Stations, advertisers and how breaks work are in `content/radio.json`.

## Who may speak, and when

First draft, not tested. The numbers are in `content/tuning.json` under `dialogue`.

- **One voice at a time.** From most to least important: story lines, GPS directions, police orders, the passenger, Tick, Dell to themself, the radio. A more important line waits for the current one to finish, and pushes back the rest. A remark that has waited 3 seconds is dropped.
- **Tick** speaks at most every 6 seconds, and at most every 20 seconds about the same thing. The meter still shows every offence.
- **Passengers** remark at most every 12 seconds, and the Foreman at most every 15.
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

`S01_hired`: four pictures, about 30 seconds. Made in Blender on your computer. **Dell's face is never shown,** because the player chooses it.

| # | Picture | Camera | Line |
|---|---|---|---|
| 1 | A tram licence on a desk, stamped CANCELLED. The photo is hidden by Nana's thumb | Slow push in | "You're Dell Marrow. You used to fly trams." |
| 2 | Dell from behind in the office chair, hat in hand. Made once for each look. The window is full of lights fading down into fog, with no ground to be seen | Slow drift to the window | "I used to do a lot of things." Then Nana: "They took your tram licence. Nobody thought to take the one for cabs." |
| 3 | Nana across the desk, filling in the wrong name on a form. Behind her, a wall of keys and one empty hook. It is dusty, and its label is worn off: that key went long ago. She takes the cab's key from her desk drawer | Slow pull back | "Nobody else has rung." Then Nana: "I don't ask what my drivers did..." |
| 4 | The key dropping into Dell's open, gloved hand. Beyond it, the Hackney, with Ozzie's boots sticking out from under it | Still. Only the key swings | No line. Tick switches on with a small, unhappy chime |

## Still to write

- **Astrid's [lesson](../../gameplay/exploration-and-progress.md#route-lessons)** on the rubbish chutes.
- **Eight [Line 9 Records](../../gameplay/exploration-and-progress.md#line-9-records):** what each one says, and Dell's line about it. Groups “The passengers” and “The night”.
