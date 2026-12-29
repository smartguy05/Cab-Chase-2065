# Noodle Heights first kit

[Daylight](day.jpg) · [Night](night.jpg) · [Smog](smog.jpg) · [Corner](corner.jpg) · [Whole tower](tower.jpg)

The Hackney passes a cookshop landing at floor 455. All three lighting studies use the same viewpoint and geometry. The surrounding buildings, Hackney, kitchen steam, fog and practical lights are preview scenery.

## Assembly

Use metres, Z up. The corner of the building at the boarding floor is the shared origin. Join tower.glb and corner.glb at identity. The corner fills six openings in the tower. For distant views replace both assemblies with tower_simple.glb. The simplified tower preserves lit window locations and the neon shop marker. The full tower uses shared meshes and has detailed frontage around the boarding floor. Profile it before populating a whole district.

The 23 separate modules use 4 m frontage bays and a 3.5 m storey. Fronts face −Y. Snap floor pieces at the wall centre of each bay. The elbow starts at the corner. Cloth is static. The two washing variants, three apartment fronts and cookshop fittings can be mixed independently. Keep UVs, the embedded wear texture, emission and two-sided cloth on import.

The check uses an existing grey district envelope near map coordinates (−395.45, −432.5). A sample origin of (−383.455, −443.5, 1592.65) accommodates the plinth and projecting lamps. This is a fit test only. The district and game have no placement changes or new collision.

## Rebuild

Run from the repository root using Blender 5.3 with the existing Hackney GLB available. The editable scene and GLBs stay local.

```sh
for stage in build overview preview
do
    blender -b --factory-startup -P tools/vehicles/run_build.py -- "tools/middles/$stage.py" || exit 1
done
python3 tools/grey_district/build.py noodle_heights
python3 tools/middles/check.py
```
