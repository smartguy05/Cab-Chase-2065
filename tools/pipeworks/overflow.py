"""Where the water of the Overflow comes from, and the culvert that leads up to it. Run from the root of the repository:
    blender -b --factory-startup -P tools/pipeworks/overflow.py [-- --picture FILE]
Writes overflow.glb. `weir` stands in the recess of the tower behind the fall: the wall is at y = 0, it looks at -y, and z = 0 is the lip that the
water goes over. `culvert` follows SHA_XX_L040 and begins where that begins on the map; `culvert_wet` is what a cab may fly through in it.
Then: game/tools/import_vehicles.sh weir culvert culvert_wet"""
import json
import math
import pathlib
import sys

HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import drain as d
from drain import V, Matrix, bpy, bmesh, block, blank, build, rng, stops, words, skin, frame, on

ROOT, LINK = HERE.parents[1], 'SHA_XX_L040'
build.PAINTS.update({
    'Weir concrete': ((.15, .15, .135), .9, 0, 0), 'Wet concrete': ((.055, .065, .055), .3, 0, 0), 'Slime': ((.035, .075, .022), .5, 0, 0), 'Deep water': ((.02, .075, .08), .06, 0, 0),
    'Foam': ((.5, .6, .6), .5, 0, .12), 'Weir letters': ((.75, .95, 1), .4, 0, 2.6), 'Weir lamp': ((1, .78, .42), .4, 0, 3), 'Warning red': ((1, .06, .03), .4, 0, 3),
    'Rail yellow': ((.5, .3, .02), .6, 0, 0), 'Plate white': ((.55, .55, .5), .5, 0, 0), 'Plate black': ((.02, .02, .02), .6, 0, 0), 'Gate iron': ((.1, .05, .03), .7, .5, 0)})
here = Matrix.Translation((0, 0, 0))


