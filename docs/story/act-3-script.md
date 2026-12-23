# Act 3 script

The lines for missions 10 to 14, the radio, what the new people say in side jobs, and how Nana changes. Second draft: 311 mission lines, 17 bulletins and 45 everyday lines. First draft: 62 [radio lines](#the-radio-in-act-3) and 18 [for Nana](#nana-after-mission-14). None have been read aloud. The missions are in `content/script/M10.csv` to `M14.csv`, the news in `radio.csv` and the everyday lines in `common.csv`. The [mission sheets](missions/act-3.md) say what happens around them.

**To review it,** use the page kept in `review-site/script/act-3/`. After changing a line, run `python3 review-site/script/build.py`, which makes all four script pages.

The rules on [who may speak, and when](act-1-script/README.md#who-may-speak-and-when) are the same as in Act 1.

## How the new people talk

These add to the [Act 1](act-1-script/README.md#how-they-talk) and [Act 2 habits](act-2-script.md#how-the-new-people-talk).

| Character | Sentences | Habit |
|---|---|---|
| **Wren** | Fast and short, half to herself. Slow only for the log | Jokes about not existing |
| **Nobody** | A new manner with each face. Their own is lost and gentle | Says "he" about whoever they were a minute ago |
| **Pell** | Pompous until he is frightened, then very small | Tells the truth by accident |
| **Colm** | Easy, in no hurry | Modest about good deeds |
| **Bram** | Soft and tired, always half to a child | Never blames anyone aloud |
| **Ada** | Steady and plain | Notices mess, and who made it |

**Dell gets quieter.** After mission 10 the jokes mostly belong to Tick. **Nana stops saying "dear"** when she is not acting, so listen for where it is missing.

## Clues, and who says them

| Mission | Line | What it sets up |
|---|---|---|
| 10 | Wren: "Only the key. Number seventy-three." Nana: "I see" | Nana's confession in mission 14 |
| 10 | Wren: "You want a person. Somebody who was in the room" | Hask |
| 11 | Dell: "Tomatoes" | Nobody notices, and lets it go |
| 11 | Nana: "If you happen to get lost yourself, take your time" | She has heard Hask's name, and is helping |
| 12 | Pell: "How do you spell Marrow?" | He learns who is driving |
| 12 | Ada: "I do Mr. Roe's bins" | The plans in the bin, in mission 17 |
| 13 | Varga: "I was told at lunchtime" | Why she turns in mission 16 |
| 13 | Ozzie: "Anybody could've traced it." Nana: "Yes, dear. I know" | The raid. She chose it |
| 14 | Nana: "I'm asking now" | The service spine, in Act 4 |

## The number

**1,908 people die in the blackout.** Radio Understory says so once after mission 13, then leaves three seconds of silence. No other line gives the number until Dell asks Roe about it in mission 18. None compares it with Line 9 or jokes near it. Ledger FM says only that Ascendant has not given one. It never depends on how you flew.

## Nana after mission 14

Her old everyday lines would undo the memorial, so 18 new ones replace them, and replace everything she says in side jobs.

- **No "dear".** Her last one is in the confession. The checker refuses any more, even to Ozzie. The first to return belongs to Act 4.
- **She asks questions now.** "I asked who they were, and I asked what for. It's all there." She used to be proud of not asking.
- **She does not ask to be forgiven,** and never mentions the key.
- **Ada's job has its own line,** because what Ada carries matters in Act 4.

## The radio in Act 3

| When | How it sounds |
|---|---|
| **After the leak,** mission 10 | People are sorry about Dell, and use the name. The advertisers are nervous |
| **After Pell runs,** mission 12 | Nobody knows why, and everybody has a theory |
| **After the blackout,** mission 13 | Quiet. News, one line from each station with a host, and Tramline's minute for Line 9. No adverts, jokes or station names. The two Sump stations play no speech |
| **After the raid,** mission 14 | The third-stage adverts offer beds upstairs. The hosts are tired, kind and staying where they are |

- **Only Ascendant's small print says 350.** No host explains it, because nobody outside the story knows about the Cut.
- **No station compares** the blackout with Line 9.
- **Last Call has no advert** from mission 14 until the [ending](act-4-script.md#the-radio-after-the-ending).

## The Halo's two stations

66 lines, from mission 12 to after the ending. First draft, not read aloud. They come on the air in mission 12, when the Halo opens, even though the top of the Glassline is high enough to hear one of them before that.

| | Halo Classical | The Terrace |
|---|---|---|
| **Who** | Perpetua Vale. She has never been below floor 800, and is proud of it | A gossip with no name, who never says anybody else's either |
| **What is funny** | She is polite about people, and has never met one | Most of the gossip is about your passengers |
| **After the blackout** | She reads Ascendant's card, and hears what it says | Their cleaner has not come, and they have never asked where she lives |
| **Before the Cut** | Somebody on floor 240 writes to her. She is asked to play something loud, and not to stop | Every house has guests, and nobody looks over the edge |
| **After the ending** | She goes downstairs, and answers the letter | They ask somebody's name |

- **Nobody in the Halo knows about the Cut.** They are told small, odd things, and repeat them.
- **The Terrace reads the traffic** for Crown Terrace and the Aviary.
- **The letters** come in three lines, and each makes sense without the others.
- **Twelve of these lines stop at the ending,** eleven in both and one after a broadcast. Two are roadblocks, because the Halo has none by then. They are in `stops_playing` in `content/radio.json`.

## Lines that depend on you

| When | What changes |
|---|---|
| **Reaching the Paper Tiger or the rehearsal hall late** | A different line says who carried people out. It is always on foot |
| **Pausing Wren's work** | One of three short lines |
| **Each sag in the blackout** | One of four short lines, from Tick or Dell |
| **Taking the linen chute** | One line from Tick |

Everything important is in `must_play`, so no route and no speed can miss it.

## People and sounds without lines

The officer at Gate Nine, the florist, the children, the old lady with the coins and the Choir never speak. The Choir sings, which needs the music tool. The crowd that counts along in mission 13 comes from the crowd voices.

## Names on screen

Subtitles say **Caller** for the voice on the telephone in mission 14, and **The parrot** for Roe's voice in mission 12.

## A lesson and more records

First draft. Father Grin's [lesson](../gameplay/exploration-and-progress.md#route-lessons) on Gate Nine, and eight [Line 9 Records](../gameplay/exploration-and-progress.md#line-9-records): “The test” after mission 10, and “The warning” after mission 14.

- **The invoice for key 73 has two lines for Dell.** Until mission 14 they do not know whose name was torn off.
- **Hask's three letters and Roe's answer** agree with what Hask says in mission 15: he wrote three times, and was invited to watch.
- **No record mentions the Cut,** because these papers are six years old.

## Still to write

- **Songs for the Halo's two stations.**
