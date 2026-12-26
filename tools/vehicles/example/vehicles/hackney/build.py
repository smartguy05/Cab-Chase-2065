"""Builds the Hackney, the player's cab. Run: blender -b --factory-startup -P tools/vehicles/run_build.py -- BUILD_SCRIPT OUTPUT_FOLDER
Metres. The front is +X, up is +Z. About 5.2 long, 2.4 wide, 1.9 high."""
import bpy, bmesh, math, sys, os
import numpy as np
from pathlib import Path
from mathutils import Vector
OUT = sys.argv[sys.argv.index('--') + 1]
bpy.ops.wm.read_factory_settings(use_empty=True)
SC = bpy.context.scene
bpy.context.preferences.filepaths.save_version = 0

# ---------- materials ----------
def mat(name, col, metal=0.0, rough=0.5, glow=0.0):
    m = bpy.data.materials.new(name); m.use_nodes = True
    b = next(n for n in m.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')
    b.inputs['Base Color'].default_value = (*col, 1); b.inputs['Metallic'].default_value = metal; b.inputs['Roughness'].default_value = rough
    if glow: b.inputs['Emission Color'].default_value = (*col, 1); b.inputs['Emission Strength'].default_value = glow
    return m
PAINT = mat('paint_main', (.80, .33, .015), 0, .79); PALE = mat('paint_patch', (.66, .53, .16), 0, .77)
SKIRT = mat('metal', (.23, .23, .24), .63, .68); CHROME = mat('chrome', (.72, .72, .74), .8, .38)
GLASS = mat('glass', (.012, .016, .022), .16, .23); BLACK = mat('trim_black', (.012, .012, .012), 0, .6); WHITE = mat('trim_white', (.75, .72, .66), 0, .5)
SIGN = mat('glow_sign', (1, .36, .03), 0, .4, 7); HEAD = mat('glow_head', (1, .78, .45), 0, .3, 6); TAIL = mat('glow_tail', (1, .03, .015), 0, .3, 6)
TEAL = mat('glow_thruster', (.05, .9, .72), 0, .3, 9); PIPE = mat('pipe', (.30, .05, .03), .2, .5)

# ---------- helpers ----------
def obj(name, verts, faces, m, smooth=True):
    me = bpy.data.meshes.new(name); me.from_pydata([tuple(v) for v in verts], [], faces); me.materials.append(m)
    bm = bmesh.new(); bm.from_mesh(me); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); bm.to_mesh(me); bm.free()
    o = bpy.data.objects.new(name, me); SC.collection.objects.link(o)
    if smooth:
        for p in me.polygons: p.use_smooth = True
    return o
def spline(xs, keys):
    """Smooth curve through (x, a, b, ...) keys, without overshoot."""
    k = np.array(sorted(keys), float); x = k[:, 0]; res = []
    for c in range(1, k.shape[1]):
        y = k[:, c]; h = np.diff(x); d = np.diff(y) / h; s = np.zeros_like(y); s[0], s[-1] = d[0], d[-1]
        for i in range(1, len(y) - 1):
            if d[i-1] * d[i] > 0: a, b = 2*h[i] + h[i-1], h[i] + 2*h[i-1]; s[i] = (a+b) / (a/d[i-1] + b/d[i])
        i = np.clip(np.searchsorted(x, xs) - 1, 0, len(h) - 1); t = (xs - x[i]) / h[i]
        res.append((2*t**3-3*t**2+1)*y[i] + (t**3-2*t**2+t)*h[i]*s[i] + (-2*t**3+3*t**2)*y[i+1] + (t**3-t**2)*h[i]*s[i+1])
    return res
def loft(name, keys, z0, n, m, sx=80, sr=40, grow=0.0):
    """A body from (x, half width, top) keys. n makes the section squarer."""
    a, b = min(k[0] for k in keys), max(k[0] for k in keys); u = (1 - np.cos(np.linspace(0, math.pi, sx))) / 2; xs = a + (b-a)*u
    w, top = spline(xs, keys); V, F = [], []
    for i, x in enumerate(xs):
        for j in range(sr + 1):
            t = math.pi * j / sr; c, s = math.cos(t), math.sin(t)
            V.append((x + grow * (1 if i == sx-1 else -1 if i == 0 else 0), (w[i]+grow) * math.copysign(abs(c)**(2/n), c), z0 + (top[i]-z0+grow) * abs(s)**(2/n)))
    r = sr + 1
    for i in range(sx - 1):
        for j in range(sr): F.append((i*r+j, i*r+j+1, (i+1)*r+j+1, (i+1)*r+j))
        F.append((i*r+sr, i*r, (i+1)*r, (i+1)*r+sr))
    F += [tuple(range(r)), tuple((sx-1)*r + j for j in range(r))]
    return obj(name, V, F, m)
