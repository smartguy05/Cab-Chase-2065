# The docs

The whole spec for Cab Chase 2165, in folders by subject. This page tells you where things are and how to keep it tidy. It is written for people and for AI agents.

## If you have just arrived

1. Read the [game overview](overview/game-overview.md). It takes five minutes.
2. Find your step in the [build guide](overview/build-guide.md).
3. Read only the pages your step needs, using the table below. You do not need them all.
4. Before changing a rule, look in [decisions](overview/plan-and-decisions.md#settled-decisions). It may already be settled.

**If two pages disagree,** the [systems reference](gameplay/systems-reference.md) wins. If something is missing or does not work, ask the developer. Do not invent a rule silently.

## Where everything is

### `overview/`: what we are making, and in what order

| Page | What is in it |
|---|---|
| [Game overview](overview/game-overview.md) | The pitch, the core loop, tone and scope |
| [Plan and decisions](overview/plan-and-decisions.md) | Every settled decision, risks, milestones and ideas for later |
| [Build guide](overview/build-guide.md) | The four phases, their steps, and when each is finished |
| [Remaining work](overview/remaining-work.md) | Everything still open, who does it, and what it holds up |
| [Four later items](overview/four-later-items.md) | Plans for the Acts 3 and 4 pictures, two-player places, later asset lists and indoor hidden things |

### `gameplay/`: how it plays

| Page | What is in it |
|---|---|
| [Gameplay systems](gameplay/gameplay-systems.md) | Controls, Heat and ID, police, hiding, fares and money, explained |
| [Systems reference](gameplay/systems-reference.md) | The exact rules and numbers. **This one wins** |
| [Flight feel](gameplay/flight-feel.md) | Speeds, handling, help from the cab, sizes of spaces, camera |
| [Traffic, police and GPS](gameplay/traffic-police-and-gps.md) | Traffic, giants, lane markers, police units and routes |
| [Cabs and garage](gameplay/cabs-and-garage.md) | Cabs, upgrades, accessories and looks |
| [Exploration and progress](gameplay/exploration-and-progress.md) | GPS use, free flight, hidden things, ranks and achievements |
| [Two players](gameplay/two-player.md) | Split screen, a monitor each, and online later |
| [Screens](gameplay/screens.md) | Every screen and what it does |

### `world/`: the city

| Page | What is in it |
|---|---|
| [The city](world/city.md) | The five layers, billboards, fog, day and night |
| [City map](world/city-map.md) | Where every district, lane and shortcut is |
| [District sheets](world/districts/README.md) | Landmarks, alleys and hiding places, one page for each layer |

### `story/`: people, missions and words

| Page | What is in it |
|---|---|
| [Characters and story](story/characters-and-story.md) | The cast, factions, the help, the campaign and the endings |
| [Act 1 missions](story/missions/act-1.md) | Missions 1 to 4, step by step |
| [Act 2 missions](story/missions/act-2.md) | Missions 5 to 9, step by step |
| [Act 3 missions](story/missions/act-3.md) | Missions 10 to 14, step by step |
| [Act 4 missions](story/missions/act-4.md) | Missions 15 to 18 and both endings, step by step |
| [Calendar and clues](story/calendar-and-clues.md) | When each mission happens, and who knows what |
| [Act 2 script](story/act-2-script.md) | How the Act 2 people talk, clues, lessons and records |
| [Act 3 script](story/act-3-script.md) | How the Act 3 people talk, clues, a lesson and records |
| [Act 4 script](story/act-4-script.md) | How Roe and Hask talk, lines that come back, the read-aloud test, and what finding all 20 records adds |
| [Story pictures](story/story-pictures.md) | Rules for every still picture, and where the lists are |
| [Side jobs](story/side-jobs.md) | Job templates, cargo and pay |
| [Act 1 script](story/act-1-script/README.md) | Radio, Tick, passenger and GPS lines, one page each |

### `audio/`: sound

| Page | What is in it |
|---|---|
| [Radio, voice and sound](audio/radio-voice-and-sound.md) | Stations, music, voices and sound effects |
| [Voice casting](audio/voice-casting.md) | The locked recipe for every voice |

### `production/`: how it gets made

| Page | What is in it |
|---|---|
| [Technical plan](production/technical-plan.md) | Systems, data files, speed budget, packs and saves |
| [Art, production and Steam](production/art-production-and-steam.md) | Visual style, the engine test, tools and licences |
| [Milestone 1 asset list](production/milestone-1-assets.md) | Everything to make for Act 1 |
| [Making vehicles](production/making-vehicles.md) | How to make cabs, traffic and giants |
| [3D modelling and review](production/modelling-review.md) | How models should look, and how to check and hand them over |

**Not in this folder:** numbers and words that the game reads are in [`content/`](../content/README.md). Tools explain themselves in their own folders, such as the [engine test](../tools/engine_test/README.md).

## Keeping it tidy

- **One subject, one home.** Write a rule in full once, and link to it from everywhere else. Do not copy it.
- **Under 500 lines a page.** When a page nears that, trim what is out of date first. If it is still too long, turn it into a folder: a `README.md` with the shared rules and a table of parts, and one page for each part. The [district sheets](world/districts/README.md) show how.
- **Put a new page in the folder that fits,** and add it to the table above. Make a new folder only when at least two pages need it.
- **Names** are small letters with hyphens, and no numbers in front. Two agents once took the same number three times in a day.
- **Links are relative,** and point at the heading when you can, such as `flight-feel.md#lane-assist`. Renaming a heading breaks links to it, so run the checker.
- **Plain English.** Short sentences, tables for facts, and no jargon without an explanation.
- **Mark guesses** as "First draft, not tested".
- **Change the doc in the same commit** as the code or data it describes.

## Before you commit

```
python3 docs/check_docs.py
python3 content/check_data.py
python3 content/map/check_map.py
```

The first checks links, page length and that every page is listed here. The other two compare the docs with the game's data.

## Working alongside another agent

More than one agent often works on this repository at once.

- **Merge `main` before you start and before you push.** Small, frequent merges are painless and large ones are not.
- **Decision numbers** in [decisions](overview/plan-and-decisions.md#settled-decisions) clash easily. Take the next free one just after merging. If both sides used the same number, the one already on `main` keeps it.
- **If you still have edits to the old numbered files,** such as `13-systems-reference.md`, merge as usual: Git follows files that were moved. The script and the district sheets were split as well, so move edits to those by hand.
