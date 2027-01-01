"""The edge of the city: one length of its wall, the tower at a corner, a fan, and two piles of wrecks. Blender 5.3, in the background:

blender -b -noaudio --factory-startup --python-exit-code 1 -P edge.py -- [render]

+X points out of the city, and the wall runs along Y. The origin of the wall is the foot of its inner face, in the middle. A pile has the
same origin, so it leans on whatever it is put in front of. A fan has its axle at the origin. The wrecks are this game's own vehicles.
"""
import math
import random
import sys
from pathlib import Path

import bpy
import bmesh
from mathutils import Matrix, Vector, noise

HERE = Path(__file__).resolve().parent
LONG,HIGH,THICK = 110.,600.,26.
SHELF_Z,SHELF_M = 430.,46.
FANS = (215.,528.)     # Their axles. tuning.json has these too
FAN_R = 40.
TAU = math.tau
COLOURS = {
    'concrete': ((.30,.28,.25),0,.9,0), 'concrete_dark': ((.15,.14,.13),0,.9,0), 'steel': ((.16,.17,.18),.6,.6,0), 'rust': ((.20,.075,.03),.2,.9,0),
    'black': ((.012,.013,.015),0,.8,0), 'hazard': ((.75,.42,.03),0,.6,0), 'glow_red': ((1,.06,.02),0,.5,5), 'glow_lamp': ((1,.72,.4),0,.5,9), 'glow_back': ((1,.42,.10),0,.6,7),
    'wreck_rust': ((0.357,0.147,0.074),.1,.95,0), 'wreck_ochre': ((0.525,0.315,0.105),.1,.85,0), 'wreck_teal': ((0.126,0.315,0.294),.1,.85,0), 'wreck_red': ((0.504,0.084,0.063),.1,.85,0),
    'wreck_bone': ((0.567,0.483,0.357),.1,.9,0), 'wreck_blue': ((0.126,0.189,0.357),.1,.85,0), 'wreck_grey': ((0.231,0.231,0.231),.2,.9,0),
}
WRECKS = ('hearth','pip','pip_moss','regent','regent_claret','kettle','skip','trestle','dart','dart_jade','porterfield','lancet','vesper','diadem','span','loop','porter','skiff','wrench','snake')


class Shape:
    def __init__(self):
        self.mesh = bmesh.new()
        self.slots = {}

    def slot(self, mat):
        return self.slots.setdefault(mat,len(self.slots))

    def add(self, points, faces, mat, at=Matrix(), smooth=False):
        vs = [self.mesh.verts.new(at @ Vector(p)) for p in points]
        for f in faces:
            face = self.mesh.faces.new([vs[i] for i in f])
            face.material_index = self.slot(mat)
            face.smooth = smooth

    def box(self, mat, x, y, z, l, w, h, turn=None):
        m = Matrix.Translation((x,y,z)) @ (turn or Matrix())
        p = [(sx*l/2,sy*w/2,sz*h/2) for sz in (-1,1) for sy in (-1,1) for sx in (-1,1)]
        self.add(p,[(0,2,3,1),(4,5,7,6),(0,1,5,4),(2,6,7,3),(0,4,6,2),(1,3,7,5)],mat,m)

    def ring(self, mat, rows, y, z, n=48):
        """Turned round the X axis: rows are x and radius."""
        for (x0,r0),(x1,r1) in zip(rows,rows[1:]):
            p = [(x,y+r*math.cos(TAU*i/n),z+r*math.sin(TAU*i/n)) for x,r in ((x0,r0),(x1,r1)) for i in range(n)]
            self.add(p,[(i,(i+1)%n,n+(i+1)%n,n+i) for i in range(n)],mat,smooth=True)

    def disc(self, mat, x, y, z, r, n=48):
        self.add([(x,y+r*math.cos(TAU*i/n),z+r*math.sin(TAU*i/n)) for i in range(n)],[tuple(range(n))],mat)

    def save(self, name):
        bmesh.ops.recalc_face_normals(self.mesh,faces=self.mesh.faces)
        data = bpy.data.meshes.new(name)
        self.mesh.to_mesh(data)
        for mat in self.slots:
            data.materials.append(material(mat))
        thing = bpy.data.objects.new(name,data)
        bpy.context.scene.collection.objects.link(thing)
        bpy.ops.object.select_all(action='DESELECT')
        thing.select_set(True)
        bpy.ops.export_scene.gltf(filepath=str(HERE/f'{name}.glb'),export_format='GLB',export_yup=True,export_animations=False,use_selection=True)
        print('edge:',name,sum(len(p.vertices)-2 for p in data.polygons),'triangles',[round(v,1) for v in thing.dimensions])
        return thing


