# Making vehicles

Use the [modelling and review notes](modelling-review.md) for current direction on geometry, finishes, vehicle families and damage.

How to make a new vehicle: a cab to drive, or traffic to fill the lanes. It is written so that a person or an AI such as Codex can follow it from start to finish.

First draft, not tested. The [Hackney example](../../tools/vehicles/example) follows every rule here.

## What works today

| Part | State |
|---|---|
| Designing, building and checking a vehicle | Works now, with Blender and Python |
| Adding a cab's numbers through a [pack](technical-plan.md#packs-mods-and-extra-content) | From build step 2.1 |
| Adding a new 3D model through a pack | After milestone 1, once it has been tried in the chosen engine |

Vehicles made now are not wasted: we can bring good ones into the game ourselves. The pack layout may still change a little, and new police units need a change to the game, so this guide covers only cabs, traffic and giants.

## Quick start

1. Copy `tools/vehicles/example/` to a new folder outside this repository, and rename it.
2. Delete `vehicles/hackney` once you have read its `build.py`. Give the pack its own ID in `pack.json`.
3. Write the vehicle down in one paragraph before modelling: who drives it, what for, and what you notice first.
4. Make a folder in `vehicles/` with a `build.py` that builds the model in Blender.
5. Run it from this repository, and look at the pictures it makes:
   ```
   blender -b --factory-startup -P tools/vehicles/run_build.py -- PATH_TO_PACK/vehicles/my_car/build.py PATH_TO_PACK/vehicles/my_car
   ```
6. Fill in `vehicle.json`, and for a cab its row in `cabs.csv`.
7. Check it, from this repository. Repeat until it says "All checks passed."
   ```
   python3 tools/vehicles/check_vehicle.py PATH_TO_PACK
   ```

The checker finds measurable mistakes. It cannot tell whether a vehicle looks good, so always look at the pictures too.

## What is in a pack

```
my_pack/
  pack.json                 who made it, and its ID
  cabs.csv                  one row for each cab. Not needed for traffic
  vehicles/
    noodle_van/
      build.py              makes everything below it
      vehicle.json          what it is
      noodle_van.glb        the model
      noodle_van_simple.glb the far-away model. Traffic only
      noodle_van.blend      the original. Keep it
      view_front.png        pictures for checking
```

Giants follow the same layout as traffic.

**`vehicle.json`:**

```json
{
  "id": "noodle_van",
  "name": "Noodle van",
  "kind": "traffic",
  "size_m": [2.2, 2.4, 5.0],
  "model": "noodle_van.glb",
  "simple_model": "noodle_van_simple.glb",
  "layers": ["middles", "shade"],
  "made_with": "Blender script written by Codex",
  "licence": "Original work",
  "sources": []
}
```

- `id` is the folder's name, in small letters, digits and `_`.
- `kind` is `cab`, `traffic` or `giant`.
- `size_m` is width, height, length.
- `layers` is where traffic flies: `halo`, `glassline`, `middles`, `shade`, `sump`.
- `sources` lists anything you did not make yourself, with its licence. Empty is best.

## Making it belong in this city

