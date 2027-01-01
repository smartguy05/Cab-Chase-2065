# Plan and decisions

## Settled decisions

| # | Question | Decision |
|---|---|---|
| D1 | When is it set? | 2165. The title is now Cab Chase 2165 |
| D2 | One city or separate maps? | One seamless open city |
| D3 | How does flying work? | Full 3D, self-levelling, camera behind the cab |
| D4 | Which platform? | Ubuntu, Steam Deck and Windows, designed for a gamepad. The Manba One is the main test controller |
| D5 | What visual style? | Realistic with a cel-shaded feel |
| D6 | How much story? | Radio chatter in flight and short scenes between jobs, voiced with AI tools |
| D7 | Is Dell customisable? | Fixed story, selectable look and voice |
| D8 | Can the player shoot? | No. Passengers and gadgets only |
| D9 | Who is making it? | One person, as a hobby. Released only if it is really good and fun |
| D10 | Which game engine? | Unreal Engine 5.9.0. Chosen by you before its [test](../production/art-production-and-steam.md#the-engine) was finished. Still open: split screen, an hour in the editor, the Steam Deck and Windows. (Changed from "if it passes the test, or else Godot 4") |
| D11 | When does coding start? | Once everything the game systems need is specified. Story, missions and map continue alongside. (Changed from "detail the whole game first") |
| D12 | How does the city open up? | One layer at a time as the story goes on |
| D13 | What does driver rank unlock? | Four special accessories and one special cab, plus looks and conveniences |
| D14 | Your computer and tools | Recorded in the [production doc](../production/art-production-and-steam.md#your-computer) |
| D15 | Do found shortcuts show on the map? | Yes on the city map, never in GPS directions |
| D16 | Who voices the GPS? | A choice of five voices, none of them story characters |
| D17 | How big is the city? | 5 km across, about 3.5 km tall |
| D18 | How is the Windows version made? | In Windows, on the same dual-boot computer |
| D19 | How is the music made? | An online service or a local tool, always ahead of time. DJ chatter uses local tools |
| D21 | What does the second player do? | Flies their own vehicle in split screen: as the police, a rival cabbie or a partner. Online later |
| D22 | Can two players play the story? | No. Two-player modes are separate |
| D23 | Prepare for online? | Yes, from the start. Built only after single-player and local two-player |
| D24 | Where is the game made, and where does it run? | Made in Ubuntu. Runs on Ubuntu, Steam Deck and Windows |
| D25 | How does the cab feel? | Weighty but forgiving. See [flight feel](../gameplay/flight-feel.md) |
| D26 | How forgiving is it? | Three difficulty levels, and a checkpoint when each mission's chase begins |
| D27 | Day, night and weather? | Yes. A 48-minute day in free flight, and missions set their own |
| D28 | How are scenes shown? | In-cab conversation, plus illustrated stills. How they are made changed in D100 |
| D29 | What is the first finish line? | Act 1. See [milestones](#milestones) |
| D30 | How fast should it run on the Steam Deck and in split screen? | 60 frames a second is the goal, and 30 is acceptable |
| D31 | Does the Steam Deck have split screen? | No. The option is hidden there |
| D32 | Can you see the ground from high up? | No. Fog always hides it. It stays when you get there, and the Sump is always in smog |
| D33 | Can each player have their own monitor when the computer has two? | Yes, as an option beside normal split screen. A follow-up in milestone 4, once there is a playable game |
| D34 | How do police cope with fog and bad weather? | Searchlights, which you can see coming. See the [police doc](../gameplay/traffic-police-and-gps.md#searchlights) |
| D35 | What does smog do to you? | No damage. It slows the cab, wears off slowly once you leave, and swirls more the faster you go, which can give you away. See the [rules](../gameplay/systems-reference.md#smog) |
| D36 | Can the player switch the headlights? | Yes, at any time. On helps you see where you are going, off helps you hide. See the [rules](../gameplay/systems-reference.md#headlights) |
| D37 | Are there video billboards? | Yes, huge ones for invented businesses, shared with the radio adverts. See the [city doc](../world/city.md#video-billboards) |
| D38 | Do billboards react to a chase? | Yes. From Heat level 3 they show your cab as wanted, and your passenger too once Made. For show only. See the [city doc](../world/city.md#wanted-pictures) |
| D39 | Where are the adverts and neon? | More the lower you go, because the rich keep them away. Billboard Gorge is the one exception high up, because "the help" lives there. See the [city doc](../world/city.md#video-billboards) |
| D40 | Who are "the help"? | The servants of the rich. They live in Billboard Gorge, under the party terraces, and make the best informants. There are six, met one at a time across the story. See [the notes](../story/characters-and-story.md#the-help) |
| D41 | Can players mod it? | Yes. Mods and extra content use one pack system, data only at first. See the [technical plan](../production/technical-plan.md#packs-mods-and-extra-content) |
| D42 | Is there a collision warning? | Yes, by sight, sound and rumble, 1.5 seconds ahead. It never steers for you. See [flight feel](../gameplay/flight-feel.md#collision-warning) |
| D43 | What does the Hackney look like? | A streamlined, rounded yellow cab in the style of the 1940s, with a checkered stripe and a metal skirt, dented and patched. Our own design, not a copy of any film or toy cab. (Changed from a boxy van.) See the [garage doc](../gameplay/cabs-and-garage.md) |
| D44 | How does Dell learn the grid can be repaired? | From Ada, who cleans for Roe, at the start of mission 17. Hask confirms it. See [the help](../story/characters-and-story.md#the-help) |
| D45 | What does the quiet ending cost? | The city is saved, but Roe stays in charge and nobody can ever prove what happened to Line 9. See [the endings](../story/characters-and-story.md#the-two-endings) |
| D46 | How do favours from the help work? | Hold one, choose when to use it, and keep it if the job fails. See the [rules](../gameplay/systems-reference.md#favours-from-the-help) |
| D47 | When does the player choose Dell's look? | When starting a new game, from four looks. It cannot be changed later for now, but the list is in a data file so more looks, and a way to change, can be added. See [new game](../gameplay/screens.md#starting-a-new-game) |
| D48 | Do the title screen and garage have music? | Yes, made ahead of time like the songs. See [making the music](../audio/radio-voice-and-sound.md#making-the-music) |
| D49 | Who is the Line 9 witness Marguerite refused to silence? | Tobias Hask. He is glimpsed in mission 7, and named in Act 3. See [Act 2](../story/missions/act-2.md#agreed-ideas) |
| D50 | Who confesses to Father Grin? | Councillor Pell, unnamed until mission 12 |
| D51 | When does Dell first doubt the report? | Mission 8, at the memorial, after Marguerite tells Varga about the bribe. Her wreath is for Line 9 |
| D52 | Can you see the lanes? | Yes. Holographic edges, arrows, gates and signs, which get worse the lower you go. See the [traffic doc](../gameplay/traffic-police-and-gps.md#lane-markers) |
| D53 | Do you have to keep steering to stay in a lane? | No. Lane assist locks you in until you clearly steer out. It replaces the gentle lane pull. See [flight feel](../gameplay/flight-feel.md#lane-assist) |
| D54 | How are new vehicles made? | With a Blender script, a fixed set of rules and a checker, as part of a pack. See [making vehicles](../production/making-vehicles.md) |
| D55 | Are there really big vehicles? | Yes. Giants: slow sky freighters 28 to 56 m long, with delivery drones and their own routes. See the [traffic doc](../gameplay/traffic-police-and-gps.md#giants) |
| D56 | How long does the story take? | Six weeks. The flicker grows by a second a week, and the Cut is due at the end of week 6. See the [calendar](../story/calendar-and-clues.md#calendar) |
| D57 | Who sent Nobody? | Ascendant, both times: for its drawings in mission 5, and for Hask in mission 11 |
| D58 | Does Dr. Sorrel know who the old man is? | Yes, and she keeps quiet until mission 15 |
| D59 | Can the Records give Nana away early? | No. The name on the invoice for the access codes is torn off |
| D60 | Does anyone die in the blackout? | Yes, in places the player was never sent. Radio Understory reads the number once, and it is the same however you flew. See [mission 13](../story/missions/act-3.md#13-blackout) |
| D61 | Does Pell leave his children? | Yes, in mission 12. He comes back for them in Act 4 |
| D62 | Is the Noodle Heights garage gone for good? | No. It reopens in both endings, with the C back on the sign |
| D63 | What does the key Nana saves open? | The service spine. She hands it over in Act 4 |
| D64 | Why would the top not fall in the Cut? | It would hang from the renewed grid and stand on nothing. See the [background](../story/characters-and-story.md#background) |
| D65 | How many people die in the blackout? | 1,908, against 212 on Line 9. Said once after mission 13, and once by Dell to Roe in mission 18. Never compared aloud |
| D66 | How did Nana learn which door her key opened? | From a newspaper picture, the morning after Line 9. He had asked for it by its number, 73 |
| D67 | Why did she keep the second key? | He offered too much for it |
| D68 | Does Nana sound the same after mission 14? | No. New everyday lines replace the old ones and her side job lines, with no "dear" until Act 4 |
| D69 | What does the radio play after the blackout? | Only the news, a few quiet lines and songs, until mission 14 starts |
| D70 | What does the broadcast ending cost? | Dell never flies a tram again, and Nana will stand trial. In the quiet ending Dell gets the trams back |
| D71 | What does Roe buy? | Silence about the Cut, Hask, Nana's confession and the repair plan. Not the logs, which are already public |
| D72 | Who decides to close the Halo in the broadcast ending? | The council, in a vote that Pell forces while the city listens |
| D73 | Can a player see both endings from one save? | Yes, but it is offered only after the credits |
| D74 | Does the Halo stay open after the ending? | Yes, dark and empty |
| D75 | Is Nana's "dear" lost in the quiet ending? | Yes, until the end of the third job afterwards |
| D76 | What is in the water? | The street sweeper, still on its round |
| D77 | Can the player fly the tram in the quiet ending? | Yes. It flies itself, and the player has only the brakes. It cannot fail |
| D78 | Does Ascendant know about the spine? | It knows there is a shaft, and has looked for the door for six years |
| D79 | Who has to keep quiet in the quiet ending? | Everyone who was at Ada's table. They all agree, and Wren is last |
| D80 | How does Dell get away in the broadcast ending? | Varga turns her back and counts, as in mission 8 |
| D81 | Does Posy ever talk? | Yes, when somebody finally asks her. The player is never told |
| D82 | Why can nobody record Roe's offer? | It comes out as birdsong |
| D83 | Why does Roe offer a deal at all? | He expects the vote to fail and the Cut to go ahead, and would rather it did not. Until tonight the deal was not the cheaper choice |
| D84 | Who pays for missions 15, 17 and 18? | Hask, with the coins Dr. Sorrel kept. A whip-round in Father Grin's plate. Nana, with the money she was paid for the key |
| D85 | Does the plate from mission 6 matter later? | Yes, in mission 17. It comes back full if it was posted, and out of the boot if it was not |
| D86 | What happens to side jobs that need the old Halo? | They stop at the ending. Oriel, Bram and Ada get [new ones](../story/side-jobs.md#after-the-ending) |
| D87 | When can the Halo's stations be heard? | From mission 12, when the Halo opens |
| D88 | What does finding all 20 Line 9 Records do? | Dell takes four belongings back to the memorial. Reading the names stays in the broadcast ending |
| D89 | When can Hask's letters be found? | After mission 15, once he has told Dell about them himself |
| D90 | Do any songs wait for the story? | Two. See [making the music](../audio/radio-voice-and-sound.md#making-the-music) |
| D91 | How do you find your way in the Sump's smog? | Lit landmarks glow from 300 m, and the Falls can be heard from 500 m. First draft, see [the Sump](../world/districts/sump.md#finding-your-way-in-the-smog) |
| D92 | What is private airspace? | Five gardens in the Halo. Crossing one adds 20 Heat if the police see it. First draft, see [private gardens](../gameplay/systems-reference.md#private-gardens) |
| D93 | Where can you hide in the Halo? | Ledges, and parking towers like those lower down. First draft, see [the Halo](../world/districts/halo.md) |
| D94 | Do ordinary passengers wait in the Sump? | Not until the ending. Then [one person does](../world/districts/sump.md#who-waits-here), at a bus stop |
| D95 | Does the game say which mission is the last? | Yes, in small text under mission 18's card, with the number of records found |
| D96 | How does the game teach you? | People say why. One short [prompt](../gameplay/screens.md#prompts) says how, once, and goes when you have done it |
| D97 | How are Dell and the cab shown in story pictures? | Dell by [hands, or far off in a hat and collar](../story/story-pictures.md), so one picture suits every look. The cab only in part, because players fly different ones |
| D98 | Where do the eight hidden things that sound indoors go? | To [spots you can hover beside](four-later-items.md#hidden-things-that-sound-indoors). They move when their districts are built |
| D99 | How much do goals, cards and bonuses tell you? | Goals say where to go, and nothing else. A bonus is [a surprise the first time](../gameplay/screens.md#words-on-the-screen), then the job card shows it. Four passengers are kept back until you have finished their mission |
| D100 | How are the story pictures and billboards made? | You make them [ahead of time with Codex image generation](../story/story-pictures.md), not in Blender. Models still use Blender. Nothing is generated while the game runs |
| D101 | May the story pictures look more like a comic book than the game? | Yes. They keep their heavy ink lines and flat shadows, as an [exception to the visual style](../production/art-production-and-steam.md#visual-style). Models and the city follow the style as written |
| D102 | Which way does north point in Unreal? | Along minus Y, so the city is not built as a mirror image. The data files do not change. See [shared measurements](../production/technical-plan.md#shared-measurements) |
| D103 | How do you fly without a gamepad? | You [point with the mouse and the cab follows](../gameplay/gameplay-systems.md#flying-with-the-mouse). The keys still work, and keys only is a setting |
| D104 | Is there a rival cab company? | Yes, Lost Call Cabs, which copies Last Call and is less liked. A small chance of meeting one of its drivers at a random pickup. For fun only, with no part in the main story. See [the rival cab company](../gameplay/gameplay-systems.md#the-rival-cab-company) |
| D105 | What do ordinary buildings have for cabs? | Most have parking garages, drop-off places and access to public transit, at several heights in different sections. They can serve as hiding places and pickups. See [garages, drop-offs and transit](../world/districts/README.md#garages-drop-offs-and-transit-in-buildings) |
| D106 | Why would a player use the lanes? | For charging, comfort and hiding: boost refills twice as fast, passengers relax, and the police lose you in the traffic. Flying outside is not lawful, so Heat does not fall while you are seen. See [lanes](../gameplay/gameplay-systems.md#flying) |
| D107 | How can lane assist hold on at higher speed? | With an upgrade, the [lane keeper](../gameplay/cabs-and-garage.md#upgrades): three tiers that take curves faster. The last also holds on in a boost |
| D108 | Where can the cab be changed? | Only [in a garage](../gameplay/cabs-and-garage.md#in-the-garage), on a screen of its own with the cab on show |
| D109 | Can a building float? | No. Every building stands on the old ground or on another building, in the Halo too. A road may lead through one if enough is left at the sides to carry it. Asked for by the developer on 29 December 2026. See the [grey city](../../tools/grey_district/README.md#the-whole-city) |
| D110 | How do roads lead from one level to another? | Lanes [straight up and straight down](../world/city-map.md#official-ways-between-layers), which carry the cab by themselves. No spirals |
| D111 | Why use the roads, apart from comfort? | A seventh type of job, the [straight ride](../gameplay/systems-reference.md#cover). Whoever leaves the road for long loses their cover |

Also settled:

- All characters, story missions, cabs, factions and districts are approved as written.
- Graphics and AI audio are made on your computer, with models in Blender. Songs are the one exception.
- Every character has a unique voice and always keeps it.
- The game is planned to be Steam-ready.
- New features: visible damage, remappable controls, GPS, free flight, hidden things, experience, achievements, route lessons, radio stations with story news and adverts, job offers that pause the world, Line 9 Records, ordinary passengers and split-screen modes.

## Decisions needed

| # | Question | Recommendation | Why | Status |
|---|---|---|---|---|
| D20 | Are the installed voices good enough? | Run round 1 of the [audition](../audio/voice-casting.md#audition) before writing the full script | They read clearly but may not act well enough | Open, needs a test on your computer |

**Assumed unless you say otherwise:** English voices, with all text kept separate so it can be translated later. Autosave with three save slots. Colour-blind, subtitle and reduced-motion options from the start. No blood, no strong swearing.

## Biggest risks

| Risk | What we do about it |
|---|---|
| **A 5 km seamless city, 18 voiced missions, 7 cabs and split-screen modes is a lot for one person** | Reusable building kits, one district finished at a time, and an agreed order for what to cut |
| **Story and game are made at the same time, and could drift apart** | Shared data files with fixed IDs, a checking script, and docs changed in the same commit as the code |
| Engines usually load open worlds sideways, and this city is tall | Test loading straight up and down the Drop before building districts |
| 3D flight in tight spaces is hard to control or makes people queasy | Self-levelling, steady camera, comfort settings |
| Players get lost when up and down matter | GPS, floor counter, landmarks, and a strong colour and sound for each layer |
| Heat and ID confuse people | Teach them in separate missions, and have Tick explain every change |
| The Steam Deck cannot handle a 5 km city | Plan traffic, view distance and lighting for it from the start, and test at every milestone |
| Unreal struggles on Ubuntu 26.04 or an 8 GB card, especially in split screen | Test it before anything else is built. Godot 4 is the fallback |
| Much of a 5 km city feels empty or repeated | Keep districts close together, vary the building kits, put passengers and hidden things in between |
| AI voices fall flat in emotional scenes | Audition early, and write lines that suit them |
| AI tools whose licence forbids selling the result | Check each tool before making final assets, and record the source of every file |
| Hiding is boring | Keep searches short, with close calls and passenger chatter |

**Proposed order for cuts, if it gets too big:** radio songs per station, traffic vehicle types, side job variety, then the number of hidden things. Never the flying, the chases or the story missions.

## The four phases

1. **Story and world,** in the cloud.
2. **Engine and assets,** on your computer, at the same time as phase 1.
3. **Put it together** into a working game.
4. **Final testing.**

The steps in each are in the [build guide](build-guide.md). The four phases are repeated for each milestone below, starting with Act 1.

## Milestones

Each one is a complete, playable game. Stopping after any of them is fine.

| # | Milestone | What is in it |
|---|---|---|
| 1 | **Act 1** | Middles, Glassline and Shade. Missions 1 to 4. Hackney, Wasp and Brick. Free flight, GPS, side jobs, ordinary passengers and the six stations of those layers |
| 2 | **Two players** | Split screen, with Cops and Cabbies first |
| 3 | **The full story** | Acts 2 to 4, the Sump and the Halo, all cabs, accessories, hidden things and achievements |
| 4 | **More for two** | Rival Cabs and Partners, and a monitor for each player |
| 5 | **Online** | The two-player modes over the internet |
| 6 | **Reach goals** | Everything in the list below |

## Before coding starts

- [x] You have read and agreed the [systems reference](../gameplay/systems-reference.md), [police doc](../gameplay/traffic-police-and-gps.md), [screens](../gameplay/screens.md) and [technical plan](../production/technical-plan.md)
- [ ] The engine test is passed, and the version locked
- [x] The docs are merged into `main`

What each later step needs is listed in the [build guide](build-guide.md#is-the-spec-ready).

## Before anything is released

- [ ] Voice audition passed (D20), and every voice recipe locked
- [ ] Every AI tool, voice, song and texture has its licence checked and recorded
- [ ] Steam's current rules and Unreal's current licence read
- [ ] Tested on Ubuntu, Steam Deck and Windows

## Reach goals

Wanted, but only after the full game above works. Nothing else may depend on them.

- **Online play** for the two-player modes. See [going online later](../gameplay/two-player.md#going-online-later).
- **Night shift:** an endless mode with rising Heat and a leaderboard.
- **Photo mode.**
- **More rival cab firms,** if [the first one](../gameplay/gameplay-systems.md#the-rival-cab-company) is fun. That one was on this list too, until the developer asked for it in the main game.
- **The noodle shop on foot:** walk around as Dell between jobs.

**Ideas for extra content.** Each would be a [pack](../production/technical-plan.md#packs-mods-and-extra-content):

- **The Help:** a story told from behind the billboards of the Gorge, with a heist on the party terraces.
- **Night shift,** from the list above.
- **Lost Call:** a story about the [rival cab company](../gameplay/gameplay-systems.md#the-rival-cab-company). Only a maybe.
- **New fares:** a few passengers with new quirks, and a mission each. Probably the easiest to make.
- **A new district,** in the parts of the city between the 13 that have no landmarks yet.

Ordinary passengers and local two-player used to be on this list. They are now part of the main plan.
