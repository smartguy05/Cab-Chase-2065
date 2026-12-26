ident,title='comet','Comet'
width,height,length=2.3,1.9,5.0
primary,secondary,accent=('E81754', '3B145B', '93FF39')
# Original Cab Chase 2165 geometry. Run with Blender -b --factory-startup -P this_script.py -- OUTPUT_FOLDER
import bpy,bmesh,sys,os,json,math
from mathutils import Vector,Matrix
from mathutils.bvhtree import BVHTree
from pathlib import Path
from math import sin,cos,pi
out=Path(sys.argv[sys.argv.index('--')+1]).resolve()
out.mkdir(exist_ok=True,parents=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
sc=bpy.context.scene
def material(name,h,metal=.25,rough=.3,light=0):
    rgb=tuple((c/255)**2.2 for c in bytes.fromhex(h))+(1,)
    m=bpy.data.materials.new(name)
    m.diffuse_color=rgb
    m.use_nodes=True
    node=m.node_tree.nodes.get('Principled BSDF').inputs
    for k,v in [('Base Color',rgb),('Metallic',metal),('Roughness',rough),('Emission Color',rgb),('Emission Strength',light)]:
        node[k].default_value=v
    return m
P=material('paint_main',primary,.08,.65)
S=material('paint_second',secondary,.075,.73)
M=material('steel','586376',.68,.61)
C=material('chrome','CED6DB',.79,.41)
K=material('rubber','151923',.03,.88)
G=material('glass','132339',.16,.24)
A=material('trim',accent,.48,.57)
H=material('glow_head','FFF0CE',0,.2,5)
T=material('glow_tail','FF2538',0,.2,4)
J=material('glow_thruster','37FFE5',0,.2,4)
L=material('glow_sign','FFB428',0,.25,3)
sides=(-1,1)
def mesh(name,vs,fs,m,b=0,smooth=False):
    data=bpy.data.meshes.new(name)
    data.from_pydata(vs,[],fs)
    bm=bmesh.new()
    bm.from_mesh(data)
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    if b:
        bmesh.ops.bevel(bm,geom=[e for e in bm.edges if e.calc_face_angle()>.42],offset=b,segments=5 if b>.02 else 3,affect='EDGES',clamp_overlap=True)
    assert all(e.is_manifold for e in bm.edges),name
    for f in bm.faces: f.smooth=smooth or bool(b)
    bm.to_mesh(data)
    bm.free()
    data.materials.append(m)
    ob=bpy.data.objects.new(name,data)
    sc.collection.objects.link(ob)
    if b:
        mod=ob.modifiers.new('Panel normals','WEIGHTED_NORMAL')
        mod.weight=80
    return ob
def shell(name,rings,m,b=0,smooth=False):
    n=len(rings[0])
    k=(len(rings)-1)*n
    f=[tuple(range(n)),tuple(range(k,k+n))]
    for i in range(k):
        j=i+1 if (i+1)%n else i+1-n
        f.append((i,j,j+n,i+n))
    return mesh(name,sum(rings,[]),f,m,b,smooth)
def box(name,x,y,z,l,w,h,m,b=.02,tilt=0,roll=0):
    rot=Matrix.Rotation(tilt,3,'Y')@Matrix.Rotation(roll,3,'X')
    return shell(name,[[Vector((x,y,z))+rot@Vector((i*l/2,j*w/2,t*h/2)) for i,j in [(1,1),(-1,1),(-1,-1),(1,-1)]] for t in sides],m,min(b,min(l,w,h)*.46))
def disc(name,x,y,z,r,d,m,axis='z',n=48,b=.009):
    def point(a,t):
        u,v,q=r*cos(a),r*sin(a),t*d/2
        return (x+q,y+u,z+v) if axis=='x' else (x+u,y+q,z+v) if axis=='y' else (x+u,y+v,z+q)
    return shell(name,[[point(i*2*pi/n,t) for i in range(n)] for t in sides],m,min(d*.4,b))
def hull(name,levels,m,y=0):
    # Rounded plan sections, each given as height, aft, fore, half beam, corner radius.
    rings=[]
    for z,a,f,w,r in levels:
        ring=[]
        for k,(x0,y0) in enumerate([(f-r,w-r),(a+r,w-r),(a+r,-w+r),(f-r,-w+r)]):
            for j in range(13):
                t=(k+j/12)*pi/2
                ring.append((x0+r*cos(t),y+y0+r*sin(t),z))
        rings.append(ring)
    ob=shell(name,rings,m,0,True)
    for p in list(ob.data.polygons)[:2]: p.use_smooth=False
    return ob
def sign(x,z,w=.94,h=.27):
    box('Meter foot',x,0,z,.48,w+.11,.09,K,.04)
    box('Meter frame',x,0,z+h*.48,.33,w,h,C,.06)
    for s in sides: box('Blank fare sign',x+s*.161,0,z+h*.48,.048,w-.074,h-.065,L,.022)
def pads(xs,y,r):
    for x in xs:
        for s in sides:
            for z,q,d,m in [(.22,1,.25,M),(.117,.97,.072,K),(.072,.95,.057,J),(.032,.87,.054,M),(.018,.74,.036,J)]:
                disc('Lift unit',x,s*y,z,r*q,d,m)
def lamp(x,y,z,r,t=1):
    for off,q,m in [(0,1.22,K),(.032,1.09,C),(.057,.88,H if t==1 else T)]:
        disc('Headlamp' if t==1 else 'Stop lamp',x+off*t,y,z,r*q,.055,m,'x')
def door(x,y,z,l,h,s,m):
    box('Door seal',x,s*y,z,l,.07,h,K,.032)
    box('Door skin',x,s*(y+.015),z,l-.032,.064,h-.035,m,.03)
    box('Latch well',x-l*.31,s*(y+.05),z+h*.25,.221,.025,.058,K)
    box('Handle',x-l*.31,s*(y+.073),z+h*.25,.18,.037,.031,C)
# Street sprinter. Twin hot boost nacelles and a ludicrous little hire light under the wing.
hull('Splitter',[(.162,-2.229,2.29,.764,.39),(.274,-2.366,2.532,1.017,.359),(.351,-2.32,2.492,1.048,.365)],S)
hull('Wedge',[(.334,-2.292,2.496,1.035,.365),(.534,-2.293,2.428,1.058,.417),(.769,-2.294,1.937,1.001,.429),(1.035,-2.209,.995,.828,.39)],P)
hull('Visor',[(.723,-1.595,1.982,.842,.587),(1.163,-1.366,1.041,.77,.59),(1.459,-.972,.338,.613,.549),(1.545,-.761,.021,.374,.359)],G)
hull('Brow',[(1.421,-1.062,.457,.623,.601),(1.521,-.916,.227,.516,.509),(1.592,-.666,.026,.327,.311)],P)
sign(-.287,1.59,.72,.218)
for s in sides:
    y=s*.811
    hull('Engine nacelle',[(.267,-2.314,.715,.249,.238),(.594,-2.368,1.052,.34,.327),(.954,-2.329,.45,.327,.314),(1.191,-2.233,-.365,.235,.219),(1.253,-2.155,-.929,.126,.124)],S,y)
    for x,r,d,m in [(-2.263,.384,.25,P),(-2.407,.353,.095,M),(-2.455,.315,.043,J),(-2.473,.263,.055,K),(-2.496,.168,.035,J),(-2.512,.124,.033,M)]:
        disc('Boost throat',x,y,.745,r,d,m,'x',64)
    box('Wing strut',-1.889,y,1.369,.213,.117,.802,M,.03,-.328)
    box('End plate',-2.072,s*1.105,1.695,.596,.076,.376,P,.029,-.19)
    box('Acid tip',-2.072,s*1.147,1.739,.504,.025,.044,A,.01,-.19)
    box('Blade headlight',2.402,s*.566,.509,.079,.485,.084,H,.03,-.754)
    box('Rear blade',-2.325,s*.282,.885,.128,.548,.083,T)
    for j in range(4):
        box('Gill',-1.47+.168*j,s*1.125,.793,.091,.072,.33,M,.019,.339)
    box('Skirt flash',.106,s*1.046,.367,3.902,.049,.057,A,.022)
    door(1.347,1.024,.553,.954,.272,s,P)
    box('Wing mirror',1.03,s*.928,.846,.339,.408,.116,S,.051,.206)
    box('Rail',-.69,s*.715,1.261,.092,.086,.445,P,.029,-.41,s*.445)
box('Carbon wing',-2.031,0,1.716,.434,2.182,.104,S,.047,-.19)
box('Wing light',-2.237,0,1.673,.048,1.704,.043,T)
box('Rear bumper',-2.323,0,.421,.164,1.253,.161,K)
for j in range(-3,4):box('Diffuser',-2.235,j*.125,.294,.483,.04,.277,M,.016,.285)
pads([-1.658,1.522],.762,.33)
for s in sides:
    box('Boost fairing',-1.29,s*1.141,.561,1.762,.044,.051,A,.017)
    box('Lamp recess',2.368,s*.566,.509,.112,.598,.141,K,.035,-.754)
    for j in range(4):
        box('Radiator',1.583+j*.135,s*.501,.852-j*.038,.069,.309,.039,S,.014,.273)
    for i in range(8):
        a=i*pi/4
        box('Turbine tab',-2.506,s*.811+.216*cos(a),.745+.216*sin(a),.037,.101,.026,M,.009,0,a+.32)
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


def mix(base, stain, amount):
    amount=min(.95,max(0,amount))
    return tuple(c*(1-amount)+d*amount for c,d in zip(base,stain))

pitch=.059
panels={'Engine nacelle':(0,2),'Wedge':(0,2),'Splitter':(0,),'End plate':(0,2)}
def weather(name,x,y,z,fleck,base):
    dirt=.016+.07*fleck
    if name in ('Engine nacelle','Boost throat','Gill','Wing strut'):
        # Soot and heat tint collect at the two boost outlets.
        heat=max(0,min(1,(-x-1.51)*1.17))
        base=mix(base,(.26,.092,.039),heat*(.18+fleck*.25))
        dirt+=heat*heat*(.27+.43*fleck)
    if name in ('Splitter','Wedge') and x>1.77 and z<.58:
        dirt+=.19*fleck
        if fleck>.91: return (.185,.113,.1)
    if name=='End plate' and y<0:
        base=(.22,.026,.119)
    return mix(base,(.022,.016,.031),dirt)
# Additional samples on broad panels, with no movement of the original surfaces.
for ob in list(sc.objects):
    data=ob.data
    mat=data.materials[0]
    if mat not in (P,S,M,A): continue
    name=ob.name.partition('.')[0]
    if name in panels:
        bm=bmesh.new()
        bm.from_mesh(data)
        for axis in panels[name]:
            normal=Vector((int(axis==0),int(axis==1),int(axis==2)))
            lo=min(v.co[axis] for v in bm.verts)
            hi=max(v.co[axis] for v in bm.verts)
            steps=int((hi-lo)/pitch)
            for j in range(1,steps):
                bmesh.ops.bisect_plane(bm,geom=bm.verts[:]+bm.edges[:]+bm.faces[:],
                    plane_co=normal*(lo+j*(hi-lo)/steps),plane_no=normal,dist=.0001)
        assert all(e.is_manifold for e in bm.edges), name
        bm.to_mesh(data)
        bm.free()
    colors=data.color_attributes.new(name='Patina',type='BYTE_COLOR',domain='POINT')
    for v in data.vertices:
        x,y,z=v.co
        fleck=sin(x*233.7+y*84.75+z*37.3)*43758.54%1
        color=weather(name,x,y,z,fleck,mat.diffuse_color[:3])
        colors.data[v.index].color=(*color,1)

for mat in (P,S,M,A):
    grain(mat)
    tree=mat.node_tree
    layer=tree.nodes.new('ShaderNodeVertexColor')
    layer.layer_name='Patina'
    tree.links.new(layer.outputs['Color'],tree.nodes.get('Principled BSDF').inputs['Base Color'])

# Bake centred dimensions and verify connected bodywork.
bpy.ops.object.select_all(action='SELECT')
parts=list(sc.objects)
bpy.context.view_layer.objects.active=parts[0]
bpy.ops.object.convert(target='MESH')
parts=list(sc.objects)
coords=[v.co for o in parts for v in o.data.vertices]
lo,hi=[Vector(map(fn,zip(*coords))) for fn in (min,max)]
shift=(lo+hi)/2
shift.z=lo.z
scale=Matrix.Diagonal(Vector([v/(hi[i]-lo[i]) for i,v in enumerate((length,width,height))]+[1]))
trees=[]
for o in parts:
    o.data.transform(scale@Matrix.Translation(-shift))
    o.data.update()
    trees.append(BVHTree.FromPolygons([v.co for v in o.data.vertices],[p.vertices[:] for p in o.data.polygons],epsilon=.0001))
connected={max(range(len(parts)),key=lambda i:math.prod(parts[i].dimensions))}
while True:
    found={i for i in range(len(parts)) if i not in connected and any(trees[i].overlap(trees[j]) for j in connected)}
    if not found: break
    connected.update(found)
print('ISOLATED', [o.name for i,o in enumerate(parts) if i not in connected])
base='cab_'+ident+'_body_v01'
print('TRIS',sum(len(p.vertices)-2 for o in parts for p in o.data.polygons))
quick=os.getenv('DRAFT')
if not quick:
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.uv.smart_project(angle_limit=1.15,island_margin=.002)
    bpy.ops.object.mode_set(mode='OBJECT')
    bpy.ops.wm.save_as_mainfile(filepath=str(out/(base+'.blend')))
    bpy.ops.object.join()
    bpy.context.object.name=base
    bpy.context.object.data.name=base
    bpy.ops.export_scene.fbx(filepath=str(out/(base+'.fbx')),use_selection=True,mesh_smooth_type='FACE',axis_forward='X',axis_up='Z',apply_unit_scale=True)
    bpy.ops.export_scene.gltf(filepath=str(out/(base+'.glb')),use_selection=True)
    (out/'vehicle.json').write_text(json.dumps(dict(id=ident,name=title,size_m=[width,height,length],kind='cab',model=base+'.glb',made_with='Blender script by Codex',licence='Original work',sources=[]),indent=2)+'\n')
# ---------- pictures ----------
w = bpy.data.worlds.new('w'); sc.world = w; w.use_nodes = True; bg = next(n for n in w.node_tree.nodes if n.type == 'BACKGROUND'); bg.inputs[0].default_value = (.16, .202, .27, 1); bg.inputs[1].default_value = .45
def light(at, e, size, col=(1, 1, 1)):
    l = bpy.data.lights.new('l', 'AREA'); l.energy = e; l.size = size; l.color = col; o = bpy.data.objects.new('l', l); o.location = at; o.rotation_euler = (Vector((0, 0, .8))-Vector(at)).to_track_quat('-Z', 'Y').to_euler(); sc.collection.objects.link(o)
light((4, 5, 6), 380, 3); light((-5, 3, 5), 375, 3, (1,.78,.57)); light((1, -6, 4), 200, 3, (.8, .9, 1))
# Long reflected strip lights pick out the curvature of the windscreen.
for sign in (-1,1):
    light((3*sign,-4*sign,1.55),65,3.8,(.68,.84,1))
    strip=list(sc.objects)[-1].data
    strip.shape='RECTANGLE'
    strip.size_y=.19
    strip.specular_factor=1
cam = bpy.data.objects.new('c', bpy.data.cameras.new('c')); sc.collection.objects.link(cam); sc.camera = cam; cam.data.lens = 50
sc.render.engine = 'CYCLES'; sc.cycles.device = 'CPU'; sc.cycles.samples = 12; sc.cycles.use_denoising = True; sc.render.threads_mode = 'FIXED'; sc.render.threads = 10; sc.render.resolution_x, sc.render.resolution_y = 1100, 620; sc.view_settings.view_transform = 'AgX'
light((-3,-5,1),105,4,(.62,.77,1))
sc.render.resolution_percentage=46 if quick else 100
sc.cycles.samples=3 if quick else 12
for mat in bpy.data.materials:
    if mat.name not in {"paint_main", "paint_second", "trim", "steel"}:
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
