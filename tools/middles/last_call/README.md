# Last Call Cabs

[Workshop](garage.jpg) · [Dispatch](office.jpg) · [Bookcase](shelf.jpg) · [Desk detail](detail.jpg) · [Clay study](detail_clay.jpg) · [Empty hook](hook.jpg) · [Fare key](drawer.jpg) · [Shopfront](front.jpg)

Use last_call.glb for the complete location. The two parts garage.glb and office.glb also fit together at identity. The combined scene has 775,842 triangles. Blender coordinates are in metres with Z up and the shop facing −Y. The service pad is centred at the origin. The office is behind the workshop. Its key board has 98 hooks, with the third row's twelfth hook left bare. The drawer and handset are separate objects.

The build checks a clear cylinder out to 4.46 m from the centre between 0.25 and 3.6 m above the floor. The cab check uses conservative per-material bounds with the cab origin 0.43 m above the floor. It covers the seven base bodies. Accessories and approach paths still need in-game checks.

The office, bookcase, desk, key, drawer and counter views are 3200 × 2000. The original workshop view is retained. The 2K timber, alloy, fabric and enamel maps include tangent-space normals and packed roughness and metallic channels. The print atlas carries the labels, receipts, ledger and signs. A separate keepsakes atlas contains the cab drawing and two notes. These are set dressing. The bookcase and desk use a fixed random seed so the leaning binders, leaves and loose sheets keep their places across builds. The key wall accounts for 396,916 triangles, including the individual blade cuts, split rings and hardware. Treat this as a close-up master. Profile it and prepare a lower-detail version for gameplay before placing it throughout the city.

The turned parts, swept tubes and key profiles come from forms.py. The telephone dial and the cabinet labels use different techniques. The numerals on the dial are mesh lettering, and the file labels use the print atlas. Run preview.py with CLAY=1 to check forms under raking light. DRAFT=1 writes smaller previews to /tmp. The default render list preserves the approved workshop JPEG.

The Hackney, surrounding towers and lighting are preview scenery. The models are static, with open window frames. Game placement, collision and interactions are pending.

## Rebuild

Run from the repository root with NumPy, Pillow, DejaVu and Lato installed under /usr/share/fonts/truetype, Blender 5.3, tools/middles/middles.blend and the seven local cab body GLBs. The editable last_call.blend and the exports stay local.

```sh
python3 tools/middles/last_call/textures.py
for stage in build preview
do
    blender -b --factory-startup -P tools/vehicles/run_build.py -- "tools/middles/last_call/$stage.py" || exit 1
done
CLAY=1 blender -b --factory-startup -P tools/vehicles/run_build.py -- tools/middles/last_call/preview.py detail
python3 tools/middles/last_call/check.py
```
