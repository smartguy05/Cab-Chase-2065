"""The airship terminal that stands on the tallest tower of the city. Blender 5.3, in the background:

blender -b -noaudio --factory-startup --python-exit-code 1 -P terminal.py -- [render]

Its origin is the middle of the tower's roof. Ships moor with their bow against a gate 125 m from there, and their lowest point level
with the roof: tools/vehicles/airships/README.md. The pier of gate 0 points along +X.
"""
import math
import sys
from pathlib import Path

import bpy
import bmesh
from mathutils import Matrix, Vector

HERE = Path(__file__).resolve().parent
GATES = 6
GATE_AT = 125.
GATE_UP = 10.
TAU = math.tau
COLOURS = {
    'stone': ((.78,.76,.70),0,.55,0), 'stone_dark': ((.42,.43,.42),0,.6,0), 'gold': ((.86,.50,.14),.8,.32,0), 'metal': ((.20,.24,.27),.7,.42,0),
    'ink': ((.03,.045,.06),.2,.5,0), 'glass': ((.02,.09,.12),.3,.12,0), 'hedge': ((.03,.12,.035),0,.9,0),
    'glow_cabin': ((1,.66,.32),0,.5,1.1), 'glow_head': ((.62,.9,1),0,.5,2.6), 'glow_tail': ((1,.05,.02),0,.5,4), 'glow_go': ((.1,1,.45),0,.5,3),
}
mesh = bmesh.new()
SLOT = {n:i for i,n in enumerate(COLOURS)}


def add(points, faces, mat, smooth=False, at=Matrix()):
    vs = [mesh.verts.new(at @ Vector(p)) for p in points]
    for f in faces:
        face = mesh.faces.new([vs[i] for i in f])
        face.material_index = SLOT[mat]
        face.smooth = smooth


def box(mat, x, y, z, l, w, h, at=Matrix(), turn=0, lean=0):
    m = at @ Matrix.Translation((x,y,z)) @ Matrix.Rotation(turn,4,'Z') @ Matrix.Rotation(lean,4,'Y')
    p = [(sx*l/2,sy*w/2,sz*h/2) for sz in (-1,1) for sy in (-1,1) for sx in (-1,1)]
    add(p,[(0,2,3,1),(4,5,7,6),(0,1,5,4),(2,6,7,3),(0,4,6,2),(1,3,7,5)],mat,at=m)


def turned(mat, rings, n=72, at=Matrix(), top=True, bottom=True, a0=0., cap=None):
    """A shape turned on a lathe: rings are radius and height, from below. Each step has its own edge, so corners stay sharp."""
    for (r0,z0),(r1,z1) in zip(rings,rings[1:]):
        p = [(r*math.cos(a0+TAU*i/n),r*math.sin(a0+TAU*i/n),z) for r,z in ((r0,z0),(r1,z1)) for i in range(n)]
        add(p,[(i,(i+1)%n,n+(i+1)%n,n+i) for i in range(n)],mat,True,at)
    for (r,z),want,down in ((rings[0],bottom,True),(rings[-1],top,False)):
        if want and r > .01:
            p = [(r*math.cos(a0+TAU*i/n),r*math.sin(a0+TAU*i/n),z) for i in range(n)]
            add(p,[tuple(reversed(range(n))) if down else tuple(range(n))],cap or mat,at=at)


def round_about(n, make, a0=0.):
    for i in range(n):
        make(Matrix.Rotation(a0+TAU*i/n,4,'Z'),i)


def near_pier(a, room):
    """Whether a way out from the middle is this close to a pier, in radians."""
    step = TAU/GATES
    return abs((a+step/2)%step-step/2) < room


