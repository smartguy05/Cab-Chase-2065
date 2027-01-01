# Rooms to fly through

Seven of the eight rooms that an alley goes straight through, as on the [asset list](../../content/assets.csv): `room_okafors-kitchen`, `room_ticket-hall`, `room_staff-canteen`, `room_paper-tiger-kitchens` and `room_tilted-ballroom`, and two that are not on it: the Arcade and the Lily House. The eighth, Behind the Falls, has no room but a broken main and a basin: `falls.py` writes `falls.glb` (`alley_falls_main`, `alley_falls_basin`). `rooms.glb` also holds one piece of hedge and one of lawn for the Maze.

[Kitchen](room_kitchen.jpg) · [Ticket hall](room_tickets.jpg) · [Canteen](room_canteen.jpg) · [Paper Tiger](room_tiger.jpg) · [Ballroom](room_ballroom.jpg) · [Arcade](room_arcade.jpg) · [Lily House](room_lilies.jpg)

- **Make them:** `blender -b -P tools/rooms/build.py` writes `rooms.glb`, `rooms.blend` and `people.json`. Pictures: `blender -b tools/rooms/rooms.blend -P tools/rooms/preview.py`.
- **`people.json`** holds for each room who sits, stands or dances where, the lights, and the plain boxes that a cab bumps into. The figures are those of the crowd in `tools/city_kit`.
- **Then:** `python3 tools/grey_district/rooms.py` puts them into the city, and `game/tools/import_vehicles.sh room_kitchen room_tickets room_canteen room_tiger room_ballroom room_arcade room_lilies alley_hedge alley_lawn` brings the models into Unreal.
- **Measures:** x to the right, y the way the cab flies, z up, in metres. The cab comes in at y = 0. The clear way at the narrowest is the last number in `ROOMS`.

## Hidden garages

`blender -b -P tools/rooms/dens.py` writes `dens.glb` and `dens.json`: five garages of the factions (`den_choir`, `den_velvet`, `den_plumbing`, `den_cousin`, `den_tidemark`), each with a door of two leaves that slide behind its front. `python3 tools/grey_district/hides.py` finds their places, and `game/tools/import_vehicles.sh den_choir den_choir_left den_choir_right` and so on brings them in.

## Walls of zigzags

`blender -b -P tools/rooms/zigzags.py` writes `zigzags.glb`: pieces of 10 × 10 m for seven zigzags and the Sideways Lift, two of each kind. `-- --picture FILE.png` also draws them all. `python3 tools/grey_district/streets.py` finds their places, and `game/tools/import_vehicles.sh alley_zig_boards_a` and so on brings them in.

## Landmarks of the Sump

`blender -b -P tools/rooms/sump.py` writes `sump.glb`: the fronts of the Department Store, the Picture House, the Car Park, ON AIR and the Sorting Office. The game hangs the lit signs on them. `game/tools/import_vehicles.sh alley_sump_store` and so on brings them in.

## Fronts of the stops

`blender -b -P tools/rooms/stops.py` writes `stops.glb`: 25 fronts of 16 m with a deck, one for each named stop that has no finished model, `landing` for passenger stops that had no building close by, and Roe's floating terrace. `python3 tools/grey_district/scenes.py` finds their places, and `game/tools/import_vehicles.sh alley_stop_florist` and so on brings them in.

## Landings of the market

`blender -b -P tools/rooms/market.py` writes `market.glb`: the landings of the upper stalls and the north gate. The stalls themselves come from [Tangle Market](../middles/market/README.md).

## Steel of the freight locks

`blender -b -P tools/rooms/locks.py` writes `locks.glb`: a piece of mast, a ring, the two gates and the wheels on top. `game/tools/import_vehicles.sh alley_lock_mast` and so on brings them in.

## Landmarks of the upper city

`blender -b -P tools/rooms/sights.py` writes `sights.glb`: the Whale, the Sundial, the Council Hall, the Dome, the Peacock Stairs, the Orangery, the Needle, the Golden Door, the Blank, the Promise, the Wheel, the Balance, the Kiss, the Plumb Line and the arm of the Woman with the Soap. `-- --picture FILE.png` also draws them. They look at their own −y. `python3 tools/grey_district/sights.py` finds their places and says what of them is solid, and `game/tools/import_vehicles.sh sight_whale` and so on brings them in.

## Rails of the freight lifts

`blender -b -P tools/rooms/lifts.py` writes `lifts.glb`: a piece of the two rails and the frame of a stop. The carriage and its doors come from `tools/middles/routes/`. `game/tools/import_vehicles.sh sight_lift_rail`, `sight_lift_stop`, `freight_lift` and `freight_door_L1` and so on bring them in.

## Frames of the lanes straight up and down

`blender -b -P tools/rooms/curtain.py` writes `curtain.glb`, the vault of the hiding place Behind the curtain. `game/tools/import_vehicles.sh sight_curtain` brings it in, and `tools/grey_district/curtain.py` says where it stands.

`blender -b -P tools/rooms/shafts.py` writes `shafts.glb`: 20 m of the four posts, a ring, the board over the way in, a foot and a top. `game/tools/import_vehicles.sh sight_shaft_posts` and so on brings them in. The lights and the words come from the game.

Everything is made by these scripts, without pictures or parts from elsewhere.
