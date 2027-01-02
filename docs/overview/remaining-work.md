# Remaining work

Everything still open, in one list, so nothing is missed. Tick a line in the same commit that finishes it, and add a line as soon as you notice something new. How each build step works is in the [build guide](build-guide.md), and is not repeated here.

**Who:** *You* is the developer. *Cloud* is story and data work in a cloud session. *Codex* is anything made on the developer's own computer with an agent.

## Do these next

1. **You:** the rest of the engine test, step 2.0. Unreal 5.9.0 is chosen, so building goes on meanwhile.
2. **You:** the voice audition, 2.B. The words of Act 1 are approved, so nothing else holds up the recordings.

Smaller things that wait for a later milestone are in [four later items](four-later-items.md).

## Milestone 1: Act 1

### Words and rules

- [x] **You:** Act 1's script is done and approved, 1 January 2027.
- [x] **You:** review the Act 1 screen text and [prompts](../gameplay/screens.md#prompts), and settle D96. All agreed.
- [x] **You:** read Act 1's script from start to finish, against the later acts. Six changes, all made.
- [x] **Cloud:** changes after that. None were asked for.
- [x] **You:** read and agree the four rule pages in [before coding starts](plan-and-decisions.md#before-coding-starts).

### Tests that hold up other work

- [ ] **You:** the rest of the engine test, 2.0: split screen, an hour in the editor, Steam Deck and Windows. Unreal 5.9.0 is already chosen, so this no longer holds up step 2.1.
- [ ] **You:** do the Steam Deck check before step 2.4. *Traffic, view distance and lighting are planned around what it can do.*
- [ ] **Codex, then you:** art test, 2.A: one cab, one tower and one corner in three kinds of light. *Holds up the art guide and every final model.*
- [ ] **Cloud, from your notes on the art test:** write the art guide.
- [ ] **You:** voice audition, 2.B. *Holds up every final voice.* Then lock each recipe in [voice casting](../audio/voice-casting.md).
- [ ] **You:** music test, 2.C, with the prompts marked for it in `content/music.json`. *Holds up every song.*

### Systems and assets

- [ ] **Codex:** steps 2.1 to 2.10, in order, with both stopping points.
- [ ] **Cloud, then Codex:** a screen for [packs](../production/technical-plan.md#packs-mods-and-extra-content): their order, switching them off, and what one overrides. It has no place in the [screens doc](../gameplay/screens.md) yet. *Done when a player can do it without editing a file.*
- [ ] **You, in step 2.1:** try the [Remap controls screen](../gameplay/screens.md#remap-controls) with the Manba One and with the keyboard. Start the game and press Menu or Esc, as in [try the buttons](../../game/README.md#try-the-buttons). *Done when every action has been moved and works, including with a back button, and you can read it on a small screen.*
- [ ] **You, in step 2.1:** open the [debug menu](../../game/README.md#debug-menu) with both sticks pressed together, and with F1. Nobody has seen it drawn yet. *Done when you can read it, use it with each device alone, and like the keys that open it.*
- [x] **You:** decide which way north points in Unreal. It is in the [shared measurements](../production/technical-plan.md#shared-measurements).
- [x] **Codex, in step 2.2:** the test in `CommandTests.cpp` still says north is not decided. Make it check the direction too.
- [ ] **You, in step 2.2:** fly the five [flight tests](../gameplay/flight-feel.md#testing-it) in the grey Noodle Heights, as in [flying it](../../game/README.md#flying-it). *Done when all five pass. If number 5 fails, stop and fix it.*
- [x] **Codex, in step 2.2:** [flying with the mouse](../gameplay/gameplay-systems.md#flying-with-the-mouse). Change `controls.csv` in the same commit, because the game reads its buttons from there.
- [x] **You, in step 2.2:** fly with the mouse and say how quickly the cab should follow it, and whether the mouse speed is right. *Done when it feels natural.*
- [x] [Prompts](../gameplay/screens.md#prompts) that teach the controls when they are needed, and "How to fly" on the pause screen to read them again. Done on 30 December 2026.
- [x] [Ordinary passengers](../gameplay/gameplay-systems.md#ordinary-passengers) wave from drop-off places and stations, all eight of Act 1, each with their own trouble. Done on 30 December 2026.
- [ ] **You:** is the pay of ordinary passengers right? It rises with the distance, and has no bonus for a clean or quick ride. The docs only said 60 to 250 marks.
- [ ] **Codex:** a regular commuter who comes back and works out what you do. It needs lines.
- [ ] **Codex:** the prompts for off duty and burned cabs, as each of those exists, and those that missions name. Those for the radio, narrow gaps and the mark of the collision warning are done, and so is the switch for all of them.
- [x] **Codex, in step 2.2:** a [speed recording](../production/technical-plan.md#testing) on one flight path, to compare each later step with. Done on 1 January 2027: `game/tools/measure_speed.sh path`. Run it at the end of each build step.
- [x] **Codex, in step 2.4:** lane assist and the collision warning. They need the route network, so step 2.2 left them out.
- [ ] **You, in step 2.2:** fly with the [gamepad](../gameplay/gameplay-systems.md#flying-with-a-gamepad) again, now that the right stick points. *Done when it feels as natural as the mouse.*
- [x] Looking around without turning on a gamepad: hold the right stick in and push it. Done on 31 December 2026.
- [x] Smoke, sparks, flames and crash sounds for a damaged cab, and real fire, smoke and sound for the explosion. Done on 30 December 2026.
- [x] Made stand-ins for [engines, wind, damage, sirens and near misses](../audio/radio-voice-and-sound.md#sound-effects). Done on 30 December 2026.
- [x] Stand-ins for the city round you, with its own sound in each layer, and for whoever passes. Done on 30 December 2026.
- [x] Sounds for menus, money, doors, job offers and crowds close by, and a volume of their own for effects and for menus. Done on 1 January 2027.
- [ ] **You:** listen to all of them. Is anything too loud, or tiring after ten minutes?
- [ ] **You, in step 2.4:** set the GPS from the [debug menu](../../game/README.md#debug-menu), follow it, then ignore it. *Done when you were rerouted, the traffic feels alive and not in the way, and lane assist helps instead of annoying.*
- [ ] **You, in step 2.5:** choose Start a chase in the [debug menu](../../game/README.md#debug-menu), then get away. *Done when you can say why they chased you and how you escaped, and the police feel dangerous but fair.*
- [ ] **You, before it is built:** agree the suggestions for [Lost Call Cabs](../gameplay/gameplay-systems.md#the-rival-cab-company): how meetings go, its look and its people. It needs the jobs of step 2.6 to work first.
- [ ] **You:** try the bug zapper, the ramps and the lanes straight up and down between levels, asked for on 29 and 30 December 2026. *Done when a drone can be shaken off without being harmless, and no vehicle turns on the spot.*
- [x] [Freight locks](../gameplay/traffic-police-and-gps.md#freight-locks), where giants change level, as stand-ins made of lights.
- [x] Steel for the [freight locks](../gameplay/traffic-police-and-gps.md#freight-locks): masts, girders, gates with names and the keeper's house, 1 January 2027. *To try:* ride up beside a ship.
- [x] **Codex, with the billboards:** adverts or something like them [along the lanes straight up and down](../world/city.md#video-billboards), so that there is something to see on the ride.
- [x] A frame for the [lanes straight up and down](../world/city-map.md#official-ways-between-layers), in place of the spirals: posts, a ring every 40 m, and a board with the floor over the way in. Done on 1 January 2027.
- [ ] **You:** ride one. Is it easier to find and to enter than before? Traffic no longer queues in there, and patrols keep their distance.
- [ ] **All district building:** keep the [space round every junction](../world/city-map.md#road-heights-at-junctions) clear, because each direction has its own height there.
- [ ] **You:** agree the suggestions for [garages, drop-offs and transit in buildings](../world/districts/README.md#garages-drop-offs-and-transit-in-buildings).
- [x] [Heavy passengers and cargo](../gameplay/flight-feel.md#passengers-and-cargo) are felt: Big Lull, the Shopper, and heavy cargo. Done on 30 December 2026. Sixpence's metal waits for mission 5, and four passengers for the Longboat's jobs.
- [x] The 13 [respray booths](../gameplay/traffic-police-and-gps.md#respray-booths) stand in the city and work. Done on 30 December 2026.
- [ ] **You:** use one in a chase. Is it easy to find, and is 3 seconds long enough to be exciting?
- [x] Eight more [accessories](../gameplay/cabs-and-garage.md#accessories) work: Plate flipper, Smoke pot, Decoy sign, Pulse horn, Ejector cushion, Police radio, Ghost lights and Second wind. Done on 30 December 2026.
- [ ] **You:** try them in a chase. Is one of them so good that nobody would fly without it?
- [x] The reel of the Grapple line, and every other accessory with a model, shows on the cab since 1 January 2027. All [accessories](../gameplay/cabs-and-garage.md#accessories) work since 31 December 2026. [Dead zones](../gameplay/systems-reference.md#rules-added-for-act-2) with the Lift stabiliser are done since 30 December 2026, except that traffic does not sink.
- [x] A job offer that comes in at the garage says to leave the garage first, because both use the same button. Done on 30 December 2026.
- [x] Most buildings along a road have [parking garages](../gameplay/traffic-police-and-gps.md#parking-garages) that traffic comes out of and goes into, and there are [more levels of road](../world/city-map.md#more-levels-of-road). Done on 30 December 2026.
- [ ] **You:** agree the names Upper Middles, Lower Middles and the Underroad.
- [x] About 490 of the parking garages are open: hide there, or pick somebody up in eight of them. Done on 30 December 2026.
- [ ] **You:** agree the names of the eight pickup garages, in `places.json` under `in_garage`.
- [x] Open garages that you have been inside are on the city map, and the GPS leads back to them. Done on 30 December 2026.
- [x] [Drop-off places](../gameplay/traffic-police-and-gps.md#drop-off-places) on the buildings, with people and cars that stop there, and a pier at most stops. Done on 30 December 2026.
- [x] A deck that floats on engines, with a cabin, for a stop that no building is near. Roe's terrace has it. Done on 30 December 2026.
- [ ] **You:** may seven stops move 15 to 25 metres on the map? They lie on a lane or right beside one, so a pier or a deck there would stand in the traffic: Corner cafe, Aviary dome, Cable steps, Clock arch, Plumb Line balcony, Department store awning and Council steps.
- [x] People shift their weight, breathe and look around, by their own material `M_Person`. Done on 30 December 2026. Passengers and crowds move their legs and arms when they walk or run, since 1 January 2027. Since 2 January 2027 some are [on their way](../gameplay/traffic-police-and-gps.md#people-on-their-way), at drop-off places and on platforms.
- [x] [Stations](../gameplay/traffic-police-and-gps.md#stations) where metro trains stop and fares wait, and lifts to them in other buildings. Done on 30 December 2026.
- [ ] **You:** agree the names of the nine stations.
- [x] **Step 2.6 is built:** offers on the radio, the job board, six kinds of job, mood, cargo, pay, fines, repairs and the display in flight.
- [x] **Street cameras:** 14 of the 27 were turned or moved a little, so that 23 now watch a road. The other four belong where they are: North gate, Trader parking, The Golden Door and the roof of the Needle.
- [ ] **You:** play ten jobs in a row. Step 2.6 is done when that is fun without any story.
- [ ] **Codex, still missing from jobs:** passengers with their own looks (they borrow those of the crowd), their mirror and voices, the favours of the five who come after Posy. The map beside the board stands since 31 December 2026. Cargo that beeps, asking passengers for help and Posy's favour are built since 31 December 2026.
- [x] **Step 2.7 is built:** the grey city loads in parts around each player. Falling from the Glassline to the Shade has no pauses, [as measured](../production/technical-plan.md#city-loading).
- [x] **Step 2.8, first part:** marks, cabs, upgrades, accessories and damage are saved, and come back after quitting. The rules for buying are built and tested.
- [x] **Step 2.8, second part:** [the garage](../gameplay/cabs-and-garage.md#in-the-garage) mends the cab and sells upgrades, a slot and seven accessories, which all work.
- [ ] **You:** should a new game start with a bug zapper? By the docs it costs 1,500 marks, so it is no longer on every cab.
- [x] **Step 2.8, third part:** the garage is a [screen of its own](../gameplay/cabs-and-garage.md#in-the-garage), with the cab on show, bars that preview each change, and paint.
- [x] The roof sign with words of your own from driver rank 3, and paint or a horn for nine ranks that gave nothing. 1 January 2027. *To try:* garage, Paint, Your own words.
- [ ] **Codex, with the art guide:** the rest of the looks: ornaments, seat covers and slogans. Five patterns, underglow and three horns can be bought since 31 December 2026. The second paint slot of driver rank 5 works since 1 January 2027.
- [x] **Step 2.8, fourth part:** experience, driver rank, reputation, twelve achievements and a page for them on the pause screen. Cabs can be bought once their faction knows you.
- [x] The city is dressed in walls, windows, parts and billboards, different in every layer, down to a dirty Sump. The developer asked for it on 30 December 2026.
- [x] Traffic has homes, work and pleasure, is heaviest in the Middles, sends its trucks and buses through the Shade, and goes on as streams of lights in the distance.
- [x] Headlights, switched with Y on a gamepad or L. Flying without them is no offence yet: that waits for night and weather.
- [x] Billboards turn over to a second advert, slat by slat, since 31 December 2026.
- [x] [Wanted pictures](../world/city.md#wanted-pictures) of your own cab on the billboards near you, since 31 December 2026.
- [x] The lit landmarks of the [Sump](../world/districts/sump.md#finding-your-way-in-the-smog) glow through the smog, and the Falls can be heard, since 31 December 2026. Their real fronts came on 1 January 2027.
- [x] The Falls themselves: a wall of brown water and foam. Done on 31 December 2026.
- [ ] Easter eggs that follow the story, and the passenger's face on the wanted pictures.
- [x] Delivery drones, 30 December 2026.
- [x] The [title screen](../gameplay/screens.md#title) with three save slots. The button choices are kept beside the saves.
- [x] Graffiti in the Sump, with nine murals to find. In groups, of 54 different pieces.
- [x] Gardens on roofs and [77 parks](../world/city.md#how-each-layer-looks) between buildings, mostly high up.
- [x] Four times as much freight, a second freight way in the Middles, and [trains](../gameplay/traffic-police-and-gps.md#trains) on four lines of their own.
- [x] The six [tram lines at the Star](../gameplay/traffic-police-and-gps.md#trams), since 31 December 2026.
- [x] Trams: bell, brake and sparks.
- [x] The broken rail of Line 9, and its gap through the hole behind it.
- [x] Trams: platforms at the six ends, with shelters and people.
- [x] Trams: the timed gap of *Between the Trams*, 31 December 2026.
- [ ] **You:** agree or change the names of the [train lines](../world/city-map.md#train-lines).
- [ ] Names for a few parks, people in them, and something to do there.
- [ ] **You:** agree or change the [murals](../gameplay/exploration-and-progress.md#murals-by-brolly): the artist's name, their number, and what the whole set earns.
- [x] [Dogs, cats, signs and boosters](../gameplay/exploration-and-progress.md#dogs-cats-signs-and-boosters) to find in the city, with a glint and a sound. Done on 30 December 2026.
- [x] All eighteen [Daredevil Gaps](../gameplay/exploration-and-progress.md#daredevil-gaps), the last five since 1 January 2027.
- [x] A small mark at each gap that you have not flown yet.
- [x] Five landmarks of the [Shade](../world/districts/shade.md): the Heart, which beats, the Organ, the Paper Tiger, the Red Mile and the Bass Bins. 31 December 2026.
- [x] The 16 landmarks of the [Halo](../world/districts/halo.md), the [Glassline](../world/districts/glassline.md) and the Slant have a first shape, since 1 January 2027: the Dome, the Whale, the Needle, the Wheel, the Woman with the Soap, the Ticker, the Kiss and the others. Codex may still make finer ones.
- [x] Stand-in sounds for three of them: the beat of the Heart, the whistling Organ and the Bass Bins. The beat is felt in the controller too.
- [x] Chute 7 with its mouth and the whole Big Pipe under it, solid and flown inside. The cab goes in nose first.
- [x] The compactor in Chute 7, open for 5 seconds and shut for 3.
- [x] The rubbish that falls down Chute 7 about every minute, with a yellow light and a stand-in rattle before it. 31 December 2026.
- [x] [Doors, washing and awnings](../gameplay/systems-reference.md#rules-added-for-act-2) in the alleys, frames at the slots and lamps at the forks, 31 December 2026. *To try:* shake off a chase behind a door.
- [x] The Three Smiles, half as large as planned because of the lanes beside them, and the walls of the five chimneys, 31 December 2026.
- [x] [Seven rooms to fly through](../gameplay/systems-reference.md#rules-added-for-act-2): a kitchen, a ticket hall, a canteen, the kitchens of the Paper Tiger, the tilted ballroom, the Arcade and the Lily House, with everybody in them. 31 December 2026. *Still to do:* voices for them, above all for Mrs. Okafor, and their own looks.
- [x] Walls for three of the zigzags, where no lane is in the way. 31 December 2026.
- [x] [The Maze](../world/districts/halo.md), a garden with solid hedges and a dead end. 31 December 2026.
- [x] [Behind the Falls](../world/districts/sump.md): a curtain of water 1,050 m tall that nobody sees through, 1 January 2027. *To try:* lose a drone behind it.
- [x] Fronts for the 17 [side streets](../gameplay/systems-reference.md#rules-added-for-act-2), with their names, 1 January 2027. *To try:* are they still wide enough at speed?
- [x] Walls for the other seven zigzags and the Sideways Lift, 1 January 2027: front doors behind the adverts, frosted pipes, car park ramps, steps with water, roots and lost balls, fountains, treetops, and a lift shaft on its side.
- [x] Shapes for 55 [hiding places](../gameplay/traffic-police-and-gps.md#filled-in-while-building-step-25): ledges, steam, parking towers, cab ranks and crowds, 31 December 2026.
- [x] Shapes for the five hidden garages of the factions, with their rule, 1 January 2027. *To try:* they need 60 reputation with their faction.
- [x] Shapes for the last three hiding places, Condenser stack, Laundry room and Under the lawn, 18 to 34 m from where they were on the map, 1 January 2027.
- [x] Behind the curtain, a hiding place, has only a plain shelf. It is a brick vault with a few chairs now.
- [x] Real places for 24 named stops, 1 January 2027: the party terrace, Posy's door, the Middles Mutual Bank, and fronts with a sign and a door for 21 others. *To try:* J28 from the terrace to Posy's door. Do you know each place at a glance?
- [x] The last four plain piers, 1 January 2027: Codex's West Platform at Tramway Cross, a stop right before the lamps of the Line 9 memorial, Roe's floating terrace, and the Pell residence. *To try:* look at each from the cab.
- [x] [Tangle Market](../world/districts/middles.md#tangle-market) has its stalls and its north gate, with people, 1 January 2027. *To try:* fly through the gate, and between the five tiers.
- [ ] **You:** hide in a parking tower during a chase. Is it fun to fly into, and is the camera good inside?
- [x] The other seven chutes, 31 December 2026. *To try:* each ends above an alley of the Shade, where the cab stops by itself.
- [x] The red texts of Unreal's that the developer saw on 31 December 2026 had two causes, both about how Lumen keeps light: too little room for it, and very dark places. Both are settings in `DefaultEngine.ini`. *Look again* when there is daylight that changes.
- [x] **[The edge of the city](../world/city.md#the-edge-of-the-city)** and [the airship terminal](../world/districts/halo.md#the-long-goodbye), 31 December 2026. *To decide after playing:* is the warning early enough, and should anything out there be worth the risk?
- [x] A first radio, with songs only. Done on 31 December 2026, ahead of step 2.9. [What is still missing](../audio/radio-voice-and-sound.md#radio-stations).
- [ ] **You:** listen to the 37 songs on the radio and the [music of a chase](../audio/radio-voice-and-sound.md#radio-stations), and say which to make again.
- [x] **Two accessories, the developer's ideas of 31 December 2026,** are built: [Cousin Vik's Shortcuts and Bubble](../gameplay/cabs-and-garage.md#always-on). *Still to do:* a voice for Vik, models for both, and ways through chutes.
- [x] **Jobs that need the roads, asked for by the developer on 31 December 2026,** are built: the [straight ride](../gameplay/systems-reference.md#cover), with J06, J07 and three new jobs, J38 to J40. *To decide after playing:* are 12 seconds without a road too many or too few, is the unmarked car noticed, and should more quiet rides become straight ones?
- [ ] In the editor's own game, not in the packaged one, Unreal stops with `SkeletalRenderGPUSkin.cpp` line 337 when a cab scrapes along a wall. It is about the dents of the cab. `-dpcvars=r.MorphTarget.Enable=0` gets round it for a film. Noticed on 31 December 2026.
- [x] No windows or drainpipes of the towers reach into the Big Pipe. 31 December 2026.
- [x] The Dead Letter Drain is a pipe to fly through in both directions, full of lost post, 1 January 2027.
- [x] The linen chute is a padded tube with a funnel at the Aviary, and sheets whirl up behind the cab, 1 January 2027.
- [x] The Overflow has a weir at the top, water all the way down with room for a cab behind it, and a culvert that leads up to it, 1 January 2027.
- [x] The four [freight lifts](../gameplay/systems-reference.md#rules-added-for-act-2) carry cabs and hide them, 1 January 2027. Hettie's favour that holds one open waits for a later act.
- [ ] **You:** ride one in a chase. Is a minute in there exciting or too long, and is it clear that honking rides on?
- [x] The Drop has its name at the top, a ring every 50 floors and a landing, 1 January 2027. An airship that lay at the bottom of it is gone.
- [x] All 18 gaps, and three [boost trails](../gameplay/cabs-and-garage.md#looks) for whoever has flown them all, 1 January 2027.
- [ ] The Line 9 records, and what the other whole sets of hidden things earn.
- [x] Driver rank 12: start at any passenger stop, from the city map. Done on 1 January 2027.
- [ ] When the altitude licence is built, it also limits where a player of rank 12 may start.
- [x] **The rest of step 2.8:** the other twelve accessories, 31 December 2026.
- [ ] The rest of the title screen: two players, and Dell's look and voice.
- [x] [Softer flashing lights](../gameplay/screens.md#settings), and the warning about them before the title. Done on 30 December 2026.
- [ ] **You:** fall down the Drop, at x 0, y 0, and see whether anything pops up or stutters.
- [x] **Codex:** find out whether the first run of a new package pauses because the graphics card's cache is empty, and if so fill it ahead of time. [One pause of 96 ms](../production/technical-plan.md#city-loading) was measured once. Done on 1 January 2027: it does, and the title waits until it is over.
- [x] One frame of half a second, 2 seconds after the start, when Unreal's physics goes through everything solid. The title waits until it is over, since 1 January 2027. Why it comes is in the [technical plan](../production/technical-plan.md#city-loading).
- [x] Walls of their own for six districts, from the [city kit](../../tools/city_kit/README.md). Done on 1 January 2027: 60 pictures a second in all six, and no stutter in fast dives.
- [ ] Walls of their own for the districts of the Middles and the Halo, which the kit does not cover.
- [ ] **Codex:** measure loading again with the first real buildings, which come from the disk, and with two players. The five real models of Noodle Heights are still loaded all the time.
- [x] The whole city stands in grey, [down to the old ground](../../tools/grey_district/README.md#the-whole-city). The developer asked for that on 29 December 2026. Since then nothing in it floats.
- [x] Haze thickens on the way down, and the Shade and the Sump are dark and smoggy. The developer asked for more smog on 30 December 2026.
- [ ] **Codex, with day, night and weather:** drifting banks in the smog. It [slows the cab and keeps its trail](../gameplay/systems-reference.md#smog) since 31 December 2026, and the police notice the trail.
- [x] The Last Call garage stands in Noodle Heights as a real model that you can fly into. Its screen comes with step 2.8.
- [ ] **Codex, after step 2.5:** what the [police doc](../gameplay/traffic-police-and-gps.md#filled-in-while-building-step-25) lists as not built.
- [ ] **Codex, after step 2.4:** what the [police and GPS doc](../gameplay/traffic-police-and-gps.md#filled-in-while-building-step-24) lists as not built: gates, crosses and sounds. Junction signs and lying signs are done since 31 December 2026. No sign stands in a wall since 1 January 2027.
- [x] A script that measures the [speed budget](../production/technical-plan.md#speed-budget) in the packaged game, in one place in each layer: `game/tools/measure_speed.sh`. Done on 30 December 2026.
- [x] Run it on the Steam Deck: it starts and can be played, 1 January 2027. Frame rate not measured yet.
- [x] The game [knows when it runs on a Steam Deck](../production/technical-plan.md#speed-budget), and has less traffic and lighter settings there, 2 January 2027.
- [ ] **You:** play that version on the Deck. Steam shows the frame rate with the button with three dots, under Performance. *Done when it is 30 or more in the Middles and in a chase.*
- [x] Fewer [giants](../gameplay/traffic-police-and-gps.md#giants) and trains on the Steam Deck, as the map data says, 2 January 2027.
- [x] [Settings](../gameplay/screens.md#settings): picture, sound, comfort, flying help, GPS and difficulty, from the pause screen and the title. Done on 30 December 2026.
- [x] [Choose what is shown](../gameplay/screens.md#settings), and the size of the small map. Done on 1 January 2027. The card of a job offer could not be seen since the display got its size setting, and is back.
- [ ] The rest of the settings, once there is something to set: subtitles and voices.
- [ ] **You:** try the settings, above all quality and frame limit on the Steam Deck.
- [x] [Rumble](../gameplay/flight-feel.md#controller). Done on 30 December 2026.
- [ ] **You:** feel the rumble with your controller. Too much, too little, or on the wrong side?
- [x] **Codex:** the cabs are yellow boxes. Bring in the models from `tools/vehicles/cabs/` before step 2.3, where you compare the three cabs.
- [ ] **You, in step 2.3:** fly the Hackney, Wasp and Brick, and crash each one. *Done when they feel different and the damage is where you hit.*
- [ ] **You, in step 2.3:** the camera cuts off the lowest part of the cab now that it has its real shape. Say if it should sit higher or further back.
- [ ] **You, in step 2.3:** ram traffic and police on purpose. *Done when it is fun, and worth it now that they hurt the cab less than a wall.*
- [x] The Cab button is off the pause screen. The cab changes only in the garage. Done on 29 December 2026.
- [x] Smoke, sparks, flames and sounds of damage, with the dents, holes, lights and the damage outline. Done on 30 December 2026.
- [ ] **Codex, in steps 2.2 to 2.9:** each system adds its own commands to the debug menu: Heat, ID, routes, police sight, time, marks and mission steps. They say "not built yet" until then.
- [x] A first pause screen: it stops the game, and has carry on, remap controls and quit. Done on 29 December 2026.
- [x] **City map,** asked for on 30 December 2026: garages, jobs, stops for the GPS, and the hiding places and shortcuts found.
- [x] The pause screen has everything, and the message about damaged button choices shows as soon as the flight starts, since 31 December 2026.
- [x] The game pauses when the controller of a player who flies with it is unplugged. Done on 30 December 2026.
- [ ] **Codex, with Steam:** pause when the Steam overlay opens, as the [rules for all screens](../gameplay/screens.md#rules-for-all-screens) say.
- [ ] **You, in step 2.1:** build and start the [Windows version](../../game/README.md#windows). *Done when it opens and Esc brings up Remap controls.*
- [x] **Codex, before split screen is joined to the game:** keep each player's buttons with the player, not with their place in the list. Done on 1 January 2027: whoever stays keeps their buttons, settings and save, and whoever joins next gets the free place.
- [x] Button pictures for the prompts, drawn by the game, so there is no licence to keep. Done on 31 December 2026. The Remap screen still has words.
- [x] Words for a pack that needs another pack or a newer game. Done on 1 January 2027, in `problem.pack_needs` and `problem.pack_game`.
- [ ] **Codex:** every row of the [asset list](../production/milestone-1-assets.md), in its order of work. The rows hold their own state.
- [ ] **Codex:** bring every other vehicle up to the look of the second revision of the rubbish barge, Plumber's Special, Niner and Quay. You liked those four, after turning down two earlier sets. *Done when you have said yes to each.*
- [ ] **Codex, then Cloud:** commit those four with a picture of each, then write down what makes them right in the [visual style](../production/art-production-and-steam.md), so every later model starts from it. It becomes part of the art guide.
- [x] **Codex:** the three files that `tools/vehicles/freight/README.md` links to and that were never committed: `scale.png`, `freight.jpg` and `launch.mp4`. Or remove the links.
- [ ] **You, in the engine:** look at each vehicle from behind at 100 m, in fog. *Done when you can tell what each one is.*
- [ ] **You:** choose the sign lettering and the reading font, and check their licences.

### Put together and test

- [x] **You:** agree new spots for the eight [hidden things that sound indoors](four-later-items.md#hidden-things-that-sound-indoors).
- [ ] **Codex, in step 3.5:** move each of the eight to its agreed spot as its district is built. Three can be found in Act 1. *Done when a cab can hover beside each one and collect it.*
- [ ] Phase 3, steps 3.1 to 3.5, and phase 4, checks 4.1 to 4.6.
- [ ] **You:** settle what only playing can: the three points in [Act 1](../story/missions/act-1.md#still-to-decide-by-playing).
- [ ] **You:** can a new player finish mission 1 with the prompts on, and mission 4 with them off?
- [ ] **Cloud:** correct every number that playing proves wrong, and take "not tested" off the ones that hold.

## Milestone 2: two players

- [ ] **Cloud, then you:** [places for two-player games](four-later-items.md#places-for-two-player-games).
- [ ] **Cloud:** the cop's rules in full: scan beam, drone, roadblock and alert, with recharge times in `content/tuning.json`.
- [ ] **Cloud:** screen text and prompts for both sides, the short symbols that stand for destinations, and the setup screen.
- [ ] **Cloud:** [whose lines are heard](../story/act-1-script/README.md#who-may-speak-and-when) when both cabs have something to say.
- [ ] **Codex:** build it, split screen first. **You:** play it with somebody.

## Milestone 3: the full story

### Words and pictures

- [x] **You:** review the [picture lists](four-later-items.md#story-picture-lists) for Acts 3 and 4. All eleven sets agreed.
- [x] **Cloud:** goals, mission cards, failure words, passengers, favours, the other five lessons, the race and allies, for missions 5 to 18.
- [x] **You:** review [those words](../gameplay/screens.md#words-on-the-screen). All agreed, with the changes you asked for made.
- [x] **You:** review the [finished pictures](../story/story-pictures.md). All 87 approved, at full size.
- [x] **Codex:** make any last changes, then enlarge every picture to about 2880 × 1920.
- [ ] **You:** read Acts 2, 3 and 4 aloud. Only Roe's offer has been.

### World

- [ ] **You:** fly the Sump and the Halo before their art is made. Widths, dead zones and gardens are all guesses.

### Assets

- [ ] **Cloud, then you:** [asset lists](four-later-items.md#asset-lists-for-acts-2-to-4) for Acts 2, 3 and 4.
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