def weir():
    """72.8 m wide and 16.8 m deep is the recess. The fall is 57 m wide, 10.3 m from the wall."""
    r = blank('weir')
    wide, fall, out = 72.4, 57, 10.3
    b = lambda x0, x1, y0, y1, z0, z1, paint: block(r, here, (x0+x1)/2, (y0+y1)/2, (z0+z1)/2, x1-x0, y1-y0, z1-z0, paint)
    # The basin, with its lip, and a slope under it that carries it
    b(-wide/2, wide/2, -out+.6, 0, -4.4, -1.6, 'Weir concrete')
    b(-fall/2, fall/2, -out, -out+1.4, -4.4, -.15, 'Wet concrete')
    b(-fall/2, fall/2, -out-.35, -out+1.5, -.35, 0, 'Weir concrete')
    b(-fall/2, fall/2, -out+1.4, 0, -1.6, .12, 'Deep water')
    for s in (-1, 1):
        b(*sorted((s*fall/2, s*wide/2)), -out-.35, 0, -4.4, 2.6, 'Weir concrete')
        b(*sorted((s*(fall/2+.2), s*wide/2)), -out-.5, -out-.35, -4.2, -3.2, 'Rail yellow')
    for k in range(13):
        x = -33+5.5*k
        r._add([V(p) for p in ((x-.5, 0, -4.4), (x+.5, 0, -4.4), (x-.5, -out+1, -4.4), (x+.5, -out+1, -4.4), (x-.5, 0, -12), (x+.5, 0, -12))], ((0, 2, 4), (1, 5, 3), (2, 3, 5, 4), (0, 1, 3, 2), (0, 4, 5, 1)), 'Weir concrete')
    # Seven culverts in the back wall, each with its iron flap and the water under it
    for k in range(7):
        x, z, R = -24+8*k, 4.6, 3.5
        n = 24
        rings = [[r.mesh.verts.new((x+math.cos(a)*q, y, z+math.sin(a)*q)) for a in (math.tau*j/n for j in range(n))] for q, y in ((R+.9, -.02), (R+.9, -1.3), (R, -1.3), (R, -.3))]
        r._paint([r.mesh.faces.new((a[j], a[(j+1) % n], c[(j+1) % n], c[j])) for a, c in zip(rings, rings[1:]) for j in range(n)], 'Weir concrete')
        r._paint([r.mesh.faces.new(rings[-1])], 'Plate black')
        # Water that bends over the sill of its pipe
        rows = []
        for t in range(7):
            u = t/6
            y, top = -.5-2.6*u, 2.3-.6*u if u < .35 else 2.1-5.6*(u-.35)**1.4
            half = R*.86*(1-.12*u)
            rows.append([r.mesh.verts.new((x+half*q, y-.25*math.cos(q*1.4), top-.5*(1-q*q)*(1-u))) for q in (-1, -.6, -.2, .2, .6, 1)])
        r._paint([r.mesh.faces.new((a[j], c[j], c[j+1], a[j+1])) for a, c in zip(rows, rows[1:]) for j in range(5)], 'Foam')
        for _ in range(14):
            r.ball(x+rng.uniform(-3, 3), -3.1+rng.uniform(-.8, .8), .1, rng.uniform(.25, .7), 'Foam', .5, 8)
        up = k % 3 != 1                                         # Some flaps never opened
        tilt = Matrix.Translation((x, -1.5, z+R)) @ Matrix.Rotation(math.radians(-62 if up else -24), 4, 'X')
        disc = [r.mesh.verts.new(tilt @ V((math.cos(a)*(R-.1), y, math.sin(a)*(R-.1)-R))) for y in (0, -.25) for a in (math.tau*j/n for j in range(n))]
        r._paint([r.mesh.faces.new(disc[:n][::-1]), r.mesh.faces.new(disc[n:])]+[r.mesh.faces.new((disc[j], disc[(j+1) % n], disc[n+(j+1) % n], disc[n+j])) for j in range(n)], 'Gate iron')
        for s in (-1, 1):
            block(r, tilt, s*1.4, -.35, -R, .3, .25, 2*R-.8, 'Gate iron')
        r.rod((x, -1.5, z+R+.2), (x, -1.5, z+R+3.3), .09, 'Steel dark')
        block(r, here, x, -1.5, z+R+3.5, 1.3, 1, .7, 'Gate iron')
        r.rod((x, -2.05, z+R+3.5), (x, -2.25, z+R+3.5), .8, 'Warning red' if not up else 'Rail yellow', n=16)
        words(r, Matrix.Translation((x, -1.38, z+R+.15)), str(k+1), .8, 'Plate white', 1)
    # The keeper's walk above them, with the wheels of the gates
    b(-wide/2, wide/2, -2.6, 0, 9.5, 9.8, 'Steel dark')
    for x in range(-35, 36, 2):
        b(x-.04, x+.04, -2.6, -2.52, 9.8, 10.9, 'Rail yellow')
    for z in (10.35, 10.9):
        b(-wide/2, wide/2, -2.62, -2.5, z-.05, z+.05, 'Rail yellow')
    # The name, on a girder from pillar to pillar, over the fall where whoever comes from below sees it
    for z in (11.6, 18.6):
        b(-wide/2, wide/2, -out-.3, -out+.3, z-.3, z+.3, 'Steel dark')
    for k in range(24):
        x0, x1 = -wide/2+wide/24*k, -wide/2+wide/24*(k+1)
        r.rod((x0, -out, 11.8 if k % 2 else 18.4), (x1, -out, 18.4 if k % 2 else 11.8), .13, 'Steel dark', n=6)
    words(r, Matrix.Translation((0, -out-.5, 15.1)), 'THE OVERFLOW', 7, 'Weir letters', 62)
    for x in range(-30, 31, 10):
        b(x-.9, x+.9, -out-1.5, -out-.9, 10.5, 10.9, 'Steel dark')
        b(x-.75, x+.75, -out-1.4, -out-1, 10.38, 10.5, 'Weir lamp')
    # What the water board has to say about it
    for x, lines, paint in ((-32.4, ('IN CASE', 'OF FLOOD', 'THIS IS IT'), 'Plate white'), (32.4, ('CAPACITY', 'EXCEEDED', 'DAILY'), 'Plate white')):
        b(x-3.4, x+3.4, -out-.62, -out-.35, -2.9, 2.4, 'Plate black')
        for k, line in enumerate(lines):
            words(r, Matrix.Translation((x, -out-.68, 1.35-1.55*k)), line, 1.05, paint, 6.2)
    # How high it stands, and how high it may
    b(-28.9, -28.1, -out-.8, -out-.6, -4, 7.4, 'Plate white')
    for k in range(19):
        b(-28.9, -28.5 if k % 3 else -28.1, -out-.84, -out-.8, -3.8+.6*k, -3.65+.6*k, 'Plate black' if k < 6 else 'Warning red')
    for s in (-1, 1):
        r.rod((s*29.6, -out-.3, 2.6), (s*29.6, -out-.3, 5.2), .12, 'Steel dark')
        r.ball(s*29.6, -out-.3, 5.5, .5, 'Warning red')
    for _ in range(260):                                        # Slime, where it has run for a hundred years
        x, long = rng.uniform(-wide/2, wide/2), rng.uniform(.6, 4.5)
        z = rng.choice((-1.7, -4.4, 1))
        y = -out+.55 if z < 0 else -.05
        b(x, x+rng.uniform(.15, .7), y-.07, y, max(z-long, -4.4) if z < 0 and z > -3 else z-long*.3, z, 'Slime')
    return r


