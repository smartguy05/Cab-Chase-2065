# Police flight division

* **Wrench** patrols shoulder to shoulder with the suspect. A white arm carries a rectangular scanner over the starboard rail. An armoured push bar and two upright rear lamps frame a short square body. Varga gets brass armour markings and a loudhailer.
* **Snake** makes a single fast interception. A long spear of white armour runs back to two swept fins flanking a dark canopy. Tolliver carries a vermilion flash, visible from below during the warning roll.
* **Drip** searches recesses. One gimballed lens fills the face of a flattened drop suspended under a broad blue beacon. The red bar at the back tells you when it looks away.

## Rebuild and check

From the repository root, with Blender 5.3 on PATH, run

```sh
p=tools/vehicles/police
for unit in wrench snake drip wrench_varga snake_tolliver wrench_damaged snake_damaged drip_damaged
do
    blender -b --factory-startup -P tools/vehicles/run_build.py -- "$p/build.py" "$p/vehicles/$unit" || exit 1
done
python3 "$p/check.py"
```

Each output directory holds the editable Blender file, close and distant GLBs, and three inspection renders. The directory name selects the finish. Generated files stay local, as in the Civic fleet.

Police use the dimensions in `content/tuning.json`, including the small drone. The checker applies the traffic triangle and material budgets to both levels. The Blender exporter also tests for detached parts.

Keep vertex colours on import. Enamel, trim, abrasion, markings and impact stains use `COLOR_0` on both `paint_main` and `paint_second`. Matte paint, muted light output and smoked glazing use glTF material properties. Close models multiply a packed road film texture by vertex colour on both paint slots. Import UVs and sample the texture to retain the fine wear. Inspection renders use the shared daylight scene. Each damaged unit has a crushed front corner. From behind, damaged Wrench has a crushed tailgate and one dead lamp. Damaged Snake has a folded fin and a broken light strip. See the [chase views](../chase.jpg). The lights, scanner and loudhailer are static. These assets still need an Unreal police import path and gameplay hookup.

## Police equipment

[All nine equipment variants](equipment/equipment.jpg) · [Patrol sweep](equipment/patrol.mp4)

The equipment uses metres with +X forward. The camera and searchlight use the swivel centre as their origin. The camera's wall plate sits 0.475 m behind it. Play Pan and Tilt together for a six-second patrol sweep or drive the pivots from a target. The camera comes in blue idle and red detected states.

The searchlight includes a 20° spot with a 120 m range. The translucent beam uses vertex alpha on the Beam assembly. Keep it separate from collision. In Unreal, limit its length at obstructions and scale the mounting hardware for the small Drip drone. The sweep is a demonstration. Placement, tracking, sight logic and state switching still need engine integration.

The gate origin is the centre of the opening. Face +X toward approaching traffic. Use the 12 m or 16 m gate according to the route width. Both are 8 m high inside. The Curtain is a separate translucent mesh. Only the frame needs collision. The three state exports change the overhead symbols and side lamps with the scan colour.

Rebuild from the repository root with Blender 5.3. The optional motion commands use FFmpeg.

```sh
p=tools/vehicles/police/equipment
blender -b --factory-startup -P tools/vehicles/run_build.py -- "$p/build.py"
python3 "$p/check.py"
blender -b --factory-startup -P tools/vehicles/run_build.py -- "$p/build.py" searchlight camera_idle --motion
ffmpeg -framerate 8 -i "$p/view_searchlight_%02d.png" -framerate 8 -i "$p/view_camera_idle_%02d.png" -filter_complex hstack -pix_fmt yuv420p -crf 17 -movflags +faststart "$p/patrol.mp4"
```
