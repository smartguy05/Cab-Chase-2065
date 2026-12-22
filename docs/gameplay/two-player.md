# Two players

Split screen, on one computer, with **each player flying their own vehicle**. Online play may come later.

Details below are proposals built on that decision. Numbers are untested.

## Modes

### Cops and Cabbies (build this one first)

One player drives a cab. The other is the police.

| | Cabbie | Cop |
|---|---|---|
| **Goal** | Deliver three fares | Work out who is on board, then box the cab in for 4 seconds |
| **Vehicle** | Any cab, with accessories | A Wrench (tough, scans well) or a Snake (fast, clumsy in alleys) |
| **Strengths** | Shortcuts, hiding places, hard drop | Straight-line speed, help from the city |
| **Tools** | Boost, accessories, passenger assists | Scan beam, one drone, one roadblock, and a city-wide alert, each with a recharge time |
| **Limits** | Heat and ID work as in the main game | Ramming an innocent cab costs time. The cop must be sure before striking |

- **Rounds last about 5 minutes,** then players swap sides. Most marks after two or four rounds wins.
- **The cab hides among computer-driven cabs** of the same model. Driving calmly is a real disguise, and panicking gives you away.
- **Computer police stay mostly out of it,** so the chase belongs to the two players.
- **Rounds can be uneven on purpose:** give the weaker player a head start, faster recharges or an extra accessory.

**The split-screen problem.** Each player can see the other's half of the screen, so nobody can truly hide. On one screen, there are three answers:

1. The cabbie's half never shows the destination, floor number or district name. Those go to the controller's rumble and to short symbols learned at the start of a round.
2. Knowing roughly where the cab is should not be enough. The cop still has to pick it out from the lookalikes and catch it.
3. If the game goes online later, each player has a private screen and hiding becomes much stronger. The mode should have a setting for each.

### Rival Cabs

Both players work the same job board for 10 minutes. The most marks wins.

- Offers go to whoever accepts first. Some fares wait in the street for whoever arrives first.
- Trouble spreads: lead your police chase past the other player and it becomes theirs too.
- Any fare who loses patience can be poached.

### Partners

Two cabs, one job, shared pay.

- **Escort:** one carries the fare, the other draws the police away.
- **Split the gang:** four passengers, two cabs, one deadline.
- **Shell game:** two identical cabs, and the police do not know which one matters. Swap passengers mid-route.

## Rules for every mode

- **The story is for one player.** Two-player modes are separate and start from the main menu.
- **Everything is available from the start:** all layers, cabs and accessories, so a visiting friend is not held back by somebody else's save.
- **Controllers:** two gamepads, or one gamepad with one keyboard and mouse.
- **The screen splits side by side.** Tall, narrow views suit a tall city and show more of what is above and below.
- **Both players always have their own** mini-map, meters, radio station and GPS voice subtitles. Only one spoken GPS voice plays at a time.

## Keeping it running smoothly

Split screen draws the city twice, which is hard on an 8 GB graphics card.

- **Matches use part of the city,** about 2 km across and running through at least three layers, instead of all 5 km. This keeps players close enough to meet as well.
- Lower detail settings apply automatically in split screen.
- **Target:** 60 frames a second at 1080p, and never below 30.
- **Not on the Steam Deck.** The game checks what it is running on and hides the two-player modes there, including when it is connected to a TV.
- Split screen is part of the [engine test](../production/art-production-and-steam.md#the-engine), so we find out early.

## A monitor for each player

A follow-up in milestone 4, not part of the first two-player version.

- On a computer with two monitors, each player can have a whole one. It is an option, and normal split screen stays.
- Players no longer see each other's view, so hiding in Cops and Cabbies really works.
- Both views are drawn at the same resolution, 1080p to start with, so a better monitor is not an advantage.
- It draws about twice as many pixels as split screen at 1080p, so it needs lower settings. Unreal has no simple switch for it that we know of, and Ubuntu may be awkward about placing windows, so begin with a small trial.

## Going online later

Online play comes after the single-player game and local two-player. It is not built yet, but **the game is prepared for it from the start**. Adding it to a finished game that was not designed for it usually means rewriting the flying, police and passengers.

What preparing for it means:

- Every action goes through one place that decides what happened, instead of each player's screen deciding for itself.
- Nothing assumes there is only one player.
- Pausing the world, as job offers do, is a single-player feature only.

## Order of work

1. Split screen with two cabs flying around, and nothing else.
2. Cops and Cabbies.
3. Rival Cabs.
4. Partners.
5. A monitor for each player.
6. Online, if all of that is fun.
