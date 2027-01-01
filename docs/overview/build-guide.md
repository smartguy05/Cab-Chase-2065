# Build guide

The four phases, the steps in each, and how to know each one is finished.

## Four phases

```mermaid
flowchart LR
    P1[Phase 1: Story and world, in the cloud] --> P3[Phase 3: Put it together]
    P2[Phase 2: Engine and assets, on your computer] --> P3
    P3 --> P4[Phase 4: Final testing]
```

| Phase | What it makes | Where | Works in |
|---|---|---|---|
| **1. Story and world** | City map, missions, script, radio, side jobs, characters, data files | Cloud | `docs/`, `content/` |
| **2. Engine and assets** | The game systems, plus models, sounds, voices and music | Your computer | `game/`, `tools/` |
| **3. Put it together** | Real map, missions, voices and art working in the game | Your computer, with script fixes from the cloud | All |
| **4. Final testing** | Balance, bugs, speed, all three platforms | Your computer and Steam Deck | All |

**Phases 1 and 2 run at the same time.**

**Go round once for each milestone, not once for the whole game.** The first round makes Act 1 only. That gives you a finished, playable game much sooner, and what you learn improves the next round. The [milestones](plan-and-decisions.md#milestones) are the later rounds.

**Testing happens in every phase.** Each build step below has its own test. Phase 4 is for what can only be judged once everything is together. If all testing waited for phase 4, a problem with the flying could mean redoing everything built on top of it.

### How phases 1 and 2 stay in step

- They meet in the data files described in the [technical plan](../production/technical-plan.md#data-files). Phase 2 uses simple stand-ins until the real content arrives, so neither waits for the other.
- Phase 1 never edits `game/`. Phase 2 edits story and map files only to correct tuning numbers.
- Both merge into `main` often.
- If a rule in the docs does not work, the doc is changed in the same commit as the code.
- Drop real content in as soon as it is ready, even during phase 2. The more of this happens early, the easier phase 3 will be.

## Is the spec ready?

| Area | State | Needed by |
|---|---|---|
| Flying, camera, damage | Ready | |
| Heat, ID, being seen, being caught | Ready | |
| Traffic, police, GPS rules | Ready | |
| Cabs, upgrades, accessories, economy | Ready | |
| Screens and controls | Ready | |
| Systems, data formats, saves | Ready | |
| [Words on the screen and prompts](../gameplay/screens.md#words-on-the-screen) | Agreed for all 18 missions. Not tested in play | Step 2.6 |
| Engine choice | Unreal 5.9.0, [chosen by you](plan-and-decisions.md#settled-decisions) before four checks of step 2.0 were done: split screen, an hour in the editor, Steam Deck and Windows | |
| Art guide | **To write, after the first art test** | Making final models |
| Voice recipes | **Needs the audition** | Making final voices |
| [City map](../world/city-map.md) | First draft written, with [district sheets](../world/districts/README.md) for every layer | Phase 3 |
| Missions 1 to 4 in detail | First draft written | Phase 3 |
| [Side job templates](../story/side-jobs.md) | First draft written | Step 2.6 |
| [Script for Act 1](../story/act-1-script/README.md) | Done and approved, 1 January 2027 | Phase 3 |
| [Asset list for milestone 1](../production/milestone-1-assets.md) | First draft written, with [music prompts](../audio/radio-voice-and-sound.md#making-the-music) | Steps 2.A to 2.E, and 3.5 |
| Two-player play areas | To write | Milestone 2 |
| [Missions 5 to 9](../story/missions/act-2.md) in detail | First draft written, with a [first draft script](../story/act-2-script.md). Not read aloud | Milestone 3 |
| [Missions 10 to 14](../story/missions/act-3.md) in detail | First draft written, with a [first draft script](../story/act-3-script.md). Not read aloud | Milestone 3 |
| [Act 4](../story/missions/act-4.md) in detail | Third draft written, with a [first draft script](../story/act-4-script.md). Only Roe's offer has been read aloud, and it passed | Milestone 3 |

What is still open, and who does it, is in [remaining work](remaining-work.md).

"Ready" means a programmer should not have to guess. It does not mean the numbers are right. Only playing will tell us that.

## Phase 1: Story and world

For milestone 1, in this order:

| # | Step | Finished when |
|---|---|---|
| 1.1 | **[City map](../world/city-map.md).** Draft done. All 13 districts placed, main lanes, routes between layers | Every mission's journey can be traced on it, and distances match the flight speeds |
| 1.2 | **[Data files](../../content/README.md).** Draft done. For cabs, accessories, fares and tuning numbers | They match the docs, and use the agreed formats |
| 1.3 | **[District sheets](../world/districts/README.md).** Draft done. For all 13 districts | Each has landmarks, routes, hiding places and hidden things placed |
| 1.4 | **[Mission sheets and files](../story/missions/act-1.md)** for 1 to 4, and all [side job templates](../story/side-jobs.md). Drafts done | Each can be played through on paper with the Heat and ID numbers |
| 1.5 | **[Script for Act 1](../story/act-1-script/README.md),** including GPS lines and six radio stations. Done and approved, 1 January 2027 | Read aloud from start to finish, and you laugh in the right places |
| 1.6 | **[Asset list](../production/milestone-1-assets.md)** for milestone 1. Draft done | Every model, sound and picture phase 2 must make is on it |

After that it carries on to Acts 2 to 4 while phases 3 and 4 finish Act 1.

## Phase 2: Engine and assets

### The game systems

| # | Step | Finished when |
|---|---|---|
| 2.0 | **Engine test.** The seven checks in the [production doc](../production/art-production-and-steam.md#the-engine) | Unreal passes, or Godot is chosen. Version locked |
| 2.1 | **Foundation.** Project, folders, Git LFS, data loading, input with remapping, debug menu | Every action can be remapped on the Manba One and keyboard. Linux and Windows builds both start. A small test [pack](../production/technical-plan.md#packs-mods-and-extra-content) changes a number in the built game, and a broken one is refused politely |
| 2.2 | **Flight.** The Hackney in plain grey towers | All five tests in the [flight doc](../gameplay/flight-feel.md#testing-it) pass |
| 2.3 | **Damage and cabs.** Crash strength, damage stages, Wasp and Brick | The three cabs feel different, and damage shows where you hit |
| 2.4 | **Living lanes.** Route network, traffic, GPS and mini-map in one grey block | You can follow the GPS, ignore it and be rerouted. The speed budget is met |
| 2.5 | **Police.** Seeing, Heat, ID, Wrench, Snake, Drip and hiding | A stranger can explain why they were chased and how they escaped |
| 2.6 | **Jobs.** Fares, mood, pay, offers and the in-flight display, using two stand-in jobs | Ten jobs in a row are fun without any story |
| 2.7 | **City loading.** Three layers of grey blocks with the Drop | Falling from the Glassline to the Shade has no pauses |
| 2.8 | **Garage and progress.** Upgrades, accessories, paint, saves, reputation, rank, achievements | Quit and reload loses nothing |
| 2.9 | **Missions, dialogue and radio.** The systems only, with stand-in content | A test mission runs from a data file, with subtitles and a news break afterwards |
| 2.10 | **Free flight, passengers, time and weather** | An hour of free flight stays interesting |

**Two stopping points.** After 2.2, if flying is not fun, stop and fix it. After 2.6, if chases and jobs are not fun without story or art, stop and fix that. Nothing later will rescue either one.

The Stopper and Plunger can wait for milestone 3, because Act 1 does not need them.

### The assets

These run alongside the systems, on the same computer:

| # | Step | Finished when |
|---|---|---|
| 2.A | **First art test,** then the art guide | One cab, one tower and one corner look right in three kinds of light |
| 2.B | **Voice audition,** then locked recipes | Every character sounds different, and the sad lines work |
| 2.C | **Music test,** then songs for six stations | You would leave each station on |
| 2.D | **Models:** three cabs, police, traffic, Act 1 characters, building kits for three layers | They match the art guide and the speed budget |
| 2.E | **Sound effects** | The cab sounds heavy, and each police unit can be recognised by ear |

The game's project, its scripts and how to add a system to it are in [`game/`](../../game/README.md).

Do not make final models before 2.A, or final voices before 2.B and the script.

## Phase 3: Put it together

| # | Step | Finished when |
|---|---|---|
| 3.1 | Replace the stand-in city with the real map | The GPS can reach every open place |
| 3.2 | Mission 3, start to finish | It matches its sheet and is worth replaying |
| 3.3 | Missions 1, 2 and 4, and the side jobs | Someone new finishes Act 1 without help |
| 3.4 | Voices, radio and story stills | No line is missing, and the radio reacts to the last mission |
| 3.5 | Art replaces the grey blocks, one district at a time, Noodle Heights first | No grey is left in the three open layers, and the eight [hidden things that sound indoors](four-later-items.md#hidden-things-that-sound-indoors) are in their new spots |

## Phase 4: Final testing

| # | Check | Finished when |
|---|---|---|
| 4.1 | **Playthroughs** by you and at least three people who have not seen it | They finish, and can say what they enjoyed |
| 4.2 | **Balance** of money, Heat, ID and difficulty | The intended spending in the [systems reference](../gameplay/systems-reference.md#money) holds up |
| 4.3 | **Platforms:** Ubuntu, Windows and Steam Deck | Speed targets met on each, and saves move between them |
| 4.4 | **Controls and comfort:** Manba One, Steam Deck, keyboard, every comfort option | Everything can be done on each |
| 4.5 | **Breaking it on purpose:** quitting mid-mission, unplugging the controller, flying into everything | No lost progress and no crashes for two hours straight |
| 4.6 | **Licences and Steam,** only if releasing | Every asset is recorded, and Steam's checks pass |

Then the next milestone begins again at phase 1.

## Starting on your computer

1. Get the latest version of this repository.
2. Open Claude in the project folder. It reads `CLAUDE.md` first, which points to the right docs.
3. Ask it to begin step 2.0, the engine test.

Do one step at a time, and play the result before moving on.