L, HW = 2.52, 1.16
def outline(k=1.0, steps=160, n=3.6, l=L, w=HW):
    P = []
    for i in range(steps):
        t = 2*math.pi*i/steps; c, s = math.cos(t), math.sin(t); P.append((k*0 + (l+k-1)*math.copysign(abs(c)**(2/n), c), (w+k-1)*math.copysign(abs(s)**(2/n), s)))
    return P
def rings(name, levels, m, steps=160):
    """Stacks plan outlines: (z, grow)."""
    V, F = [], []
    for z, g in levels: V += [(x, y, z) for x, y in outline(1+g, steps)]
    for l in range(len(levels)-1):
        for i in range(steps): j = (i+1) % steps; F.append((l*steps+i, l*steps+j, (l+1)*steps+j, (l+1)*steps+i))
    F += [tuple(range(steps)), tuple((len(levels)-1)*steps+i for i in range(steps))]
    return obj(name, V, F, m)
def ball(name, at, size, m, seg=40, cut=None):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=seg, ring_count=seg//2, location=at); o = bpy.context.object; o.name = name; o.scale = size
    bpy.ops.object.transform_apply(location=True, scale=True, rotation=True); o.data.materials.append(m)
    if cut is not None:
        bm = bmesh.new(); bm.from_mesh(o.data); bmesh.ops.bisect_plane(bm, geom=bm.verts[:]+bm.edges[:]+bm.faces[:], plane_co=(0,0,cut), plane_no=(0,0,1), clear_inner=True); bm.to_mesh(o.data); bm.free()
    bpy.ops.object.shade_smooth(); return o
def cyl(name, at, r, depth, axis, m, seg=32, r2=None):
    bpy.ops.mesh.primitive_cone_add(vertices=seg, radius1=r, radius2=r if r2 is None else r2, depth=depth, location=at); o = bpy.context.object; o.name = name
    o.rotation_mode = 'QUATERNION'; o.rotation_quaternion = Vector((0,0,1)).rotation_difference(Vector(axis)); bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    o.data.materials.append(m); bevel(o, min(r, depth)*.18); return o
def bevel(o, w, seg=2):
    b = o.modifiers.new('b', 'BEVEL'); b.width = w; b.segments = seg; b.limit_method = 'ANGLE'; apply(o)
    for p in o.data.polygons: p.use_smooth = True
    o.data.set_sharp_from_angle(angle=math.radians(40))
def apply(o):
    bpy.context.view_layer.objects.active = o
    for md in list(o.modifiers): bpy.ops.object.modifier_apply(modifier=md.name)
def box(name, at, size, m, bv=.01):
    bpy.ops.mesh.primitive_cube_add(size=1, location=at); o = bpy.context.object; o.name = name; o.scale = size; bpy.ops.object.transform_apply(location=True, scale=True, rotation=True); o.data.materials.append(m)
    if bv: bevel(o, bv)
    return o
def tube(name, pts, r, m):
    c = bpy.data.curves.new(name, 'CURVE'); c.dimensions = '3D'; c.bevel_depth = r; c.bevel_resolution = 3; s = c.splines.new('BEZIER'); s.bezier_points.add(len(pts)-1)
    for p, q in zip(s.bezier_points, pts): p.co = q; p.handle_left_type = p.handle_right_type = 'AUTO'
    o = bpy.data.objects.new(name, c); SC.collection.objects.link(o); bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active = o
    bpy.ops.object.convert(target='MESH'); o = bpy.context.object; o.data.materials.clear(); o.data.materials.append(m)
    for p in o.data.polygons: p.use_smooth = True
    return o
def rounded(pts, r, k=6):
    """Rounds the corners of a flat outline."""
    out = []
    for i, p in enumerate(pts):
        p = np.array(p, float); a = np.array(pts[i-1], float)-p; b = np.array(pts[(i+1) % len(pts)], float)-p
        q = min(r, np.linalg.norm(a)*.45, np.linalg.norm(b)*.45); A, B = p+a/np.linalg.norm(a)*q, p+b/np.linalg.norm(b)*q
        out += [tuple((1-t)**2*A + 2*t*(1-t)*p + t*t*B) for t in np.linspace(0, 1, k)]
    return out
