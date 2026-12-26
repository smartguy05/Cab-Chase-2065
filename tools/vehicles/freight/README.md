# Heavy Freight

- **Quay** moves entire container stacks between freight lifts. Its aft bridge overlooks twenty-four corrugated boxes. The middle bay stays empty for side-to-side flight. The fittings leave 6.25 m clear across the opening, with 5.3 m above the deck to the top of the cargo and open sky above.
- **Cistern** transports water between districts in a long insulated cylinder with an external service spine and twin pump manifolds.
- **Porter** is a short-haul tractor carrying a single detachable cold store slung below a high backbone.
- **Apiary** is a mobile sorting depot with two launch strips flanking a raised control tower. **Skiff** couriers leave with individual parcels.
- **Ballast** carries aggregate from demolition sites in three tapered hoppers suspended between trusses.

The five ships need dedicated freight corridors with clearance for their full turning envelopes. Layer tags describe intended districts. These assets do not add traffic routing or spawn rules. Skiff is ordinary traffic.

Three pictures are kept in Git LFS: [`scale.png`](scale.png) compares the ships with Loop, [`freight.jpg`](freight.jpg) shows all four angles, and [`launch.mp4`](launch.mp4) shows the drones taking off.

## Using the assets

The five freighters use `kind: giant`. Each vehicle directory has the full and simple GLBs, editable Blender file, metadata, build script and inspection views. Import the vertex colour attribute `COLOR_0` on `paint_second` to reproduce the cargo colours, guard rails, wear and fittings. The inspection renders use the Civic pack's three-tone lighting and fine outlines. In the engine, apply those at render time.

Apiary's 12 pads are empty in both gameplay meshes. In Blender coordinates, the six X stations are −16.45, −10, −3.55, 2.9, 9.35 and 15.8 m, each with Y ±4.5198 m. Place Skiff's origin at Z 6.58 m, facing outboard. The separate `launch.glb` contains one six-second animation of the whole group. The drone instances share one mesh. Keep the demonstration out of the traffic list.

## Rebuilding

Run from the repository root with Blender 5.3. The builders share the neighbouring Civic and Highline helpers. Models and individual views are local build outputs. The optional scale comparison reads the Civic Loop Blender file.

```sh
set -e
fleet=tools/vehicles/freight
build_vehicle() {
    "${BLENDER:-blender}" -b --factory-startup -P tools/vehicles/run_build.py -- "$@"
}
for folder in "$fleet"/vehicles/*; do
    build_vehicle "$folder/build.py" "$folder"
done
python3 tools/vehicles/check_vehicle.py "$fleet"
build_vehicle "$fleet/scale.py"
frames=$(mktemp -d)
build_vehicle "$fleet/launch.py" --frames "$frames"
ffmpeg -v error -y -framerate 12 -i "$frames/%03d.png" -frames:v 72 -c:v libx264 -pix_fmt yuv420p -crf 16 -movflags +faststart "$fleet/launch.mp4"
```

Omit `--frames "$frames"` and the FFmpeg step for the Blender scene, animated GLB and still alone.
