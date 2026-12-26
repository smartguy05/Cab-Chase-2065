# Last Call cab parts • v01

Open Garage.jpg for the four example loadouts, interior inserts, Tick, seat covers, ornaments and signs. Equipment.jpg shows all 18 gadgets. Damage.jpg shows the damage controls applied together and three impound props.

## Using the assets

Blender coordinates use metres, +X forward and +Z up. The build scripts use Blender 5.3.1. The original seven full cab files remain unchanged. These are first-pass models for art and assembly review. Unreal materials, collisions, sockets, gameplay triggers, audio and particles are separate work.

- **damage/** contains alternate bodies with the stock signs removed. Use one in place of the original body. Set individual shape keys from 0 to 1. Front, rear, left, right, roof and underside each have Scuff, Dent and Breach. Use Scuff for paint loss, add Dent for deformation and enable Breach for exposed structure. Left and right also have LooseDoor. Brick takes shallower dents. The preview activates left, rear and roof together. Breach uses a projected torn-metal patch over the surface. There is no actual hole, destruction simulation, shattered glass or final bare-frame state. The overlays are designed for discrete switching at the endpoints. Review combinations for clipping.
- **signs/** contains the seven extracted stock signs in body space. Pair the matching GLB with the damage body at identity. For a replacement, use Beacon, Crown, Deco or the decoy instead of the stock sign. Sign faces are blank for runtime text. The seven JSON files give suggested mounting transforms for all gadgets and replacement signs in cab-local Blender space. Apply uniform scale, XYZ Euler degrees and translation. Arrays can contain paired placements. Each position is sampled from the body. The four pictured loadouts were reviewed in Blender. Some mounts share a location, and other combinations may need offsets or brackets.
- **cabin/** contains separate interior sets for mirror shots and story scenes. Existing outer shells have opaque windows and solid geometry. Use the interiors separately. Place Tick or an ornament with the cabin JSON coordinates. The mirror stem attaches to the implied ceiling. Seat covers are generic 62 cm inserts. Adjust their scale and position per cushion.
- **Tick** has an animated demonstration with Blink, Disapproval, Alarm and Speak controls. The phosphor emission pulses in Blender. Drive emission with the dialogue in engine. Use the GLB or Blender file for animation.
- **gear/** contains independent attachment models. The grapple's Extend60m control runs the cable end to 60 m along local +X. The wall clamp has Fold and the cushion has Deploy. The plate flipper has a half-turn animation. The other gear is static. Mirror or repeat as needed.
- **yard/** contains three static wrecks derived from the project's Highline traffic meshes with folded noses, impound clamps and striped bindings.
- **manifest.json** lists exported triangles, controls and animation counts. The cab body limit applies to the body alone. Budget mounted gear separately. Imports have not been tested in Unreal.

## Rebuilding

Use the original model folders alongside this directory and the project's vehicle runner. Rebuilding overwrites the selected outputs. From this folder, for example

```bash
export repo=$(git rev-parse --show-toplevel)
bash run.sh tick inside/wasp gear/grapple_line looks/dog marquee/deco yard/diadem
bash run.sh damage/wasp sockets fit/hackney
python3 validate.py
python3 catalog.py
```

The sockets pass reads all seven damage and sign pairs. The example pass expects the corresponding gear and sign files. Catalog generation uses Pillow and DejaVu Sans. GLBs are the primary exchange files. Each new model has an editable Blender file except the extracted signs, whose source is the original cab. FBX copies are included for interiors, gear, Tick, yard props, alternate signs and looks.

Original project work. Procedural Blender geometry by Codex, using the project's cab builders, original Hackney script and Highline traffic GLBs. See the original vehicle metadata for provenance. No external models, textures or commercial marks are included.
