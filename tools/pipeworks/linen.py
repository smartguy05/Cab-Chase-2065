"""The linen chute, through which the Halo's sheets go down to be washed. Run from the root of the repository:
    blender -b --factory-startup -P tools/pipeworks/linen.py [-- --picture FILE]
Writes linen.glb: `linen`, the tube, and `linen_mail`, what is soft or shines in it. Both follow HAL_AV_L006 and begin where that begins on the map.
Nothing in it is solid by itself: landmarks.py puts four smooth walls round it, as round the rubbish chutes.
Then: game/tools/import_vehicles.sh linen linen_mail"""
import json
import math
import pathlib
import sys

HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import drain as d
from drain import V, Matrix, bpy, bmesh, block, blank, build, rng, words, skin, frame, on

ROOT, LINK = HERE.parents[1], 'HAL_AV_L006'
build.PAINTS.update({
    'Lacquer': ((.62, .6, .55), .25, 0, 0), 'Padding': ((.58, .55, .5), .9, 0, 0), 'Padding shade': ((.4, .37, .34), .9, 0, 0), 'Gilt': ((.55, .33, .07), .25, 1, 0),
    'Sheet': ((.7, .69, .66), .95, 0, 0), 'Sheet blue': ((.42, .52, .6), .95, 0, 0), 'Sheet rose': ((.6, .42, .4), .95, 0, 0), 'Linen lamp': ((1, .8, .52), .4, 0, 2.6),
    'Linen letters': ((1, .86, .55), .4, 0, 2.4), 'Navy board': ((.012, .02, .05), .35, 0, 0), 'Lift pad': ((.2, .95, .85), .4, 0, 2.4)})
link = next(l for l in json.loads((ROOT/'content/map/routes.json').read_text())['lines'] if l['id'] == LINK)
points = {p['id']: p for p in json.loads((ROOT/'content/map/routes.json').read_text())['points']}
start, end = (V((points[link[k]]['x'], points[link[k]]['y'], points[link[k]]['floor']*3.5)) for k in ('from', 'to'))
LONG = (end-start).length
FIRST, LAST = d.tubes['mouths'][LINK], LONG-d.tubes['pipes'][LINK]
d.places[:] = [(end-start)*k/100 for k in range(101)]
d.ends[:] = [LONG*k/100 for k in range(101)]
d.W, d.H, d.FIRST, d.LAST = link['width_m']/2, link['height_m']/2, FIRST, LAST
W = d.W
INWARDS = ('SHEETS THIS WAY', 'NO SHOES', 'NO CREASES PAST THIS POINT', 'PILLOWS KEEP LEFT', 'STAFF ARE NOT LAUNDRY', 'DO NOT FOLD THE DRIVER', 'NEARLY CLEAN')


