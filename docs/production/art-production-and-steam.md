# Art, production and Steam

## Visual style

For 3D assets, follow the [modelling and review notes](modelling-review.md) from the fleet and Last Call reviews.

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
- Each layer keeps the colours in the [city doc](../world/city.md).
- Avoid thick comic-book cartoon looks and anything too close to photographs. This sits between them.
- **One exception:** the [story pictures](../story/story-pictures.md), and the character sheets they are drawn from, keep their heavier comic-book ink. The game itself does not.

**First art test:** one Hackney, one tower and one street corner, lit three ways: Halo, Middles and Shade. Agree on that before making anything else.

The drawings on the review site are only placeholders and do not follow this style.

## Who makes what, and where

**All graphics and AI audio are made on your computer, not in the cloud.** There are two exceptions, both made ahead of time: songs may come from an online service, and [story pictures and billboards](../story/story-pictures.md) from Codex image generation.

| Work | Where | Tools |
|---|---|---|
| Planning, scripts, lists, data tables | Cloud or computer | This repository |
| Game code, once planning is complete | Cloud or computer | Depends on the engine |
| 3D models: cabs, characters, buildings, props | **Your computer** | Blender |
| Textures, concept art, icons, store art | **Your computer** | Blender and GIMP |
| Voices | **Your computer** | Kokoro first, then Piper, eSpeak NG and VOICEVOX |
| Story pictures, billboards | Codex on your computer, ahead of time | See [story pictures](../story/story-pictures.md) |
| Songs | Online service or your computer, ahead of time | See [making the music](../audio/radio-voice-and-sound.md#making-the-music) |
| Sound effects | **Your computer** | Free-licence libraries, recordings, FFmpeg |
| Putting it together and playtesting | **Your computer** | Engine, Manba One controller |

Claude can still help with the work on your computer, by running there or by connecting to it, but the files are generated on that machine.

## Your computer

| Part | What you have | What it means |
|---|---|---|
| Graphics card | AMD Radeon RX 6600 XT, 8 GB | Fine for the game and for Blender. 8 GB is the tightest limit for the engine and local AI |
| Processor | Ryzen 9 3900X, 12 cores | Strong. Good for building, and for running voices without the graphics card |
| Memory | 64 GB, about 30 GB usually free | Comfortable. Close other apps when the engine is open |
| Main drive | About 248 GB free | Enough, but the engine and its working files are big. Keep only the live project here |
| Hard drive | 2.6 TB free | Blender originals, raw audio and backups |
| System | Ubuntu 26.04 and Windows, dual boot | Everything is made in Ubuntu. Windows is only for making and testing the Windows version. See [the engine](#the-engine) |

**Installed tools:**

| Needed for | Tool | Can you sell what it makes? |
|---|---|---|
| 3D models | Blender 5.3.1, linked to Claude through Blender MCP | Yes |
| Voice | Kokoro, Piper, VOICEVOX, eSpeak NG | See the [voice section](../audio/radio-voice-and-sound.md#voices) |
| Music | None yet. See [making the music](../audio/radio-voice-and-sound.md#making-the-music) | Depends on the choice |
| Sound effects | FFmpeg for editing only | Needs a source: free-licence libraries, or recording your own |
| Textures and images | GIMP 3.2. No image generator | Yes. Blender's own procedural materials plus public-domain texture libraries should cover most of it |

Not having an image generator is no loss. This art style needs clean, consistent materials more than generated pictures, and it leaves less to declare on Steam.

## The engine

**Choice: Unreal Engine 5.9.0.** You chose it before the test below was finished. Split screen, an hour in the editor, the Steam Deck and Windows are still to be checked.

**Can your computer run it?** On paper, yes. Epic asks for 8 GB of graphics memory on Linux and lists the RX 6000 series for its Lumen lighting. Your card is on the weaker side of what Epic recommends, so expect medium settings, and it sets a sensible target for players too.

**Making the Windows version is solved.** Epic does not support making one from the Linux editor, but you can restart into Windows and build it there.

**Where you work: Ubuntu.** That is where Blender, the voice tools and Claude's connections already are. Epic recommends Ubuntu 22.04, so 26.04 may have rough edges, and the test below is there to find them. Restart into Windows only to make and check the Windows version. That needs Unreal installed on the Windows side too, so allow disk space there as well.

### Where the game runs

| | Ubuntu computer | Steam Deck | Windows computer |
|---|---|---|---|
| **Version** | Linux | Linux, or the Windows version through Steam's compatibility layer, whichever runs better | Windows |
| **Target** | 1080p, 60 frames a second, medium | 1280 × 800, low. Goal of 60 frames a second, 30 is acceptable | 1080p, 60 frames a second, on a card like yours |
| **Split screen** | Yes. Goal of 60 frames a second, 30 is acceptable | No. The option is hidden | Yes, as on Ubuntu |
| **Tested** | Every day | At each milestone | At each milestone |

- **The Steam Deck sets the limit.** It is much weaker than your computer, so a 5 km city has to be planned around it from the start: traffic numbers, view distance and lighting all need a low setting that still looks good.
- Text must be readable on a 7 inch screen, and everything must work without a keyboard.
- Saves move between all three through Steam.
- File names are treated as case-sensitive everywhere, because Linux cares and Windows does not.

| | Unreal Engine 5 | Godot 4 (installed) | Unity 6 (installed) |
|---|---|---|---|
| **Huge open city** | Built-in tools | You build most of it yourself | Possible, more work than Unreal |
| **Realistic light, cel-shaded finish** | Strongest | Good, simpler | Good |
| **Works on Ubuntu 26.04** | Epic recommends 22.04, so it needs testing | Yes, you have it running | Newer versions list it |
| **Windows version from Linux** | Not officially | Yes | Not with its faster build type |
| **Cost** | Free until $1 million in sales | Free, always | Free under $200,000 a year |

**The test (step 2.0 in the [build guide](../overview/build-guide.md)):** install it, open one of Epic's free sample scenes, and check that:

1. the editor stays open for an hour without crashing
2. a busy scene holds 60 frames a second at 1080p on medium settings. Unreal's own medium counts, which draws at about 1363 × 767 and sharpens it up to 1080p. Full 1080p is recorded as well, for comparison only
3. it loads smoothly while the camera drops straight down past tall buildings
4. the same scene in split screen on your computer stays above 30 frames a second. The goal is 60
5. a Linux version builds and runs in Ubuntu, and a Windows version builds and runs in Windows
6. a sample scene runs at 30 frames a second on your Steam Deck, for one player. The goal is 60, so also try the lightest settings and note how close it gets
7. at least 100 GB stays free on the drive it is installed on

**If it fails, use Godot 4.** It is already installed, makes Windows versions from Linux and has no royalties. The cost is building our own city loading, and simpler lighting.

### Unreal's licence, in plain terms

This is a summary, not legal advice. It comes from Epic's announcements and change log. The licence itself could not be opened from here, and it was updated on 10 December 2026, so read the current version before releasing.

- **Just for you:** free.
- **Sold on Steam:** free until that game has earned **$1 million in total**. After that Epic takes 5% of what comes in above it. At $5 a copy, that is 200,000 copies.
- **Seat fees** are for larger companies, not for you.
- **What counts** is what players pay, before Steam takes its share.
- **On release:** Epic has a Release Form. Fill it in when you publish.
- **Credits:** include Epic's required notice.
- **Using Claude with it:** Epic removed its restriction on giving engine code to AI tools on 30 October 2026. Items on Epic's store marked "NoAI" are still off limits.

### If you sell it for a few dollars

| Consider | What it means |
|---|---|
| **Upfront cost** | $100 to Steam, returned after $1,000 in sales |
| **Steam's share** | Usually 30% |
| **Tax** | Income from sales is taxable. Steam collects tax and bank details before you can sell |
| **Licences** | Every voice, song, texture and font must allow commercial use. One bad file can block a release, so check as you go |
| **AI disclosure** | Voices and music must be declared, and it appears on the store page. Some players avoid AI-made games |
| **Copyright** | Purely AI-made songs or voices may not be protected, so others might be able to reuse them |
| **Name** | Check that "Cab Chase 2165" is free to use |
| **Support** | People who paid expect fixes, at least for a while |

## Asset rules

- **Names:** `type_name_part_version`, for example `cab_hackney_door-left_v02`.
- **Scale:** 1 unit is 1 metre, everywhere.
- **Keep the originals.** Blender files and full-quality audio are saved as well as the exported versions.
- **Large files** do not belong in ordinary Git. Decide on Git LFS or a separate backup before the first model is made.
- **Every asset has a row** in the [asset list](milestone-1-assets.md), `content/assets.csv`: name, status, source tool, licence, where it is used.

## What needs making

This is the whole game. For Act 1, see the [milestone 1 asset list](milestone-1-assets.md).

| Asset | Count | Notes |
|---|---|---|
| Player cabs | 7 | Each with damage for six areas, paintable, with roof signs. First drafts of all seven, with damage, gadgets and insides, are in `tools/vehicles/cabs/` |
| Police units | 5 | Wrench, Snake, Drip, Stopper, Plunger |
| Named officers' vehicles | 2 | Varga, Tolliver |
| Traffic vehicles | 12 | Shared parts, many colours. First drafts are in `tools/vehicles/`: three fancy cars in `highline`, five civic vehicles in `civic`, and a delivery drone in `freight` |
| Giants | 5 | First drafts of all five in `tools/vehicles/freight/` |
| Characters | 21 | 4 crew, 13 for the 12 fares (the Twins are two), 4 opposition. Tick and the Foreman are screens or objects |
| The help | 6 | Ordinary passenger bodies with their own heads and uniforms. Only Posy is needed for Act 1 |
| Ordinary passengers | 8 | Shared bodies with swapped heads and clothes |
| Landmarks | 13 or more | At least one for each district |
| Building kits | 5 | One for each layer, made of reusable pieces |
| Hidden things | 5 | Dogs, cats, signs, boosters, and one evidence case for the Line 9 Records |
| Accessories | 18 | Small visible parts on the cab where possible |

Reusable building kits are what make a city this size possible for one person. Before placing any of them, read how much space to keep clear [round a junction](../world/city-map.md#road-heights-at-junctions): roads pass over and under each other there.

## Steam

The game is planned as Steam-ready from the start, even though releasing it is optional.

| Feature | Plan |
|---|---|
| **Achievements** | The 30 in the [progress doc](../gameplay/exploration-and-progress.md#achievements), each with an ID and two icons |
| **Cloud saves** | Yes. Three save slots |
| **Controller** | Full support, correct button prompts, no launcher that needs a mouse |
| **Two players** | Listed as split-screen. Steam's Remote Play Together can let a friend join a split-screen game from elsewhere, which is a cheap first taste of online |
| **Overlay** | The game pauses when it opens |
| **Without Steam** | Everything still works, and achievements are kept in the game |
| **Steam Deck** | A main target. See [where the game runs](#where-the-game-runs) |
| **Settings** | Graphics presets, frame rate limit, ultrawide, colour-blind options, reduced camera shake |

**Before release:**

1. Steamworks account and the $100 fee for the game. Valve returns it once the game has earned $1,000.
2. Store page with screenshots, trailer and description.
3. A public "coming soon" page for at least two weeks.
4. **AI disclosure.** Steam asks about AI-made content that players see or hear, and shows the answer on the store page. The voices, and any AI music or images, must be declared, along with a promise that nothing in them infringes. Making everything in advance avoids the extra rules for AI that runs during play.
5. Content survey for age ratings.
6. Check that the name "Cab Chase 2165" is free to use.

Steam's rules change, so check its current documentation before paying or submitting. Nothing here needs doing until the game is fun.
