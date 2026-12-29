# Tangle Market

[North gate](market_gate.jpg) · [Rope Walk approach](market_lane.jpg) · [Watch detail](market_watch.jpg)

| Counter studies | Standalone models |
| --- | --- |
| [Second Hand and Melon Club](market_front.jpg) | watches.glb and fruit.glb |
| [Night Light and Seven Spices](market_light.jpg) | lamps.glb and spices.glb |
| [Blue Fin and Kiln Nine](market_landing.jpg) | fish.glb and pots.glb |
| [Stem & Leaf and Short Wave](market_salvage.jpg) | flowers.glb and radios.glb |

The local market.blend and market.glb assemble one demonstration tier with gate.glb, eight shops and overhead cables. The scene has 1,596,334 triangles. The gate faces −Y in Blender and the approach runs along +Y. Each individual stall faces −Y with the origin at deck height, centred on the counter line. Each has separate deck, awning and stock meshes. Attach the four hanger ends at 8 m to the local rig when placing individually. The long cables extend to the edge of the assembly for connection to the surrounding buildings.

Use the separate assets for the [district](../../../docs/world/districts/middles.md). The north gate belongs on floor 460 and the upper stalls on 485. The additional tiers, towers and practical lights in the renders are preview scenery. The paired views rearrange the stalls for inspection. The watch counter holds 41 watches and a sold ticket for Mission 1. The gate points towards chute 7 for Mission 3.

These are static close-up models. Sway, collision, distance meshes and in-game placement remain pending. The measured 12.07 m clear width is for the centred straight approach between heights 0 and 4.5 m in the combined file.

## Build

Use Blender 5.3, DejaVu Serif Bold, Python with Pillow and NumPy, and the local [Last Call](../last_call/README.md) and [Middles](../README.md) scenes for materials and preview towers. Run from the repository root. Generated maps, Blender and GLB files stay local.

```sh
python3 tools/middles/market/canvas.py
for stage in build preview
do
    blender -b --factory-startup -P tools/vehicles/run_build.py -- "tools/middles/market/$stage.py" || exit 1
done
python3 tools/middles/market/check.py
```

Append gate, lane, front, light, landing, salvage or watch to the preview command for a single shot. DRAFT=1 writes smaller studies to /tmp. Use check.py --geometry to skip the JPEG checks.
