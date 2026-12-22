# 06 Plan and decisions

## Settled decisions

| # | Question | Decision |
|---|---|---|
| D1 | When is it set? | 2165. The title is now Cab Chase 2165 |
| D2 | One city or separate maps? | One seamless open city |
| D3 | How does flying work? | Full 3D, self-levelling, camera behind the cab |
| D4 | Which platform? | PC first, designed for a gamepad. The Manba One is the main test controller |
| D5 | What visual style? | Realistic with a cel-shaded feel |
| D6 | How much story? | Radio chatter in flight and short scenes between jobs, voiced with AI tools |
| D7 | Is Dell customisable? | Fixed story, selectable look and voice |
| D8 | Can the player shoot? | No. Passengers and gadgets only |
| D9 | Who is making it? | One person, as a hobby. Released only if it is really good and fun |
| D10 | Which game engine? | Unreal Engine 5, if it passes a [test on your computer](09-art-production-and-steam.md#the-engine). If not, Godot 4 |
| D11 | Prototype before the detail is finished? | No. The whole game is detailed before any code |
| D12 | How does the city open up? | One layer at a time as the story goes on |
| D13 | What does driver rank unlock? | Four special accessories and one special cab, plus looks and conveniences |
| D14 | Your computer and tools | Recorded in the [production doc](09-art-production-and-steam.md#your-computer) |
| D15 | Do found shortcuts show on the map? | Yes on the city map, never in GPS directions |
| D16 | Who voices the GPS? | A choice of five voices, none of them story characters |
| D17 | How big is the city? | 5 km across, about 3.5 km tall |

Also settled:

- All characters, story missions, cabs, factions and districts are approved as written.
- Graphics and AI audio are made on your computer, with models in Blender.
- The game is planned to be Steam-ready.
- New features: visible damage, remappable controls, GPS, free flight, hidden things, experience, achievements, route lessons, radio stations, job offers that pause the world, Line 9 Records, ordinary passengers and couch co-op.

## Decisions needed

| # | Question | Recommendation | Why | Status |
|---|---|---|---|---|
| D18 | Can you get a Windows installation, on this computer or another? | Yes, a second drive or partition, needed only before release | It is the only supported way to make a Windows version with Unreal | Open |
| D19 | How is the music made? | Try ACE-Step on your computer, then Suno if it falls short | Keeps to your "on my computer" rule if possible | Open |
| D20 | Are the installed voices good enough? | Audition four characters before writing the full script | They read clearly but may not act well enough | Open |
| D21 | What does the second player do in co-op? | Shares the cab as navigator | Fresh, funny, and needs no split screen | Open |

## Biggest risks

| Risk | What we do about it |
|---|---|
| **A 5 km seamless city, 18 voiced missions, 7 cabs and co-op is a lot for one person** | Reusable building kits, one district finished at a time, and an agreed order for what to cut |
| **Detailing everything first means flying is not tested until late** | Write a flight sheet detailed enough to argue about, and make flying the very first thing built. Expect some docs to change afterwards |
| Engines usually load open worlds sideways, and this city is tall | Test loading straight up and down the Drop before building districts |
| 3D flight in tight spaces is hard to control or makes people queasy | Self-levelling, steady camera, comfort settings |
| Players get lost when up and down matter | GPS, floor counter, landmarks, and a strong colour and sound for each layer |
| Heat and ID confuse people | Teach them in separate missions, and have Tick explain every change |
| Unreal struggles on Linux or an 8 GB card, or cannot make a Windows version | Test it before the technical plan. Godot 4 is the fallback |
| Much of a 5 km city feels empty or repeated | Keep districts close together, vary the building kits, put passengers and hidden things in between |
| AI voices fall flat in emotional scenes | Audition early, and write lines that suit them |
| AI tools whose licence forbids selling the result | Check each tool before making final assets, and record the source of every file |
| Hiding is boring | Keep searches short, with close calls and passenger chatter |

**Proposed order for cuts, if it gets too big:** radio songs per station, traffic vehicle types, side job variety, then the number of hidden things. Never the flying, the chases or the story missions.

## Planning stages

**Stage 1: Foundations.** Done.

**Stage 2: Lock the big decisions.** Nearly done. D18 to D21 remain, and none of them holds up the first documents in stage 3.

**Stage 3: Detail the whole game.** New documents, in this order:

1. Flight feel sheet: speeds, turning, camera, collisions, damage from impacts.
2. City map: where all 13 districts sit, main lanes, shafts, and all six routes between layers.
3. District sheets: landmarks, routes, hiding places, hidden things.
4. Heat and ID walkthroughs: play out several missions on paper with the numbers.
5. Police behaviour: what each unit does, moment to moment.
6. GPS sheet: lane network, rerouting rules, lines for all five voices.
7. Mission sheets: all 18, in the same form as the mission 3 example, plus six route lessons.
8. Side job and ordinary passenger sheets: templates and variations.
9. Character sheets: look, voice, sample lines.
10. Economy and experience table: income, prices and rank across the whole game.
11. Co-op sheet: every action for the second player.
12. Screens: in-flight display, mini-map, job offer, job board, garage, map, settings, remapping.
13. Full script: every spoken line with its ID, including radio.
14. Art guide and asset list.
15. Sound and music list.

**Stage 4: Technical plan.** Engine, systems, save data, Steam connection, asset pipeline between your computer and the repository.

**Stage 5: Build.** Starts only when the checklist below is complete. Build order: flying, then one block of the Middles, then mission 3 from start to finish, then the rest.

These can happen on your computer during stage 3, because they are not game code: the Unreal test, the voice audition, the music test and the first art test.

## Ready-to-build checklist

No code starts until every box is ticked.

- [ ] D18 to D21 decided
- [ ] Unreal test passed, or Godot chosen
- [ ] Flight feel sheet
- [ ] City map and all 13 district sheets
- [ ] Heat and ID numbers walked through on paper
- [ ] All police units specified
- [ ] GPS sheet
- [ ] Co-op sheet
- [ ] All 20 Line 9 Records written
- [ ] All 18 mission sheets, 6 route lessons and side job templates
- [ ] All character sheets
- [ ] Economy and experience table balanced
- [ ] All cabs, damage stages, upgrades and accessories specified
- [ ] All 100 hidden things placed, and all 30 achievements specified
- [ ] All screens sketched, including remapping
- [ ] Full script written
- [ ] Art guide agreed after the first art test
- [ ] Radio, music and sound list
- [ ] Every AI tool and voice has its licence checked
- [ ] Technical plan
- [ ] Agreed test for "is this fun?"

## Reach goals

Wanted, but only after the full game above works. Nothing else may depend on them.

- **Night shift:** an endless mode with rising Heat and a leaderboard.
- **Photo mode.**
- **Rival cab firms** that race you to pickups.
- **The noodle shop on foot:** walk around as Dell between jobs.

Ordinary passengers and couch co-op used to be on this list. They are now part of the main plan.
