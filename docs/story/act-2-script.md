# Act 2 script

The lines for missions 5 to 9, the radio, and what the new people say in side jobs. Second draft: 274 mission lines, 18 bulletins and 54 everyday lines. First draft: 26 [darker adverts](#darker-adverts) and 60 [radio lines](#new-radio-chatter). None have been read aloud. The missions are in `content/script/M05.csv` to `M09.csv`, the radio in `radio.csv` and the everyday lines in `common.csv`. The [mission sheets](missions/act-2.md) say what happens around them.

**To review it,** use the page kept in `review-site/script/act-2/`. After changing a line, run `python3 review-site/script/build.py`, which makes this page and the Act 1 page.

The rules on [who may speak, and when](act-1-script/README.md#who-may-speak-and-when) are the same as in Act 1.

## How the new people talk

These add to the [Act 1 habits](act-1-script/README.md#how-they-talk).

| Character | Sentences | Habit |
|---|---|---|
| **Sixpence** | Short, bright, often with "!" | Polite to objects. Never understands that it is a crime |
| **Hettie** | Blunt and practical | Orders people to eat |
| **Father Grin** | Rolling and grand, until he means it. Then short | "My child". Cross with himself for being good |
| **Teddy** | Polite and hurried | Always knows the time |
| **Dr. Sorrel** | Exact, no comfort in them | States awful things as facts |
| **Marguerite** | Sweet and unhurried | "Dear". Never says what she did |
| **Tolliver** | Loud, for the cameras. Quiet and good when they are off | Talks about how he looks |
| **Nobody** | Pleasant and vague | Unsure of things people are always sure of |

## Clues, and who says them

| Mission | Line | What it sets up |
|---|---|---|
| 5 | Sixpence: "They have only coloured in the top" | The Cut |
| 5 | Nana: "The less this office knows about those, the better" | She has dealt with Ascendant before |
| 6 | Stranger: "I signed it. There was a lunch" | Pell, in mission 12 |
| 7 | Sorrel: "It was four last week. It is five now" | The flicker grows |
| 7 | Sorrel, to an old man: "Eat something that didn't grow under a lamp" | Hask. With the tomato plant beside him, it can be linked to mission 8 |
| 7 | Old man: "You land like a tram pilot" | He knows who Dell is |
| 8 | Dell: "Nobody pays to silence a man who saw nothing" | Dell's first doubt |
| 8 | Dell: "Nana?" and no answer | Nana's secret, in mission 14 |
| 9 | Advert: "A better city, starting at the top" | The Cut, in public |
| After 9 | Soft Landing advert: no longer insures "homes on the lower floors" | Somebody has told the insurers |

**Dell never mentions the tomato plant.** If they did, they would have to recognise the witness in mission 8. Players may get there first.

**Nana really has not heard of the Cut.** She sold access codes without knowing what they were for. So her answer in mission 6 is honest, and her silence in mission 8 is not.

## Names that stay hidden

Subtitles would give people away, so `shown_as` in the mission file replaces the name on screen for the whole mission: **Customer** for Nobody, **Stranger** for Pell and **Old man** for Hask. Their voices do not change. `name_hidden_until` in `content/fares.json` says when each name may appear, and the checker refuses a mission that would give one away.

## Story pictures

| Set | Pictures |
|---|---|
| `S07_fitting` | Ozzie under the cab with Gerald, the new lift unit. Then Nana in the doorway |
| `S09_regulars` | 1. The cab on every billboard. 2. Children playing cabs. 3. Nana counting money, not smiling. 4. **Ada emptying the bin in Roe's office,** with Roe at the window, seen from behind. 5. The advert, with only the top of the city coloured in |

Nobody names Ada or Roe, and she has no line. Players should know her face again in mission 12.

## Agreed ideas

- **Benny's cousin was on Line 9.** In mission 1 Benny said a cousin "used to ride" it. In mission 9 Benny gives the name, Frankie, and Dell knows the seat: "Row six. By the window." Benny has always known who Dell was, and kept asking for them.
- **Hask recognises Dell** as a tram pilot, and says only "Yes."
- **Uncle Bao commentates on the race.** It plays from every screen, so you hear him whatever your radio is doing.
- **Sergeant Tolliver means it.** Off the microphone he says "That was real flying."
- **Grin keeps the button** and gives back the rest.

## People without lines

The waiter, the man in the dressing gown, the officer at the check, the florist, the caller and the trumpeter never speak. Others tell you what they did. That keeps the number of voices down.

## Darker adverts

First draft. They replace the Act 1 adverts after mission 4 and run until mission 14. Nobody threatens you outright. Each business just knows a little more than it should.

- **Two for each of the nine advertisers** from the start of Act 2, and eight more that wait for a mission.
- **Ascendant never says "Lift Renewal Programme" before mission 9,** when it is announced.
- **Two finish an Act 1 joke:** Gleam finds its tenth dentist, and the woman with the soap does turn her head.
- **The Constabulary describes your cab badly** after mission 9, whatever colour you have painted it.
- **Kept for the third stage:** offers to move people out of the Shade, and the number 350. Nobody says which floor the Cut stops at until mission 12.

## New radio chatter

First draft. The five stations with hosts get 36 new lines, added to the Act 1 ones. They are about people quietly getting ready: pans tied down, a hand bell in the signal box, shoes by the door.

- **Adstream runs a blank advert.** "It has been paid for. We are not told by whom." This sets up the Blank, in [mission 17](missions/act-4.md#17-favours).
- **The Tramline host hides the card they were sent to read.** This prepares for Act 3, when they stop reading the script.
- **No line depends on something you may have skipped,** such as helping people in mission 6.

**The two Sump stations** are written too, with 11 lines for Old World Radio and 12 for the Drip, because the Sump opens in mission 7. They stay off the air until then, even though the Shade is low enough to hear them, and they still need songs.

| Station | The joke | Underneath it |
|---|---|---|
| **Old World Radio** | Recorded before lift, for people on solid ground. "And now the weather. Dry." | Nobody ever switched it off |
| **The Drip** | A hermit reads out other people's lost post | They are kind about it. One birthday card, six years old, is from somebody "getting the tram". Nobody says which tram. One letter complains about a street sweeper, which sets up [mission 15](missions/act-4.md#15-the-witness) |

Neither has adverts or news.

## Lessons and records

First draft. Three [lessons](../gameplay/exploration-and-progress.md#route-lessons): Sixpence on the freight lifts, Dr. Sorrel on the Overflow, and Ozzie on the Drop. Four [Line 9 Records](../gameplay/exploration-and-progress.md#line-9-records), “The inquiry”.

- **Dell says what they see on a record, and never what it proves.** Varga tells them the evidence was changed in mission 16.
- **Each lesson says why the route matters to its teacher.** Sixpence was once kept in a box. Dr. Sorrel hides patients. Ozzie knows how near the bottom is.

## Still to write

- **Songs for the Sump's two stations.**
