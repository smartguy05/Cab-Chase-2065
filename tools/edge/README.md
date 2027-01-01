# The edge of the city

[The wall](edge_wall.png) · [The shelf](edge_shelf.png) · [A pile](edge_pile.png)

`edge.py` models what stands where [the city ends](../../docs/world/city.md#the-edge-of-the-city): a length of wall, a corner tower, a fan, and two piles of wrecks. `ACabEdgeWall` in the game puts 200 lengths side by side.

```sh
blender -b -noaudio --factory-startup --python-exit-code 1 -P edge.py -- render
../../game/tools/import_vehicles.sh edge_wall edge_corner edge_fan edge_pile_a edge_pile_b
../../game/tools/import_city.sh gas
```

- It takes half a minute. The wrecks are this game's own vehicles from `tools/vehicles/`, bent and repainted, so there is no licence to check.
- +X points out of the city. The heights of the fans and of the shelf are in `edge.py`, and again in `CabEdgeWall.cpp` and `edge.fans_at_m`.