**Realistic, with a cel-shaded feel.** See the [art style](art-production-and-steam.md#visual-style).

- **No wheels.** Everything is held up by glowing thrusters underneath. This is the mistake AI tools make most often.
- **One strong shape.** You must know it from its outline alone, from 100 m away, in fog. Start with two or three big forms, and add detail last.
- **The back matters most.** The player sees their own cab, and most traffic, from behind.
- **One idea each.** A noodle van with a steaming chimney is better than a van with six clever things on it.
- **It has a job and a past.** Dents, repairs, odd panels, stickers without words. Wear goes where hands, rain and walls would touch it.
- **Leave room for ink.** Outlines are drawn along edges, so clear panels and rounded corners look better than hundreds of tiny parts.

| Layer | What vehicles are like there |
|---|---|
| **Halo** | Silent, seamless, pale. No visible bolts, and nothing for sale |
| **Glassline** | Polished and corporate, all alike, tinted glass |
| **Middles** | Working vehicles: vans, scooters, cabs, small buses. Colourful and repaired |
| **Shade** | Mismatched, loud neon, armour made of scrap, missing lights |
| **Sump** | Rusty and sealed against the smog, with big lamps and filters |

**Keep it original.** Styles and periods are free to use, such as a 1940s sedan. Do not copy a vehicle from a film, game, toy or real maker, or use their names, badges or markings. Never give an AI somebody else's picture and ask for the same thing.

## Giants

Slow freighters, two to four times the size of the largest ordinary traffic. How they fly is in the [traffic doc](../gameplay/traffic-police-and-gps.md#giants).

- **Make it feel huge with small things.** Size only shows next to something you know: doors, railings, ladders, windows with lights on, a tiny crew cabin. Without those it looks like a toy close up.
- **One simple outline, repeated cargo.** A long spine with rows of containers, tanks or crates. Build one crate and repeat it in a few colours.
- **Think of a ship, not a lorry:** a bridge high at one end, cranes, decks and a deep hull.
- **Many small thrusters** in long rows underneath, not four big ones.
- **Rows of red lights** along the edges and corners, using `glow_tail`, so it can be seen in fog.
- **Look at it from below.** The player often flies underneath, and may hide there, so give the belly pipes, hatches and lamps. Add a picture called `view_below.png`.
- **Drone docks:** leave open bays or landing pads for delivery drones. Do not put flying drones in the model, because the game adds them. A drone is a separate vehicle of kind `traffic`, about 0.8 to 1.2 m wide.
- **Leave a gap at least 6 m wide and 5 m high** through the cargo if you want players to fly through it.

| Idea | Layer | What you notice first |
|---|---|---|
| Container carrier | Middles, Shade | A wall of mismatched crates with a tiny lit bridge |
| Tanker | Shade | Three huge round tanks, dripping |
| Flying depot | Glassline, Middles | A hive with drones coming and going from every side |
| Vehicle transporter | Middles | Two open decks of brand new cars, locked in rows |

## Size

1 unit is 1 metre. These are the limits that the checker uses.

| | Width | Height | Length |
|---|---|---|---|
| **Cab** | 1.4–2.8 m | 1.4–2.5 m | 4–8 m |
| **Traffic** | 0.8–3.5 m | 0.8–4 m | 1.8–14 m |
| **Giant** | 7–14 m | 6–16 m | 28–56 m |

- **Height decides which gaps a cab can use.** It rolls onto its side to pass through a slot, so a cab under 2.2 m high fits a normal slot, and under 1.8 m wide and high fits the Wasp's.
- **Alleys are 8 to 12 m wide,** and lanes are about 12 m wide and 8 m high.
- The model may differ from `size_m` by 5%, which leaves room for mirrors.

## Rules for the model

| Rule | Why |
|---|---|
| The front points along **+X** and up is **+Z**, in Blender | Otherwise it flies backwards or on its side |
| The origin is in the middle, level with the underside | It turns around its centre |
| Apply all scale and rotation before exporting | Or the size comes out wrong |
| Export as `.glb`, with nothing else in it: no camera, lamps or ground | They would end up in the game |
| Faces point outwards, with no holes | Holes show sky through the car |
| Every part touches the body | Floating mirrors and handles are easy to miss |

**Most triangles:**

| Model | Limit | Aim for |
|---|---|---|
| Cab | 120,000 | 60,000–100,000 |
| Traffic, close up | 20,000 | 8,000–15,000 |
| Traffic, far away | 1,500 | 500–1,000 |
| Giant, close up | 60,000 | 30,000–50,000 |
| Giant, far away | 4,000 | 1,500–3,000 |

Up to 80 close vehicles and 500 far ones are drawn at once on a PC, which is why traffic has to be so much lighter. The far-away model needs only the outline, the main colour and the lights.

**Material names.** The game finds parts by these names, so spell them exactly.

| Name | Used for | Needed on |
|---|---|---|
| `paint_main` | The colour players and traffic can change | All |
| `paint_second` | The second paint colour | If it has one |
| `glass` | Windows | Cabs |
| `glow_head` | Headlights | All |
| `glow_tail` | Tail lights, red | All |
| `glow_thruster` | Thrusters underneath | All |
| `glow_sign` | The roof sign. **Leave it blank:** the game writes on it | Cabs |
| Anything else | `metal`, `chrome`, `rubber` and so on | Your choice |

The garage paints every part of a cab whose material starts with `paint_`. It keeps the light and dark of the colours that the model has there. `import_vehicles.py` does this with the material `M_CabPaint`, and `import_vehicles.sh paint` does only that.

- Use as few materials as you can: up to 12 for a cab, and up to 6 for traffic.
- Do not put words in the model or its textures. Text is added by the game so it can be translated.
- No textures are needed for a first version. Plain colours are fine.

**Damage.** Every cab must one day show damage at the front, rear, left, right, roof and underside. How that is done will be settled in the art test. Until then, make doors, bumpers, the roof sign and lamps as separate objects in the `.blend`, even if the exported model joins them.

## Numbers for a cab

Traffic has no numbers: the [traffic rules](../gameplay/traffic-police-and-gps.md#traffic) decide how it flies. A cab needs one row in `cabs.csv`, with the same columns as [ours](../../content/cabs.csv).

- **ID:** the pack's ID, a colon, then the vehicle's, such as `my_pack:rocket`.
- **Five stats from 1 to 10** that add up to **26 or less**, like ours. To be great at something, be bad at something else.
- **What stats do** is in [flight feel](../gameplay/flight-feel.md). Speed 5 is 260 km/h, and each point is 20 km/h.
- **Slots:** 2 to start and 3 at most. The Brick's 3 and 4 make up for its low stats.
- **Price:** between 4,000 and 15,000 marks. Compare it with the [cabs we have](../gameplay/cabs-and-garage.md#cabs).
- **Trait:** leave it empty, or use one of ours. A pack cannot add a new kind of trait, because packs contain no code.

## Tips for building with a script

Learned while making the Hackney:

- **Build big to small:** lower body, upper body, cabin, wings, windows, lights, then trim. Look at a picture after each.
- **Smooth bodies come from cross-sections.** Describe the width and height at a few points along the car, and join them with a smooth curve. See `loft` in the example.
- **Cut windows and doors out of the body's own surface,** raised by about a centimetre. Flat panels never fit a curved body. See `patch`.
- **Calculate where the surface is** before placing handles, mirrors and trim. Guessed positions float or sink. See `on_tub` and `on_wing`.
- **Look from the front, the back and the side, every time.** Most mistakes show from only one of them.
- **Thrusters need a glowing band round the edge.** Glow only on the bottom is hidden from the player's view.
- **Real cars have few straight lines.** Give every hard edge a small bevel so it catches the light.
- **Build one side and mirror it,** then add dents and repairs to one side only.
- **Fix random numbers with a seed,** so the same script always makes the same car.

## Asking Codex to do it

Start Codex in this repository so it can read this guide, and let it write to your packs folder too:

```
codex --sandbox workspace-write --add-dir ~/my-packs
```

**On Ubuntu, if Blender came from the Snap store,** the plain `blender` command refuses to start inside Codex's sandbox. The prompt below tells Codex to use `/snap/blender/current/blender` instead, which was tested and works. If yours came from somewhere else, change that line.

Ask for **one vehicle at a time**: the results are better, and mistakes are not repeated five times. Fill in the capitals.

```
Read docs/production/making-vehicles.md and tools/vehicles/example/vehicles/hackney/build.py.
Make one new vehicle in the pack at PACK_FOLDER. Create the pack from the
example if it is not there. Change nothing in this repository.

Kind: TRAFFIC, GIANT OR CAB
Idea: WHO DRIVES IT, WHAT FOR, AND THE ONE THING YOU NOTICE FIRST
Layer: WHERE IT FLIES
Size: WIDTH x HEIGHT x LENGTH in metres

It has no wheels. The design is original, with no real brands and no words.
Write build.py so that it makes the .blend, the .glb, the far-away model if it
is traffic or a giant, and pictures from the front, back and side.
Run it with:
/snap/blender/current/blender -b --factory-startup -P tools/vehicles/run_build.py -- BUILD_SCRIPT OUTPUT_FOLDER
After each run, open all three pictures and list what looks wrong: floating
parts, holes, a weak outline, or anything unlike the idea. Fix it and run again,
at least three times.
Finish only when check_vehicle.py says "All checks passed." Then tell me what
you made, its size and triangles, and what you are still unhappy with.
```

**Ideas to start with.** The game needs [12 traffic vehicles](art-production-and-steam.md#what-needs-making), with [a first list of kinds](milestone-1-assets.md#traffic-the-twelve-kinds). These are only suggestions:

| Idea | Layer | What you notice first |
|---|---|---|
| Noodle van | Middles | A steaming chimney and a fold-down counter |
| Delivery scooter | Middles, Shade | A box twice as big as its rider |
| [Lost Call](../gameplay/gameplay-systems.md#the-rival-cab-company) cab | Middles | Almost your cab, in slightly the wrong yellow |
| Office shuttle | Glassline | A smooth glass loaf, one of hundreds |
| Private pod | Halo | A pale pebble with no visible door |
| Scrap hauler | Shade, Sump | A cage of junk held together with chains |

For a first cab, try something small and quick with poor toughness. It is easier to build than a large one.

## Before you call it finished

- [ ] The checker says "All checks passed."
- [ ] You know what it is from its outline alone, from behind
- [ ] No wheels, words, real brands or copied designs
- [ ] Nothing floats, sinks in or shows a hole from the front, back or side
- [ ] Thrusters, headlights and tail lights can all be seen
- [ ] It looks as if it belongs in its layer, and has a past
- [ ] `made_with`, `licence` and `sources` are true
- [ ] `build.py` and the `.blend` are saved. The models stay out of ordinary Git until Git LFS is set up in step 2.1