def prism(pts, axis, lo, hi):
    f = {'y': lambda a, b, c: (a, c, b), 'x': lambda a, b, c: (c, a, b)}[axis]; n = len(pts)
    return obj('cutter', [f(a, b, lo) for a, b in pts] + [f(a, b, hi) for a, b in pts], [tuple(range(n)), tuple(range(n, 2*n))] + [(i, (i+1) % n, n+(i+1) % n, n+i) for i in range(n)], BLACK, False)
def patch(name, make, grow, pts, axis, lo, hi, m):
    """A piece of a body's surface, cut out by an outline and raised a little."""
    o = make(grow, m); o.name = name; c = prism(pts, axis, lo, hi); b = o.modifiers.new('i', 'BOOLEAN'); b.operation = 'INTERSECT'; b.solver = 'EXACT'; b.object = c; apply(o); bpy.data.objects.remove(c)
    o.data.materials.clear(); o.data.materials.append(m)
    for p in o.data.polygons: p.use_smooth = True; p.material_index = 0
    o.data.set_sharp_from_angle(angle=math.radians(35)); return o
def grown(pts, g):
    c = np.mean(np.array(pts), 0); s = np.ptp(np.array(pts), 0); return [tuple(c + (np.array(p)-c) * (1 + 2*g/s)) for p in pts]

# ---------- body ----------
rings('skirt', [(.20, -.34), (.25, -.17), (.34, -.05), (.44, 0), (.70, .012), (.73, 0)], SKIRT)
rings('skirt_lip', [(.725, .02), (.735, .034), (.75, .034), (.76, .02)], CHROME)
rings('band', [(.755, .012), (.875, .006)], WHITE)
N = 160; V, F = [], []   # checks: two rows of black squares, equal in length round the cab
P = outline(1.016, 1600); d = [0]
for i in range(1600): d.append(d[-1] + math.dist(P[i], P[(i+1) % 1600]))
def at(s):
    s %= d[-1]; i = min(np.searchsorted(d, s, 'right')-1, 1599); t = (s-d[i]) / (d[i+1]-d[i]); a, b = P[i], P[(i+1) % 1600]; return a[0]+(b[0]-a[0])*t, a[1]+(b[1]-a[1])*t
step = d[-1] / (2*round(d[-1]/.12))
for k in range(round(d[-1]/step)):
    z = .757 if k % 2 else .816; p, q = at(k*step), at((k+1)*step); i = len(V); V += [(*p, z), (*q, z), (*q, z+.058), (*p, z+.058)]; F.append((i, i+1, i+2, i+3))
obj('checks', V, F, BLACK, False)
rings('sill', [(.87, .006), (.90, .0), (.935, -.03), (.96, -.09)], PAINT)
TUB = [(-2.46, .30, 1.00), (-2.36, .62, 1.10), (-2.05, .84, 1.21), (-1.5, .95, 1.27), (-.7, .985, 1.27), (.2, .975, 1.265), (.8, .90, 1.262), (1.4, .74, 1.245), (2.0, .57, 1.215), (2.34, .46, 1.17), (2.46, .36, 1.08)]
tub = lambda g, m: loft('tub', TUB, .86, 3.4, m, grow=g)
CABIN = [(-2.18, .30, 1.10), (-1.9, .56, 1.26), (-1.5, .72, 1.42), (-1.0, .80, 1.545), (-.45, .82, 1.60), (.1, .81, 1.595), (.5, .78, 1.52), (.8, .74, 1.38), (1.08, .66, 1.18)]
cabin = lambda g, m: loft('cabin', CABIN, 1.05, 2.9, m, grow=g)
tub(0, PAINT); cabin(0, PAINT)
def on_tub(x, z, out=.006):
    w, top = (float(v[0]) for v in spline(np.array([x]), TUB)); return w * max(0, 1 - ((z-.86)/(top-.86))**3.4)**(1/3.4) + out
def on_wing(x, z, c, r, out=.006): return c[1] + r[1]*math.sqrt(max(0, 1 - ((x-c[0])/r[0])**2 - ((z-c[2])/r[2])**2)) + out
REAR = ((-1.62, .84, .87), (.88, .345, .38))
for s in (1, -1):
    ball('wing_front', (1.42, s*.80, .87), (.98, .375, .36), PAINT, 56, .86); ball('wing_rear', (-1.62, s*.84, .87), (.88, .345, .38), PAINT, 56, .86)

