# 06 Plan and decisions

## Decisions needed

Each has a recommendation, and these docs assume it until it is changed.

| # | Question | Recommendation | Why | Status |
|---|---|---|---|---|
| D1 | "2065" is only about 40 years away. How do we make it the far future? | Count from the invention of lift: 2065 *After Lift* | Keeps the title, and makes the failing grid ancient | Open |
| D2 | One seamless city, or separate maps? | Separate district maps | Far less work, and each can be polished | Open |
| D3 | Full 3D flight, or a simpler style such as side-on or top-down? | Full 3D, self-levelling, third person | The vertical city is the main attraction | Open |
| D4 | Which platforms? | PC first, designed for a gamepad | Easiest place to test and release | Open |
| D5 | What visual style? | Stylised, bold shapes and colours | Reads well at speed and costs less than realism | Open |
| D6 | How much story? | Radio chatter in flight, short scenes between jobs | Never stops the driving | Open |
| D7 | Is Dell a fixed character or customisable? | Fixed story, selectable look and voice | Keeps the plot, lets players see themselves | Open |
| D8 | Can the player shoot? | No. Passengers and gadgets only | Keeps the focus on driving | Open |
| D9 | Who is making this, and with what budget? | Needs your answer | Decides how much of the scope is realistic | Open |
| D10 | Which game engine? | Decide after D3, D4 and D9 | Depends on all three | Waiting |
| D11 | Does "no code until everything is detailed" include a prototype? | Detail everything mission 3 needs, prototype it, then detail the rest | Flight feel can't be proven on paper, and it could change every other doc | Open |

## Biggest risks

| Risk | What we do about it |
|---|---|
| 3D flight in tight spaces is hard to control or makes people queasy | Prototype it first. Self-levelling, steady camera, comfort settings |
| Players get lost when up and down matter | A strong colour and sound for each layer, landmarks, a floor counter, a clear route marker |
| Heat and ID confuse people | Teach them in separate missions, and have Tick explain every change |
| Too much content for the team | Prove one mission, then add layers one at a time |
| Hiding is boring | Keep searches short, with close calls and passenger chatter |

## Planning stages

**Stage 1: Foundations (this set of docs).** Done as a first draft.

**Stage 2: Lock the big decisions.** Answer D1 to D9 and D11, confirm names and tone, cut or add anything.

**Stage 3: Fill in the detail.** New documents, in this order:

1. Flight feel sheet: speeds, turning, camera, collisions.
2. Heat and ID walkthroughs: play out several missions on paper with the numbers.
3. Prototype mission: route map and layout for mission 3.
4. Police behaviour: what each unit does, moment to moment.
5. District sheets: a map, landmarks, routes and hiding places for each.
6. Mission sheets: all 18, in the same form as the mission 3 example.
7. Character sheets: look, voice, sample lines.
8. Economy table: income and prices across the whole campaign.
9. Screens: in-flight display, job board, garage, map.
10. Art and sound direction, with reference boards.

**Stage 4: Technical plan.** Choose the engine, list the systems, define the prototype.

**Stage 5: Prototype.** Mission 3 only, plain blocks for graphics. If flying and chasing are not fun, we fix that before making anything else.

## Ready-to-build checklist

No code starts until its list is fully ticked. The split into two lists assumes the D11 recommendation. If you would rather detail the whole game first, both lists must be complete before any code.

For the prototype:

- [ ] D1 to D11 decided
- [ ] Flight feel sheet written
- [ ] Heat and ID numbers walked through on paper for mission 3
- [ ] Mission 3 route map drawn, with hiding places and shortcuts marked
- [ ] Behaviour written for Wrench, Snake and Drip units
- [ ] In-flight display sketched
- [ ] Hackney and at least two accessories fully specified
- [ ] Agreed test for "is this fun?"

For the full game, after the prototype works:

- [ ] All 18 mission sheets
- [ ] All 13 district sheets
- [ ] All character sheets with sample dialogue
- [ ] Economy table balanced
- [ ] All police units, cabs and accessories specified
- [ ] Screens, art direction and sound direction agreed

## Ideas parked for later

- Two-player co-op: one drives, one handles gadgets and the passenger.
- Endless night shift mode with rising Heat and a leaderboard.
- Photo mode.
- Rival cab firms that race you to pickups.
- Legitimate fares who have no idea what sort of cab they are in.
- Dell on foot inside the noodle shop between jobs.
