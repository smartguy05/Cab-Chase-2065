# Haulage and tramways

**Span** is a low deck carrier built around the gap between its two lift assemblies. The cab wraps around a raked windscreen above the forward lift. Paired intake stacks, mirrors and a roof cooler break up the cab profile. Guard rails protect four circular lift ducts beneath the deck. An emissive rim wraps each duct so the lift is visible in [rear views](../chase.jpg). A striped crash bar, recessed towing plate and tall corner lamps identify the stern from below. Six interchangeable loads serve the six Glassline and Middles districts.

**Meridian** runs in permanently joined pairs under a single track. Rounded ends, arched window frames, brass rubbing strips, deep red lower panels, suspended wheel sets and a concertina joint distinguish it from free-flying buses. The damaged Line 9 version is a static wreck with a buckled side, failing suspension and corroded panels.

[First draft and revision](comparison.jpg) · [Carrier and loads](span.jpg) · [Longboat underneath](clearance.jpg) · [Trams](meridian.jpg)

## Build from the repository root

Use Blender 5.3 and the neighbouring Civic, Highline, police and working-vehicle helpers.

```sh
p=tools/vehicles/transit
for folder in "$p"/vehicles/*; do
    blender -b --factory-startup -P tools/vehicles/run_build.py -- "$p/build.py" "$folder" || exit 1
done
python3 tools/vehicles/check_vehicle.py "$p"
blender -b --factory-startup -P tools/vehicles/run_build.py -- "$p/clearance.py"
```

Each directory receives the editable assembly, close and distant GLBs and three inspection views. These generated files stay local. The detailed paint slots multiply vertex colours by a packed surface texture. Unreal's current vehicle shader still needs that texture input.

The six loaded Span directories also contain `load.glb` and `load_simple.glb`. To swap cargo, attach either load to the empty Span at the same origin with identity rotation and scale. The pallet is part of the load. Each assembled vehicle already includes its load.

The detailed assembly leaves a centred opening of 8.90 m at the bottom 40 cm of the vehicle. The simplified housings leave 8.61 m. The clearance test compares the seven cab body bounds against the lift assemblies in straight, centred flight. It renders the Longboat with a 30 cm gap below the lift housings. Turning, collision volumes, convoy spawns and hiding still need testing in Unreal. The current police code checks giant freighters for hiding.

Meridian is a rigid two-car mesh. The overhead track, route text, suspension animation and game placement are separate work. Keep `meridian_wreck` out of live traffic. It uses the traffic mesh budget for validation and has unlit lamps.