# ---------- windows, doors ----------
for s in (1, -1):
    lo, hi = (0.3, 1.3) if s > 0 else (-1.3, -0.3)
    fw = [(.06, 1.285), (.66, 1.285), (.50, 1.42), (.30, 1.50), (.06, 1.515)]; rw = [(-.80, 1.285), (-.03, 1.285), (-.03, 1.518), (-.45, 1.525), (-.72, 1.44)]; qw = [(-1.30, 1.29), (-.90, 1.29), (-.86, 1.43), (-1.02, 1.45)]
    for nm, w in (('front', fw), ('rear', rw), ('quarter', qw)):
        patch(f'frame_{nm}', cabin, .008, rounded(grown(w, .022), .07), 'y', lo, hi, CHROME); patch(f'glass_{nm}', cabin, .014, rounded(w, .055), 'y', lo, hi, GLASS)
    for nm, a, b in (('front', .02, .88), ('rear', -.86, 0.0)):
        door = rounded([(a, .905), (b, .905), (b, 1.262), (a, 1.262)], .07)
        patch(f'gap_{nm}', tub, .003, grown(door, .008), 'y', lo*1.6, hi*1.2, BLACK); patch(f'door_{nm}', tub, .008, door, 'y', lo*1.6, hi*1.2, PALE if nm == 'rear' else PAINT)
        box('handle', (a+.13, s*on_tub(a+.13, 1.17, .016), 1.17), (.16, .03, .028), CHROME, .012)
    ball('mirror', (.80, s*.98, 1.37), (.05, .075, .075), CHROME, 24); tube('mirror_arm', [(.74, s*.66, 1.20), (.77, s*.84, 1.29), (.80, s*.97, 1.35)], .014, CHROME)
    for z in (1.12, 1.155): tube('trim_bonnet', [(x, s*on_tub(x, z), z) for x in np.linspace(.98, 1.75, 9)], .010, CHROME)
    for z in (1.0, 1.045): tube('trim_wing', [(x, s*on_wing(x, z, *REAR), z) for x in np.linspace(-2.22, -1.65, 9)], .011, CHROME)
for s in (1, -1):   # split windscreen and split rear window
    ws = [(s*.025, 1.255), (s*.64, 1.255), (s*.60, 1.44), (s*.44, 1.505), (s*.025, 1.525)]; bw = [(s*.03, 1.31), (s*.50, 1.31), (s*.45, 1.42), (s*.30, 1.475), (s*.03, 1.485)]
    patch('frame_screen', cabin, .008, rounded(grown(ws, .022), .06), 'x', .42, 1.3, CHROME); patch('glass_screen', cabin, .014, rounded(ws, .05), 'x', .44, 1.3, GLASS)
    patch('frame_back', cabin, .008, rounded(grown(bw, .022), .06), 'x', -2.2, -1.1, CHROME); patch('glass_back', cabin, .014, rounded(bw, .05), 'x', -2.2, -1.13, GLASS)

# ---------- front ----------
def grille(w, z0, z1, k=20): return rounded([(-w*.80, z0), (w*.80, z0), (w, z1-.12), (w*.55, z1), (-w*.55, z1), (-w, z1-.12)], .13, k)
def slab(name, pts, x0, x1, m, bv): o = prism(pts, 'x', x0, x1); o.name = name; o.data.materials[0] = m; bevel(o, bv, 3); return o
slab('grille_frame', grille(.41, .30, 1.21), 2.30, 2.565, CHROME, .035); slab('grille_dark', grille(.345, .36, 1.145), 2.4, 2.572, BLACK, .01)
for i in range(-6, 7):
    y = i*.05; top = 1.135 - .10*(abs(i)/6)**2.2
    tube('grille_bar', [(2.572, y*.86, .38), (2.60, y*.95, .75), (2.578, y, top)], .0145, CHROME)
tube('bonnet_ornament', [(2.60, 0, 1.12), (2.55, 0, 1.235), (2.3, 0, 1.262), (1.7, 0, 1.262)], .022, CHROME)
for s in (1, -1):
    cyl('headlight_rim', (2.22, s*.80, 1.02), .15, .20, (1, 0, 0), CHROME); ball('headlight', (2.31, s*.80, 1.02), (.05, .122, .122), HEAD, 32)
    ball('headlight_pod', (2.05, s*.80, 1.01), (.30, .15, .15), PAINT, 32)

