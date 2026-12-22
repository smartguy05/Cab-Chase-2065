# 01 Game overview

## Pitch

The city of Plumb is a thousand floors tall. The top gets sunlight, and the bottom gets whatever falls. You are Dell Marrow, a disgraced pilot driving for Last Call Cabs, a company whose customers are all wanted for something. Each job is a getaway: collect the fare, look like an ordinary cab for as long as you can, and disappear into the city when that stops working.

**Year:** 2165. **Built for:** Ubuntu, Steam Deck and Windows, with a gamepad. A Steam release is possible later. **Made by:** one person, as a hobby.

## What makes it different

1. **You can win by driving well or by driving badly.** Blending into traffic is as valid as flying flat out. Most good runs use both.
2. **The city is a vertical risk dial.** Going up means better pay, more police and fewer hiding places. Going down means fewer police and more ways to wreck.
3. **The passenger changes the ride.** Every fare has a quirk that alters how you must fly. A jewel thief's loot sets off scanners. A chemist's cargo must not be shaken.

Use these to settle arguments. A feature that supports none of them should probably be cut.

The city is **one seamless open world**. Between jobs you can switch off your roof light and fly anywhere you have unlocked, to explore, learn shortcuts and find hidden things. The cab also **shows its damage** as it builds up, so a bad night is visible from the outside.

## Core loop

```mermaid
flowchart LR
    A[Pick a job] --> B[Choose cab and accessories]
    B --> C[Reach the pickup]
    C --> D[Drive quietly]
    D -->|Heat or ID gets too high| E[Chase]
    E --> F[Escape or hide]
    F --> D
    D --> G[Drop off and get paid]
    E --> G
    G --> H[Repair, upgrade, repaint]
    H --> A
```

A typical job lasts 5 to 8 minutes. A garage visit takes 1 or 2.

## A sample ride

> You collect Madame Oriel from a party in the upper city. She is wearing somebody else's necklace. You slide into the traffic stream at lane speed and pass one scanner gate behind a freight hauler that blocks the beam. A second gate has no cover, so you dive between two towers. A patrol sees you leave the lane.
>
> Now it is a chase. You drop two hundred floors down a freight shaft, clip a billboard, and turn into an alley full of laundry. You cut the engine and settle on a ledge between two parked delivery vans. The searchlights slide past. Oriel says the turn was a little sharp and takes it off the tip.

## Tone

Funny, grubby and fast. The criminals are colourful and the police are competent. The story underneath is sincere: a cover-up, and a city about to drop its poorest people. Aim for roughly a Teen rating: slapstick crashes and no gore.

## Inspiration and originality

*The Fifth Element* sets the feeling: layered traffic, huge vertical streets, a worn-out cab. The game needs its own look and names. Avoid the film's characters, its cab design and its version of New York.

## Scope of the first full version

| In | Out for now |
|---|---|
| Single-player story campaign, 18 missions | Online multiplayer (reach goal) |
| Split-screen modes for two players, each in their own vehicle | |
| Repeatable side jobs and ordinary passengers | Leaving the cab on foot (reach goal) |
| One seamless city: 5 layers, 13 districts | Player-fired weapons |
| 7 cabs, 5 upgrade tracks, 18 accessories | Real-money purchases |
| 12 fares with quirks, plus 2 special story passengers | A randomly generated city |
| Free flight, 100 hidden things, 30 achievements | Consoles and phones |
| GPS navigation, 10 radio stations, full voice acting | |
| Steam features: achievements, cloud saves, controller support | |

The whole game is detailed on paper before any code. When building starts, the first thing built is one mission in one small area, to prove the flying and chasing are fun. See the [plan](06-plan-and-decisions.md).