def material(name):
    if name in bpy.data.materials:
        return bpy.data.materials[name]
    rgb,metal,rough,glow = COLOURS[name]
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    p = next(n for n in mat.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')
    p.inputs['Base Color'].default_value = (*(c*(.15 if glow else 1) for c in rgb),1)
    p.inputs['Metallic'].default_value = metal
    p.inputs['Roughness'].default_value = rough
    if glow:
        p.inputs['Emission Color'].default_value = (*rgb,1)
        p.inputs['Emission Strength'].default_value = glow
    return mat


def stripes(s, x, y0, y1, z, h):
    """Slanting bars of warning paint on a face that looks into the city."""
    n = max(1,round((y1-y0)/(h*1.6)))
    w = (y1-y0)/n
    for i in range(n):
        a = y0+i*w
        s.add([(x,a,z),(x,a+w*.5,z),(x,a+w,z+h),(x,a+w*.5,z+h)],[(0,1,2,3)],'hazard')


def wall():
    s = Shape()
    rng = random.Random('wall')
    s.box('concrete',THICK/2,0,HIGH/2,THICK,LONG,HIGH)
    # Slabs, no two quite flush, and seams between them
    rows = 20
    for j in range(rows):
        for i in range(5):
            y,z = -LONG/2+(i+.5)*LONG/5,(j+.5)*HIGH/rows
            if any(math.hypot(y,z-f) < FAN_R+9 for f in FANS) or abs(z-SHELF_Z) < 16:
                continue
            s.box(rng.choice(('concrete','concrete','concrete_dark')),-.5,y,z,1+rng.random()*1.4,LONG/5-1,HIGH/rows-1)
            if rng.random() < .22:      # Something has run down it for years
                long = rng.uniform(10,24)
                s.box('rust',-1.6,y+rng.uniform(-6,6),z-long/2+12,.5,rng.uniform(.6,2.4),long)
    # A pier at each joint. Half of it belongs to the next length
    for e in (-1,1):
        s.box('concrete_dark',-5,e*(LONG/2-2.5),HIGH/2+6,10,5,HIGH+12)
        for z in range(40,int(HIGH),80):
            s.box('steel',-5.3,e*(LONG/2-2.6),z,11,5.4,3)
        s.box('glow_red',-5,e*(LONG/2-2.5),HIGH+14,3,3,4)
        s.box('glow_red',-10.3,e*(LONG/2-1.5),SHELF_Z+34,.6,1.4,10)
    for f in FANS:
        s.ring('steel',((-.5,FAN_R+9),(-7,FAN_R+7),(-8,FAN_R+4),(-7,FAN_R+1.5),(4,FAN_R+1)),0,f)
        s.ring('hazard',((-8.1,FAN_R+5.6),(-8.3,FAN_R+4.4),(-8.1,FAN_R+3.2)),0,f)
        # Light from outside comes through the gas, so the blades are dark before it
        s.disc('glow_back',-1.6,0,f,FAN_R+1.2)
        for k in range(12):             # The grille behind the blades
            a = TAU*k/12
            s.box('steel',-2.2,20*math.cos(a),f+20*math.sin(a),.8,FAN_R,.9,Matrix.Rotation(a,4,'X'))
        for r in (14,27):
            s.ring('steel',((-2.7,r+.6),(-2.7,r-.6)),0,f)
        for k in range(8):
            a = TAU*(k+.5)/8
            s.box('glow_lamp',-8.6,(FAN_R+4.4)*math.cos(a),f+(FAN_R+4.4)*math.sin(a),.8,2.4,2.4,Matrix.Rotation(a,4,'X'))
    # The shelf that catches whoever falls from higher up
    s.box('concrete',-SHELF_M/2,0,SHELF_Z-3,SHELF_M,LONG,6)
    s.box('steel',-SHELF_M+.5,0,SHELF_Z+2.5,1.6,LONG,9)
    stripes(s,-SHELF_M-.4,-LONG/2,LONG/2,SHELF_Z-1.5,7)
    for i in range(5):
        y = -LONG/2+(i+.5)*LONG/5
        s.add([(0,y-1,SHELF_Z-44),(0,y+1,SHELF_Z-44),(0,y-1,SHELF_Z-6),(0,y+1,SHELF_Z-6),(-SHELF_M+3,y-1,SHELF_Z-9),(-SHELF_M+3,y+1,SHELF_Z-9),(-SHELF_M+3,y-1,SHELF_Z-6),(-SHELF_M+3,y+1,SHELF_Z-6)],
              [(0,1,3,2),(4,6,7,5),(0,4,5,1),(2,3,7,6),(0,2,6,4),(1,5,7,3)],'steel')
    # Pipes, and a walk along the top
    for y,r,top in ((-47,2,SHELF_Z-6),(-42,1.2,SHELF_Z-6),(46,1.6,HIGH)):
        s.add([(-2.6-r+r*math.cos(TAU*i/10),y+r*math.sin(TAU*i/10),z) for z in (0,top) for i in range(10)],[(i,(i+1)%10,10+(i+1)%10,10+i) for i in range(10)],'rust',smooth=True)
    s.box('concrete',THICK/2,0,HIGH+2,THICK+10,LONG,4)
    stripes(s,-5.1,-LONG/2,LONG/2,HIGH+.3,3.4)
    for x in (-4,THICK+4):
        for z in (6,8):
            s.box('steel',x,0,HIGH+z,.4,LONG,.4)
        for i in range(11):
            s.box('steel',x,-LONG/2+(i+.5)*LONG/11,HIGH+6,.5,.5,4)
    for i in range(5):
        s.box('glow_lamp',-5.3,-LONG/2+(i+.5)*LONG/5,HIGH-3,1,5,1)
    return s.save('edge_wall')


def corner():
    s = Shape()
    w = 62
    s.box('concrete_dark',0,0,HIGH/2+15,w,w,HIGH+30)
    for z in range(50,int(HIGH),90):
        s.box('steel',0,0,z,w+3,w+3,4)
    s.box('concrete',0,0,HIGH+33,w+12,w+12,8)
    for a in range(4):
        m = Matrix.Rotation(TAU*a/4,4,'Z')
        for y in (-12,12):
            p = m @ Vector((w/2+.6,y,HIGH-40))
            s.box('glow_lamp',p.x,p.y,p.z,1.2 if a%2 == 0 else 5,5 if a%2 == 0 else 1.2,50)
    s.box('steel',0,0,HIGH+70,4,4,70)
    s.box('glow_red',0,0,HIGH+107,6,6,6)
    return s.save('edge_corner')


def fan():
    s = Shape()
    s.ring('steel',((-5,.1),(-4.6,3),(-3,5.4),(3,6)),0,0,24)
    s.ring('hazard',((-3.05,5.55),(-2.2,5.75)),0,0,24)
    blades = 7
    for k in range(blades):
        m = Matrix.Rotation(TAU*k/blades,4,'X')
        rows = []
        for i in range(7):              # From the hub to the tip, less and less twisted
            t = i/6
            r,wide,twist = 5+(FAN_R-6)*t,6+9*math.sin(math.pi*min(1,t*.75+.1)),math.radians(58-36*t)
            for e in (-1,1):
                for thick in (-.35,.35):
                    u = e*wide/2
                    rows.append((u*math.sin(twist)*.55+thick*math.cos(twist),u*math.cos(twist)-thick*math.sin(twist),r))
        faces = [(0,2,3,1),(24,25,27,26)]
        for i in range(6):
            a,b = i*4,i*4+4
            faces += [(a,b,b+2,a+2),(a+1,a+3,b+3,b+1),(a,a+1,b+1,b),(a+2,b+2,b+3,a+3)]
        s.add(rows,faces,'rust' if k in (2,5) else 'steel',m)
    return s.save('edge_fan')


def vehicles():
    """Every kind of wreck once, simple and whole: lists of points, and of faces with the name of their material."""
    made = {}
    for path in sorted(HERE.parent.glob('vehicles/*/vehicles/*')):
        if path.name not in WRECKS:
            continue
        for kind,file in (('simple',path/f'{path.name}_simple.glb'),('whole',path/f'{path.name}.glb')):
            before = set(bpy.data.objects)
            bpy.ops.import_scene.gltf(filepath=str(file))
            new = [o for o in bpy.data.objects if o not in before]
            points,faces = [],[]
            bpy.context.view_layer.update()
            for o in new:
                if o.type == 'MESH':
                    base = len(points)
                    points += [o.matrix_world @ v.co for v in o.data.vertices]
                    faces += [([base+i for i in f.vertices],o.data.materials[f.material_index].name.split('.')[0]) for f in o.data.polygons]
            for o in new:
                bpy.data.objects.remove(o)
            made[path.name,kind] = points,faces
    return made


def pile(name, kinds):
    """A slope of wrecks, 56 m along the wall and 42 m out of it, on a heap of rubble that nobody sees through them."""
    s = Shape()
    rng = random.Random(name)
    wide,deep,high = 56,40,26
    up = lambda x,y: high*max(0,1+x/deep)**1.35*(.78+.3*noise.noise((y*.06,x*.05,len(name)+ord(name[-1]))))
    n = 12
    grid = [(-deep*i/n,wide*(j/n-.5),max(0,up(-deep*i/n,wide*(j/n-.5))-1.5)+rng.uniform(-.5,.5)*(0<i<n)) for i in range(n+1) for j in range(n+1)]
    s.add(grid,[(i*(n+1)+j,i*(n+1)+j+1,(i+1)*(n+1)+j+1,(i+1)*(n+1)+j) for i in range(n) for j in range(n)],'black')
    names = sorted({k for k,_ in kinds})
    paints = ('wreck_rust','wreck_rust','wreck_rust','wreck_grey','wreck_ochre','wreck_teal','wreck_red','wreck_bone','wreck_blue','wreck_grey')
    spots = []
    for _ in range(9000):
        x,y = -deep*rng.random()**1.15-1,wide*(rng.random()-.5)
        if all(math.dist((x,y),p) > 2.9 for p in spots):
            spots.append((x,y))
    for i,(x,y) in enumerate(spots):
        which = rng.choice(names)
        points,faces = kinds[which,'whole' if i%40 == 0 else 'simple']
        low = min(p.z for p in points); tall = max(p.z for p in points)-low
        size = max(max(abs(p.x) for p in points),max(abs(p.y) for p in points))
        squash,shrink = rng.uniform(.55,.95),min(1,8/size)
        turn = Matrix.Rotation(rng.uniform(0,TAU),4,'Z') @ Matrix.Rotation(rng.choice((0,0,.4,-.5,1.2,math.pi,math.pi*.9))+rng.uniform(-.3,.3),4,'X') @ Matrix.Rotation(rng.uniform(-.7,.7),4,'Y')
        at = Matrix.Translation((x,y,up(x,y)+tall*.1+rng.random()**2*3.2)) @ turn
        seed = Vector((i*3.1,i*1.7,0))
        bent = []
        for p in points:
            q = Vector((p.x*shrink,p.y*shrink,(p.z-low-tall/2)*squash*shrink))
            bent.append(q+noise.noise_vector(q*.45+seed)*.55)
        a,b = rng.choice(paints),rng.choice(paints)
        look = {'paint_main':a,'paint_second':b,'glass':'black'}
        if i%11 == 0:     # Nobody came back to switch them off
            look.update(glow_head='glow_lamp',glow_tail='glow_red')
        vs = [s.mesh.verts.new(at @ p) for p in bent]
        for f,mat in faces:
            try:
                face = s.mesh.faces.new([vs[k] for k in f])
            except ValueError:
                continue
            face.material_index = s.slot(look.get(mat,'wreck_grey'))
    print(len(spots),'wrecks')
    return s.save(name)


bpy.ops.wm.read_factory_settings(use_empty=True)
things = {'wall':wall(),'corner':corner(),'fan':fan()}
kinds = vehicles()
things['a'],things['b'] = pile('edge_pile_a',kinds),pile('edge_pile_b',kinds)

if 'render' in sys.argv:
    scene = bpy.context.scene
    things['corner'].hide_render = True
    def put(thing, at, mirror=False):
        o = bpy.data.objects.new('Copy',thing.data)
        o.location = at
        o.scale.y = -1 if mirror else 1
        scene.collection.objects.link(o)
    for k in (-1,0,1):
        put(things['wall'],(0,k*LONG,0))
        for f in FANS:
            put(things['fan'],(-5,k*LONG,f))
        for z in (0,SHELF_Z):
            put(things['a'],(-1,k*LONG-27.5,z),k == 1)
            put(things['b'],(-1,k*LONG+27.5,z),k == 0)
    for o in things.values():
        o.hide_render = True
    world = scene.world = bpy.data.worlds.new('Sky')
    world.use_nodes = True
    next(n for n in world.node_tree.nodes if n.type == 'BACKGROUND').inputs[0].default_value = (.30,.36,.42,1)
    sun = bpy.data.objects.new('Sun',bpy.data.lights.new('Sun','SUN'))
    sun.data.energy = 3.5
    sun.rotation_euler = (.7,-.5,.3)
    scene.collection.objects.link(sun)
    cam = scene.camera = bpy.data.objects.new('Camera',bpy.data.cameras.new('Camera'))
    scene.collection.objects.link(cam)
    cam.data.clip_end = 3000
    scene.render.engine = 'CYCLES'
    scene.cycles.samples = 16
    scene.render.resolution_x,scene.render.resolution_y = 1400,840
    for name,at,to in (('wall',(-260,-130,560),(0,10,500)),('shelf',(-105,-45,470),(-10,8,445)),('pile',(-75,-25,24),(-14,5,9))):
        cam.location = at
        cam.rotation_euler = (Vector(to)-Vector(at)).to_track_quat('-Z','Y').to_euler()
        scene.render.filepath = str(HERE/f'edge_{name}.png')
        bpy.ops.render.render(write_still=True)
