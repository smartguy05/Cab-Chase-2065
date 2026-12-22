# Highline

**Lancet** is a Glassline courier's weekend sprint craft. Twin scarlet lances extend far beyond the cockpit and leave open air between their tips.

**Diadem** is a Halo private salon for passengers who want to look out without being seen. A long smoked-glass gallery floats visually between ivory shells edged in champagne gold.

**Vesper** carries Glassline club owners home after closing. Two tall violet rudders flare up from a broad swept delta, framing the tail light.

From the repository root, rebuild the pack with Blender on PATH or set BLENDER to its executable.

```sh
for folder in tools/vehicles/highline/vehicles/*; do
    "${BLENDER:-blender}" -b --factory-startup -P tools/vehicles/run_build.py -- "$folder/build.py" "$folder"
done
python3 tools/vehicles/check_vehicle.py tools/vehicles/highline
```

Keep highline.py alongside pack.json. Generated models and inspection renders stay local.
