# Remaining work

Everything still open, in one list, so nothing is missed. Tick a line in the same commit that finishes it, and add a line as soon as you notice something new. How each build step works is in the [build guide](build-guide.md), and is not repeated here.

**Who:** *You* is the developer. *Cloud* is story and data work in a cloud session. *Codex* is anything made on the developer's own computer with an agent.

## Do these next

1. **You:** the engine test, step 2.0. Everything in the game waits for it.
2. **You:** mark the screen text and prompts on their review page.
3. **You:** read Act 1 aloud, one mission at a sitting.
4. **Cloud:** the picture lists for Acts 3 and 4. They need nothing from you first.

## Milestone 1: Act 1

### Words and rules

- [ ] **You:** read missions 1 to 4 aloud. [How to do it](#reading-act-1-aloud). *Done when you laugh in the right places.*
- [ ] **You:** review the screen text and [prompts](../gameplay/screens.md#prompts), then settle D96. *Done when every item is marked good.*
- [ ] **Cloud:** make the changes from both. *Done when the checkers pass and the asset list has the new recording counts.*
- [ ] **You:** read and agree the four rule pages in [before coding starts](plan-and-decisions.md#before-coding-starts).

### Tests that hold up other work

- [ ] **You:** engine test, 2.0. *Holds up every system.*
- [ ] **Codex, then you:** art test, 2.A: one cab, one tower and one corner in three kinds of light. *Holds up the art guide and every final model.*
- [ ] **Cloud, from your notes on the art test:** write the art guide.
- [ ] **You:** voice audition, 2.B. *Holds up every final voice.* Then lock each recipe in [voice casting](../audio/voice-casting.md).
- [ ] **You:** music test, 2.C, with the prompts marked for it in `content/music.json`. *Holds up every song.*

### Systems and assets

- [ ] **Codex:** steps 2.1 to 2.10, in order, with both stopping points.
- [ ] **Codex:** every row of the [asset list](../production/milestone-1-assets.md), in its order of work. The rows hold their own state.
- [ ] **Codex, then you:** the vehicle models. Neither the first set nor the first revision has the look you want, so none is accepted yet. *Done when you say one vehicle is right, and the rest match it.* Do one vehicle first, not all of them.
- [ ] **You, then Cloud:** write down what the look needs, from your feedback to Codex, in the [visual style](../production/art-production-and-steam.md). Then every later model starts from it. It becomes part of the art guide.
- [ ] **Codex:** the three files that `tools/vehicles/freight/README.md` links to and that were never committed: `scale.png`, `freight.jpg` and `launch.mp4`. Or remove the links.
- [ ] **You, in the engine:** look at each vehicle from behind at 100 m, in fog. *Done when you can tell what each one is.*
- [ ] **You:** choose the sign lettering and the reading font, and check their licences.

### Put together and test

- [ ] Phase 3, steps 3.1 to 3.5, and phase 4, checks 4.1 to 4.6.
- [ ] **You:** settle what only playing can: the three points in [Act 1](../story/missions/act-1.md#still-to-decide-by-playing).
- [ ] **You:** can a new player finish mission 1 with the prompts on, and mission 4 with them off?
- [ ] **Cloud:** correct every number that playing proves wrong, and take "not tested" off the ones that hold.

## Milestone 2: two players

- [ ] **Cloud:** play areas for [Cops and Cabbies](../gameplay/two-player.md), about 2 km across and three layers deep. *Done when each has start points, drop-offs, hiding places and roadblock spots on the map.*
- [ ] **Cloud:** the cop's rules in full: scan beam, drone, roadblock and alert, with recharge times in `content/tuning.json`.
- [ ] **Cloud:** screen text and prompts for both sides, the short symbols that stand for destinations, and the setup screen.
- [ ] **Cloud:** [whose lines are heard](../story/act-1-script/README.md#who-may-speak-and-when) when both cabs have something to say.
- [ ] **Codex:** build it, split screen first. **You:** play it with somebody.

## Milestone 3: the full story

### Words and pictures

- [ ] **Cloud:** picture lists for Act 3: `S14_fifteen_minutes`, `S14_lowtide`.
- [ ] **Cloud:** picture lists for Act 4: `S15_sorrel`, `S15_chandelier`, `S16_call`, `S16_hat`, `S17_table`, `S17_nine_forty`, `S18_dock`, `S18_names`, `S18_tram`. *Done when each has its pictures described as in [Act 2](../story/act-2-script.md#story-pictures).*
- [ ] **Cloud:** goals, mission cards, failure words, quirks and favours for missions 5 to 18, the other five lessons, races and allies, in `content/text.csv`. Prompts are already written. Tick's failure lines need gentler versions around missions 13 and 14.
- [ ] **You:** read Acts 2, 3 and 4 aloud. Only Roe's offer has been.

### World

- [ ] **Cloud, when each district is built:** a window, balcony or new place for the eight hidden things that [sound as if they are indoors](../world/districts/README.md). Dell never leaves the cab.
- [ ] **You:** fly the Sump and the Halo before their art is made. Widths, dead zones and gardens are all guesses.

### Assets

- [ ] **Cloud:** asset lists for Acts 2, 3 and 4, one act at a time, once Act 1 has shown how long things take. *Done when the checker compares them with the data, as it does for Act 1.*
- [ ] **Codex and you:** make them. This includes the other four cabs, the Stopper and Plunger, the 14 Act 1 rows marked "can wait", and the songs marked `later`.

## Milestones 4 to 6

Rival Cabs and Partners, a monitor for each player, online play, then the [reach goals](plan-and-decisions.md#reach-goals). Do not plan these in detail until milestone 2 has been played. Each needs its own rules, words and asset list first.

## Before any release

The four checks in [before anything is released](plan-and-decisions.md#before-anything-is-released), and:

- [ ] **You:** somebody else tries the flashing light warning, the softer flashing setting and the colour-blind colours.
- [ ] **You:** fill in who made what for the credits, from the licence column of the asset list.

## Reading Act 1 aloud

Missions 1 to 4 are about ten minutes of talking, so allow half an hour in all. Use the script review page, kept in `review-site/script/`.

1. Do one mission at a sitting, in order. Play both parts, or get somebody to read with you.
2. Say each line once, at normal speed, without practising.
3. Mark a line if you **stumble**, if it is **too long** for the moment, or if a joke **falls flat**. A word of explanation is enough.
4. Leave radio, passengers and GPS lines for another day. They are heard one at a time, so sample ten of each.
