# Billboard Gorge

[Party terrace](party_terrace.jpg) · [Posy’s door](posys_door.jpg)

The terrace at floor 790 and the service balcony at floor 700 use local coordinates in metres with Z up. Both face −Y. The terrace origin is the centre of the carpet at the landing. The balcony origin is at the apartment wall. Leave the approach clear between the two display frames.

The two Blender scenes contain the editable geometry. Each exports its own GLB. Place guests.glb at the terrace origin for the 12 static background guests. They are designed for a distant arrival view. The previews add lighting and a surrounding skyline. The embedded posters use the project's existing billboard artwork. The small boards on these sets are decorative sections of the frontage. The full thirty-storey landmark, flight paths, collision and character animation remain separate work.

## Build and inspect

Start at the repository root. Follow the [Last Call build instructions](../middles/last_call/README.md) first to generate the shared surface materials and middles.blend for the preview skyline. The Blender and GLB files are local build outputs.

```sh
for name in party_terrace posys_door
do
    for stage in build preview
    do
        blender -b --factory-startup -P tools/vehicles/run_build.py -- "tools/glassline/$stage.py" "$name" || exit 1
    done
done
python3 tools/glassline/check.py
```
