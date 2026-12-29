# Noodle Heights landmarks

All three assemblies face −Y with Z up. Preview buildings, roofs and passing Hackneys are scenery. The GLBs contain the landmark hardware and embedded surface maps. The Blender files retain the editable assemblies.

* [The Ladle](ladle.jpg) spans 40 m along its two design dimensions, a 12 m copper bowl and 28 m from the rim to the centre of the hanging eye. The handle has its own flicker curve on the Unsteady transformer material over 96 frames. The bowl, pouring soup and catch basin stay lit. In Unreal drive this material separately. GLB retains its steady emission.
* [Last Call roof sign](last_call.jpg) has seven individually removable letters. The empty fifth bay retains the broken C mounts and dangling leads. The garage and office are a separate location.
* [Steam Stacks](stacks.jpg) has twelve chimneys on 9 m centres, with four shared flue meshes. The narrowest clearance between plinths is 3.599 m. The upper gaps are wider. The Blender scene includes steam volumes. Use the twelve Steam outlet nodes for engine particles.

## Placement check

Run the check against the Noodle Heights grey district. It replaces each marker's bounds in memory, aligning the bottom of the hardware to the marker base, and tests the proposed positions against the other blocks, route reservations and hover points. Positions are map metres. The marker base is 4 m above the named floor. The test does not place models, build roof supports, simulate a flight, or change the map. Check the stack weave with gameplay collision during integration.

## Build from the repository root

Use Blender 5.3. The preview needs the Middles assembly and the Hackney body GLB. Generate the grey district with the existing district builder if needed.

```sh
p=tools/middles/landmarks
for name in ladle last_call stacks; do
    for stage in build preview; do
        blender -b --factory-startup -P tools/vehicles/run_build.py -- "$p/$stage.py" "$name" || exit 1
    done
done
python3 "$p/check.py"
```