# ---------- back ----------
for s in (1, -1):
    o = ball('tail_rim', (-2.33, s*.83, 1.03), (.10, .085, .17), CHROME, 32); ball('tail_light', (-2.375, s*.83, 1.03), (.085, .062, .14), TAIL, 32)
    for z in (.95, 1.0, 1.05, 1.10): box('tail_bar', (-2.452, s*.83, z), (.012, .10, .008), CHROME, 0)
box('boot_bar', (-2.475, 0, 1.0), (.02, .46, .022), CHROME, .008); ball('boot_badge', (-2.475, 0, 1.0), (.025, .045, .07), CHROME, 20)

# ---------- roof sign ----------
def signshape(w, z0, z1): return rounded([(-w, z0), (w, z0), (w*.82, z1), (-w*.82, z1)], .09, 8)
box('sign_base', (-.12, 0, 1.612), (.34, .92, .045), SKIRT, .015); slab('sign_frame', signshape(.42, 1.625, 1.90), -.245, .005, CHROME, .03)
slab('sign_front', signshape(.365, 1.655, 1.868), 0, .018, SIGN, .008); slab('sign_back', signshape(.365, 1.655, 1.868), -.258, -.24, SIGN, .008)

# ---------- skirt lamps, thrusters, pipes ----------
def on_skirt(s): x, y = at(s); a, b = at(s-.02), at(s+.02); n = Vector((b[1]-a[1], -(b[0]-a[0]), 0)).normalized(); return Vector((x, y, 0)), n if n.dot(Vector((x, y, 0))) > 0 else -n
quarter = d[-1]/4
for c in (0, 2*quarter):
    for off in (-1.52, -1.18, -.80, .80, 1.18, 1.52) if c == 0 else (-1.52, -1.0, -.5, .5, 1.0, 1.52):
        p, n = on_skirt(c+off); p.z = .56; cyl('lamp_rim', p, .062, .05, n, CHROME, 24); q = p + n*.022; ball('lamp', q, (.043, .043, .043), HEAD, 20)
for x, r in ((1.62, .36), (-.05, .30), (-1.66, .36)):
    for s in (1, -1):
        cyl('thruster', (x, s*.60, .165), r*.80, .13, (0, 0, 1), SKIRT, 40, r); cyl('thruster_ring', (x, s*.60, .098), r*.76, .03, (0, 0, 1), CHROME, 40); cyl('thruster_glow', (x, s*.60, .080), r*.62, .03, (0, 0, 1), TEAL, 40); cyl('thruster_band', (x, s*.60, .150), r*1.0, .035, (0, 0, 1), TEAL, 40)
for s in (1, -1):
    y = s*1.19
    tube('pipe_a', [(.98, s*1.15, .42), (.86, y, .46), (.78, y, .60), (.60, y, .635), (-.30, y, .635), (-.44, y, .635)], .024, SKIRT); tube('pipe_b', [(.92, s*1.15, .36), (.76, y, .42), (.66, y, .545), (.50, y, .57), (-.30, y, .57), (-.44, y, .57)], .020, PIPE)
    box('pipe_box', (-.56, s*1.185, .60), (.26, .09, .17), SKIRT, .02); tube('pipe_c', [(-.68, y, .60), (-.90, y, .60), (-1.02, y, .68), (-1.08, s*1.16, .74)], .022, SKIRT)
    for x in (.35, -.1): box('clip', (x, y, .602), (.035, .06, .14), CHROME, .008)
    box('hatch', (1.30, s*1.165, .56), (.34, .03, .22), SKIRT, .012)
    for z in (.50, .56, .62): box('vent', (1.30, s*1.182, z), (.24, .012, .022), BLACK, 0)

# ---------- dents, then join ----------
parts = [o for o in SC.objects if o.type == 'MESH']
DENTS = [(Vector((1.55, 1.14, 1.05)), .20, .045), (Vector((-1.9, -1.12, 1.02)), .17, .035), (Vector((-2.2, .35, 1.16)), .20, .035), (Vector((.95, -1.0, .95)), .14, .02)]
for o in parts:
    if o.data.materials[0] in (PAINT,):
        for v in o.data.vertices:
            for c, r, dp in DENTS:
                k = (v.co-c).length / r
                if k < 1: v.co -= Vector((c.x*.15, c.y, .25)).normalized() * dp * (1-k*k)**2


