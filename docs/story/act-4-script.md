# Act 4 script

The lines for missions 15 to 18, both endings, and the news after each. Second draft: 333 mission lines and 15 bulletins, plus 58 lines of [radio after the ending](#the-radio-after-the-ending). None have been read aloud. The missions are in `content/script/M15.csv` to `M18.csv`, and the news in `radio.csv`. The [mission sheets](missions/act-4.md) say what happens around them.

**To review it,** use the page kept in `review-site/script/act-4/`. Read Roe's offer first, in mission 18. After changing a line, run `python3 review-site/script/build.py`, which makes all four script pages.

The rules on [who may speak, and when](act-1-script/README.md#who-may-speak-and-when) are the same as in Act 1.

## How the new people talk

These add to the [Act 1](act-1-script/README.md#how-they-talk), [Act 2](act-2-script.md#how-the-new-people-talk) and [Act 3 habits](act-3-script.md#how-the-new-people-talk).

| Character | Sentences | Habit |
|---|---|---|
| **Roe** | Calm and complete. Never hurries, never raises his voice | Offers, agrees and is sorry. He never lies and never threatens, he only says what he would do |
| **Hask** | Plain and hoarse, with an engineer's exactness | Counts, starting from two. Kind to machines and plants |
| **Varga** | Formal even when she is ashamed | Asks if there is a form |

**Nana stays careful.** She has no "dear" in any of these missions. The first one is in the last scene of the broadcast ending, and the checker refuses any before it.

## Roe's offer

Every scene after it depends on how reasonable he sounds, so these matter more than any joke.

- **He is telling the truth.** Everybody below floor 350 really would be safe.
- **He answers every question,** and his tone never changes, however bad the answer is.
- **He does not know who took his plan.** He never thinks of Ada, in either ending.
- **He never says 1,908.** Dell does, and he has to work out what it is.
- **He wants the deal** because the vote will probably fail and the Cut would go ahead. He would rather it did not.
- **The 1,908 comes early.** After it the player needs time to start listening to him again.
- **He finishes on his two best arguments:** the licence, then "Mine is certain".
- **Tick cannot settle it.** Nobody may hint that the vote will succeed.

### The test

This is how the offer is tested: read aloud, with somebody who does not know the story. The lines are on the review page, under mission 18.

1. **Tell them only this:**

   > You used to fly trams, and it was the best job in the world. One fell, 212 people died, and you were blamed. It wasn't your fault. A man called Roe had cut the power. Mrs. Quill, who gave you a job when nobody else would, had sold him the key without knowing what it was for. Last week his test killed 1,908 people.
   >
   > There isn't enough power left for the whole city. Tonight Roe will switch off the bottom third. But you've found his own secret plan. If the Halo closed for a year, the power could be mended, and nobody would have to fall. The Halo is the top of the city, where the rich live.
   >
   > You're on your way to the council with a witness, Mr. Hask. An honest police inspector, Varga, has written down what he saw. Your friend Miss Adair is listening in. A moment ago, somebody cut the power to your cab, and you nearly fell. Then Roe rings you.

   If they ask about the bird, say: "There's a parrot that copies his voice. It doesn't matter here."
2. **You read Roe. They read Dell.** Read Roe warmly, or you will be testing your performance and not the lines. Go on to Tick's "I cannot work out the council", then stop. It is the last thing a player hears before choosing.
3. **Ask three things:** Which light would you fly to, the council or his terrace? Which line decided it? How sure are you, out of ten? Ask people one at a time, discuss nothing until they have answered all three, and write down their exact words.
4. **Try it with three or four people.** That proves nothing by itself, so look for a repeated reason more than the score. If one person says something odd, ignore it. If two do, change it.

| What you hear | What it probably means |
|---|---|
| A split, mostly 4 to 7 out of 10 | It works. Leave it alone |
| All for the council, because of "We had allowed for more" | That line is still too strong for where it sits |
| All for the council, because the good side always wins | The vote does not feel risky enough |
| All for the terrace, because of "Mine is certain" | The council needs a little more hope |
| They ask who somebody is | Fix the introduction, not the scene |

**To print it,** run `python3 review-site/read-aloud/build.py`. It makes your copy, their copy and an answer sheet from the script as it is now.

Do not say which you would choose.

**Result: it passed,** reported on 23 December 2026. The developer ran it. How many people heard it, and what they said, was not written down. The offer stays as it is.

## Lines that come back

| Line | First heard | Now |
|---|---|---|
| "Two. Three. Four" | Hask, mission 7 | He never had a one, because he was still saying stop. He says it when the Halo goes dark, and never counts from one before that |
| "More wine?" | The parrot, mission 12 | Roe, on the terrace, in both endings. In one, Posy answers |
| Counting to fifteen | Varga, mission 8 | At dawn, with her back to Dell |
| "Evening, Rosie" | Dell, near the memorial | "Morning, Rosie", from the first tram |
| "Running on time" | The Tramline host, after mission 10 | The signal box, and the first tram |
| "We are in a hurry" | Anders, mission 3 | On purpose this time |
| "Where to, please?" | Tick, always | Before the choice, and then it says nothing else |

## Lines that depend on you

| When | What changes |
|---|---|
| **The three you choose,** mission 17 | Getting in, doing the job, and afterwards. Each line fits any of the three jobs |
| **The seven you did not,** mission 18 | One moment each |
| **The ending** | The last pictures, the last scene and the news |

Everything important is in `must_play`, so no route and no speed can miss it.

## Small parts

Five people speak once or twice: the old lady at the Refuge, Pell's daughter, the cook in the shaft, the engineer in the control room and a neighbour at the memorial. Each has [their own voice](../audio/voice-casting.md#small-parts). The hosts of Radio Understory and Tramline also speak in mission 18, in their usual voices.

## The radio after the ending

58 lines, for free flight. Second draft, not read aloud. They start when mission 18 ends, and the third-stage adverts stop.

| | After either ending | If you broadcast it | If you trade quietly |
|---|---|---|---|
| **How it sounds** | Relief. The top and the bottom are sharing stairs | Loud, crowded and honest. Not everybody is pleased | Calm. People sleep. Some of them nearly ask |
| **Adverts** | 8 | 10 | 10 |
| **Hosts** | 5, and one traffic report | 11, and a new station name | 11 |
| **Hermit,** on the Drip | 1 | | |

- **Neither ending is marked as the good one.** The broadcast radio has the bill, the grumbling and the cap on its peg. The quiet radio has the best night's sleep in the city, and Dell's brakes.
- **In the quiet ending nobody knows about the Cut.** Hosts may notice something odd, and never guess what it was.
- **Last Call advertises again.** In one ending they ask. In the other, "any reason" is missing, and nobody mentions it.
- **No line counts weeks,** because free flight does not move the [calendar](calendar-and-clues.md#calendar).
- **Nine older lines stop,** besides the Halo's own, because they would no longer be true. They are in `stops_playing` in `content/radio.json`:

| When | What stops |
|---|---|
| **Either ending** | The gap of 310 floors. The Slant sinking by a hand's width |
| **Broadcast** | "This broadcast is not happening." The driver whom Mrs. Okafor cannot name. Nana saying "I didn't ask why" about the Twins, and "I'm not asking" over the soup |
| **Quiet deal** | Dell "used to" fly four hundred people. Nana saying that she asked who and what for, in two lines |

- **The Halo's two stations** have their own endings, counted on the [Act 3 page](act-3-script.md#the-halos-two-stations). Both hosts come downstairs.
- **Old World Radio does not change.** It is a recording.

## Somebody at the bus stop

After either ending, one person waits at the [last bus stop](../world/districts/sump.md#who-waits-here) in Old Street. Five lines, reviewed, to be kept exactly as they are. They only talk about the bus, and nobody else mentions them.

## Side jobs after the ending

Oriel, Bram and Ada each have a last scene. The four jobs and their lines are in the [side jobs doc](side-jobs.md#after-the-ending).

## The last lesson, and all 20 records

First draft. Hask's [lesson](../gameplay/exploration-and-progress.md#route-lessons) on the service spine fits both endings. The last four [Line 9 Records](../gameplay/exploration-and-progress.md#line-9-records), “The warning”, appear after mission 15. The scene and two lines for finding all 20 are here too.

- **Hask's three letters and Roe's answer come after he has told Dell about them,** in mission 15. They agree with him: he wrote three times, and was invited to watch.
- **Dell gives things back, and does not read the names.** The broadcast ending already does that, and it should happen only once.
- **The papers do not decide the vote.** Ascendant calls the logs forged from mission 10, which is why Hask has to speak.
