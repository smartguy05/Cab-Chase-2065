# Commercial traffic

* **Kettle** brings hot lunches to high-rise loading docks. Its curved insulated van body has a side hatch, an offset flue and a split rear door. Both serving hatches leave a 1.65 × 0.72 m area clear for translated names. Centre decals at x = −0.75, y = ±1.22, z = 1.64 m in Blender coordinates, facing outward. The Shade refit carries a larger stove and an improvised exhaust.
* **Skip** is a narrow delivery bike. A helmeted rider leans over a single steering fork, with an insulated food carrier behind the seat. The Shade bike carries extra panniers and a salvaged front shield.
* **Trestle** is a cab-over box truck. A narrow offset driver's cab leaves room for a separate power plant. The tall rear shutter sits above a folding tail lift and two ringed thrust ducts. See the [chase views](../chase.jpg). The Shade operator has patched the box and added external bracing.

[Compare standard and Shade versions](commercial.jpg)

## Rebuild

Run from the project root with Blender 5.3 on PATH.

```sh
p=tools/vehicles/commercial
for folder in "$p"/vehicles/*; do
    blender -b --factory-startup -P tools/vehicles/run_build.py -- "$p/build.py" "$folder" || exit 1
done
python3 tools/vehicles/check_vehicle.py "$p"
```

The directory name selects the design. Each folder receives a Blender file, near and distant GLBs and three inspection renders. These outputs stay local. The scripts share the Civic, Highline and police modelling helpers, plus the [dent and rust treatment](../patina.py) used on the green Pip.

Shade versions have extra hardware, warmer lift lights and damaged sheet metal. The close meshes carry dents and corrosion around impact sites, panel edges and fittings. Keep vertex colours on both paint slots when importing. The distant models retain the larger hardware and colour changes. The rider is static. Company text, rider animation and Unreal traffic integration are outside these model files.

## Surface detail

Use [the comparison sheet](comparison.jpg) to review these vehicles against the first pass. The new inspection scene uses daylight. The ground and sun are excluded from the exported assets.

Each close GLB embeds a 1024-pixel tile of rain streaks, pitting and scratches. Multiply the base colour texture by vertex colour on both paint slots. [The shared finish script](../workshop_finish.py) packs the image into the Blender file too. The current Unreal vehicle material reads colour factors and vertex colours only. It will need a texture sample before the fine detail can appear in the game.