def grain(mat):
    """Fine pitting on enamel and rolled steel, in metres. No displaced geometry."""
    tree = mat.node_tree
    bsdf = next(n for n in tree.nodes if n.type == "BSDF_PRINCIPLED")
    coords = tree.nodes.new("ShaderNodeTexCoord")
    coords.location = (-960, -420)
    noise = tree.nodes.new("ShaderNodeTexNoise")
    noise.location = (-730, -420)
    noise.inputs["Scale"].default_value = 54
    noise.inputs["Detail"].default_value = 4
    noise.inputs["Roughness"].default_value = 0.68
    tree.links.new(coords.outputs["Object"], noise.inputs["Vector"])
    bump = tree.nodes.new("ShaderNodeBump")
    bump.location = (-450, -420)
    bump.inputs["Strength"].default_value = 0.52
    bump.inputs["Distance"].default_value = 0.0028
    tree.links.new(noise.outputs["Fac"], bump.inputs["Height"])
    tree.links.new(bump.outputs["Normal"], bsdf.inputs["Normal"])


# Weather the existing metalwork. Keep the colour in the mesh after export.
def patina(name, pos, base):
    x, y, z = pos
    chip = math.sin(x*173.2 + y*74.9 + z*117.8)*41791 % 1
    dirt = (0.079, 0.037, 0.012)
    fade = 0.035 + 0.10*chip
    if name == 'skirt':
        fade += max(0, .64-z) * (1 + chip)
        if abs(z-.44) < .025 and chip > .71:
            return (.36, .33, .27)
    elif name.startswith('door'):
        fade += max(0, .986-z)*3.5
        # One second-hand door still carries the donor's lighter yellow.
        if name == 'door_rear' and y > 0:
            base = (.80, .33, .015)
    elif name.startswith('wing'):
        for centre, radius, _ in DENTS:
            distance = (pos-centre).length/radius
            if distance < 1.15 and abs(z-centre.z+.08*(x-centre.x)) < .02+.036*chip and chip > .28:
                return (.25, .20, .14) if chip > .74 else (.17, .059, .022)
        if abs(y) > 1.10 and z < .987:
            fade += .28*chip
    elif name == 'cabin':
        fade += .32*max(0, 1-abs(x+.12)*4)*max(0, 1-abs(abs(y)-.44)*6)
    elif name.startswith('pipe'):
        fade += .19*chip
    return tuple(c*(1-fade)+d*fade for c,d in zip(base,dirt))

weathered = {PAINT, PALE, SKIRT, PIPE}
for material in weathered:
    grain(material)
    tree = material.node_tree
    base = tree.nodes.get("Principled BSDF").inputs["Base Color"]
    material.diffuse_color = base.default_value
    layer = tree.nodes.new("ShaderNodeVertexColor")
    layer.layer_name = "Patina"
    tree.links.new(layer.outputs["Color"], base)

for o in parts:
    material = o.data.materials[0]
    if material not in weathered:
        continue
    colors = o.data.color_attributes.new(name="Patina", type="BYTE_COLOR", domain="POINT")
    for v in o.data.vertices:
        colors.data[v.index].color = (*patina(o.name.partition(".")[0], v.co, material.diffuse_color), 1)

bpy.ops.object.select_all(action='DESELECT')
for o in parts: o.select_set(True)
bpy.context.view_layer.objects.active = parts[0]; bpy.ops.object.join(); cab = bpy.context.object; cab.name = 'cab_hackney_body_v01'; cab.data.name = cab.name
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True); SC.cursor.location = (0, 0, 0); bpy.ops.object.origin_set(type='ORIGIN_CURSOR')
bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.uv.smart_project(angle_limit=1.15, island_margin=.002); bpy.ops.object.mode_set(mode='OBJECT')
print('SIZE', [round(x, 3) for x in cab.dimensions], 'TRIANGLES', sum(len(p.vertices)-2 for p in cab.data.polygons), 'MATERIALS', len([m for m in cab.data.materials]))
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT, 'cab_hackney_body_v01.blend'))
bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, 'cab_hackney_body_v01.fbx'), use_selection=True, mesh_smooth_type='FACE', axis_forward='X', axis_up='Z', apply_unit_scale=True)
bpy.ops.export_scene.gltf(filepath=os.path.join(OUT, 'cab_hackney_body_v01.glb'), use_selection=True)

