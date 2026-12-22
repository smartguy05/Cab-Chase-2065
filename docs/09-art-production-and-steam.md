# 09 Art, production and Steam

## Visual style

**Realistic, with a cel-shaded feel.** The world is built with believable proportions, materials and light, then drawn with a graphic edge.

| Realistic | Cel-shaded |
|---|---|
| Real-world scale and proportions | Shadows fall in two or three clear steps, not a smooth fade |
| Believable materials: wet metal, glass, rust, concrete | Dark ink outlines on cabs, people and important edges |
| Smog, haze, rain, reflections, depth | Highlights are clean shapes |
| Detailed damage and wear | Strong, limited colours for each layer |

**Guidelines:**

- Outlines get thinner with distance and disappear on far buildings, or the city becomes a mess of lines.
- The cab, police and hiding places always get the strongest outlines, so they read at speed.
- Each layer keeps the colours in the [city doc](03-city.md).
- Avoid thick comic-book cartoon looks and anything too close to photographs. This sits between them.

**First art test:** one Hackney, one tower and one street corner, lit three ways: Halo, Middles and Shade. Agree on that before making anything else.

The drawings on the review site are only placeholders and do not follow this style.

## Who makes what, and where

**All graphics and AI audio are made on your computer, not in the cloud.**

| Work | Where | Tools |
|---|---|---|
| Planning, scripts, lists, data tables | Cloud or computer | This repository |
| Game code, once planning is complete | Cloud or computer | Depends on the engine |
| 3D models: cabs, characters, buildings, props | **Your computer** | Blender |
| Textures, concept art, icons, store art | **Your computer** | To list |
| Voices | **Your computer** | Your installed AI tools, to list |
| Music and sound effects | **Your computer** | To list |
| Putting it together and playtesting | **Your computer** | Engine, Manba One controller |

Claude can still help with the work on your computer, by running there or by connecting to it, but the files are generated on that machine.

**Tools to list (decision D14):**

| Needed for | Tool and version | Licence allows selling the result? |
|---|---|---|
| Modelling | Blender, version to confirm | Yes. Blender's licence does not cover what you make with it |
| Voice | | |
| Music | | |
| Sound effects | | |
| Images and textures | | |

Also needed: graphics card and its memory, processor, system memory and free disk space. These decide which engine and AI tools are practical.

## Asset rules

- **Names:** `type_name_part_version`, for example `cab_hackney_door-left_v02`.
- **Scale:** 1 unit is 1 metre, everywhere.
- **Keep the originals.** Blender files and full-quality audio are saved as well as the exported versions.
- **Large files** do not belong in ordinary Git. Decide on Git LFS or a separate backup before the first model is made.
- **Every asset has a row** in an asset list: name, status, source tool, licence, where it is used.

## What needs making

| Asset | Count | Notes |
|---|---|---|
| Player cabs | 6 | Each with damage for six areas, paintable, with roof signs |
| Police units | 5 | Wrench, Snake, Drip, Stopper, Plunger |
| Named officers' vehicles | 2 | Varga, Tolliver |
| Traffic vehicles | 12 | Shared parts, many colours |
| Characters | 21 | 4 crew, 13 for the 12 fares (the Twins are two), 4 opposition. Tick and the Foreman are screens or objects |
| Landmarks | 13 or more | At least one for each district |
| Building kits | 5 | One for each layer, made of reusable pieces |
| Hidden things | 5 | Dogs, tokens, cats, signs, boosters |
| Accessories | 14 | Small visible parts on the cab where possible |

Reusable building kits are what make a city this size possible for one person.

## Steam

The game is planned as Steam-ready from the start, even though releasing it is optional.

| Feature | Plan |
|---|---|
| **Achievements** | The 30 in the [progress doc](07-exploration-and-progress.md#achievements), each with an ID and two icons |
| **Cloud saves** | Yes. Three save slots |
| **Controller** | Full support, correct button prompts, no launcher that needs a mouse |
| **Overlay** | The game pauses when it opens |
| **Without Steam** | Everything still works, and achievements are kept in the game |
| **Steam Deck** | Readable text and the default controls. A goal, not a promise |
| **Settings** | Graphics presets, frame rate limit, ultrawide, colour-blind options, reduced camera shake |

**Before release:**

1. Steamworks account and the $100 fee for the game. Valve returns it once the game has earned $1,000.
2. Store page with screenshots, trailer and description.
3. A public "coming soon" page for at least two weeks.
4. **AI disclosure.** Steam asks about AI-made content that players see or hear, and shows the answer on the store page. The voices, and any AI music or images, must be declared, along with a promise that nothing in them infringes. Making everything in advance avoids the extra rules for AI that runs during play.
5. Content survey for age ratings.
6. Check that the name "Cab Chase 2165" is free to use.

Steam's rules change, so check its current documentation before paying or submitting. Nothing here needs doing until the game is fun.
