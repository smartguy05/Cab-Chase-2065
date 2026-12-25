# Engine test kit

This kit measures and records the seven checks of build step 2.0. They decide whether the game uses Unreal or Godot 4. The checks are in the [production doc](../../docs/production/art-production-and-steam.md#the-engine).

It needs Linux and Python 3, and nothing else. It does not install, start or control Unreal.

## Before you start

1. Check the drive you plan to install on. Give a folder that already exists:

   ```
   python3 tools/engine_test/run.py disk /path/on/that/drive
   ```

2. Download Unreal yourself. You need an Epic account.
3. Store the exact version you installed, for example:

   ```
   python3 tools/engine_test/run.py engine 5.6.1
   ```

   This removes the free-space result from step 1, because installing Unreal uses space. You measure it again in check 7.

4. Open one of Epic's free sample scenes.

Results from two versions must not be mixed. To test another version, give a new file before the command: `run.py --results other.json engine VERSION`. Use the same `--results` for every command after that.

## Unreal 5.9.0 on Ubuntu 26.04

Turn off Unreal's build accelerator, or C++ projects fail at the linking step with `/bin/sh: 0: cannot open rm: No such file`. In four clean builds, both with it failed and both without it worked, in the same time. Put this in `~/.config/Unreal Engine/UnrealBuildTool/BuildConfiguration.xml`:

```xml
<?xml version="1.0" encoding="utf-8" ?>
<Configuration xmlns="https://www.unrealengine.com/BuildConfiguration">
  <BuildConfiguration>
    <bAllowUBAExecutor>false</bAllowUBAExecutor>
  </BuildConfiguration>
</Configuration>
```

## Recording frame times

Checks 2, 3, 4 and 6 need a recording of how long each frame took. Use one of these:

- **Unreal's CSV profiler**, in a packaged Development or Test build. Do not use a Shipping build. Look up "CSV Profiler" in Epic's documentation for your version to see how to start and stop it, and where it saves the file.
- **MangoHud**. Its own README explains how to turn on logging and where the logs go. Use the full log, not the summary file.

**Turn off vertical sync and any frame limit while recording.** Otherwise the numbers show the limit, not what the computer can do. If the computer needs a limit to stay safe, set it above the frame rate that the check asks for, and say so in the note. Then a pass still counts, but it does not show how much speed is left over. Check the game, the graphics driver, MangoHud and, on a Steam Deck, the system's own settings.

Record only the part you are testing. Loading screens and menus count as frames too.

The Unreal CSV reader was written without a real capture. Check it against the first one: open the file, and compare its `FrameTime` column and the length of the recording with what the kit prints.

## The seven checks

Run these from the project folder. They work from any folder if you give the full path to `run.py`.

**1. The editor stays open for an hour.** Find the editor's process number in the System Monitor app. Choose the editor itself, not a launcher or helper. Then use the editor normally while this runs:

```
python3 tools/engine_test/run.py editor --pid 12345
```

Closing the editor early counts as a fail. Ctrl+C stops the watch and records nothing.

**2. A busy scene at 1080p on medium settings.**

```
python3 tools/engine_test/run.py frames busy_scene recording.csv --note "1080p, medium, drawn at 71%. Full 1080p: average 90, p99 14 ms"
```

Unreal's medium draws at about 1363 × 767 and sharpens it up to 1080p. That is the recording that counts. Make a second one with `-ExecCmds="r.ScreenPercentage 100"` for full 1080p, and put its numbers in the note. To judge it without changing the results, give a separate file: `run.py --results other.json ...`.

**3. The camera drops straight down past tall buildings.** This has two halves, because buildings that appear late do not show up in frame times. Record the drop, watch it, and say whether it looked smooth:

```
python3 tools/engine_test/run.py frames drop recording.csv
python3 tools/engine_test/run.py looked-smooth yes
```

**4. The same scene in split screen, on your computer.** 30 frames a second passes, but the goal is 60.

```
python3 tools/engine_test/run.py frames split_screen recording.csv
```

**5. Linux and Windows versions build and run.** Record each part once you have tried it, with `yes` or `no`. Run the Linux version in Ubuntu and the Windows version in Windows.

```
python3 tools/engine_test/run.py build linux_build yes
python3 tools/engine_test/run.py build linux_run yes
python3 tools/engine_test/run.py build windows_build yes
python3 tools/engine_test/run.py build windows_run yes
```

**6. A sample scene on the Steam Deck, for one player.** 30 frames a second passes, but the goal is 60. Record it on low settings, then try the lightest settings and note how close it gets. Only the last recording is kept, so finish with the settings you would really use:

```
python3 tools/engine_test/run.py frames steam_deck recording.csv --note "Low. Lightest settings gave 52"
```

**7. Free space on the drive.** Measure now that Unreal and the samples are installed, even if you measured before installing. Only this result counts:

```
python3 tools/engine_test/run.py disk /path/to/unreal
```

## The verdict

```
python3 tools/engine_test/run.py report
```

This prints a table and says whether to lock this Unreal version, use Godot 4 or finish the remaining checks. You can repeat any check. The new result replaces the old one.

Results are kept in `results.json` in this folder. Every command gives one of these exit codes:

| Code | Meaning |
|---|---|
| 0 | It worked, and the check passed or still has parts to do. For `report`, everything passed |
| 1 | The check failed. For `report`, a check failed or is still to do |
| 2 | Bad input, or the watch was stopped. Nothing was recorded |

## The limits

Every limit is in `limits.json`.

- **From the production doc:** the hour for the editor, the averages of 60 and 30 frames a second, and 100 GB of free space.
- **Proposals the developer has not agreed yet:** the 99th percentile (`max_p99_ms`: 99 of every 100 frames must be at least this fast), the worst frame (`max_worst_ms`) and the shortest recording allowed (`min_seconds`). Agree these before trusting a verdict.

## Testing the kit

```
cd tools && python3 -m unittest discover -s engine_test/tests -t . -v
```
