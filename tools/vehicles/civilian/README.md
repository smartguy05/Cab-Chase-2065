# Civilian commuters

* **Pip** is a cheap two-seat runabout. A tall bubble, circular lamps and a cream cap make it easy to pick out in the Middles. The older green car in Shade has a replacement hatch, dented doors and rust below the vents.
* **Hearth** is a family saloon with squared shoulders and three vertical tail lamps on each side. The touring version carries two strapped cases on a roof rack.
* **Regent** carries executives across Glassline. A long smoked passenger compartment sits between two raised rear shoulders. Satin trim, a narrow rear light and a recessed grille distinguish it from the cabs. Fleet cars come in graphite and oxblood.

## Rebuild

Run from the repository root with Blender 5.3 on PATH.

```sh
p=tools/vehicles/civilian
for folder in "$p"/vehicles/*; do
    blender -b --factory-startup -P tools/vehicles/run_build.py -- "$p/build.py" "$folder" || exit 1
done
python3 tools/vehicles/check_vehicle.py "$p"
```

The output folder name selects the car and finish. Keep the neighbouring Highline, Civic and police helpers available. Generated Blender sources, paired GLBs and inspection renders stay local. See [the fleet sheet](civilian.jpg) for all six finishes.

Preserve both paint slots and their vertex colours on import. Lower panels collect dirt, vents leave oxide streaks and the older cars have scrapes through the primer. The Regent is kept cleaner. The fine bump effect is specific to Blender. The distant meshes omit mirrors, fittings and the individual scrapes. These drafts have no game spawn entries yet.

All six cars use the [working vehicle finish](../workshop_finish.py) and daylight inspection scene. Their close GLBs use a packed texture multiplied by vertex colours on both paint slots. The current Unreal material still needs support for this texture.
