# Cab Chase 2165 park kit

[Daylight preview](plants.jpg) · [GLB library](plants.glb) · [Editable Blender library](plants.blend)

Each piece is one mesh in metres, Z up, facing −Y. Replace the row translations when placing meshes. Origins are at bottom centre. Both wall pieces have their backs at Y = 0. Ivy hangs from Z = 0 to −6 m. The planter origin aligns with the lowest trailing foliage. The preview walls and ground are separate from the library.

| Piece | Triangles |
| --- | ---: |
| Oak | 1,164 |
| Cherry | 1,044 |
| Poplar | 794 |
| Cloud pine | 1,044 |
| Palm | 828 |
| Hedge | 296 |
| Shrub | 324 |
| Flower bed | 624 |
| Meadow tuft | 288 |
| Ivy | 750 |
| Balcony planter | 478 |
| Park bench | 228 |
| Park lamp | 224 |
| Fountain | 884 |
| Bandstand | 1,458 |
| **Total** | **10,428** |

## Rebuild

From the repository root with Blender 5.3 and Python 3, run

```sh
blender -b --factory-startup -t 6 -P tools/vehicles/run_build.py -- tools/greenery/build.py
python3 tools/greenery/check.py
```

The build writes both libraries and the 1920 × 456 Cycles preview. The checker uses only the Python standard library.

## Licence

Original work for Cab Chase 2165. All geometry and materials are generated locally. No third-party assets.
