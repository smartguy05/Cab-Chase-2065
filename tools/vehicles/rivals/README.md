# Rival taxis

[See the four Middles liveries](rivals.jpg). These are traffic drafts for slot 8.

* Dart is a burnt orange fastback with a short boot and double horizontal tail lamps. Dart Jade has dents in both flanks and rust along its sills.
* Porterfield is a blue long-roof cab with twin round headlights, upright rear lamps and a luggage rack. Porterfield Ochre carries two strapped cases and shows heavier wear.

Both designs use blank warm lamps for the roof signs. They share the headlight material to stay within the six traffic slots. Add localised lettering separately in Unreal. Import the packed paint texture and multiply it by vertex colour on both paint materials. The distant models keep the signs and replace the checks with a solid band.

## Rebuild

Run from the repository root with Blender 5.3 and the adjacent vehicle helpers available.

```sh
p=tools/vehicles/rivals
for folder in "$p"/vehicles/*; do
    blender -b --factory-startup -P tools/vehicles/run_build.py -- "$p/build.py" "$folder" || exit 1
done
python3 tools/vehicles/check_vehicle.py "$p"
```

Each folder receives an editable Blender scene, two GLBs and three daylight views. Generated files stay local. The pack does not change traffic spawning or the player cab roster.
