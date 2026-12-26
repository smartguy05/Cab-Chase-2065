# Civic fleet

- **Pulse** is an ambulance for emergency transfers up from Shade. Its white isolation pod has a turquoise medical cross and split rear loading doors.
- **Baler** collects refuse below the Glassline. Rust runs down the compactor ribs and sludge streaks the rear packer. Salvaged panels and mint lights mark the repairs.
- **Loop** is a two-section commuter bus. A flexible waist lets the two blue passenger cabins take corners around the towers.
- **Deluge** fights fires on the outside of the towers. Twin pressure tanks feed a roof-mounted water cannon.
- **Gantry** repairs the lifts and lane lights. A folded yellow crane carries a suspended grab over an open work deck.

These are static traffic models. Equipment, articulation and warning lights are modelled in their travel positions. The builders share the section and export tools in the neighbouring highline pack. From the repository root run

```sh
for folder in tools/vehicles/civic/vehicles/*; do
    "${BLENDER:-blender}" -b --factory-startup -P tools/vehicles/run_build.py -- "$folder/build.py" "$folder"
done
python3 tools/vehicles/check_vehicle.py tools/vehicles/civic
```

Generated models and individual renders stay local.

## Finish and rendering

The GLBs use six material slots. Import vertex colours and multiply the base colour of `paint_second` by `COLOR_0` to retain the accent paint, metal fittings, dark guards and scuffed edges. Both distances use matte enamel and worn metal. The Blender materials also use procedural bump for fine pitting. That detail stays in Blender, while the GLBs carry roughness, metallic values and vertex colour. Only the glazing uses the glass material.

The inspection renders apply three light levels and a fine outline in Blender after export. The editable Blender scenes and GLBs retain the physical materials so the game can shade moving vehicles under its own lights. To reproduce the preview style in the game, use the engine's stepped lighting and outline passes.
