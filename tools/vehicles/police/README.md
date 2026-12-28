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

Keep vertex colours on import. Enamel, trim, abrasion, markings and impact stains use `COLOR_0` on both `paint_main` and `paint_second`. Matte paint, muted light output and smoked glazing use glTF material properties. Fine surface grain is specific to Blender. The inspection renders use diffuse hangar lighting and a shadow floor added after export. Each damaged unit has a crushed front corner. The lights, scanner and loudhailer are static. These assets still need an Unreal police import path and gameplay hookup.