def crown():
    # The neck on the tower, and brackets that carry the forecourt
    turned('stone_dark',[(50,-16),(54,-9),(54,-3)],top=False)
    def bracket(m,_):
        p = [(53,-1,-14),(53,1,-14),(53,-1,-3),(53,1,-3),(80,-1,-4.2),(80,1,-4.2),(80,-1,-3),(80,1,-3)]
        add(p,[(0,1,3,2),(4,6,7,5),(0,4,5,1),(2,3,7,6),(0,2,6,4),(1,5,7,3)],'stone',at=m)
    round_about(36,bracket,TAU/72)
    # The forecourt, where cabs can land
    turned('stone',[(80,-3),(82,-2.2),(82,-.4),(81.4,0)],96)
    turned('gold',[(82.15,-1.6),(82.15,-1.0)],96,top=False,bottom=False)
    for r in (66.5,77):
        for i in range(96):
            a = TAU*(i+.5)/96
            if not near_pier(a,.09 if r > 70 else .11):
                box('glow_head' if r > 70 else 'glow_cabin',r*math.cos(a),r*math.sin(a),.05,1.9 if r > 70 else .5,.28,.12,turn=a+math.pi/2)
    def planter(m,i):
        box('stone',71,0,.5,2.2,7,1,m)
        box('hedge',71,0,1.5,1.7,6.5,1.3,m)
    round_about(GATES*2,lambda m,i: planter(m,i),TAU/GATES/4)
    # The concourse: warm light behind dark glass
    turned('stone',[(60,0),(60,1.2)],cap='stone')
    turned('glass',[(58,1.2),(58,13)],top=False,bottom=False)
    def mullion(m,i):
        box('stone',58.3,0,7.1,1.4,.55,11.8,m)
        # Somebody is always in, but not in every room
        for k,z in enumerate((3.6,7.2,10.8)):
            if (i*7+k*5)%9 not in (0,4):
                box('glow_cabin',58.05,2.55,z,.14,3.7,1.9,m)
    round_about(72,mullion)
    for z in (5.3,8.9):
        turned('gold',[(58.5,z-.16),(58.5,z+.16)],top=False,bottom=False)
    turned('stone',[(61,13),(64,13.8),(64,15.4),(63.4,15.8)],cap='stone_dark')
    turned('gold',[(64.12,14.3),(64.12,14.9)],top=False,bottom=False)
    def post(m,i):
        box('gold',62.6,0,16.5,.14,.14,1.4,m)
    round_about(120,post)
    turned('gold',[(62.7,17.15),(62.7,17.3)],120,top=False,bottom=False)
    # A garden on the roof, because this is the Halo
    for i in range(18):
        a = TAU*(i+.5)/18
        turned('hedge',[(.2,0),(1.9,1.1),(1.5,3.2),(.3,4.6)],9,Matrix.Translation((52*math.cos(a),52*math.sin(a),16.4)))
        turned('stone',[(1.5,0),(1.7,.9)],9,Matrix.Translation((52*math.cos(a),52*math.sin(a),15.7)))
    # The lounge, and its dome of gold
    turned('stone',[(43,15.7),(43,17)],cap='stone')
    turned('glass',[(40,17),(40,26)],top=False,bottom=False)
    def pillar(m,i):
        box('stone',40.6,0,21.5,1.3,1.0,9,m)
        if i%5 != 2:
            box('glow_cabin',40.05,3.5,21.3,.14,5.2,5.6,m)
    round_about(36,pillar)
    turned('stone',[(42,26),(44,26.6),(44,27.8)],cap='stone')
    dome = [(42*math.cos(t),27.8+15*math.sin(t)) for t in [math.pi/2*i/10 for i in range(9)]]
    turned('gold',dome,bottom=False,top=False)
    def rib(m,i):
        for (r0,z0),(r1,z1) in zip(dome,dome[1:]):
            box('stone',(r0+r1)/2+.1,0,(z0+z1)/2+.15,math.hypot(r1-r0,z1-z0)+.3,.7,.6,m,lean=math.atan2(z0-z1,r1-r0))
    round_about(18,rib)
    r,z = dome[-1]
    # The control tower
    turned('stone',[(r+1,z-1),(r+1,z+1.5),(7.5,z+3),(6.2,61)])
    def strip(m,i):
        box('glow_head',6.9,0,(z+62)/2,.3,.35,61-z-6,m)
    round_about(4,strip,TAU/8)
    turned('stone',[(6.5,60),(12,62.5),(12,63.3)])
    turned('glass',[(11,63.3),(12.6,68)],24,top=False,bottom=False)
    turned('glow_cabin',[(10.3,63.4),(11.6,64.4)],24,top=False,bottom=False)
    def frame(m,i):
        box('gold',11.9,0,65.7,.3,.3,4.9,m,lean=.33)
    round_about(24,frame)
    turned('stone',[(13.4,68),(13.8,68.6),(12.8,69.8),(3,71)])
    turned('metal',[(1.6,70.5),(1.1,92),(.35,108)],12)
    for z,r in ((78,5.5),(86,4),(94,2.6)):
        for k in range(3):
            a = TAU*k/3
            box('metal',r/2*math.cos(a),r/2*math.sin(a),z,r,.25,.25,turn=a)
            turned('glow_tail',[(.5,z-.5),(.5,z+.5)],8,Matrix.Translation((r*math.cos(a),r*math.sin(a),0)))
    turned('glow_tail',[(.3,107.5),(1.1,108.6),(.3,109.7)],12)


