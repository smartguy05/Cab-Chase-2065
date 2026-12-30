# Flying Metro

[Passenger and freight trains](metro.jpg) · Original traffic models for the Middles.

Place the lead origin at zero, then step **−22.6 m along X** per car. Keep every rotation at identity, including the rear cab. +Z is up. Each origin lies on the underside below the body centre. The body envelope is 22 × 3.6 × 4 m including lift and roof equipment. Each joined end adds 0.3 m of rubber gangway or steel coupling.

| Car | Detail triangles | Simple triangles |
| --- | ---: | ---: |
| metro_front | 8,684 | 900 |
| metro_middle | 8,412 | 900 |
| metro_back | 8,684 | 900 |
| metro_engine | 8,292 | 744 |
| metro_cargo | 7,976 | 600 |

The passenger train uses two middle cars. The freight engine pulls two cargo cars. Warm emissive panes back shallow seat and passenger silhouettes. Preserve vertex colours and multiply them by the embedded wear texture on both detailed paint slots. The simple meshes use vertex colours alone.

## Rebuild

From this folder with Blender 5.3, Python and Pillow installed, run

```sh
bash run.sh all audit render
bash run.sh views
python3 -B sheet.py render views
python3 -B verify.py
python3 -B ../check_vehicle.py .
```

The build uses the neighbouring Highline, Civic and workshop helpers. The audit checks part contact. The verifier checks exported dimensions, material data and both triangle budgets. The project checker reports the ordinary traffic limits of 3.5 m width and 14 m length for all five cars. Keep the metro dimensions for line placement.
