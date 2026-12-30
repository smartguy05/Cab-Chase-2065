# Route models

[Freight lift](route_freight_lift.jpg) · [Shutters closed](route_closed.jpg) · [Lane frame](route_signs.jpg) · [District signs](route_districts.jpg) · [Commerce Ramp](route_bend.jpg) · [Full spiral](route_ramp.jpg) · [Service spine](route_shaft.jpg) · [Overflow](route_overflow.jpg) · [The Drop](route_drop.jpg)

The 13 editable Blender scenes and matching GLBs use metres and Z up. Vehicles, towers, fog and inspection lights appear only in the previews. Unreal placement, collisions, distance switching, animation and gameplay triggers remain separate work.

## Placement

- **freight_lift** faces −Y. Its origin is at the front of the deck. Back in to (0, 5.7, 0.15) with the nose facing out. The opening measures 14 × 10 m and the deck is 12 m deep. Keep all six shutter nodes separate. They export open. Move the X translations of Door L1 through R3 to zero to close them. The closed preview also turns the Clear lamps red.
- **signs** is a parts library. Select individual nodes from the display layout. The frame sits at the centre of a 12 × 8 m lane and faces −Y. Place edge lights every 25 m, arrows every 100 m and advance signs 150 m before the junction. Use Flow and Closed as alternative signals. Keep projected markers free of collision. Each End node carries its district ID.
- **ramp_** followed by a route ID identifies a whole spiral. Place it at the first point returned by map_shapes.path_of with no extra rotation. The geometry already includes each direction's approach height. Keep the repeated vanes and arrows instanced. The five routes are Gate Nine, Commerce, Sunset, Cooper’s and Low.
- **Shaft sections** stack every 35 m with the origin on the centreline at the bottom. Sides 0 through 3 face the bore from +Y, −X, −Y and +X respectively. Omit panels at entrances and trim the final section to length. Match those cuts on the corresponding _simple mesh. Overflow includes grilles and requires separate water effects.

| Section | Clear width | Detailed triangles | Distance triangles |
| --- | ---: | ---: | ---: |
| service_spine | 12 m | 50,384 | 1,008 |
| overflow | 60 m | 183,200 | 5,040 |
| drop | 160 m | 424,240 | 28,416 |

## Rebuild and check

Use Blender 5.3, DejaVu Sans Bold and Serif Bold, Python with NumPy and Pillow, the [Middles skyline](../README.md) and all seven cab body GLBs. Run from the repository root. Generated maps, scenes and GLBs stay local.

```sh
p=tools/middles/routes
python3 tools/middles/landmarks/scale_print.py
for m in freight_lift signs service_spine service_spine_simple overflow overflow_simple drop drop_simple ramp_GLA_XX_L030 ramp_MID_XX_L036 ramp_MID_XX_L037 ramp_SHA_XX_L028 ramp_SHA_XX_L029; do
    blender -b --factory-startup -P tools/vehicles/run_build.py -- "$p/make.py" "$m" || exit 1
done
python3 "$p/check.py"
for shot in freight_lift closed signs districts bend ramp shaft overflow drop; do
    blender -b --factory-startup -P tools/vehicles/run_build.py -- "$p/preview.py" "$shot" || exit 1
done
```

Set DRAFT=1 or CLAY=1 on a preview command for a small review image in /tmp. The checker reads the exported meshes, tests packed textures and face normals, checks cab clearance and district coverage, and compares shaft dimensions and ramp marker positions with the expected geometry.
