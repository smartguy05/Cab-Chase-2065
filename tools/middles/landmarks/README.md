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

## Tangle Market

These are first-pass models for [the Middles](../../../docs/world/districts/middles.md). Coordinates are Blender metres with Z up. The market stalls, skyline, roof and Hackney in the previews are separate scenery.

| Landmark | Floor | Triangles | Placement |
| --- | --- | ---: | --- |
| [The Big Scale](big_scale.jpg) | 500 | 161,076 | Place the origin on the deck. Approach the low pan along Y at X = −14 and Z = 7.85. The clear rectangle is 3.2 m wide and 2.5 m tall. The rear crate leaves room for the collectible. |
| [The Lantern Net](lantern_net.jpg) | 515 | 1,154,920 | Attach the two support lines at X = ±60 and Z = 4. Five shared meshes make 50 strands of 80 lamps. Swap to lantern_net_simple.glb at the same origin for distant views (78,120 triangles). |
| [The Tuna](tuna.jpg) | 470 | 21,036 | Suspend above the seafood stalls from the four rods at Z = 6. The Camera eye node faces −Y with its pivot at (−7, −1.63, 0.44). |

The models are static. Collision, camera tracking, distance switching, placement and flight testing in Unreal remain open. The clearance test projects the exported triangles along the flight path. It assumes a straight, level approach.

[The Big Scale dial](scale_dial.jpg) reads the difference in tonnes on either side of zero. The four iron weights ride high while the fruit crate rides low. Both faces use the same print, with independent pointers. The foundry paint and bronze have packed colour, normal and metallic-roughness maps. This is the close-up model. Profile it before using it throughout the district.

Use Blender 5.3, Python with NumPy and Pillow, DejaVu Sans Bold, DejaVu Serif Bold and the [market scene](../market/README.md) in addition to the preview dependencies above. Run from the repository root. Set CLAY=1 or DRAFT=1 for smaller studies in /tmp.

```sh
p=tools/middles/landmarks
python3 "$p/scale_print.py"
for name in big_scale lantern_net lantern_net_simple tuna; do
    blender -b --factory-startup -P tools/vehicles/run_build.py -- "$p/tangle.py" "$name" || exit 1
done
python3 "$p/check_tangle.py"
for name in big_scale lantern_net tuna; do
    blender -b --factory-startup -P tools/vehicles/run_build.py -- "$p/preview.py" "$name" || exit 1
done
DIAL=1 blender -b --factory-startup -P tools/vehicles/run_build.py -- "$p/preview.py" big_scale
```

## Tramway Cross

These are static first passes for [Tramway Cross](../../../docs/world/districts/middles.md). All positions are local Blender metres with Z up. Clock and memorial face −Y. Preview scenery, tram cars and rail extensions stay out of the exports.

| Landmark | Floor | Triangles | Placement |
| --- | --- | ---: | --- |
| [The Star](star.jpg) | 480 | 122,076 | The origin lies between the bottom two rails at wheel contact height. Each pair extends 42 m in either direction. Rotate the local X axis by 0°, 60° and 120° for the three levels at Z = 0, 8 and 16 m. Each pair has lines at local Y = ±3.55 m. |
| [The Stopped Clock](stopped_clock.jpg) | 490 | 38,876 | Place the piers at floor height. The face is stopped at 8:14. Leave a centred passage along Y under the clock for the future booking hall. The rear hiding ledge faces +Y. |
| [Line 9 Memorial](line_9_memorial.jpg) | 470 | 120,640 | Seat the steps on the deck. Leave a quiet approach from −Y. Each of the four cases holds 53 lamps. [Votive 114](votive.jpg) sits unlit on the service bracket. Flowers leave space for the mission collectible. |

Use the [Meridian](../../vehicles/transit/README.md) at 3.907 m below rail height. The exported tram bounds leave 4.004 m between two passing cars in straight, level travel. The checker tests the six tram envelopes, both hand angles, a 4 × 4.3 m opening, clearance over the rear ledge, all 212 lamp nodes and their emission states. Live traffic, the timed gap, sound, collision and in-game placement remain separate work. The Star contains the junction section only. Continue the rails at their ends and attach the vertical hangers to the city structure.

Build with the Tangle Market dependencies, the Middles skyline and the Meridian GLB. The scale print script supplies the shared enamel and bronze finishes. Run from the repository root.

```sh
p=tools/middles/landmarks
python3 "$p/scale_print.py"
for name in star stopped_clock line_9_memorial; do
    blender -b --factory-startup -P tools/vehicles/run_build.py -- "$p/cross.py" "$name" || exit 1
done
python3 "$p/check_cross.py"
for name in star stopped_clock line_9_memorial; do
    blender -b --factory-startup -P tools/vehicles/run_build.py -- "$p/preview.py" "$name" || exit 1
done
DETAIL=1 blender -b --factory-startup -P tools/vehicles/run_build.py -- "$p/preview.py" line_9_memorial
```
