# Hidden things

[The four models](finds.jpg): nodding dog, missing cat, old street sign and pirate booster, for four of the seven sets of [hidden things](../../docs/gameplay/exploration-and-progress.md#hidden-things).

They are made from simple shapes by one script, in metres, Z up, facing −Y. The origin is where they stand. The sign's origin is where it meets its wall. The dog and the cat are about a metre tall, or nobody would see them from a cab. The letters on the sign are Blender's own font, which is free for any use.

```sh
blender -b --factory-startup -P tools/finds/build.py
```

Then, from `game/`: `tools/import_city.sh find_dog find_cat find_sign find_booster`.

Where they are in the grey city is worked out by [`finds.py`](../grey_district/finds.py). Run it alone after moving one on the map, which takes 6 seconds. Building the city runs it too.
