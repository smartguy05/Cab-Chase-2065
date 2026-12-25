# Plan for the four later items

Four pieces of story and world work are still open once Act 1's words are done. This page says how each gets finished. Everything else that is open is in [remaining work](remaining-work.md).

First draft. Counts marked "about" are guesses until the work is done.

## Order

| Order | Item | Start | Must be done before |
|---|---|---|---|
| **1** | [Story picture lists](#story-picture-lists) for Acts 3 and 4 | Now. It waits for nothing | The asset lists for Acts 3 and 4 |
| **2** | [Hidden things](#hidden-things-that-sound-indoors) that sound indoors | Choose the new spots now. Place them as each district is built | Step 3.5 of milestone 1, for three of them |
| **3** | [Places for two-player games](#places-for-two-player-games) | When the Hackney flies well, after step 2.2 | Milestone 2 |
| **4** | [Asset lists](#asset-lists-for-acts-2-to-4) for Acts 2 to 4 | When Noodle Heights is finished, in step 3.5 | Milestone 3 |

**Two dates have changed:**

- **All eight hidden things are in Act 1's layers,** not in later ones. Two dogs and a cat can be found from the start, so they are needed for milestone 1. The five records only appear after missions 8 and 10.
- **The first two-player places cannot use the Sump or the Halo.** Neither is built until milestone 3, which comes after two-player.

## Story picture lists

Eleven sets have their scenes and lines, but nothing says what each picture shows. Two are in Act 3 and nine in Act 4.

| Step | Who | Done when |
|---|---|---|
| **1. Write Act 3's two sets** | Cloud | Each picture has what it shows, which line it sits under, and one slow movement |
| **2. Write Act 4's nine sets** | Cloud | The same, with both endings |
| **3. Put them on a review page** | Cloud | Each picture is beside its lines, with ticks and notes |
| **4. Review them** | You | Every picture is marked good |
| **5. Save them** | Cloud | They are in the act scripts, and the checker finds a list for every set a mission uses |

**Rules for every set:**

- **Dell's face is never shown,** because there are four looks. Use hands, hat, back or shadow. A picture that shows the back of the head must be made four times, so avoid it.
- **One picture for every one or two lines,** and none without a reason to be there.
- **The protected moments are described, never explained.** No picture may point out a link between two scenes.

| Set | What it covers | Pictures |
|---|---|---|
| **S14_fifteen_minutes** | The telephone call, and packing up the garage | About 3 |
| **S14_lowtide** | Boots in the noodle shop, the sign on the van, Nana by the water, two empty hooks | About 4 |
| **S15_sorrel** | Dr. Sorrel at the dock with a jar of coins | About 3 |
| **S15_chandelier** | The tomato plant, and Hask listening to people count | About 2 |
| **S16_call** | The lamp-radio rings, and Nana knows the voice | About 3 |
| **S16_hat** | Varga's hat on the wall, and the fines paid back | About 3 |
| **S17_table** | Ada's taped strips on the table. An extra picture if the plate was posted | About 5 |
| **S17_nine_forty** | Pell and the drawing, then Ada going back in | About 2 |
| **S18_dock** | The key, Gerald polished, and the tin | About 4 |
| **S18_names** | The broadcast ending: the terrace, the staff stairs, the names, dawn, the depot | About 9 |
| **S18_tram** | The quiet ending: the table, the terrace, Ada and the bins, the plant, the cap | About 6 |

That is about 44 pictures. The opening of the game has 4.

## Hidden things that sound indoors

Dell never leaves the cab, so each needs a spot you can hover beside. You asked for these to wait until their districts are built. This keeps to that, and only chooses the spots early.

| Step | Who | Done when |
|---|---|---|
| **1. Choose the eight spots** | You, from the table below | Each is marked good or changed |
| **2. Leave the map alone** until its district is being built | Everyone | |
| **3. Move each one with its district** | Codex, in step 3.5 | A cab can hover within 6 m and collect it |
| **4. Correct its name and floor** in the same commit | Codex | `check_map.py` passes, and the district sheet says the same |

| Now | Suggested spot | What, and when it appears |
|---|---|---|
| **In the ticket office drawer** | Asleep on the ticket office window ledge | Cat, Tramway Cross. After mission 1 |
| **Behind the Golden Door** | On the ledge above the Golden Door | Dog, Ledger Row. After mission 2 |
| **On a security desk** | On the roof of the security hut | Dog, Ascendant Plaza. After mission 2 |
| **Varga's old desk, police pound** | The same desk, thrown out in the pound yard | Record. After mission 8 |
| **Test control room** | On its outside balcony | Record. After mission 10 |
| **Scheduling office** | On its window sill | Record. After mission 10 |
| **Accounts, on somebody's chair** | A broken chair, put out on the Accounts balcony | Record. After mission 10 |
| **Safety office, unopened post** | The post box outside its window, overflowing | Record. After mission 10 |

## Places for two-player games

The two-player rules ask for part of the city, about 2 km across and three layers deep, but nobody has said which part. These two were picked by measuring the map.

| Place | What is in it | Hiding places | Why |
|---|---|---|---|
| **East side** (build first) | Ledger Row, Tangle Market and Tramway Cross, with part of the Shade | 48 | The most ways to hide, from bankers to market stalls |
| **West side** | Billboard Gorge, Noodle Heights, Lantern Row and the Slant | 28 | More open, so it favours the cop |
| **Deep or high** (milestone 3) | The Sump or the Halo | To count | Only once they are built |

Both of the first two include the Drop, and both use only the Glassline, Middles and Shade.

| Step | Who | Done when |
|---|---|---|
| **1. Fly both places in grey blocks** | You | You can cross one in about 30 seconds, and it feels neither cramped nor empty |
| **2. Set the edges** | Cloud | Each has edges you cannot fly past, and a rule for what happens there |
| **3. Place the starts and drop-offs** | Cloud | No start sees the other, and no drop-off is much nearer than the rest |
| **4. Place roadblocks and lookalike cabs** | Cloud | Every way out has at least one alternative, and no spot has just one cab |
| **5. Write the cop's tools in full** | Cloud | Ranges and recharge times are in `content/tuning.json` |
| **6. Teach the checker** | Cloud | It fails if a place has too few exits, hiding places or drop-offs |
| **7. Review the plans on a page** | You | Both are marked good |
| **8. Play five rounds on each** | You and a friend | Each side wins at least once |

**Only three cabs exist by milestone 2:** the Hackney, Wasp and Brick. The [two-player rules](../gameplay/two-player.md#rules-for-every-mode) promise all of them, which becomes true in milestone 3.

## Asset lists for Acts 2 to 4

Everything that has to be made: models, pictures, sounds, songs and voices.

**One list, not four.** `content/assets.csv` gets an `act` column. A thing used in several acts stays on one row, under the act that needs it first.

| Step | Who | Done when |
|---|---|---|
| **1. Time the first district** | You | You know roughly how long a landmark, a person and a sound take |
| **2. Add the `act` column** | Cloud | Every row of today's list says 1, and nothing else changes |
| **3. Make the checker work for any act** | Cloud | It names whatever the data uses and the list lacks, one act at a time |
| **4. List Act 2** | Cloud | The checker finds nothing missing |
| **5. List Act 3** | Cloud | The same |
| **6. List Act 4** | Cloud | The same, including both endings |
| **7. Add an act filter to the asset page** | Cloud | You can see one act at a time |
| **8. Cut what is too much** | You | Every row is marked must, can wait or cut |

| Act | The big new things | New voices in its missions |
|---|---|---|
| **Act 2** | The Sump, Tolliver and the race | 12 |
| **Act 3** | The Halo and Gate Nine, the blackout, two picture sets | 5 |
| **Act 4** | The service spine, the first tram, both endings, nine picture sets | 7 |

Side jobs, lessons, records and radio add to each act. The checker will count those.

**Why this is last:** every guess about how long things take is worthless until one district is finished. The Act 1 list has 318 rows, so listing three more acts too early means doing it twice.