link = next(l for l in json.loads((ROOT/'content/map/routes.json').read_text())['lines'] if l['id'] == LINK)
points = {p['id']: p for f, k in (('routes', 'points'), ('places', 'places')) for p in json.loads((ROOT/f'content/map/{f}.json').read_text())[k]}
start, end = (V((points[link[k]]['x'], points[link[k]]['y'], points[link[k]]['floor']*3.5)) for k in ('from', 'to'))
LONG = (end-start).length
FIRST, LAST = d.tubes['mouths'][LINK], LONG-d.tubes['pipes'][LINK]


def along():
    """From here on the helpers of the drain work along this way."""
    n = 100
    d.places[:] = [(end-start)*k/n for k in range(n+1)]
    d.ends[:] = [LONG*k/n for k in range(n+1)]
    d.W, d.H, d.FIRST, d.LAST = link['width_m']/2, link['height_m']/2, FIRST, LAST


def culvert():
    along()
    W, H = d.W, d.H
    r = blank('culvert')
    steps = math.ceil((LAST-FIRST)/6)
    at = [FIRST+(LAST-FIRST)*k/steps for k in range(steps+1)]
    lower, upper = (math.pi, math.tau), (0, math.pi)
    for s0, s1, paint in ((lower[0], lower[1], 'Wet concrete'), (upper[0], upper[1], 'Weir concrete')):
        skin(r, [(s, .15) for s in at], paint, 20, s0, s1)
    skin(r, [(s, .9) for s in at[::-1]], 'Weir concrete')
    count = round((LAST-FIRST)/12)
    for k in range(1, count):
        s = FIRST+(LAST-FIRST)*k/count
        skin(r, [(s-.6, .15), (s-.5, -.12), (s+.5, -.12), (s+.6, .15)], 'Gate iron' if k % 4 == 0 else 'Weir concrete')
        if k % 2:
            skin(r, [(s+1, .9), (s+.8, 1.5), (s-.8, 1.5), (s-1, .9)], 'Gate iron', 24)
    for s, out in ((FIRST, -1), (LAST, 1)):
        m, n, rings, old = frame(s), 48, [], set(r.mesh.faces)
        for w, h, square, y in ((W+.1, H+.1, 0, 0), (W+.1, H+.1, 0, 1), (W+1, H+1, 0, 1), (W+1, H+1, 0, .5), (W+2.6, H+3.4, 1, .5), (W+2.6, H+3.4, 1, -1.5), (W+.6, H+.6, 0, -1.5)):
            row = []
            for k in range(n):
                c, q = math.cos(math.tau*k/n), math.sin(math.tau*k/n)
                f = 1/max(abs(c), abs(q)) if square else 1
                row.append(r.mesh.verts.new(m @ V((w*c*f, out*y, h*q*f+square))))
            rings.append(row)
        for i, paint in enumerate(('Rail yellow', 'Rail yellow', 'Rail yellow')+('Weir concrete',)*3):
            r._paint([r.mesh.faces.new((rings[i][k], rings[i][(k+1) % n], rings[i+1][(k+1) % n], rings[i+1][k])) for k in range(n)], paint)
        bmesh.ops.recalc_face_normals(r.mesh, faces=[f for f in r.mesh.faces if f not in old])
    return r


