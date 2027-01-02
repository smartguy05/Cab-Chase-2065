# Screens

Layout and behaviour for every screen. Final art comes later.

## In flight

```
┌──────────────────────────────────────────────────────────────┐
│ Passenger mirror                          Heat ring          │
│ Marks, mood, time left     Goal           Wanted poster (ID) │
│                          Subtitles                           │
│                                                              │
│                                                              │
│                         The cab                              │
│ Radio                                                        │
│ Mini-map  │H   Job offer card                                │
│           │e                            Boost    Accessory 1 │
│           │i                            Damage   Accessory 2 │
│ Next turn │g             Speedometer                         │
└──────────────────────────────────────────────────────────────┘
```

| Part | Shows | When |
|---|---|---|
| **Mini-map** | Lanes within 400 m, route, police you know about, hiding places you have found | Always |
| **Goal mark** | A diamond where the GPS leads, seen through buildings, with the distance, its floor and an arrow up or down. At the edge of the screen while it is out of view | With a destination |
| **Height strip** | Your floor, target floor, layer borders | Always |
| **Heat ring** | Six segments. Flashes red and blue in a pursuit. Becomes a countdown during a search | When above 0, or on a job |
| **Wanted poster** | Passenger portrait, from blurred to clear | On a criminal job |
| **Mirror and mood** | Passenger reacting | With a passenger |
| **Speed** | In the middle at the bottom, under the cab: the speed as a large number, in a bow of lights that fills up, with the limit under it. In a lane the lights are [green, yellow and red](flight-feel.md#speed-colours). The bow ends at the cab's own top speed with a boost, so a fall can go past it. A soft shade lies behind it for bright roofs. The developer chose it out of four on 31 December 2026 | Always |
| **Radio** | The station and its song, or that there is no signal, above the mini-map | For 4 seconds after a change |
| **Boost** | Bar | Always |
| **Damage** | The cab that you fly, seen from above, in its real shape. Its six areas turn red and their edges crumple. The line around it is the underside | When damaged, or for 5 seconds after a hit |
| **Accessories** | Icon, uses left, recharge | When fitted |
| **Job offer card** | One line and the button to review it | For 30 seconds |
| **Goal** | What to do now, in one line, and beside it the floor it is on and how many floors up or down that is. A bar under it fills while somebody gets in or out | Always on a job, because a goal that goes away was easy to miss |
| **Prompt** | How to do something new. See [prompts](#prompts) | The first time it matters |
| **Direction** | A symbol beside the words of the GPS, and a large bent arrow above the cab to turn round. See [GPS routes](traffic-police-and-gps.md#gps-routes) | 8 seconds before a turn, and for as long as the way leads back |
| **Collision warning** | A mark at the edge of the screen, on the side of the danger. See [flight feel](flight-feel.md#collision-warning) | 1.5 seconds before a hit |
| **Boxed-in ring** | Fills around the cab | When being caught |

Most parts can be [switched off](#settings) one by one, and the whole display can be scaled from 80% to 150%.

**Colour is never the only signal.** Each police unit has its own shape on the mini-map, and Heat has numbers as well as colours.

## Other screens

| Screen | What it does |
|---|---|
| **Title** | Continue, new game, load, two players, settings, quit. See [below](#title) |
| **Job offer** | World paused. Fare, quirk, bonus once you know it, pickup, drop-off, route on a small map, pay, expected police interest. Accept, decline, save for later |
| **Job board** | Six offers, the story mission, sort by pay, faction or layer (best paid first, nobody's jobs last, highest pickup first). A line below says the type, the layer of the pickup and who it is for. A small map beside the list, and beside a job's card, shows the cab, where the job starts, its stops in order and its end, and how high each is. Half a screen has no room for that map and leaves it out. Shows the favour you hold, a switch to use it, and which jobs it would not help. Small text under mission 18's card says that it is the last one, and how many records you have found |
| **City map** | One layer at a time, with a side view of the whole city. Garages, jobs, stops, landmarks, and what you have found. Sets the GPS. See [below](#city-map) |
| **Garage** | Turn the cab around with the right stick. Tabs for cabs, upgrades, accessories, paint, repair. Shows how a change affects stats before you buy, and what is special about each cab, once that is built (not yet for the Brick, the Special and the Niner) |
| **Results** | Pay broken down line by line, experience, reputation, the bonus even if you missed it, retry |
| **Failed** | Why it happened, in Tick's words. Checkpoint, restart, leave |
| **Case file** | Line 9 Records, to read or hear |
| **Bulletins** | Important radio news to replay |
| **Progress** | Rank, achievements, hidden sets, reputation |
| **Pause** | Carry on, map, progress, how to fly, settings, title screen and quit. During a job it says which one and what to do now, with buttons to start it again or to leave it, which asks first and hangs it back on the job board. Otherwise there is a button for the job board. Somebody who waved cannot be started again. The whole game stops, for every player in it, until everybody who paused is done |
| **Settings** | Controls, picture, sound, language and subtitles, comfort, GPS, difficulty. See [below](#settings) |
| **Remap controls** | List of actions, press to change, warning on clashes, reset, separate layouts for each device |
| **Stills** | Story pictures with subtitles. Pause, skip |
| **Two-player setup** | Mode, sides, vehicles, play area, handicap, controller check |


## City map

The developer asked for it on 30 December 2026: a way to find the garage, set waypoints and see what has been found. View or M opens it, and so do the pause screen and the job board.

- **Always shown:** you, both garages, landmarks and passenger stops. The small ones appear when you zoom in.
- **Lifts:** every lane straight up or down, with an arrow, on the level where it begins. The list has those of the level the cab is on.
- **Your work:** where the job goes next, or where each job on the board starts. Choosing one of those opens its card. Story missions join them in step 2.9.
- **Rubbish chutes:** a C at the opening of each of the eight. The developer could not find Chute 7 (31 December 2026). The GPS leads to just above the opening, not through it.
- **The linen chute** has a C too, and **freight lifts** an F at each of their stops. The GPS leads to 25 m before the doors. The developer asked for both on 1 January 2027.
- **Respray booths:** a B, from mission 2 on.
- **What you have found:** hiding places once you have been within 40 m, open [parking garages](traffic-police-and-gps.md#parking-garages) once you have been inside, and shortcuts once you have flown half of one. A short message says so.
- **Go there** makes a place the only destination and closes the map. If no place is under the pointer, it sets a marker on the nearest road within 150 m.
- **Add a stop** puts up to 8 places in a row, and does so again to take one out. The GPS leads to them in order, and drops each within 20 m. After the last one it goes off at once: the developer asked for that on 31 December 2026, as a mark on a place that you have reached only confuses.
- **Your stops come before the job.** After the last one the GPS leads to the job again. Taking a new job clears them.
- **Tow home:** T or RB, or the job board. Ozzie tows the cab to the garage at once, because the city is large. The developer asked for it on 30 December 2026.
  - It is free, and asks once first.
  - Not during a job or a chase, or it would be the easy way out of both.
  - It clears your stops, and the cab stays as damaged as it was.
- **Stops and discoveries are saved.**
- Up and down on the D-pad change the layer, left and right go through the places. The mouse drags and zooms.

- **Start here:** from driver rank 12, T or RB on a passenger stop asks whether to start there or to be towed home. Built on 1 January 2027, not tested by the developer yet.
  - The cab then hovers at the edge of the stop like at a kerb, outside the lanes, or stands in its parking garage and looks out.
  - It is free, and like towing not possible during a job or a chase. It clears your stops too.
  - All layers are open for it, because no [licence](../world/city.md#opening-the-layers) keeps the cab out of one yet. The licence has to limit this as well.

Numbers are `map` in `content/tuning.json`.

### Search areas

First draft, built on 1 January 2027. From driver rank 10, when five or fewer of a set of hidden things are missing, the map draws a wide gold circle round each of them, on the layer where it lies. Under the pointer, or when you zoom in, a circle says which set it is and about which floor, to the nearest 20. The thing is somewhere inside, and not in the middle. What a passenger told you about has its own sign and gets no circle. The Line 9 records get none until they are in the game. The numbers are `map.search` in `content/tuning.json`.

## Remap controls

First draft, not tested. The rules for buttons are in [changing the buttons](gameplay-systems.md#changing-the-buttons).

- One list for one device: the device, every action, what can be a toggle, upside-down climbing, the dead zone (gamepad only), [flying with the mouse](gameplay-systems.md#flying-with-the-mouse) and its speed (keyboard only), reset, back.
- **Moving about always uses the same keys,** whatever has been changed: arrows, Enter and Esc, or D-pad, left stick, A and B, or a mouse.
- Choose an action, then press the new button. Esc cancels, or B or a click if it is on the other device. When changing pause on a keyboard, Esc is taken as the new button.
- If the button is taken, the screen names what uses it and offers to swap. If a swap is not possible, it says so.
- Reset asks first, and only changes the device being shown.
- Every change is saved and works at once. In split screen each player opens their own, in their own half.
- **It opens from the settings,** under Controls, and goes back there.
- **It looks like the other pages,** with a bar at the right that shows how much of the list is above and below, since 2 January 2027. All pages were looked at in the size of the Steam Deck, 1280 by 800, on that day.

## Settings

Built on 30 December 2026. Not tested by the developer yet. It opens from the pause screen and from the title.

- **Left and right change a setting,** and it works at once. A, Enter or a click goes to the next choice. A few words below say what it does.
- **Only settings that do something are shown.** The rest of the words wait in `content/text.csv`.
- **Picture and sound belong to the computer.** Everything else is each player's own, also in split screen.
- **Put it all back** asks first, and only changes that page.

| Page | What is there |
|---|---|
| **Controls** | [Remap controls](#remap-controls) |
| **Picture** | Full screen, resolution, overall quality, frame limit, brightness |
| **Sound** | Everything, the radio, the music of a chase, effects, and menus and notices. Voices get their own when they exist |
| **Comfort** | Softer flashing lights, colour-blind colours, camera lean, keep the view one width, a steady dot in the middle, controller rumble, size of the display |
| **Choose what is shown** | On or off: small map and height, mark where you have to go, what to do now, marks with mood and time, Heat ring, wanted picture, speed, floor and lights, boost, damage, accessories, radio |
| **Flying help** | [Hold the lane](flight-feel.md#lane-assist), crash warning, slide along walls, tip through narrow gaps, steady after a hit, show how to do things |
| **GPS** | The line in the air: full, faint or off. Size of the small map |
| **Difficulty** | Easy ride, standard, hard fare. It can change at any time, even in a chase |

- **Softer flashing lights:** police lights and the Heat ring change less than once a second instead of two to four times, and all cars together. The flash of an explosion and of the bug zapper is an eighth as bright, and street lamps do not stutter. Broken lamps and adverts in the Shade and the Sump always fade slowly, never faster than about once a second. It belongs to the computer, because both players see the same city.
- **Colour-blind colours** turn green, yellow and red into blue, pale yellow and dark orange, wherever they mean good, take care and bad: the speed, the mood of a passenger, waiting at a stop, and the bars in the shop. They differ in how light they are too. Scanner gates keep their own colours, and their signs say it in words. It belongs to the computer.
- **Size of the display** makes all words, maps and menus 80 to 150% as large, since 1 January 2027. It belongs to the computer. On the Steam Deck everything is small at 100%. At 150% the lights round the speed touch the cab.
- **The Steam Deck starts lighter,** since 2 January 2027: full screen, 540 lines, overall quality Low and a display of 120%, each as `start_on_deck` in `content/tuning.json`. First draft, not measured on a Deck. Whoever has chosen something keeps it, and Put it all back goes to the Deck's start.
- **Low has no bounced light.** The sky lights the shadows instead, which takes about a third off the work of the graphics card and looks almost the same.
- **Choose what is shown** and the size of the small map are each player's own, since 1 January 2027. What a player must not miss cannot be switched off: orders of the police, the ring while boxed in, the edge of the city, which way to turn, crash warning, offers, prompts, and what people say. The words of the GPS stay above the place of the map.
- **Size of the small map** is 80 to 160%. With two players it is never above 100%, because the speed is right beside it. The card of a job offer goes above the map where there is no room beside it.
- **Full screen** has no border and fills the desktop. The resolution setting is how many lines are drawn, so a large screen does not slow the game down. It starts at 810, which keeps the developer's computer at [60 frames a second](../production/technical-plan.md#speed-budget).
- **Not built yet:** language, subtitles, camera shake (there is none), levelling out by itself, and the GPS voice.

The list, its choices and its starts are `settings` in `content/tuning.json`. What was chosen is saved beside the buttons, and only what somebody changed.

## Title

Built on 30 December 2026. Not tested by the developer yet.

- **The living city is behind it,** with its traffic, seen from just above the street where the game begins. The view turns slowly.
- **It waits until the picture runs smoothly,** up to 40 seconds. The first time a version runs on a computer it takes longest, about 8 seconds. Otherwise it is about one. After 4 seconds it says so.
- **Continue** comes first and says which game it is. It is the one that was played last.
- **A warning about flashing lights** comes before all of it, once for each computer. It asks there and then whether to soften them. This and every other note stand on a dark plate, or the lit windows behind make them hard to read.
- **Three slots,** each with rank, jobs and hours. Starting a new game over an old one asks first. The old one is put aside as a file and never deleted, but only the last one for each slot is kept.
- **A game that cannot be read** says so, and can only be started over. One from a newer version of the game cannot be chosen or replaced.
- **A new game asks how hard** it should be, last of all. It begins on what this player has set now, and says that it can be changed at any time.
- **You begin in the garage** that you were in last, with the nose to the door. A new game begins at Last Call Cabs. It was a lane at first, and the developer was hit by traffic every time.
- **From the pause screen** you can go back to the title. That saves first.
- Films, tests and anything unattended skip it. `-CabTitle` shows it there too.
- **Not built yet:** two players, credits and the choice of Dell's look and voice.

## Starting a new game

1. Pick one of three save slots.
2. **Choose Dell's look and voice.** Four looks and two voices, in any mix. Turn the look around, and press a button to hear the voice.
3. The story pictures begin.

- **It is fixed for that save, for now.** The choices are in `content/dell.json`, and the save stores their IDs, not a position in a list. New looks can be added at any time, and `can_change_later` is there for a changing screen in future.
- **If a saved look is missing,** such as one from a pack that was removed, the first look is used and the save keeps the old ID.
- **Every player has their own.** In two-player modes each player picks a look on the setup screen, and it is not part of the story save.
- All looks share one body, coat, hat and gloves, so story pictures need little extra work. Only picture 2 of the opening shows the back of Dell's head, so it is made once for each look.

## Words on the screen

Agreed, not tested in play. Every menu, button, goal and warning for all 18 missions is in `content/text.csv`, apart from place names, titles and achievements, which are with their own data. The default buttons are in `content/controls.csv`.

- `{name}` and other words in brackets are filled in by the game. `{=costs.repaint}` is a number from `tuning.json`, so changing the number changes the words.
- **Words that begin with `debug.`** are for the debug menu. Players never see it.
- **`milestone`** is `1` for words that Act 1 needs, and `3` for the full story.
- **Each mission step that you play has a goal.** During an event, the goal before it stays, unless the event has a goal of its own.
- **A goal says where, never why.** It does not give away a name, a surprise or a hint that a person is about to say. In the last mission it never leans towards either ending.
- **A bonus is a surprise the first time.** The results screen names it even if you missed it: "Missed: Not a leaf lost". From then on the mission's job card shows it, as a reason to fly it again. If you fail before the results, it stays a surprise.
- **Four passengers are kept back** until you have finished their mission: Nobody, Pell, Hask and Varga. Their job card uses `name.….first` instead of the name, and "Nana couldn't say" for the quirk and the help. They are listed in `content/fares.json` under `kept_back_on_first_ride`.
- **Lines marked `tick`** appear on the meter when a job fails. They are read, not spoken. The spoken line for that failure still plays. Missions 13, 14 and 18 have plainer lines of their own, such as `failed.wrecked.tick.M14`.
- **`name_before`** in `places.json` keeps a name back. Marguerite's flat is "A flat in Noodle Heights" until mission 8.

## Prompts

Agreed, not tested in play. Nana, Ozzie, Tick and the passengers explain *why*. A prompt only says *how*, in one line, with the player's own buttons in it. All of them are in `content/prompts.json`.

- **They come up only when needed,** and only for a player who has not done that thing yet. Each goes as soon as it is done.
- **One at a time,** half a second after anyone stops speaking, for up to 12 seconds. If it is not done, it comes back once, a minute later, and then no more.
- **Never while you are hiding still,** unless the prompt is about hiding, and never during story pictures.
- **Every prompt can be read again** in the pause menu, under "How to fly". They can be switched off in the settings.
- **Each player has their own,** and the save remembers what they have done.
- **In the game since 30 December 2026,** without missions: how to fly, one thing after another, then lanes, GPS, boost, police, damage and hidden things as each comes up. A prompt that was shown twice counts as known.
- **With the mouse flying,** `with_mouse` in the same file has the words (and `with_gamepad` those that only fit a stick), because `controls.csv` only knows the keys. `how_to_fly` lists what each page of "How to fly" shows.
- **Help from a passenger** is said with its button at the pickup, and again in every chase for as long as it would do something. It was told once in a game until 1 January 2027, and the developer never found it. Only help that is built is promised: Oriel's, the twins' and Big Lull's so far.
- `teaches` in a mission step names the prompts for that step. A prompt with `when` can come up at any time. One with `only_if` also waits for that to happen.

## Rules for all screens

- Everything works with a gamepad alone, a keyboard alone, or a mouse.
- Button pictures match the device used last. The game draws them itself since 31 December 2026: letters in rings, a D-pad with the lit arm, a stick with L or R and a dot where to push it, and a cap with the name for every other button and key.
- Text is at least 20 pixels tall at 1280 × 800, so it reads on a Steam Deck.
- Back always goes back one step. Nothing is bought without a clear confirmation or an undo before leaving.
- The game pauses if a controller disconnects or the Steam overlay opens.

## Split screen

Side by side. Each half keeps the mini-map, height strip, Heat, boost, speed and accessories. The mirror, radio name and damage outline appear only when they change. In Cops and Cabbies, the police half replaces the wanted poster with suspect notes, and the cabbie's half hides the destination name and floor number.