def pier(m, _):
    a,b = 57.,GATE_AT-5
    long,mid = b-a,(a+b)/2
    up = GATE_UP-4       # The floor of the walkway
    box('stone',mid,0,up-.6,long,11,1.2,m)
    box('gold',mid,0,up-.6,long-.4,11.3,.4,m)
    box('glass',mid,0,up+3,long,8.6,6,m)
    box('stone',mid,0,up+6.5,long+1,10.4,1,m)
    for s in (-1,1):
        for i in range(15):
            x = a+5+(long-8)*i/14
            box('stone',x,s*4.5,up+3,.5,.7,6,m)
            if i < 14 and (i*5+s)%7:
                box('glow_cabin',x+(long-8)/28,s*4.36,up+3,(long-8)/14-1.1,.14,3.3,m)
        box('glow_head',mid,s*5.3,up+7.1,long-6,.25,.25,m)
        # A truss under it, down to the brackets
        box('metal',mid+2,s*3.6,up-4.4,long-26,.8,.8,m)
        for i in range(8):
            x0 = a+12+(long-22)*i/8
            d = (long-22)/8
            box('metal',x0+d/2,s*3.6,up-2.8,math.hypot(d,3.2),.45,.45,m,lean=math.atan2(3.2,d)*(1 if i%2 else -1))
    # The gate: a collar that closes round the ship's bow, between two towers with lamps
    for s in (-1,1):
        box('stone',b-1.5,s*7.6,GATE_UP,7,3.4,16,m)
        box('gold',b-1.5,s*7.6,GATE_UP+8.3,7.5,3.9,.7,m)
        box('gold',b-1.5,s*7.6,GATE_UP-8.3,7.5,3.9,.7,m)
        for k,z in enumerate((-5,0,5)):
            box('glow_go' if k else 'glow_tail',b+2.1,s*7.6,GATE_UP+z,.3,1.5,.9,m)
        box('metal',b-1.5,s*7.6,GATE_UP+12,.5,.5,7,m)
        box('glow_tail',b-1.5,s*7.6,GATE_UP+15.8,.9,.9,.9,m)
    for k,(w,h) in enumerate(((11,8.6),(10.2,7.8),(11,8.6),(10.2,7.8),(11,8.6))):
        box('ink' if k%2 else 'metal',b+.5+k,0,GATE_UP-.2,1.02,w,h,m)


crown()
round_about(GATES,pier)
bmesh.ops.recalc_face_normals(mesh,faces=mesh.faces)
bpy.ops.wm.read_factory_settings(use_empty=True)
data = bpy.data.meshes.new('Terminal')
mesh.to_mesh(data)
for name,(rgb,metal,rough,glow) in COLOURS.items():
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    p = next(n for n in mat.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')
    p.inputs['Base Color'].default_value = (*(c*(.15 if glow else 1) for c in rgb),1)
    p.inputs['Metallic'].default_value = metal
    p.inputs['Roughness'].default_value = rough
    if glow:
        p.inputs['Emission Color'].default_value = (*rgb,1)
        p.inputs['Emission Strength'].default_value = glow
    data.materials.append(mat)
thing = bpy.data.objects.new('Terminal',data)
bpy.context.scene.collection.objects.link(thing)
bpy.ops.export_scene.gltf(filepath=str(HERE/'terminal.glb'),export_format='GLB',export_yup=True,export_animations=False)
print('terminal:',sum(len(p.vertices)-2 for p in data.polygons),'triangles',[round(v,1) for v in thing.dimensions])

if 'render' in sys.argv:
    scene = bpy.context.scene
    world = scene.world = bpy.data.worlds.new('Sky')
    world.use_nodes = True
    next(n for n in world.node_tree.nodes if n.type == 'BACKGROUND').inputs[0].default_value = (.30,.42,.55,1)
    sun = bpy.data.objects.new('Sun',bpy.data.lights.new('Sun','SUN'))
    sun.data.energy = 3.5
    sun.rotation_euler = (.9,.2,.6)
    scene.collection.objects.link(sun)
    cam = scene.camera = bpy.data.objects.new('Camera',bpy.data.cameras.new('Camera'))
    scene.collection.objects.link(cam)
    cam.data.clip_end = 3000
    scene.render.engine = 'CYCLES'
    scene.cycles.samples = 24
    scene.render.resolution_x,scene.render.resolution_y = 1500,900
    for name,at,to in (('far',(-230,-250,130),(0,0,20)),('near',(-95,-100,14),(0,-10,22)),('gate',(175,-42,26),(110,0,10))):
        cam.location = at
        cam.rotation_euler = (Vector(to)-Vector(at)).to_track_quat('-Z','Y').to_euler()
        scene.render.filepath = str(HERE/f'terminal_{name}.png')
        bpy.ops.render.render(write_still=True)
