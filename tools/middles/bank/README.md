# Middles Mutual Bank

[Tramway Cross](bank_shut.jpg) · [Ringing bell](bank_ringing.jpg) · [After the withdrawal](bank_open.jpg)

Mission 3 starts outside the branch at 17:30 in clear weather. The branch clock shows that time. Place one version at a time with the same transform. The origin is on the landing edge in front of the entrance. Blender uses metres, Z up, with the front facing −Y. Floor 465 is the map address.

| Local file | Contents | Triangles |
| --- | --- | ---: |
| shut.glb | Closed doors, dark beacons, bell at rest | 213,198 |
| ringing.glb | Closed doors, lit beacons, loopable StrikerAction | 213,198 |
| open.glb | Lit beacons, exposed socket, dropped deposit slips and 1.91 m between door leaves | 205,738 |
| bell.glb | Removable gong and striker in their mounted positions | 10,820 |

The open version assumes the twins already have the bell. For a carried prop, group the two bell nodes and move the group pivot to the gong centre at (1.881, 3.549, 2.489) in Blender. The door leaves have individual hinge pivots. The lobby is dressed for the view from the landing. The towers and scene lights belong to the previews.

These are close-up models. Runtime detail levels, collision, placement, state transitions and alarm audio remain to be implemented.

## Rebuild

From the repository root use Python with NumPy and Pillow, Blender 5.3 and DejaVu Serif Bold. Build the [Middles](../README.md) scene for the preview towers and [Last Call](../last_call/README.md) for its packed materials first. Keep middles.blend and last_call/last_call.blend in their respective folders. Generated maps, editable Blender scenes and GLBs stay local.

```sh
python3 tools/middles/bank/stone.py
for stage in build preview
do
    blender -b --factory-startup -P tools/vehicles/run_build.py -- "tools/middles/bank/$stage.py" || exit 1
done
python3 tools/middles/bank/check.py
```

Append a state name to the preview command to render one view. Set DRAFT=1 for a smaller preview in /tmp. Run the check after rendering all three full-size views.