sc, out = SC, Path(OUT)
width, height, length = 2.4, 1.9, 5.2
quick = os.getenv("DRAFT")
# ---------- pictures ----------
w = bpy.data.worlds.new('w'); sc.world = w; w.use_nodes = True; bg = next(n for n in w.node_tree.nodes if n.type == 'BACKGROUND'); bg.inputs[0].default_value = (.16, .202, .27, 1); bg.inputs[1].default_value = .45
def light(at, e, size, col=(1, 1, 1)):
    l = bpy.data.lights.new('l', 'AREA'); l.energy = e; l.size = size; l.color = col; o = bpy.data.objects.new('l', l); o.location = at; o.rotation_euler = (Vector((0, 0, .8))-Vector(at)).to_track_quat('-Z', 'Y').to_euler(); sc.collection.objects.link(o)
    return l
light((4, 5, 6), 380, 3); light((-5, 3, 5), 375, 3, (1,.78,.57)); light((1, -6, 4), 200, 3, (.8, .9, 1))
# Long reflected strip lights pick out the curvature of the windscreen.
for sign in (-1,1):
    strip=light((3*sign,-4*sign,1.55),65,3.8,(.68,.84,1))
    strip.shape='RECTANGLE'
    strip.size_y=.19
cam = bpy.data.objects.new('c', bpy.data.cameras.new('c')); sc.collection.objects.link(cam); sc.camera = cam; cam.data.lens = 50
sc.render.engine = 'CYCLES'; sc.cycles.device = 'CPU'; sc.cycles.samples = 12; sc.cycles.use_denoising = True; sc.render.threads_mode = 'FIXED'; sc.render.threads = 10; sc.render.resolution_x, sc.render.resolution_y = 1100, 620; sc.view_settings.view_transform = 'AgX'
light((-3,-5,1),105,4,(.62,.77,1))
sc.render.resolution_percentage=46 if quick else 100
sc.cycles.samples=3 if quick else 12
for mat in bpy.data.materials:
    if mat.name not in {"paint_main", "paint_patch", "pipe", "metal"}:
        continue
    tree = mat.node_tree
    normal = tree.nodes.new("ShaderNodeNewGeometry").outputs["Normal"]
    dot = tree.nodes.new("ShaderNodeVectorMath")
    dot.operation = "DOT_PRODUCT"
    dot.inputs[1].default_value = (0.26, -0.32, 0.91)
    tree.links.new(normal, dot.inputs[0])
    ramp = tree.nodes.new("ShaderNodeValToRGB")
    ramp.color_ramp.interpolation = "CONSTANT"
    stops = ramp.color_ramp.elements
    stops[0].color = (0.45, 0.49, 0.56, 1)
    stops[1].position = 0.61
    stops.new(0.12).color = (0.79, 0.82, 0.86, 1)
    tree.links.new(dot.outputs["Value"], ramp.inputs[0])
    base = mat.node_tree.nodes.get("Principled BSDF").inputs["Base Color"]
    mix = tree.nodes.new("ShaderNodeMixRGB")
    mix.blend_type = "MULTIPLY"
    mix.inputs[0].default_value = 1
    if base.is_linked:
        tree.links.new(base.links[0].from_socket, mix.inputs[1])
    else:
        mix.inputs[1].default_value = base.default_value
    tree.links.new(ramp.outputs["Color"], mix.inputs[2])
    tree.links.new(mix.outputs[0], base)
sc.render.use_freestyle = True
sets = sc.view_layers[0].freestyle_settings.linesets
ink = sets[0] if sets else sets.new("Outline")
ink.select_crease = False
ink.linestyle = bpy.data.linestyles.new("Civic ink")
ink.linestyle.thickness = 1.32
ink.linestyle.color = (0.009, 0.015, 0.023)
ink.linestyle.alpha = 0.76

cam.data.type='ORTHO'
for label,pos in [('front',(7,6,2.6)),('back',(-8,-6,2.9)),('side',(0,10,.65))]:
    cam.location=Vector(pos)+Vector((0,0,height/2))
    cam.rotation_euler=(-Vector(pos)).to_track_quat('-Z','Y').to_euler()
    cam.data.ortho_scale=max(height*2.26,length*1.13 if label=='side' else .88*length+.72*width)
    sc.render.filepath=str(out/('view_'+label+'.png'))
    bpy.ops.render.render(write_still=True)
