# Middles transport kit

[West platform](stop_west.jpg) · [Boarding area](stop_platform_detail.jpg) · [Passenger stops](stop_stops.jpg) · [Cab rank](stop_cab_rank.jpg) · [Drivers’ counter](stop_tea.jpg) · [Line 9](stop_broken_end.jpg)

The ten Blender scenes and matching GLBs use metres and Z up. The origin on each deck is at the centre of the front edge, facing −Y. Attach the backs of the passenger stops and rank to a building. Connect the tram platform hangers at Z = 7 to local supports. Preview vehicles, towers, overhead line extensions and lighting stay out of the exports.

## Placing the models

| File stem | Triangles | Use |
| --- | ---: | --- |
| balcony | 10,824 | 10 × 4 m landing with diagonal stays, planters and a bench. |
| platform | 9,292 | Same footprint with lamps and a rear guardrail. |
| steps | 10,564 | Seven rises to an entrance 1.26 m above the boarding deck. |
| cab_rank | 48,968 | 40 × 12 m, ten numbered bays. Bay centres start at X = −18 and repeat every 4 m. Back in along +Y to Y = 4.8, facing −Y. The preview leaves bay 06 free. |
| tram_platform | 10,376 | 20 × 7 m transfer deck. Cabs approach the front. Trams serve the back. |
| shelter | 8,192 | Barrel roof, lighting and two benches. Place at (0, 3.52, 0) on the transfer deck. |
| overhead | 1,944 | Repeat every 20 m along X. Datum is the wheel contact surface. |
| posts | 960 | Cantilevers fit the overhead section at the same origin. |
| broken_end | 8,696 | Attach the −X side to retired track only. The torn running surface and hanging cables extend beyond the +X end. |
| west | 45,932 | Mission 1 pickup on floor 468. Includes the four intact tram modules, signs, ticket machines, luggage and camera mast. |

For west, position both posts and overhead at (0, 8.79, 3.54). Run the Meridian along X with its vehicle origin at Y = 8.79 and Z = −0.367. The cab hover target for west and the three passenger stops is (0, −1.95, 0.15), with the cab aligned along X. Offset the deck when aligning that target to a map marker. The camera, destination board and call buttons are static. The route numbers are illustrative. Passenger characters, pickups, hiding logic, collisions, distance meshes and Unreal placement remain separate work.

## Rebuild and check

Use Blender 5.3, DejaVu Sans Bold and Serif Bold, Python with NumPy and Pillow, the [Middles skyline](../README.md), all seven cab body GLBs and the [Meridian](../../vehicles/transit/README.md). Run from the repository root. Generated textures, Blender scenes and GLBs stay local.

```sh
p=tools/middles/stops
python3 tools/middles/landmarks/scale_print.py
for m in balcony platform steps cab_rank tram_platform overhead posts shelter broken_end west; do
    blender -b --factory-startup -P tools/vehicles/run_build.py -- "$p/make.py" "$m" || exit 1
done
python3 "$p/check.py"
for m in west platform_detail cab_rank tea stops broken_end; do
    blender -b --factory-startup -P tools/vehicles/run_build.py -- "$p/preview.py" "$m" || exit 1
done
```

The checker reads the exported triangles, normals and embedded maps. It compares the west assembly with each module and tests straight, level approaches using the largest dimensions across all seven cab bodies. It also tests the tram passage up to wheel contact. These checks exclude attachments, bank, turn and physics tolerances. Set DRAFT=1 or CLAY=1 for small inspection renders under /tmp.
