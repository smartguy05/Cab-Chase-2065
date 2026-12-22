# Engine test scene

A stand-in city for [build step 2.0](../README.md). It gives the kit something to measure: a busy flight, a long fall and split screen. It is a throwaway, not the start of the game.

It needs Unreal 5.9.0. The scripts look for it in `UnrealEngine-5.9` in your home folder. To use another folder, set `UNREAL` first.

## What has been tried

| | Status |
|---|---|
| Building the editor version, generating and testing on Linux | Works |
| All three modes on Linux, unpackaged, for 15 to 35 seconds in a 1280 x 720 window | Works |
| Packaging for Linux with `package.sh` | Works |
| All three modes on Linux from the package, for 35 to 65 seconds in a 1920 x 1080 window | Works. These were trial runs and do not count |
| Anything on Windows | **Not tried** |
| Anything on the Steam Deck | **Not tried** |
| A recording that is fair to judge | **Not done** |

## 1. Generate the assets

```
tools/engine_test/scene/generate.sh
```

This builds the project, then makes 80 tower pieces, their simple versions, a cab and the materials in `Content/Generated`. It took about 4 minutes and used 840 MB. Unreal also keeps its own prepared copies in its shared cache. The same settings always make the same set. The last lines show a content number that you can compare.

The script limits memory to 18 GB and processors to 14 threads, and refuses to start with less than 20 GB of memory available. `settings.sh` has these numbers.

On Windows, from a command prompt, with `UNREAL` and `SCENE` as full paths:

```
"%UNREAL%\Engine\Build\BatchFiles\Build.bat" CabEngineTestEditor Win64 Development -project="%SCENE%\CabEngineTest.uproject"
"%UNREAL%\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "%SCENE%\CabEngineTest.uproject" -run=CabGenerate -unattended -nullrhi
```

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
| `-ShotAt=N` | Takes one picture after N seconds. This causes a slow frame, so do not use it for a real recording |
| `-windowed -ResX=1920 -ResY=1080` | Unreal's own options for the window |
| `-stdout` | Shows the log in the terminal on Linux |

The three tests on the computer, and one on the Steam Deck:

```
./CabEngineTest.sh -CabTest=busy  -Quality=medium -windowed -ResX=1920 -ResY=1080 -stdout
./CabEngineTest.sh -CabTest=drop  -Quality=medium -windowed -ResX=1920 -ResY=1080 -stdout
./CabEngineTest.sh -CabTest=split -Quality=medium -windowed -ResX=1920 -ResY=1080 -stdout
./CabEngineTest.sh -CabTest=busy  -Quality=low -Traffic=deck -ResX=1280 -ResY=800 -stdout
```

**Check the size.** The window can come out a little too small on a 1080p screen: one run was 1920 x 1048. If the `CabTest settings: window` line does not say 1920 x 1080, run it again. Unreal's `-fullscreen` option should avoid this, but it has not been tried here.

**Before each drop, make sure that it reads from the drive.** Linux keeps files it has read lately in memory, so a repeated drop reads less from the drive. Restart the computer first, or close the game and drop its files from memory, from the `Packaged/Linux` folder:

```
for f in CabEngineTest/Content/Paks/*; do dd if="$f" iflag=nocache count=0; done
```

On Windows, restart the computer.

On Windows, run `CabEngineTest.exe` with the same options. On the Steam Deck, also turn off the system's own frame limit.

To try it without packaging, run `UnrealEditor` with the full path of `CabEngineTest.uproject`, `-game` and the same options. That is good for checking that it works, but not for judging speed. The first run is slow, because Unreal prepares the shaders and textures.

## What it prints

The game waits until every block, shader and texture is ready and has stayed ready for 5 seconds. Then it records with Unreal's CSV profiler and quits. Look for these lines:

- `CabTest settings:` what was really in use. Check these before you trust a number.
- `CabTest late blocks:` how often a block within 400 m of a camera was not yet drawn at full detail. A frame rate alone cannot show this.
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
- **Low has no Lumen lighting. Low and medium have no Lumen reflections and no volumetric fog.** That is how Unreal 5.9 sets those levels.
- **A few late blocks are normal in level flight.** A block is first asked for when it comes within 400 m, which is also when it should be visible, so any loading time counts. Look at how long they were late. A fall looks 4 seconds ahead, so there it should be 0.
- **Only the drop tests reading from the drive.** Each 350 m of height has its own 8 tower pieces, so a fall keeps reading new ones. Busy and split stay at nearly the same height and read very few.

## What it does not show

- It is **not one of Epic's sample scenes**, which the production doc asks for.
- It **does not use World Partition**, Unreal's own system for large worlds. It loads blocks with its own small loader.
- **The stand-in towers may be lighter or heavier than the final art.** They have 60,000 to 93,000 triangles each and three 2048 textures.
- **The drop is a fairly light loading test.** Each 350 m of height has only 8 different tower pieces, so a whole fall reads 64 pieces, about 5 to 6 MB each second. A pass shows that the method works, not that a full city with many more different assets would load as smoothly.
- There is no flying, collision, sound, police, GPS, rain, people or menus, so the work on the processor is lighter than in the real game.
- Traffic is simple. Cars fly straight, pass through each other and can appear or disappear in view.
- Late blocks are about shapes. Textures can still sharpen a moment after a tower appears.

## Settings and tests

Every number is in `Config/scene.json`. `outline_group_blocks` matters for speed: when one distant outline changes, Unreal works on its whole group again, so the groups must stay small. In the recording, `SceneCulling/NumUpdatedInstances` shows this work. It should average a few hundred, not thousands. After changing `seed`, `tower_layers`, `tower_variants` or `texture_px`, generate again.

After building, run the automatic tests with:

```
"$UNREAL/Engine/Binaries/Linux/UnrealEditor-Cmd" "$SCENE/CabEngineTest.uproject" -ExecCmds="Automation RunTests CabTest; Quit" \
    -unattended -nullrhi -nosplash -nosound -stdout -log
```

Read the results in the log. The exit code alone is not enough.
