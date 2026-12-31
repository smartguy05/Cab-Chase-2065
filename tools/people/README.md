# Street people

The sixteen people, their clothes and all carried objects are original geometry authored here in Python. The build starts with an empty Blender scene. It uses no downloaded meshes, character generators, textures or external services. Only the preview reads existing game scenery from `../greenery/plants.glb`.

## Rebuild and review

Run from `tools/people` with Blender 5.3.1. Each command runs in the background with eight threads. Run one at a time. The build replaces both crowd files.

```sh
blender --background -t 8 --python-exit-code 1 -P build.py
blender --background -t 8 --python-exit-code 1 -P check.py
for shot in lineup faces back park side
do
    blender --background -t 8 --python-exit-code 1 -P preview.py -- "$shot" || exit 1
done
```

The four review images are [front](crowd_lineup.jpg), [heads](crowd_faces.jpg), [back](crowd_back.jpg) and [park](crowd_park.jpg). The park camera is 1.54 m high and 10 m from the centre of the group. The portrait sheet crops temporary mesh copies to the individual frames and removes the umbrella canopy above Rain. The side study goes in `_work/`. Prefix a preview command with `DRAFT=1` for a half-size proof or `CLAY=1` for a neutral material study. Set `SILHOUETTE=1` with `lineup` or `side` for a half-size black proof without benches or scenery. These studies go in `_work/`, which can be discarded after review.

## Game contract

- Keep the names and order below. Each person is one static mesh with no parent, children, rig or animation. Preserve identity rotation, unit scale and the six-column layout with 1.48 m column spacing and 2.15 m row spacing.
- Model in metres with Z up and the chest facing −Y. Keep local ground at zero, the standing origin between the feet and the seated origin under the hips. Keep overall height within 5 cm of the original bounds in `check.py`. The bounds include hats, the raised hand and the umbrella.
- Reader, Lunch, Listen and Rest fit the 2 m park bench. Hip centres are near local Y 0 and Z 0.62 m. The seat top is at 0.5275 m. Place the origin 3 cm forward of the bench centre and keep both soles on the ground.
- Use 6,000–10,000 triangles and at most three materials per person. Textile, Complexion and Trim share the same vertex colour input with different roughness. The Blender corner colour layer `Pigment` drives Base Color. glTF stores it as `COLOR_0`, which Blender imports as `Color`. Keep props in the same mesh and close to the fingers so the game's vertex shader moves them together.
- Aim for adult proportions between 7 and 7½ heads, believable balance, dyed fabric and one readable accent per person. Keep the graphic treatment subtle. Review silhouettes, eye direction, grips, garment intersections and foot clearance from several angles. Automated checks cannot judge these details.

## Construction and budget

The cast has eight feminine outlines. Each build has its own shoulder, rib cage, waist, hip, belly and stance dimensions. Compare Runner’s slim frame, Fitter’s broad chest, Tourist’s belly, Shopper’s short round shape, Office’s long limbs and Vendor’s stoop. Hail wears a dress with tights, Stroll a long cardigan, Office an open jacket over a shirt and Fitter bib overalls. Rain, Courier and Club retain strong colour accents.

The trouser legs share an inseam. The sleeve surface curves from the armhole into a series of cross sections perpendicular to the arm. The pelvis and shoulders tilt in opposite directions. The standing pelvis sits at 0.928 m before height scaling, with the crotch 0.107 m below it. The head uses millimetre profiles in a tilted neck frame. Fewer samples on the back of the skull and under hats leave room for rounded hair, scarves and hat profiles.

## What the checks measure

`check.py` uses named point selections on the saved Blender meshes. They mark vertices, with no precomputed ratios. The script also inspects the GLB primitives and imports the GLB into an empty scene. It compares the sets of vertex positions to five decimal places in metres, allowing the exporter to split vertices at colour and material boundaries.

- Body height runs from the sole to the centre of the bare crown. For the seated figures the check restores the 0.308 m difference between standing and seated hip levels. Head height is the perpendicular distance between the chin and crown planes, so looking down does not shorten it. The neck must lean forward, rise less than 6% of height from its buried base to its middle ring and measure 4–6.2% across.
- Shoulder breadth spans the outer sleeve caps along the horizontal axis through the shoulder seams. It excludes outstretched arms, straps and props. The check requires a downward slope and a span of 21–24% of height on narrow frames or 24–27% on broad frames.
- Each arm is measured across the upper sleeve, forearm and cuff. The diameter is the longest chord of the corresponding mesh ring. Ordinary sleeves must measure 6.1–6.7% and 4.7–5.3% of height, respectively. The cuff must be narrower and the elbow must bend. Shopper, Rain, Stroll and Rest have the winter allowance of 15% above the 6.5% and 5% targets.

The table gives the reimported triangle counts and overall bounds including props. The last two columns use bare body height.

| Person | Triangles | Overall height (m) | Heads | Shoulders |
| --- | ---: | ---: | ---: | ---: |
| Hail | 9502 | 1.961 | 7.210 | 23.68% |
| Office | 9570 | 1.861 | 7.198 | 25.11% |
| Shopper | 9586 | 1.718 | 7.207 | 23.70% |
| Student | 9046 | 1.697 | 7.094 | 23.13% |
| Courier | 9586 | 1.796 | 7.211 | 25.58% |
| Fitter | 9126 | 1.827 | 7.214 | 26.35% |
| Rain | 9886 | 2.021 | 7.209 | 23.22% |
| Runner | 9186 | 1.800 | 7.213 | 22.22% |
| Vendor | 9286 | 1.745 | 7.193 | 25.83% |
| Tourist | 8850 | 1.785 | 7.159 | 26.38% |
| Club | 9342 | 1.933 | 7.214 | 23.58% |
| Stroll | 9458 | 1.794 | 7.213 | 22.72% |
| Reader | 9918 | 1.538 | 7.099 | 23.03% |
| Lunch | 8806 | 1.449 | 7.198 | 26.55% |
| Listen | 9522 | 1.443 | 7.213 | 22.74% |
| Rest | 9822 | 1.425 | 7.195 | 25.69% |
| **Total** | **150,492** | | | |
