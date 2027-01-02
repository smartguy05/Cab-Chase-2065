# The game

The Unreal project of Cab Chase 2165, begun in [build step 2.1](../docs/overview/build-guide.md#the-game-systems). It needs Unreal 5.9.0. The scripts look for it in `UnrealEngine-5.9` in your home folder. To use another folder, set `UNREAL` first. On a new computer, read the [engine test's notes](../tools/engine_test/README.md#unreal-590-on-ubuntu-2604) first.

## Scripts

| Script | Does |
|---|---|
| `tools/build.sh` | Builds the editor version. The tests need it |
| `tools/test.sh FILTER` | Runs the tests whose names contain `FILTER`, such as `CabChase.Project`, and prints how many passed and failed. It fails if none ran. `CabChase` alone runs them all |
| `tools/package.sh` | Makes the Linux version in `Packaged/Linux`, replacing the old one. It took 2 minutes and made 1.2 GB |
| `tools/start_check.sh` | Starts the packaged game once without a window, checks that its first map opens, and closes it |
| `tools/pack_check.sh` | Starts the packaged game with two sample [packs](#packs) beside it, and checks that the good one changes a number and the broken one is left out. It uses the [switches](#debug-menu) of the debug menu |
| `tools/film.sh SCRIPT` | Plays a [script](#debug-menu) in the real game and keeps its pictures in `Saved/Shots`. `tools/films/cabs.txt` shows the cabs and their damage |
| `tools/import_vehicles.sh [NAME...]` | Brings [vehicle models](#models-of-vehicles) into `Content/Vehicles` |
| `tools/check_read_results.sh` | Checks the counting of test results. Does not start Unreal |

**Every Unreal program goes through one guard,** `limited` in the [engine test's settings](../tools/engine_test/scene/settings.sh). It limits memory and processors, and lets other programs go first. Exit code 3 means too little memory, and 4 means another Unreal program of ours is running. It can also keep away from the builds of others, but the developer paused that on 29 December 2026. `CAB_AVOID_BUILDS=on` brings it back: then 4 can also mean a build, and 5 means a test was stopped because one started. Wait and try again. Do not go round it: this computer has crashed under load.

## Build it and start it

On Linux, from this folder. The first build takes longest:

```
tools/build.sh
tools/package.sh
Packaged/Linux/CabChase.sh
```

The last line opens the game in a window, with a Hackney in the grey towers of Noodle Heights. Press Alt+F4 to stop. While other heavy work runs, wait before you start it, because this line does not go through the guard.

### Flying it

Step 2.2. The buttons are those of `content/controls.csv`, or your own. The cabs are their own [models](#models-of-vehicles). A cab whose model is missing is a yellow box with a white lamp at the front.

| Do this | Gamepad | Keyboard and mouse |
|---|---|---|
| Accelerate, brake and reverse | Left stick up, down | W, S |
| Steer, climb and dive | Point with the right stick, or left stick to the sides, right and left trigger to go up and down | Point with the mouse, or A and D, Space and Left Ctrl |
| Boost, hard drop, drift | A, B, X | Left Shift, F, Q |
| Go dark | Hold Y | Hold C |
| Look around, look behind | Right stick, press it | Hold right click and move the mouse, R |

With the mouse, a small ring shows where you point, and the cab follows. Pointing up or down works only while you move forward. Space without W stops the cab and lifts it straight up. To fly with keys only, or change the mouse speed, press Esc and look near the end of the keyboard list.

Hold the brake at a standstill to reverse. Speed, floor and the boost meter are at the bottom right.

For the [five flight tests](../docs/gameplay/flight-feel.md#testing-it), open the [debug menu](#debug-menu):

- **Change the cab** swaps to the Brick or the Comet where you are, for test 4.
- **Count crashes from now** at the start of a loop, then **How the cab is flying** at the end, for test 1. A crash is a hit that would do damage. Glancing hits do not count.
- **Back to the start** puts you where you began, stopped.
- **Set the GPS** shows the way to any stop, garage or passenger. The pink line is the legal route.
- **Set Heat** and **Set ID** start trouble with the police. **Show what police see** draws their view and lists every unit.
- **Damage the cab** and **Repair the cab** show what [damage](../docs/gameplay/gameplay-systems.md#visible-damage) looks like in each of the six places.

How the cab flies is in `Source/CabFlight/`: `FCabFlightModel` is the rules, with no world, so the tests can fly it. `FCabPointer` turns the mouse into the same push that a stick gives. `ACabPawn` moves it through the towers.

### Try the buttons

1. Plug in the gamepad and start the game. Click on the window, then press Menu on the gamepad or Esc on the keyboard. The game stops. Choose **Change buttons**.
2. The first row chooses the gamepad or the keyboard. Move with the D-pad or the arrow keys, and choose with A or Enter.
3. Choose an action, then press its new button. If something else uses it, the game offers to swap.
4. Close the screen with B or Esc, and choose **Carry on**. **Buttons now,** in the [debug menu](#debug-menu), lists the button of every action. Only pause does something you can see until flying works, in step 2.2. The automatic tests press all the others.
5. Open the screen again, hold B, and unplug the gamepad. The screen should close.
6. Close the game and start it again. Your buttons should still be there. **Each `package.sh` makes the folder new,** so they may be lost then.

To go back to the defaults, choose reset at the end of the list.

## What is where

| Place | Holds |
|---|---|
| `Config/` | Unreal's settings. `DefaultGameUserSettings.ini` is what a new player starts with: a 1920 x 1080 window and at most 60 frames a second |
| `Config/DefaultEngine.ini` | On Linux the game is built for Shader Model 6 and 5. Graphics without mesh shaders, such as Intel UHD 620, use 5, with no Nanite, so the city looks simpler there. Windows is 6 only |
| `Config/DefaultInput.ini` | Written by the editor when it is missing, then kept |
| `Source/CabChase/` | The main module. It starts the game and says which parts it is made of, in `CabGameMode` |
| `Config/DefaultGame.ini` | The game's version, `ProjectVersion`. Packs are compared with it |
| `Source/CabContent/` | Reads the [data files](#data-files) and [packs](#packs) |
| `Source/CabDamage/` | How hurt a cab is and where, with no world. `ACabPawn` shows it on the model |
| `Source/CabRoutes/` | The route network, the GPS and lane assist, with no world |
| `Source/CabTraffic/` | The traffic rules, and `UCabCity`, which shows traffic, giants and lane lights and which everybody in a game shares |
| `Source/CabHud/` | What helps one player find the way: `UCabNavigator` on their cab, with the mini-map and the ribbon |
| `Source/CabPolice/` | Heat and ID (`FCabHeat`) and the units (`FCabPoliceModel`) with no world, `UCabLaw` for the police of a game, and `UCabWanted` for each cab |
| `Source/CabJobs/` | Which jobs are offered, how a ride goes and what it pays (`FCabJobBoard`, `FCabRide`) with no world, and `UCabJobs` for each cab: the radio offers, the board, the marks and the screens. The screens themselves are lists, `SCabListScreen` in `CabInput` |
| `Content/Vehicles/` | The [models](#models-of-vehicles) |
| `Source/CabInput/` | [Buttons](#buttons): what each player presses, and the Remap controls screen |
| `Source/CabDebug/` | The [debug menu](#debug-menu). Never in a Shipping build |
| `Source/CabFlight/` | [Flying](#flying-it): the cab, its camera and the speed readout |
| `Source/CabProgress/` | What a player owns, what the garage sells and the rules for it (`FCabProgress`, `CabGarage`), with no world, and the save files (`UCabSaves`). See [saves](../docs/production/technical-plan.md#saves) |
| `Source/CabLoading/` | Which parts of the city should be there, and in what order (`FCabBlockLoader`), with no world. See [city loading](../docs/production/technical-plan.md#city-loading) |
| `Source/CabRadio/` | The radio: which stations a height can hear, and their songs from `Music/`. `tools/import_music.py` brings new ones in |
| `Source/CabGrey/` | Puts the grey city in the world, with a sun and a sky, and loads its small parts and windows as the players move |
| `Grey/city.json` | The rest of the [grey city](../tools/grey_district/README.md#the-whole-city), made by `python3 tools/grey_district/city.py` |
| `Grey/noodle_heights.json` | The grey district, made by [`tools/grey_district`](../tools/grey_district/README.md). To make it again: `python3 tools/grey_district/city.py`. The same run makes `Grey/city.json`, `Grey/garages.json`, `Grey/ledges.json` and `Grey/finds.json` |
| `Source/NAME/` | One folder for each other system. Folders that no `Target.cs` file names are not finished |

The first map is Unreal's own empty one, `/Engine/Maps/Entry`.

## Data files

The words and numbers are in [`content/`](../content/README.md), never here.

| Running | Data folder, in code |
|---|---|
| In the editor, and in tests | `FPaths::ProjectDir() / TEXT("../content")` |
| A built game | `FPaths::ProjectDir() / TEXT("Data")`, which is `CabChase/Data` in the package |

`WITH_EDITOR` tells the two apart. The folder is not called `content` in the package, because Windows would mix it up with Unreal's own `Content`.

`CabChase.Build.cs` copies every `.json` and `.csv` file there as ordinary, readable files. It leaves out `assets.csv` and `map/mission_trips.json`, which only help to make the game. The copy in `game/Data` is made again by each package, so never change it.

Code gets them from `FCabContent::Current()`, in `Source/CabContent/Public/CabContent.h`:

- `Tuning("flight.boost.seconds")`, `Text("goal.M01.pickup")`, `Cabs()` and `Controls()` have their own types.
- `Find("missions", "M03")` finds any other item by its ID, and `Value("radio", "breaks.songs_between")` any other value.
- It loads once, as the game starts. The log lines that begin with `LogCabContent` say how it went.
- `Reload()` reads every file again. The debug menu uses it. A system that keeps copies of numbers goes on with the old ones.
- `CabUnits::ToUnreal`, in `CabUnits.h`, turns a place in the data into a place in Unreal. Use nothing else for this.
- A new data file must be named at the top of `CabContentMerge.cpp`. If it can break, give it a check in `CabContentRules.cpp`.

## Packs

[What packs are](../docs/production/technical-plan.md#packs-mods-and-extra-content), and their rules, are in the technical plan. To try one, put its folder in the `Packs` folder and start the game:

| Running | Packs folder |
|---|---|
| In the editor | `game/Packs` |
| A Development build | `CabChase/Packs` in the package |
| A Shipping build | `Packs` in the game's folder in the player's own settings. **Not tried yet** |

There is no screen for packs yet. Until then, their order is read from the player's `GameUserSettings.ini`, by folder name. The last one wins. **Not tried yet in a built game:**

```
[CabContent.Packs]
+Order=faster_cabs
+Off=some_other_pack
```

Two samples are in `Source/CabContent/Private/Tests/Data/Packs`: one that works and one that is broken.

## Buttons

The rules are in [changing the buttons](../docs/gameplay/gameplay-systems.md#changing-the-buttons). **Change buttons** on the pause screen opens it.

Every local player has an `ACabPlayerController`, in `Source/CabInput/Public/CabInputGame.h`. Never ask for "the" player: use the controller of the cab in question.

- `Cab()->Get("steer").Value` is what the player asks for now, from -1 to 1 each way. `.Push` is the same before steering is shaped.
- `CabEvents()` lists what started or ended in this frame, for things that happen once, such as the horn.
- `CabPrompt::Fill` puts the player's own buttons into the words of a prompt.
- Before opening another menu, call `ReleaseAll(true)`. It lets go of everything except toggles, so that a hiding cab stays dark.

| Thing | Where |
|---|---|
| The players' choices | `controls.json`, beside the folder of the saves. Delete it to start again. Films and tests use `Saved/Settings/controls.json` |
| Whether the controls could be read | The log lines that begin with `LogCabInput` |
| Which directions an action has | `PartsOf` in `CabControls.cpp`. A new action with directions needs a line there |

- **A new action** is a row in `content/controls.csv`.
- **A pack that renames a button** in `text.csv` must use the new name in `controls.csv` too. If the controls of the packs cannot be used, the game takes all its own controls, words and numbers for this module, and the log says why.
- **A change to the controls,** in an update or a pack, keeps every choice that still fits. See `CabLayout.h`.
- **Unreal's own keys for testing,** such as F5 for a shader view, are switched off in `DefaultInput.ini`. F11 and Alt+Enter still switch to full screen.
- **Unreal's own dead zone** in `DefaultInput.ini` does nothing here, because Enhanced Input reads the stick before it.

## Debug menu

Only in builds for testing, never in Shipping. Each player has their own, in their own part of the screen, and it takes only their keys. The game goes on behind it. The keys are a first draft, not tested:

| | Gamepad | Keyboard |
|---|---|---|
| Open and close | Press both sticks together | F1 |
| Move | D-pad | Arrow keys |
| Do it | A | Enter |
| Back | B | Esc |

Without the menu, F2 starts a chase, and F4 keeps a picture of the screen in `Saved/Seen`, to show something strange. The warnings that Unreal writes on the screen are in the log as "On the screen", as far as Unreal lets the game read them.

The first row chooses which player the commands act on. Left and right change a value, and go faster if you hold them. The first stick you press still sounds the horn or looks behind. If you give F1 to an action, it still opens the menu.

- **Running one:** Enter or A opens a line that has values. Change them, then press it again. A line without values runs at once.
- **Start a chase** puts a patrol right behind the cab at 50 Heat. F2 does it without the menu, and the screen says so while nobody chases you. View on the gamepad, or M, opens the jobs.
- **Start a job** takes any template, and **Go to the goal** puts the cab at its next place. **Somebody waves soon** brings an ordinary passenger, and then the goal is where they stand. `tools/films/jobs.txt` and `jobs_failed.txt` use both.
- **Commands that say "not built yet"** do nothing. They wait for their system.
- **To add a command,** write it in `UCabDebugHost::Initialize`, in `Source/CabDebug/Private/CabDebugGame.cpp`, with `Registry->Add`. Use the ID that is already in the list, such as `set_heat`. Its words go in `content/text.csv`, as `debug.set_heat`. Add your module to `CabDebug.Build.cs`, never the other way round, because Shipping builds do not have CabDebug.
- **Read the data again** does not change the buttons, or the numbers in the `controls` block. They change when the game starts again. Neither does the order of packs.

**For scripts,** two switches make a packaged Development build print something and quit. They work with `-nullrhi`:

| Switch | Prints |
|---|---|
| `-CabShowTuning=flight.climb_ms` | `CabDebug: tuning flight.climb_ms = 25 from game` |
| `-CabShowPacks` | Every pack, with `on`, `off` or `broken`, and what is wrong with it |

The exit code is 1 if the number was not found or the data could not be read. A broken pack still gives 0, because the game goes on.

`-CabScript=FILE` plays a list of commands for the first player and is meant for `film.sh`. One on each line:

| Line | Does |
|---|---|
| `wait 1.5` | Waits that many seconds |
| `fly accelerate=1 steer=-0.5` | Flies like this until the next `fly`. Also `tilt`, `honk`, `climb`, `brake`, `boost`, `drop`, `drift` and `dark` |
| `goal METRES TURN` | Puts the cab that far before the place where the job goes next, turned so far from looking at its pier |
| `place X Y Z HEADING` | Puts the cab there, stopped. Metres |
| `run hurt_cab left 30` | Any command of the menu, with its values |
| `hold Gamepad_RightX 0.5` | Holds a stick or trigger of the player's own gamepad there, until the next `hold` of it |
| `press Gamepad_Special_Left` | Presses a button of the player's own gamepad once. `down` and `up` do one half of it |
| `frames` | Writes to the log how long the frames took since the last time it was asked. Taking a picture makes a pause, so do not measure across one |
| `auto SECONDS` | Flies the job that runs to its end, along the GPS and with lane assist, as a careful player would. The next line waits until the job is over or the time is up. The log names each crash, each place where the cab got stuck, and how the job went: look for `LogCabAuto`. A getaway has to be ended by hand, because nobody hides |
| `police snake 12 3 150 hit` | Puts a police unit 12 m ahead and 3 m to the right, turned by 150 degrees, after a hard hit. The last two can be left out |
| `shot NAME` | Keeps a picture |
| `console ProfileGPU` | Gives the engine a command of its own. This one writes to the log what the graphics card spends its time on |
| `quit` | Closes the game |

## Models of vehicles

`Content/Vehicles` is made by `tools/import_vehicles.sh` from the `.glb` files in `tools/vehicles`. Never change it by hand. After a model changes, run the script with its name and commit the result, which goes to Git LFS. All of them take about 10 minutes.

The outlines in the damage picture are in `Outlines/cabs.json`. Run `python3 tools/cab_outlines/build.py` from the repository after changing a cab's shape. In a film, `knock KMH` throws the traffic near the cab to its right, as in `tools/films/ramming.txt`.

Police are in `Content/Vehicles/Police`, whole and dented. `tools/films/police_models.txt` shows them up close. Cameras and scanner gates are there too, and `tools/films/watchers.txt` shows them. The Last Call garage is in `Content/Places`, from `tools/middles/last_call`, and `tools/films/garage.txt` flies into it. Models with their own bumps and wear use the material `M_Place`. A model may carry one surface picture, which its paint is multiplied by. Models that carry the same one share it, in `Content/Vehicles/Surfaces`.

- **Cabs** are in `Cabs/NAME`: a body with the 20 damage shapes, such as `left_Dent`, and the roof sign apart from it.
- **Everything else** is in `Traffic/NAME`, as one still shape.
- **One material,** `M_Vehicle`, holds the colour, metal, roughness and glow of every part. Slots that start with `glow_` are lights, and the game dims and brightens them.

## Adding a module

Each system is a module with its own tests. For one called `CabContent`:

```
Source/CabContent/
  CabContent.Build.cs
  Public/                    headers that other modules may use
  Private/                   everything else
    CabContentModule.cpp
    Tests/                   its tests
```

`CabContent.Build.cs`, with any other modules it needs added to the list:

```
using UnrealBuildTool;

public class CabContent : ModuleRules
{
	public CabContent(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine" });
	}
}
```

`Private/CabContentModule.cpp`:

```
#include "Modules/ModuleManager.h"

IMPLEMENT_MODULE(FDefaultModuleImpl, CabContent)
```

- Mark every class or function that another module uses with `CABCONTENT_API`.
- No module may depend on `CabChase`, the main one.
- Put tests inside `#if WITH_DEV_AUTOMATION_TESTS`. Name them `CabChase.CabContent.WhatIsTrue`, so that `test.sh CabChase.CabContent` finds them. `Source/CabChase/Private/Tests/ProjectTests.cpp` is an example.

**To switch it on,** change three files:

1. `CabChase.uproject`, in `Modules`: `{ "Name": "CabContent", "Type": "Runtime", "LoadingPhase": "Default" }`
2. `Source/CabChase.Target.cs`: `ExtraModuleNames.Add("CabContent");`
3. `Source/CabChaseEditor.Target.cs`: the same line.

CabDebug is the exception. `CabChase.uproject` and `CabChase.Target.cs` leave it out of Shipping builds, and a test checks that they still do.

Until then the folder is ignored, even if its code does not compile. Only its `Build.cs` must be correct, because Unreal reads all of those.

## Files that are not text

`.gitattributes` in this folder sends Unreal's own files, such as `.uasset` and `.umap`, to Git LFS. Run `git lfs install --local` once in each new copy of the repository.

## Windows

**Not tried yet.** From a command prompt in Windows, with `UNREAL` and `GAME` as full paths:

```
"%UNREAL%\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun -project="%GAME%\CabChase.uproject" -platform=Win64 -clientconfig=Development -build -cook -stage -pak -iostore -ubtargs=-NoUBTMakefiles -stagingdirectory="%GAME%\Packaged"
```
