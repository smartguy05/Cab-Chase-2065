# Cab Chase 2165

A flying-cab getaway game for Ubuntu, Steam Deck and Windows. One hobby developer. The spec is in `docs/`. Read `docs/README.md` first: it says where everything is and how to keep it tidy. Then go to your step in `docs/overview/build-guide.md`.

## Rules

- Work on one build step at a time, in the order given for its phase in `docs/overview/build-guide.md`. A step is done only when its "Finished when" test passes. The developer plays it before the next one starts.
- `docs/gameplay/systems-reference.md` wins if docs disagree. If something is missing or does not work, ask. Do not invent a rule silently. Update the doc in the same commit as the code.
- Keep every page in `docs/` under 500 lines, link instead of copying, and run `python3 docs/check_docs.py` before committing.
- Numbers and text come from `content/`, never hard-coded.
- Never assume a single player. Split screen and later online play depend on it.
- Graphics and AI audio are made on the developer's own computer, not in a cloud session. Models use Blender. Songs may come from an online service, and story pictures from Codex image generation, but only ahead of time. Nothing is generated while the game runs.
- Every character has a unique voice and always keeps it. Use the locked recipes in `docs/audio/voice-casting.md`.
- Before adding any asset, voice, font or library, check that its licence allows selling the game, and record it.

## Four phases

1. Story and world: cloud sessions, in `docs/` and `content/`. Runs at the same time as phase 2.
2. Engine and assets: the developer's computer, in `game/` and `tools/`. Use stand-in content until phase 1 delivers.
3. Put it together.
4. Final testing.

Repeated for each milestone. The first is Act 1 only.

## Where to look

| Topic | Doc |
|---|---|
| Everything still to do | `docs/overview/remaining-work.md`. Tick a line in the commit that finishes it, and add what you notice |
| Flying, sizes of spaces, camera | `docs/gameplay/flight-feel.md` |
| Exact rules and numbers | `docs/gameplay/systems-reference.md` |
| Traffic, police, GPS | `docs/gameplay/traffic-police-and-gps.md` |
| Data files and their checker | `content/README.md` |
| City map and its checker | `docs/world/city-map.md`, `content/map/` |
| Districts, alleys, hiding places | `docs/world/districts/` |
| Missions, step by step | `docs/story/missions/act-1.md`, `docs/story/missions/act-2.md`, `docs/story/missions/act-3.md`, `docs/story/missions/act-4.md`, `content/missions/`, `content/script/` |
| Side jobs | `docs/story/side-jobs.md`, `content/jobs.json` |
| Radio, GPS and everyday lines | `docs/story/act-1-script/README.md`, `content/radio.json`, `content/script/` |
| What to make for Act 1 | `docs/production/milestone-1-assets.md`, `content/assets.csv` |
| Screens, their words, prompts and controls | `content/text.csv`, `content/prompts.json`, `docs/gameplay/screens.md`, `docs/gameplay/gameplay-systems.md` |
| Architecture, data formats, saves, speed budget | `docs/production/technical-plan.md` |
| Cabs and accessories | `docs/gameplay/cabs-and-garage.md` |
| Decisions already made | `docs/overview/plan-and-decisions.md` |
