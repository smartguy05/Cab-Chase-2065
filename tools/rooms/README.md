# Rooms to fly through

Seven of the eight rooms that an alley goes straight through, as on the [asset list](../../content/assets.csv): `room_okafors-kitchen`, `room_ticket-hall`, `room_staff-canteen`, `room_paper-tiger-kitchens` and `room_tilted-ballroom`, and two that are not on it: the Arcade and the Lily House. The eighth, Behind the Falls, has no room but a broken main and a basin: `falls.py` writes `falls.glb` (`alley_falls_main`, `alley_falls_basin`). `rooms.glb` also holds one piece of hedge and one of lawn for the Maze.

[Kitchen](room_kitchen.jpg) · [Ticket hall](room_tickets.jpg) · [Canteen](room_canteen.jpg) · [Paper Tiger](room_tiger.jpg) · [Ballroom](room_ballroom.jpg) · [Arcade](room_arcade.jpg) · [Lily House](room_lilies.jpg)

- **Make them:** `blender -b -P tools/rooms/build.py` writes `rooms.glb`, `rooms.blend` and `people.json`. Pictures: `blender -b tools/rooms/rooms.blend -P tools/rooms/preview.py`.
- **`people.json`** holds for each room who sits, stands or dances where, the lights, and the plain boxes that a cab bumps into. The figures are those of the crowd in `tools/city_kit`.
- **Then:** `python3 tools/grey_district/rooms.py` puts them into the city, and `game/tools/import_vehicles.sh room_kitchen room_tickets room_canteen room_tiger room_ballroom room_arcade room_lilies alley_hedge alley_lawn` brings the models into Unreal.
- **Measures:** x to the right, y the way the cab flies, z up, in metres. The cab comes in at y = 0. The clear way at the narrowest is the last number in `ROOMS`.

## Hidden garages

`blender -b -P tools/rooms/dens.py` writes `dens.glb` and `dens.json`: five garages of the factions (`den_choir`, `den_velvet`, `den_plumbing`, `den_cousin`, `den_tidemark`), each with a door of two leaves that slide behind its front. `python3 tools/grey_district/hides.py` finds their places, and `game/tools/import_vehicles.sh den_choir den_choir_left den_choir_right` and so on brings them in.

Everything is made by these scripts, without pictures or parts from elsewhere.
