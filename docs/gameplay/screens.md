# Screens

Layout and behaviour for every screen. Final art comes later.

## In flight

```
┌──────────────────────────────────────────────────────────────┐
│ Passenger mirror                          Heat ring          │
│ Mood, assist ready                        Wanted poster (ID) │
│                                                              │
│                                                              │
│                         (city)                               │
│                                                              │
│ Mini-map  │H   Job offer card                                │
│           │e   Subtitles, centred       Boost    Accessory 1 │
│           │i                            Speed    Accessory 2 │
│ Next turn │g   Radio station            Damage   Time, pay   │
└──────────────────────────────────────────────────────────────┘
```

| Part | Shows | When |
|---|---|---|
| **Mini-map** | Lanes within 400 m, route, police you know about, hiding places you have found | Always |
| **Height strip** | Your floor, target floor, layer borders | Always |
| **Heat ring** | Six segments. Flashes red and blue in a pursuit. Becomes a countdown during a search | When above 0, or on a job |
| **Wanted poster** | Passenger portrait, from blurred to clear | On a criminal job |
| **Mirror and mood** | Passenger reacting | With a passenger |
| **Boost, speed** | Bar and number | Always |
| **Damage** | Outline of the cab with six areas | When damaged, or for 5 seconds after a hit |
| **Accessories** | Icon, uses left, recharge | When fitted |
| **Job offer card** | One line and the button to review it | For 30 seconds |
| **Collision warning** | A mark at the edge of the screen, on the side of the danger. See [flight feel](flight-feel.md#collision-warning) | 1.5 seconds before a hit |
| **Boxed-in ring** | Fills around the cab | When being caught |

Every part can be switched off, and the whole display can be scaled from 80% to 150%.

**Colour is never the only signal.** Each police unit has its own shape on the mini-map, and Heat has numbers as well as colours.

## Other screens

| Screen | What it does |
|---|---|
| **Title** | Continue, new game, load, two players, settings, quit |
| **Job offer** | World paused. Fare, quirk, pickup, drop-off, route on a small map, pay, expected police interest. Accept, decline, save for later |
| **Job board** | Six offers, the story mission, sort by pay, faction or layer. Shows the favour you hold, a switch to use it, and which jobs it would not help. Mission 18's card says that it is the last one, and how many records you have found |
| **City map** | One layer at a time, with a side view of the whole city. Markers, discovered shortcuts, hidden thing counts, garages |
| **Garage** | Turn the cab around with the right stick. Tabs for cabs, upgrades, accessories, paint, repair. Shows how a change affects stats before you buy |
| **Results** | Pay broken down line by line, experience, reputation, retry |
| **Failed** | Why it happened, in Tick's words. Checkpoint, restart, leave |
| **Case file** | Line 9 Records, to read or hear |
| **Bulletins** | Important radio news to replay |
| **Progress** | Rank, achievements, hidden sets, reputation |
| **Pause** | Resume, map, restart, settings, leave |
| **Settings** | Controls, picture, sound, language and subtitles, comfort, GPS, difficulty |
| **Remap controls** | List of actions, press to change, warning on clashes, reset, separate layouts for each device |
| **Stills** | Story pictures with subtitles. Pause, skip |
| **Two-player setup** | Mode, sides, vehicles, play area, handicap, controller check |

## Starting a new game

1. Pick one of three save slots.
2. **Choose Dell's look and voice.** Four looks and two voices, in any mix. Turn the look around, and press a button to hear the voice.
3. The story pictures begin.

- **It is fixed for that save, for now.** The choices are in `content/dell.json`, and the save stores their IDs, not a position in a list. New looks can be added at any time, and `can_change_later` is there for a changing screen in future.
- **If a saved look is missing,** such as one from a pack that was removed, the first look is used and the save keeps the old ID.
- **Every player has their own.** In two-player modes each player picks a look on the setup screen, and it is not part of the story save.
- All looks share one body, coat, hat and gloves, so story pictures need little extra work. Only picture 2 of the opening shows the back of Dell's head, so it is made once for each look.

## Rules for all screens

- Everything works with a gamepad alone, a keyboard alone, or a mouse.
- Button pictures match the device used last.
- Text is at least 20 pixels tall at 1280 × 800, so it reads on a Steam Deck.
- Back always goes back one step. Nothing is bought without a clear confirmation or an undo before leaving.
- The game pauses if a controller disconnects or the Steam overlay opens.

## Split screen

Side by side. Each half keeps the mini-map, height strip, Heat, boost, speed and accessories. The mirror, radio name and damage outline appear only when they change. In Cops and Cabbies, the police half replaces the wanted poster with suspect notes, and the cabbie's half hides the destination name and floor number.