def tube():
    r = blank('linen')
    n = math.ceil((LAST-FIRST)/2)
    # Padded inside, with a seam every two metres, as nobody up there could bear a creased sheet
    rows = []
    for k in range(n):
        a, b = FIRST+(LAST-FIRST)*k/n, FIRST+(LAST-FIRST)*(k+1)/n
        rows += [(a, .14), (a+(b-a)*.25, .03), (a+(b-a)*.75, .03)]
    skin(r, rows+[(LAST, .14)], 'Padding', 20)
    m = math.ceil((LAST-FIRST)/12)
    skin(r, [(FIRST+(LAST-FIRST)*k/m, .5) for k in range(m, -1, -1)], 'Lacquer', 24)
    for k in range(1, m):
        s = FIRST+(LAST-FIRST)*k/m
        skin(r, [(s-.35, .13), (s-.3, -.03), (s+.3, -.03), (s+.35, .13)], 'Gilt', 24)
        skin(r, [(s+.5, .5), (s+.45, .68), (s-.45, .68), (s-.5, .5)], 'Gilt', 24)
        if k % 4 == 2:          # Nothing stands under it, so it floats, like the piers
            skin(r, [(s+1.3, .5), (s+1.1, 1.25), (s-1.1, 1.25), (s-1.3, .5)], 'Lacquer', 24)
    # A funnel takes in whoever does not aim well
    wide = 4.8
    lip = [(FIRST-8, wide-W), (FIRST-6, wide-W-1.1), (FIRST-3, .9), (FIRST, .14)]
    def square(rows, paint, n=40):
        # A square hole, as Bram says, that gets round on its way down
        made = []
        for s, off in rows:
            row, share = [], min(1, max(0, (FIRST-s)/6))
            for k in range(n):
                c, q = math.cos(math.tau*(k+.5)/n), math.sin(math.tau*(k+.5)/n)
                f = (1+(1/max(abs(c), abs(q))-1)*share)*(W+off)
                row.append(r.mesh.verts.new(frame(s) @ V((c*f, 0, q*f))))
            made.append(row)
        r._paint([r.mesh.faces.new((a[k], a[(k+1) % n], b[(k+1) % n], b[k])) for a, b in zip(made, made[1:]) for k in range(n)], paint)
    square(lip, 'Padding')
    square([(s, o+.45) for s, o in lip[::-1]], 'Lacquer')
    square([(FIRST-8, wide-W+.55), (FIRST-8.5, wide-W+.55), (FIRST-8.5, wide-W-.1), (FIRST-8, wide-W-.1)], 'Gilt')
    skin(r, [(LAST, .14), (LAST+1.6, .9), (LAST+1.6, 1.3), (LAST-.2, .5)], 'Gilt', 32)
    for s in (LONG*.1, LONG*.35, LONG*.6, LONG*.85):
        for side in (-1, 1):
            f = frame(s) @ Matrix.Rotation(side*math.pi/2, 4, 'Z')
            block(r, f, 0, -W-1.15, 0, 34, .25, 4.4, 'Navy board')
            for z in (-2.3, 2.3):
                block(r, f, 0, -W-1.15, z, 34.4, .4, .2, 'Gilt')
            for x in (-14, -5, 5, 14):
                block(r, f, x, -W-.75, 0, .3, .8, .3, 'Gilt')
    bmesh.ops.recalc_face_normals(r.mesh, faces=[])
    return r


def sheet(r, m, wide, long, paint):
    """A crumpled sheet in the frame m: x across, y along, lifted in folds."""
    nx, ny, p = 7, 6, rng.uniform(0, 6)
    grid = [[r.mesh.verts.new(m @ V((wide*(i/(nx-1)-.5), long*(j/(ny-1)-.5), .1+.13*(1+math.sin(i*1.9+j*.8+p))+rng.uniform(0, .05)))) for i in range(nx)] for j in range(ny)]
    r._paint([r.mesh.faces.new((a[i], a[i+1], b[i+1], b[i])) for a, b in zip(grid, grid[1:]) for i in range(nx-1)], paint)


