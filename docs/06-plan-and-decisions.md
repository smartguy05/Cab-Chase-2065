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
| D11 | Prototype before the detail is finished? | No. The whole game is detailed before any code |

Also settled:

- All characters, story missions, cabs, factions and districts are approved as written.
- Graphics and AI audio are made on your computer, with models in Blender.
- The game is planned to be Steam-ready.
- New features: visible damage, remappable controls, GPS, free flight, hidden things, experience, achievements, route lessons and radio stations.

## Decisions needed

| # | Question | Recommendation | Why | Status |
|---|---|---|---|---|
| D10 | Which game engine? | Unreal Engine 5, subject to your computer's specs | It has built-in tools for large open worlds and realistic lighting, and a cel-shaded finish can be added on top | Open |
| D12 | In free flight, how much of the city is open at first? | All of it except the service spine | Exploring is more fun without walls, and the top and bottom are risky enough already | Open |
| D13 | What should driver rank unlock? | Looks and conveniences only | Exploring stays optional, and cabs stay balanced around money | Open |
| D14 | What are your computer's specs, and which AI tools are installed? | Needs your answer | Decides the engine, the art pipeline and the voice work | Open |
| D15 | Do shortcuts you have discovered appear on the city map? | Yes on the map, never in GPS directions | Rewards exploring and keeps the GPS official | Open |
| D16 | Who is the voice of the GPS? | Tick, the cab's meter | One less voice in the cab, and the jokes suit the character | Open |
| D17 | How big is the city? | 3 km across and about 3.5 km tall | Big enough to get lost in, and still possible for one person to fill | Open |

## Biggest risks

| Risk | What we do about it |
|---|---|
| **A seamless city, 18 voiced missions and 6 cabs is a lot for one person** | Reusable building kits, one district finished at a time, and an agreed order for what to cut |
| **Detailing everything first means flying is not tested until late** | Write a flight sheet detailed enough to argue about, and make flying the very first thing built. Expect some docs to change afterwards |
| Engines usually load open worlds sideways, and this city is tall | Test loading straight up and down the Drop before building districts |
| 3D flight in tight spaces is hard to control or makes people queasy | Self-levelling, steady camera, comfort settings |
| Players get lost when up and down matter | GPS, floor counter, landmarks, and a strong colour and sound for each layer |
| Heat and ID confuse people | Teach them in separate missions, and have Tick explain every change |
| AI tools whose licence forbids selling the result | Check each tool before making final assets, and record the source of every file |
| Hiding is boring | Keep searches short, with close calls and passenger chatter |

**Proposed order for cuts, if it gets too big:** radio songs per station, traffic vehicle types, side job variety, then the number of hidden things. Never the flying, the chases or the story missions.

## Planning stages

**Stage 1: Foundations.** Done.

**Stage 2: Lock the big decisions.** Mostly done. D10 and D12 to D17 remain.

**Stage 3: Detail the whole game.** New documents, in this order:

1. Flight feel sheet: speeds, turning, camera, collisions, damage from impacts.
2. City map: where all 13 districts sit, main lanes, shafts, and all six routes between layers.
3. District sheets: landmarks, routes, hiding places, hidden things.
4. Heat and ID walkthroughs: play out several missions on paper with the numbers.
5. Police behaviour: what each unit does, moment to moment.
6. GPS sheet: lane network, rerouting rules, Tick's lines.
7. Mission sheets: all 18, in the same form as the mission 3 example, plus six route lessons.
8. Side job sheets: templates and variations.
9. Character sheets: look, voice, sample lines.
10. Economy and experience table: income, prices and rank across the whole game.
11. Screens: in-flight display, job board, garage, map, settings, remapping.
12. Full script: every spoken line with its ID, including radio.
13. Art guide and asset list.
14. Sound and music list.

**Stage 4: Technical plan.** Engine, systems, save data, Steam connection, asset pipeline between your computer and the repository.

**Stage 5: Build.** Starts only when the checklist below is complete. Build order: flying, then one block of the Middles, then mission 3 from start to finish, then the rest.

Art and voice tests on your computer can happen during stage 3, because they are not code.

## Ready-to-build checklist

No code starts until every box is ticked.

- [ ] D10 and D12 to D17 decided
- [ ] Flight feel sheet
- [ ] City map and all 13 district sheets
- [ ] Heat and ID numbers walked through on paper
- [ ] All police units specified
- [ ] GPS sheet
- [ ] All 18 mission sheets, 6 route lessons and side job templates
- [ ] All character sheets
- [ ] Economy and experience table balanced
- [ ] All cabs, damage stages, upgrades and accessories specified
- [ ] All 100 hidden things placed, and all 30 achievements specified
- [ ] All screens sketched, including remapping
- [ ] Full script written
- [ ] Art guide agreed after the first art test
- [ ] Radio, music and sound list
- [ ] AI tools listed and their licences checked
- [ ] Technical plan
- [ ] Agreed test for "is this fun?"

## Ideas parked for later

- Two-player co-op: one drives, one handles gadgets and the passenger.
- Endless night shift mode with rising Heat and a leaderboard.
- Photo mode.
- Rival cab firms that race you to pickups.
- Legitimate fares who have no idea what sort of cab they are in.
- Dell on foot inside the noodle shop between jobs.
