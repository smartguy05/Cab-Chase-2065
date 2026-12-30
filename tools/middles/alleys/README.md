# Shortcut models

[Chute intake](alley_chute.jpg) · [Compactor](alley_closed.jpg) · [Cat Door](alley_cat.jpg) · [Standard slot](alley_slot.jpg) · [Fishmonger's Fork](alley_fish.jpg) · [Boiler Fork](alley_boiler.jpg) · [Three Smiles](alley_smiles.jpg) · [Maze marker](alley_maze.jpg) · [Laundry Line](alley_washing.jpg) · [Stall Run](alley_market.jpg)

Fourteen editable Blender assemblies with matching GLBs. Models use metres with Z up. Local +Y follows travel, with the origin at the centre of the entrance unless noted. The inspection scenes add cabs, towers and lighting. These are modular art assets. Unreal placement, collision, moving parts, cloth response and distance meshes remain separate work.

## Chutes

Rotate +Y down the route slope. Use **rim** at the mouth, then repeat **duct** every 10 m and trim the last section. Allow 1 m along the route for each **press** and reserve 9.1 m on either side of the centreline for its cylinders. Keep the 5 × 5 m opening clear. The exploded preview shows the mechanism outside the building.

Both jaw nodes export open. Move Jaw L from X = −2.86 and Jaw R from X = 2.86 to zero for the closed pose. The ten tooth pairs leave a 5 mm seam. The map calls for 5 seconds open and 3 shut. The linen chute uses the liner alone.

## Slots and forks

- **cat** and **slot** have 1.8 m and 2.2 m pinch points respectively. Keep the Gauge at the entrance and repeat the two liner nodes at 8 m intervals. The Wasp fits upright. Other cab bodies exceed 2.2 m upright. Sideways clearance depends on vehicle height and attitude.
- **fish** and **boiler** each supply one 7 m portal and a separate Signal node. Instance twice. Blue leads to the chute, white to the cold store. Green leads out of Boiler Fork, red to the boiler. Override the signal material on the blind branch as in preview.py. Place **shutter** at the far end of that branch. The previews shorten the blind branches for inspection.
- **smiles** is one 105 m tall advert. Use three copies. Keep the Backing and Gold cap on the blind branch only. Use the other two as non-colliding light displays at the through routes. Align to the map's 8 m passages when placed.
- **maze** sits on its base. Place the clipped cone beside the private dead end, outside the 7 m passage.

## Laundry and market

Repeat **balcony** along +Y every 6 m. The hard walls maintain a 6 m passage. **washing** has a cord and five individual pieces of washing. The origin is the low point of the cord. **market** has left and right 5.4 m awnings with scalloped hems. **festoon** hangs above the stalls. Treat fabric and its lightweight supports as soft obstacles. Keep hard wall collision separate.

## Rebuild

Run from the repository root with Blender 5.3, DejaVu Sans and Serif Bold, Python, NumPy and Pillow. The previews use the [Middles skyline](../README.md) and Wasp and Hackney GLBs. The checker uses all seven cab bodies. Textures, Blender files and GLBs stay local.

```sh
p=tools/middles/alleys
python3 tools/middles/landmarks/scale_print.py
for m in rim duct press cat slot fish boiler shutter smiles maze washing market balcony festoon; do
    blender -b --factory-startup -P tools/vehicles/run_build.py -- "$p/make.py" "$m" || exit 1
done
python3 "$p/check.py"
for s in chute closed cat slot fish boiler smiles maze washing market; do
    blender -b --factory-startup -P tools/vehicles/run_build.py -- "$p/preview.py" "$s" || exit 1
done
```

Set DRAFT=1 or CLAY=1 for smaller previews in /tmp. The checker reads exported geometry, packed maps, normals, cab dimensions, clear openings, the closed jaw seam and the gold overlay.

## Chimneys, zigzags, closing gaps and side streets

[Back Stairs](alley_stairs.jpg) · [Cooling Fins](alley_fins.jpg) · [Rope Walk](alley_rope.jpg) · [Drift corner](alley_corner.jpg) · [Loading Bay](alley_loading.jpg) · [Doors closed](alley_shut.jpg) · [Strainer](alley_strainer.jpg)

[Promenade](alley_halo.jpg) · [Marble Street](alley_glassline.jpg) · [Kettle Cut](alley_kettle.jpg) · [Valve Street](alley_shade.jpg) · [Shoe Lane](alley_sump.jpg)

These 16 additional assemblies share the units, local build dependencies and review settings above. They are reusable modules and selected route examples. Unique moving trams, revolving doors and other location-specific mechanics still need game implementation.

| Stems | Placement |
| --- | --- |
| stairs, signal, fins | Centre on the vertical leg and stack at 17.5 m intervals. Align the cab's long axis with Y. The bore clears 5 m across X and 10 m across Y. Gallery braces seat into the deck above. Omit end walls where a route connects and trim partial sections. |
| rope, vault, drum | Place at the first map vertex of Rope Walk, Vault Alley or Drum Alley with no rotation. Each assembly has four pairs of side walls. The three bends and gradients are baked into the geometry. Keep both sides together to preserve 12 m between the rails. |
| loading, velvet | Four-metre opening. Each panel slides 2 m along X into a side pocket. Zero both Slide translations to close. |
| deposit, strainer | Four-metre delivery shutter and five-metre filter rake. Reserve space through Z = 15.14 m. Move Vertical from Z = 10.14 to zero to close. |
| halo, glassline, kettle, broom, shade, sump | Each pair spans Y = −10 to +10. Repeat at 20 m intervals, leaving the centre clear. Allow room below the lowest walkways for their stays. Separate the two Block nodes to dress wider streets. Steam is a preview effect. |

Gates export open with green lamps. Override the Clear material to show the warning phase. Read the cycle from the placed route's cycle_s in routes.json. Loading Bay uses 5 s open and 5 s closed, Night Deposit and the Strainer use 6 and 5, and the Velvet Rope uses 6 and 4. The inspection cameras show static poses. The checker tests the travel envelope against each housing.

Run from the repository root after preparing the materials and cab models above.

```sh
p=tools/middles/alleys
for m in stairs signal fins rope vault drum loading deposit velvet strainer halo glassline kettle broom shade sump; do
    blender -b --factory-startup -P tools/vehicles/run_build.py -- "$p/streets.py" "$m" || exit 1
done
python3 "$p/check_streets.py"
for s in stairs fins rope corner loading shut strainer halo glassline kettle shade sump; do
    blender -b --factory-startup -P tools/vehicles/run_build.py -- "$p/preview.py" "$s" || exit 1
done
```

## Pipeworks and hiding places

[Big Pipe](alley_big_pipe.jpg) · [Intake](alley_throat.jpg) · [Dead Letter Drain](alley_dead_letter.jpg) · [Parking towers](alley_towers.jpg) · [Soup Street](alley_soup.jpg) · [Bays](alley_inside.jpg)

[Inspection gantry](alley_gantry.jpg) · [Signal gantry](alley_signal_deck.jpg) · [Window cradle](alley_cradle.jpg) · [Inside the O](alley_letter_o.jpg) · [Platform canopy](alley_canopy.jpg) · [Laundry ledge](alley_laundry_shelf.jpg) · [Grille](alley_grille.jpg) · [Burst main](alley_burst.jpg)

These 15 Blender and GLB assemblies use metres, Z up. Place the tunnels at their first map vertex, with no additional rotation. The inlet, header and individual tube legs are separate nodes. Keep the joints aligned. The final Big Pipe elbow has extra headroom to maintain lateral clearance across the change in gradient.

| File stem | Map line |
| --- | --- |
| big_pipe | SHA_PW_A01, from chute 7 |
| dead_letter | SUM_OF_A06 |
| overflow_link | SHA_XX_L040 |
| pool_link | SUM_OF_L002 |

**Parking.** Use soup for the Middles, shareholder for Glassline and carriage for Halo. The floor origin is at the only opening. Back in along +Y, facing −Y, and climb in the court at Y = 5.6. The eight deck heights are Z = 0 to 35 in steps of 5. Shift sideways in the court to X = −10, −6, −2, 2, 6 or 10, then back into the bay to Y = 15.44. Hover 0.16 m above the deck. The parked vehicles appear only in the review scene.

**Ledges.** The six common decks measure 12 × 6 m with a local origin at the front edge. Approach along +Y with the cab aligned along X, targeting (0, 2.83, 0.16). Attach brackets at the rear or connect the cradle cables to overhead supports. The laundry and signals are static.

**Vents.** Set the cab base at (0, 0, 1.36) over the outlet, aligned along X. The burst preview adds steam. The GLBs contain the physical fittings only. Hiding triggers, steam damage, live effects, collision, distance meshes and Unreal placement remain separate work.

Use the build dependencies described above, then run from the repository root.

```sh
p=tools/middles/alleys
for m in big_pipe dead_letter overflow_link pool_link soup shareholder carriage gantry signal_deck cradle letter_o canopy laundry_shelf grille burst; do
    blender -b --factory-startup -P tools/vehicles/run_build.py -- "$p/hideouts.py" "$m" || exit 1
done
python3 "$p/check_hideouts.py"
for s in big_pipe throat dead_letter towers soup inside gantry signal_deck cradle letter_o canopy laundry_shelf grille burst; do
    blender -b --factory-startup -P tools/vehicles/run_build.py -- "$p/preview.py" "$s" || exit 1
done
```

The checker uses the combined bounds of the seven cab bodies for landing and parking. It tests straight travel through each tube leg and the central width of the two race pipes. A full-speed flight through the joins still needs testing in the engine.

## Respray booth and street props

[Vic’s Panels and Paint](alley_vic.jpg) · [Pipe Dreams Bodywork](alley_dreams.jpg) · [Inside the spray bay](alley_sprayer.jpg) · [All 13 signs](alley_shop_signs.jpg)

[All 20 props](alley_clutter.jpg) · [Delivery bikes](alley_bikes.jpg) · [Market seating](alley_garden.jpg) · [Workshop tools](alley_workbench.jpg) · [Rooftop equipment](alley_roof.jpg)

Three Blender scenes and GLBs contain one shared booth, 13 separately selectable signs and 20 individual props. The map includes two shops each in Halo and the Sump in addition to the original nine. The preview light colours and parked cabs are scene dressing.

- **booth** faces −Y. Back a cab along +Y to (0, 5.54, 0.255). The Turntable node pivots at its centre. With the cab aligned along Y, slide Spray 1 and Spray -1 between Y = 1.84 and 10.94. Park both at 10.94 before rotating. The front apron projects 2.42 m ahead of the entrance.
- **shop_signs** uses the respray booth IDs from content/map/places.json as node names. Select one node and replace its display translation with (0, −0.863, 7.68) relative to the booth. Leave its rotation unchanged.
- **clutter** contains the bicycles, bins, crates, flowers, fern, seating, extractor, louvre, receiver, aerial, paint pail, compressor, tool chest, safety cone and work lamp. Each prop has its own pivot near its base. Replace the grid translations when placing individual meshes. The whole library is about 130,000 triangles. Select only the props required for a scene.

The checker compares all sign IDs with the map and checks the prop origins, approach and rotation using the combined bounds of all seven cab bodies. The carriage positions and turntable are static in the exports. Paint effects, cycling controls, gameplay eligibility, collision and placement in Unreal remain separate work.

Run from the repository root with the same dependencies as the other alley kits.

```sh
p=tools/middles/alleys
for m in booth shop_signs clutter; do
    blender -b --factory-startup -P tools/vehicles/run_build.py -- "$p/workshop.py" "$m" || exit 1
done
python3 "$p/check_workshop.py"
for s in vic dreams sprayer shop_signs clutter bikes garden workbench roof; do
    blender -b --factory-startup -P tools/vehicles/run_build.py -- "$p/preview.py" "$s" || exit 1
done
```