def soft():
    r = blank('linen_mail')
    cloth = ('Sheet',)*5+('Sheet blue', 'Sheet rose')
    m = math.ceil((LAST-FIRST)/12)
    for k in range(1, m):
        s = FIRST+(LAST-FIRST)*k/m
        for a in (35, 145):
            p = on(math.radians(a), -.06)
            block(r, frame(s+6), p.x, 0, p.z, .12, 2.2, .12, 'Linen lamp')
        if k % 4 == 2:
            for j in range(8):
                a = math.tau*(j+.5)/8
                p = on(a, 1.27)
                block(r, frame(s), p.x, 0, p.z, .9, 1.5, .1, 'Lift pad', Matrix.Rotation(math.pi/2-a, 4, 'Y'))
    for k, text in enumerate(INWARDS):
        s = FIRST+30+(LAST-FIRST-60)*k/(len(INWARDS)-1)
        f = frame(s) @ Matrix.Translation((0, 0, W-.5))
        block(r, f, 0, .05, 0, 2.9, .05, .5, 'Navy board')
        words(r, f, text, .3, 'Linen letters', 2.7)
    # What stuck on the way: sheets along the bottom and the sides, and cushions
    for _ in range(260):
        s, a = rng.uniform(FIRST+6, LAST-6), math.radians(rng.choice((rng.uniform(235, 305), rng.uniform(195, 345))))
        p = on(a, -.02)
        sheet(r, frame(s) @ Matrix.Translation(p) @ Matrix.Rotation(-math.pi/2-a, 4, 'Y') @ Matrix.Rotation(rng.uniform(-.5, .5), 4, 'Z'), rng.uniform(.7, 1.3), rng.uniform(1.2, 3), rng.choice(cloth))
    for _ in range(120):
        s, a = rng.uniform(FIRST+6, LAST-6), math.radians(rng.uniform(245, 295))
        p = on(a, -.16)
        r.ball(*(frame(s) @ p), rng.uniform(.25, .4), rng.choice(cloth), .6, 8)
    # And strips that hang from the ceiling and brush the roof
    for _ in range(90):
        s, a = rng.uniform(FIRST+20, LAST-20), math.radians(rng.uniform(55, 125))
        p, long = on(a, .05), rng.uniform(.3, .75)
        block(r, frame(s), p.x, rng.uniform(-.1, .1), p.z-long/2, rng.uniform(.3, .6), .02, long, rng.choice(cloth))
    # Its name at the mouth, and on its sides for everybody below
    f = frame(FIRST-9.3) @ Matrix.Translation((0, -.1, 5.6))
    block(r, f, 0, .2, 0, 8.6, .2, 1.5, 'Navy board')
    words(r, f, 'LINEN ONLY', 1.1, 'Linen letters', 8)
    f = frame(LAST+1.7) @ Matrix.Translation((0, .1, 4.9)) @ Matrix.Rotation(math.pi, 4, 'Z')
    block(r, f, 0, .2, 0, 11, .2, 1.5, 'Navy board')
    words(r, f, 'NO WAY UP. LAUNDRY COMES DOWN', .8, 'Linen letters', 10.4)
    for s in (LONG*.1, LONG*.35, LONG*.6, LONG*.85):
        for side in (-1, 1):
            words(r, frame(s) @ Matrix.Rotation(side*math.pi/2, 4, 'Z') @ Matrix.Translation((0, -W-1.34, 0)), 'HALO LAUNDRY', 3, 'Linen letters', 31)
    return r


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    rng.seed('linen')
    for part in (tube(), soft()):
        it = part.finish()
        v = it.data.vertices
        print(it.name, len(it.data.polygons), 'faces', [round(f(q.co[i] for q in v), 1) for f in (min, max) for i in range(3)])
    bpy.ops.export_scene.gltf(filepath=str(HERE/'linen.glb'), export_apply=True, export_yup=True)
    if '--picture' in sys.argv:
        scene = bpy.context.scene
        for s in range(int(FIRST)+12, 140, 24):
            lamp = bpy.data.objects.new('l', bpy.data.lights.new('l', 'POINT'))
            lamp.data.energy, lamp.location = 260, frame(s).translation
            scene.collection.objects.link(lamp)
        scene.world = bpy.data.worlds.new('w')
        scene.world.use_nodes = True
        next(n for n in scene.world.node_tree.nodes if n.type == 'BACKGROUND').inputs[0].default_value = (.5, .55, .6, 1)
        cam = bpy.data.objects.new('c', bpy.data.cameras.new('c'))
        scene.collection.objects.link(cam)
        scene.camera, cam.data.lens, cam.data.clip_end = cam, 22, 2000
        scene.render.resolution_x, scene.render.resolution_y = 960, 540
        scene.view_settings.view_transform = 'Standard'
        for name, at, to in (('a', frame(FIRST-26) @ V((3, 0, 6)), frame(FIRST).translation), ('b', frame(FIRST+18) @ V((0, 0, .8)), frame(FIRST+50).translation), ('c', frame(LONG*.1) @ V((40, 0, 8)), frame(LONG*.1).translation), ('d', frame(LAST+24) @ V((4, 0, 3)), frame(LAST).translation)):
            cam.location = at
            cam.rotation_euler = (to-at).to_track_quat('-Z', 'Y').to_euler()
            scene.render.filepath = sys.argv[-1].replace('.png', f'_{name}.png')
            bpy.ops.render.render(write_still=True)
