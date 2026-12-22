# Cab Chase 2165

A flying-cab getaway game for Ubuntu, Steam Deck and Windows. One hobby developer. The spec is in `docs/`; start with `docs/17-build-guide.md`.

## Rules

- Work on one build step at a time, in the order given for its phase in `docs/17-build-guide.md`. A step is done only when its "Finished when" test passes. The developer plays it before the next one starts.
- `docs/13-systems-reference.md` wins if docs disagree. If something is missing or does not work, ask. Do not invent a rule silently. Update the doc in the same commit as the code.
- Numbers and text come from `content/`, never hard-coded.
- Never assume a single player. Split screen and later online play depend on it.
- Graphics and AI audio are made on the developer's own computer, not in a cloud session. Models use Blender. Songs may come from an online service, but only ahead of time. Nothing is generated while the game runs.
- Every character has a unique voice and always keeps it. Use the locked recipes in `docs/12-voice-casting.md`.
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
| Flying, sizes of spaces, camera | `docs/11-flight-feel.md` |
| Exact rules and numbers | `docs/13-systems-reference.md` |
| Traffic, police, GPS | `docs/14-traffic-police-and-gps.md` |
| Data files and their checker | `content/README.md` |
| City map and its checker | `docs/18-city-map.md`, `content/map/` |
| Districts, alleys, hiding places | `docs/19-district-sheets.md` |
| Missions, step by step | `docs/20-act-1-missions.md`, `docs/24-act-2-missions.md`, `content/missions/`, `content/script/` |
| Side jobs | `docs/21-side-jobs.md`, `content/jobs.json` |
| Radio, GPS and everyday lines | `docs/22-act-1-script.md`, `content/radio.json`, `content/script/` |
| What to make for Act 1 | `docs/23-milestone-1-assets.md`, `content/assets.csv` |
| Screens and controls | `docs/15-screens.md`, `docs/02-gameplay-systems.md` |
| Architecture, data formats, saves, speed budget | `docs/16-technical-plan.md` |
| Cabs and accessories | `docs/05-cabs-and-garage.md` |
| Decisions already made | `docs/06-plan-and-decisions.md` |
