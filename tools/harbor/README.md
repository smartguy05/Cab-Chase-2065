# The airship terminal

[From afar](terminal_far.png) · [The concourse](terminal_near.png) · [A gate](terminal_gate.png)

`terminal.py` models [The Long Goodbye](../../docs/world/districts/halo.md#the-long-goodbye), and `tools/grey_district/harbor.py` finds the place for its tower. The two ships, Meridian and Foundry, are Codex's, in `tools/vehicles/airships/`.

```sh
blender -b -noaudio --factory-startup --python-exit-code 1 -P terminal.py -- render
python3 ../grey_district/harbor.py
../../game/tools/import_vehicles.sh terminal airship_meridian airship_foundry
```

- Without `render` it makes only the model, in a few seconds.
- The origin is the middle of the tower's roof. Six gates stand 125 m from there, 10 m up. The pier of the first points along +X.
- Ships moor with their bow against a gate and their lowest point level with the roof.
- It is original work, with no pictures or fonts in it.