def culvert_wet():
    W, H = d.W, d.H
    r = blank('culvert_wet')
    # What runs down it all day, in the bottom
    rows, n = [], int((LAST-FIRST)/1.5)
    for k in range(n+1):
        m = frame(FIRST+(LAST-FIRST)*k/n)
        half = 3.1+.25*math.sin(k*.7)
        rows.append([r.mesh.verts.new(m @ V((half*q, 0, -H*math.sqrt(1-(half/W)**2)+.1+.05*math.sin(k*1.9+q*4)))) for q in (-1, -.5, 0, .5, 1)])
    r._paint([r.mesh.faces.new((a[j], a[j+1], b[j+1], b[j])) for a, b in zip(rows, rows[1:]) for j in range(4)], 'Deep water')
    for _ in range(900):
        s, x = rng.uniform(FIRST+1, LAST-3), rng.uniform(-2.7, 2.7)
        block(r, frame(s), x, 0, -H*math.sqrt(1-(3.1/W)**2)+.17, rng.uniform(.06, .2), rng.uniform(.6, 2.6), .03, 'Foam')
    for s, out, text in ((FIRST, -1, 'OVERFLOW: STAFF AND WATER ONLY'), (LAST, 1, 'NO WAY DOWN. TRY THE WATERFALL')):
        m = frame(s) @ Matrix.Translation((0, out*.56, H+2.75)) @ (Matrix() if out < 0 else Matrix.Rotation(math.pi, 4, 'Z'))
        words(r, m, text, .95, 'Weir letters', 2*W+2)
        for k in range(-4, 5):
            block(r, frame(s), k*2.3, out*1.3, H+1.35, .9, .25, .16, 'Weir lamp')
    # Lamps on both sides, one in five dead, and the floor in large figures for whoever goes up and for whoever comes down
    count = round((LAST-FIRST)/12)
    for k in range(1, count):
        m = frame(FIRST+(LAST-FIRST)*k/count)
        for a in (30, 150):
            p = on(math.radians(a), -.28)
            block(r, m, p.x, 0, p.z, .25, 1.7, .22, 'Weir lamp' if (k*2+(a > 90)) % 5 else 'Dead lamp')
    low, rise = start.z/3.5, (end.z-start.z)/3.5
    for floor in range(math.ceil((low+rise*FIRST/LONG)/10)*10, int(low+rise*LAST/LONG), 10):
        s = (floor-low)/rise*LONG
        if FIRST+12 < s < LAST-12:
            s += 4
            for y, turn in ((-.08, 0), (.08, math.pi)):
                words(r, frame(s) @ Matrix.Translation((0, y, H-.72)) @ Matrix.Rotation(turn, 4, 'Z'), f'FLOOR {floor}', .72, 'Plate white', 5)
            block(r, frame(s), 0, 0, H-.72, 5.4, .1, .95, 'Plate black')
    for _ in range(500):                                        # Weed and lime, hanging and running down
        a, s = math.radians(rng.choice((rng.uniform(20, 160), rng.uniform(185, 230), rng.uniform(310, 355)))), rng.uniform(FIRST+2, LAST-2)
        p, long = on(a, .1), rng.uniform(.2, .8)
        block(r, frame(s), p.x, 0, p.z-long/2+.1, rng.uniform(.05, .3), rng.uniform(.1, 1.4), long, 'Slime')
    return r


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    rng.seed('overflow')
    for part in (weir(), culvert(), culvert_wet()):
        it = part.finish()
        n = it.data.vertices
        print(it.name, len(it.data.polygons), 'faces', [round(f(v.co[i] for v in n), 1) for f in (min, max) for i in range(3)])
    bpy.ops.export_scene.gltf(filepath=str(HERE/'overflow.glb'), export_apply=True, export_yup=True)
    if '--picture' in sys.argv:
        scene = bpy.context.scene
        for s in range(int(FIRST)+15, int(LAST), 45):
            lamp = bpy.data.objects.new('l', bpy.data.lights.new('l', 'POINT'))
            lamp.data.energy, lamp.location = 2500, frame(s).translation
            scene.collection.objects.link(lamp)
        scene.world = bpy.data.worlds.new('w')
        scene.world.use_nodes = True
        next(n for n in scene.world.node_tree.nodes if n.type == 'BACKGROUND').inputs[0].default_value = (.5, .55, .6, 1)
        cam = bpy.data.objects.new('c', bpy.data.cameras.new('c'))
        scene.collection.objects.link(cam)
        scene.camera, cam.data.lens, cam.data.clip_end = cam, 22, 2000
        scene.render.resolution_x, scene.render.resolution_y = 960, 540
        scene.view_settings.view_transform = 'Standard'
        for name, s in (('a', FIRST-22), ('b', FIRST+60)):
            cam.matrix_world = frame(s) @ Matrix.Rotation(math.pi/2, 4, 'X')
            scene.render.filepath = sys.argv[-1].replace('.png', f'_{name}.png')
            bpy.ops.render.render(write_still=True)
        for o in scene.objects:
            o.hide_render = o.name.startswith('culvert')
        for name, place, to in (('c', (-12, -58, -12), (0, -8, 6)), ('d', (-8, -24, 3), (4, 0, 4))):
            cam.location = place
            cam.rotation_euler = (V(to)-V(place)).to_track_quat('-Z', 'Y').to_euler()
            scene.render.filepath = sys.argv[-1].replace('.png', f'_{name}.png')
            bpy.ops.render.render(write_still=True)
