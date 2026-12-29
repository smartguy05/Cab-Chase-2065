# Engine test scene

A stand-in city for [build step 2.0](../README.md). It gives the kit something to measure: a busy flight, a long fall and split screen. It is a throwaway, not the start of the game.

It needs Unreal 5.9.0. The scripts look for it in `UnrealEngine-5.9` in your home folder. To use another folder, set `UNREAL` first.

## What has been tried

| | Status |
|---|---|
| Building the editor version, generating and testing on Linux | Works |
| All three modes on Linux, unpackaged, for 15 to 35 seconds in a 1280 x 720 window | Works |
| The look (fog, adverts, neon, lights) on Linux, unpackaged, in all three modes on low and medium, and busy on high | Works |
| Packaging for Linux with `package.sh`, with the look | Works |
| All three modes on Linux from the package, with the look, on medium, for 35 to 65 seconds in a 1920 x 1080 window | Works. These were trial runs and do not count |
| The newest look (brighter lane markers, a nearer giant in split screen, fewer repeated adverts), from the package with [`run_capped.sh`](#short-runs-with-a-frame-limit): all three modes on medium at full length | Works. The frame rate was limited, so these say nothing about speed |
| The same, on low: 31 seconds of the drop, 20 of split and 30 of busy with Steam Deck traffic at 1280 x 800 | Works, on the computer |
| The same, with `-Effects=off`: 30 seconds of busy on medium | Works |
| The newest look: busy on low with desktop traffic | Works, for 20 seconds |
| The newest look: anything on high, and `-Effects=off` in the drop or split | **Not tried** |
| Anything on Windows | **Not tried** |
| Anything on the Steam Deck | **Not tried** |
| A recording that is fair to judge | **Not done** |

## 1. Generate the assets

```
tools/engine_test/scene/generate.sh --pictures=FOLDER
```

`FOLDER` holds the billboard pictures, each as `NAME/ad.png`. The names are `ascendant`, `halo_heights`, `gleam`, `lather_light`, `soft_landing`, `upward_academy`, `uncle_bao`, `last_call_v2`, `constabulary`, `krill`, `limbs`, `second_sky`, `big_drop`, `madame_static` and `clockwork_pets`. The pictures are not in Git. Without `--pictures`, the billboards get plain coloured stand-ins and everything else works the same.

The vehicle models come from `tools/vehicles` in this repository: the Hackney in `example`, and the packs `highline`, `civic` and `freight`. Most of the packs' `.glb` files are not in Git either. **A vehicle without its model gets a simple shape of the same size**, and the log says which ones. To use another folder, add `--vehicles=FOLDER`. `--vehicles=` with nothing after it uses only simple shapes.

This builds the project, then makes 80 tower pieces, their simple versions, the cars, the adverts, the building detail and the materials in `Content/Generated`. It took about 4 minutes and used about 900 MB. Unreal also keeps its own prepared copies in its shared cache. The same settings always make the same set. The last lines show a content number that you can compare.

The script limits memory to 18 GB and processors to 8 threads, and refuses to start with less than 20 GB of memory available. With `CAB_AVOID_BUILDS=on` it also refuses while somebody else's build is running, and stops a test if one starts. The developer paused that on 29 December 2026. A virtual machine may stay on, and counts as a build only while it works hard. Do not go round that: on 2026-12-22 the computer crashed once and lost its graphics card once during this work. `settings.sh` has these numbers.

On Windows, from a command prompt, with `UNREAL` and `SCENE` as full paths:

```
"%UNREAL%\Engine\Build\BatchFiles\Build.bat" CabEngineTestEditor Win64 Development -project="%SCENE%\CabEngineTest.uproject"
"%UNREAL%\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "%SCENE%\CabEngineTest.uproject" -run=CabGenerate -unattended -nullrhi
```

Add `-Pictures=FOLDER` there for the real pictures, and `-Vehicles=FOLDER` with the full path of `tools/vehicles` for the models.

You can also copy `Content/Generated` from Linux.

## 2. Package

Judge only a packaged Development build. Shipping builds have no CSV profiler. On Linux, after generating:

```
tools/engine_test/scene/package.sh
```

This builds, cooks and packages the game into `Packaged/Linux`. It took about 3 and a half minutes and made 2.0 GB, of which 1.1 GB is game data. It uses the same limits as `generate.sh`, and also refuses to start with less than 120 GB of free disk space.

**Packaging again deletes the old package, and the recordings inside it.** Copy any recordings you want to keep first.

On Windows this has not been tried. Unreal's own command there is:

```
"%UNREAL%\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun -project="%SCENE%\CabEngineTest.uproject" -platform=Win64 -clientconfig=Development -build -cook -stage -pak -iostore -stagingdirectory="%SCENE%\Packaged"
```

For the Steam Deck, copy the packaged Linux folder to it.

## 3. Run

The packaged game is `Packaged/Linux/CabEngineTest.sh`. Its recordings go to `Packaged/Linux/CabEngineTest/Saved/CabTest`. Add these to it:

| Option | Meaning |
|---|---|
| `-CabTest=busy`, `drop` or `split` | Needed. Which test to run |
| `-Seconds=N` | How long to record. Normally 65, or 35 for the drop, which cannot be longer |
| `-Traffic=desktop` or `deck` | 80 near and 500 simple cars, or 40 and 200. Split screen shares them between the players. Normally `desktop` |
| `-Quality=low`, `medium` or `high` | Unreal's own quality groups. Normally `medium` |
| `-Effects=on` or `off` | `off` gives the plain scene without the look, to measure what the look costs. Normally `on` |
| `-ShotAt=N` | Takes one picture after N seconds. This causes a slow frame, so do not use it for a real recording |
| `-ShotEvery=N` | With `-ShotAt`: another picture every N seconds after the first |
| `-windowed -ResX=1920 -ResY=1080` | Unreal's own options for the window |
| `-stdout` | Shows the log in the terminal on Linux |

The three tests on the computer, and one on the Steam Deck:

```
./CabEngineTest.sh -CabTest=busy  -Quality=medium -windowed -ResX=1920 -ResY=1080 -stdout
./CabEngineTest.sh -CabTest=drop  -Quality=medium -windowed -ResX=1920 -ResY=1080 -stdout
./CabEngineTest.sh -CabTest=split -Quality=medium -windowed -ResX=1920 -ResY=1080 -stdout
./CabEngineTest.sh -CabTest=busy  -Quality=low -Traffic=deck -ResX=1280 -ResY=800 -stdout
```

**The size of the window.** On a 1080p screen, the desktop often makes the window 1920 x 1048 to leave room for its title bar. The game notices this before it records, and opens the window again without a title bar. If the size is still wrong, it prints `CabTest warning: the window is ...`. Do not use that recording: a smaller picture is easier to draw.

**Before each drop, make sure that it reads from the drive.** Linux keeps files it has read lately in memory, so a repeated drop reads less from the drive. Restart the computer first, or close the game and drop its files from memory, from the `Packaged/Linux` folder:

```
for f in CabEngineTest/Content/Paks/*; do dd if="$f" iflag=nocache count=0; done
```

On Windows, restart the computer.

On Windows, run `CabEngineTest.exe` with the same options. On the Steam Deck, also turn off the system's own frame limit.

### Short runs with a frame limit

`run_capped.sh` checks that the package works without working the graphics card hard. **Do not judge speed with it**, because it limits the frame rate.

```
tools/engine_test/scene/run_capped.sh NAME FPS SECONDS [the game's options]
tools/engine_test/scene/run_capped.sh look 62 20 -CabTest=busy -Quality=medium -ShotAt=5
```

- **It draws at 1920 x 1080 without showing a window.** For a smaller picture, add `-ResX=` and `-ResY=`. Do not add `-Seconds=` or `-ExecCmds=`, because yours would replace the script's own, and the frame limit with it.
- **Frame limits:** 62 for busy, 56 for the drop and 45 for split. On a Radeon RX 6600 XT they kept the middle reading at 59 to 66% use on medium. Single readings still reach 80 to 90%.
- **It notes how busy the card is every 3 seconds**, in `NAME.use`, and the game's log in `NAME.log`. Both go to `Saved/Capped`, or to the folder in `CAB_OUT`. With a limit of 45 the readings can all fall at the same point of a frame, and then show about 0% while the game runs normally. `GPUTime` in the recording is better.
- **It uses the same limits as the other scripts**, and with `CAB_AVOID_BUILDS=on` it refuses beside a build and stops if one starts (exit code 4 or 5).
- **It stops with exit code 9 if the kernel's log shows a problem with the card** since the computer started. It looks before and after the run. Run nothing more, and restart the computer.

To try it without packaging, run `UnrealEditor` with the full path of `CabEngineTest.uproject`, `-game` and the same options. That is good for checking that it works, but not for judging speed. The first run is slow, because Unreal prepares the shaders and textures.

## The look

Everything here comes from `Config/scene.json` and is turned off by `-Effects=off`.

- **Fog.** It follows the table of viewing distances in [the city doc](../../../docs/world/city.md): clear in the Halo, 2 km at the bottom of the Glassline, 600 m at the bottom of the Middles, about 180 m at the bottom of the Shade (the table says 200 m), and 64 to 87 m in the Sump (the table says 75 m). It hides the ground from every height. The fog moves its starting height with the camera, because Unreal's own fog puts a veil over everything when the camera is more than 655 m above it. On medium and high it is volumetric, so lamps light it. **Unreal's own medium has no volumetric fog. The scene turns it on**, because the game needs it. Low uses cheap fog that is just as thick, but lamps do not light it.
- **Moving smog** around and behind the cab, stronger with speed, and smaller trails behind a few cars near the camera.
- **Billboards** with the picture, the business name and a scrolling slogan. Those within 400 m of a camera move and the rest hold still. The brightest ones nearby get a real lamp. **Neighbours never show the same business**: boards that face the same way within 20 m, or within the height of the lower one, or of the higher one if both are giants. The giants of the Gorge choose their pictures together. In the busy flight, two large boards may still match for a moment if they are more than 250 m apart.
- **Neon and adverts** increase the lower you go. The exception is the Billboard Gorge in the Glassline. The busy flight passes through it from about 39 to 48 seconds, so record at least 60 seconds of busy.
- **Headlights**, a few **police searchlights**, pipes, balconies, vents, ledges, walkways and cables. Pipes, ledges and railings give a little light of their own (`trim_light`), and lamps light pools of wall here and there (`wall_lamps`), so that the buildings show at night. These lamps are only drawn on the walls. They do not light anything else.
- **The Hackney**, with TAXI on its roof sign.
- **Traffic from the vehicle packs**, at their real sizes and only in the layers their `vehicle.json` allows. `traffic_mix` says how much of the traffic each one is where it may fly. The rest are simple cars in 8 colours. One in ten in the Middles is another cab. The number of cars has not changed.
- **Giants**: four freighters fly east at 40 km/h, and one of them, the Apiary, sends out 12 delivery drones. `giant_ways` holds their routes, and traffic, markers and walkways keep out of them. The Steam Deck has three routes, and never more than 2 giants within 800 m. The busy flight passes under the Apiary at about 21 seconds. The drop passes the Quay at about 21 seconds, and the second player in split screen flies under the Porter at about 12 to 15 seconds. The drones are only 2 m long, so from the busy flight they are a few pixels each and look like other traffic.
- **Lane markers**: edge lights, arrows that pulse the way traffic flows, gates and junction signs. They fade in from 300 m, and only add light, so they never hide a car. Only one level in five has them in each direction (`marker_every_levels`).
- **Low has less sun and sky** (`low_sun` and `low_sky`), because it has no shadows and no Lumen. Without this, its towers turn bright brown.

The `CabTest settings: effects` line shows which fog was used and how many lamps and dressed blocks there were. On low, ignore the two `r.VolumetricFog` numbers in it, because that fog is off.

In the recording, `CabTraffic/GameThread/All` is the time for all vehicles, about 0.6 ms a frame in trial runs. `CabLook/GameThread/Blocks` and `CabLook/GameThread/Moving` are the time our own code spends on the look. In trial runs each took about 0.1 ms a frame, and `Blocks` about 0.2 ms in split screen. If they grow much, something is wrong in our code. `Plan`, `DressAdverts` and `DressDetail` are parts of `Blocks`. In split screen, a few single frames still take 1 to 3 ms there.

## What it prints

The game waits until every block, shader and texture is ready and has stayed ready for 5 seconds. Then it records with Unreal's CSV profiler and quits. Look for these lines:

- `CabTest settings:` what was really in use. Check these before you trust a number.
- `CabTest late blocks:` how often a block within 400 m of a camera was not yet drawn at full detail. A frame rate alone cannot show this.
- `CabTest late adverts:` and `CabTest late detail:` the same for the billboards, and for the signs and building detail. A few hundredths of a second is normal, because they are only added once their block is in sight. In trial runs the longest was 0.1 s when the computer was not disturbed. The number of times looks high, about 1,500 in a busy run, because each block counts from the frame when it is first wanted, and at most `dress_blocks_per_frame` are done in a frame. Billboards are wanted from 1,000 m and detail from 400 m, so this happens far away. A picture taken with `-ShotAt` stops the game for about 0.3 s, and that shows here too. Much longer times mean that the city was emptier than it should be, so the recording is too easy.
- `CabTest loading:` how many detailed tower pieces were read during the recording.
- `CabTest recording: PATH` the file to give to `run.py frames`.

| Exit code | Meaning |
|---|---|
| 0 | The recording is ready |
| 2 | A wrong or missing option |
| 3 | Bad settings, missing assets or no graphics card |
| 4 | It was not ready in 30 minutes |
| 5 | No recording, or the game had to stop and load during it |
| 6 | The game was closed early |

Any other code is a crash, or the game was stopped from outside: stopping `CabEngineTest.sh` itself with a signal gives 143.

## Reading the results

- **Unreal's quality levels also lower the resolution.** The picture is drawn at 50% of the width and height on low, 71% on medium and 87% on high, then scaled up. So 1920 x 1080 on medium is really drawn at about 1363 x 767. Decide before the real recording whether check 2 means this or full resolution, and write which one it was in the result's `--note`. To measure full resolution, add `-ExecCmds="r.ScreenPercentage 100"` and check the `CabTest settings:` line.
- **Low has no Lumen lighting. Low and medium have no Lumen reflections.** That is how Unreal 5.9 sets those levels. Fog is our own choice: see [The look](#the-look).
- **A few late blocks are normal in level flight.** A block is first asked for when it comes within 400 m, which is also when it should be visible, so any loading time counts. Look at how long they were late. A fall looks 4 seconds ahead, so there it should be 0.
- **Only the drop tests reading from the drive.** Each 350 m of height has its own 8 tower pieces, so a fall keeps reading new ones. Busy and split stay at nearly the same height and read very few.

- **Slow frames: close everything else, and use the package.** Trial runs from the package had 0 to 4 frames slower than 13 ms in 65 seconds when the computer was quiet. Two causes were found, and neither is the scene:
  - **Other programs.** Groups of frames of 20 to 50 ms came when the whole processor was more than 90% busy, because other programs (a compiler and a speech program) were running. Every step was slow at once. The graphics card's clock fell too, probably because the card was waiting. The scripts here give Unreal a low priority, so it loses to other programs.
  - **Running without packaging.** Then one frame of 26 to 42 ms comes every 15 seconds exactly, with no work of ours or of the drawing in it. Its cause inside Unreal is not known. The package does not have it.

  To check a slow frame, add `"-ExecCmds=r.GPUCsvStatsEnabled 1"`, which adds a column for each step, and note how busy the processor was.
- **The graphics card stopped once.** On the computer, the card disappeared from the system ("device lost from bus" in the kernel's log) while a drop on low was loading. The desktop stopped too, and only a restart can bring the card back. The cause is not known. The card was not hot or working hard. If it happens again, check the card, its power cable and its driver before you trust any recording.

## What it does not show

- It is **not one of Epic's sample scenes**, which the production doc asks for.
- It **does not use World Partition**, Unreal's own system for large worlds. It loads blocks with its own small loader.
- **The stand-in towers may be lighter or heavier than the final art.** They have 60,000 to 93,000 triangles each and three 2048 textures.
- **The drop is a fairly light loading test.** Each 350 m of height has only 8 different tower pieces, so a whole fall reads 64 pieces, about 5 to 6 MB each second. A pass shows that the method works, not that a full city with many more different assets would load as smoothly.
- **The look is a quick likeness**, not final art. The smog trail is drawn as flat puffs. It does not flow around objects.
- There is no flying, collision, sound, police chases, GPS, rain, people or menus, so the work on the processor is lighter than in the real game.
- Traffic is simple. It has no police chases and no lane changes. Cars keep to lanes along the canyons and never meet each other, the player, a tower, a walkway or an advert, but they fly straight and can appear or disappear in view.
- Late blocks are about shapes. Textures can still sharpen a moment after a tower appears.

## Settings and tests

The numbers to adjust are in `Config/scene.json`. The shapes of the simple cars and the building detail are in the code that makes them, and so are small details of the lamps and puffs. `outline_group_blocks` matters for speed: when one distant outline changes, Unreal works on its whole group again, so the groups must stay small. In the recording, `SceneCulling/NumUpdatedInstances` shows this work. It should average a few hundred, not thousands. After changing `seed`, `tower_layers`, `tower_variants`, `texture_px` or `vehicle_glow`, generate again. Changes to the amount of neon, fog and light, `trim_light` and `wall_lamps` need no generating, but the package must be made again.

After building, run the automatic tests with:

```
"$UNREAL/Engine/Binaries/Linux/UnrealEditor-Cmd" "$SCENE/CabEngineTest.uproject" -ExecCmds="Automation RunTests CabTest; Quit" \
    -unattended -nullrhi -nosplash -nosound -stdout -log
```

Read the results in the log. The exit code alone is not enough.
