ident,title='plumbers_special',"Plumber's Special"
width,height,length=2.4,1.9,5.4
primary,secondary,accent=('F0A32B', '152444', 'E7EDF3')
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
P=material('paint_main',primary,.045,.79)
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
# A confiscated pursuit car. Ozzie left the ram bars and painted straight over the old patrol livery.
B=material('siren_blue','125DFF',0,.25,3)
hull('Bumper',[(.174,-2.42,2.393,.94,.353),(.354,-2.657,2.609,1.16,.376),(.581,-2.65,2.594,1.203,.381)],K)
hull('Pursuit shell',[(.493,-2.626,2.598,1.189,.39),(.791,-2.653,2.575,1.176,.373),(.984,-2.563,2.457,1.129,.396),(1.049,-2.46,1.779,1.012,.366)],S)
hull('Sprayed bonnet',[(.927,-.538,2.538,1.155,.423),(1.009,-.432,2.424,1.123,.462),(1.084,-.44,1.806,.954,.39)],P)
hull('Screen',[(1.01,-2.062,1.615,1.043,.289),(1.558,-1.267,.871,.871,.251)],G)
hull('Roof',[(1.527,-1.37,.977,.929,.229),(1.622,-1.248,.823,.844,.199),(1.667,-1.128,.691,.736,.184)],P)
sign(.263,1.66,.955,.256)
box('Emergency bar',-.366,0,1.687,.303,1.655,.095,K)
box('Grille',2.572,0,.768,.092,1.416,.344,K)
for i in range(4):box('Slat',2.624,0,.659+i*.065,.042,1.31,.023,M)
box('Push bumper',2.729,0,.651,.076,1.361,.08,M)
box('Aft bumper',-2.63,0,.427,.147,2.128,.174,M,.052)
box('Trunk',-2.631,0,.766,.094,1.753,.319,P,.044)
box('Spoiler',-2.464,0,1.155,.352,2.247,.082,S,.039,.12)
for s in sides:
    box('Beacon',-.366,s*.56,1.764,.259,.512,.119,T if s==1 else B,.045)
    box('Patrol post',-.294,s*.958,1.302,.124,.083,.571,S,.016,0,s*.311)
    box('Patrol post',-1.155,s*.949,1.302,.129,.107,.57,P,.016,-.33,s*.311)
    door(.34,1.146,.753,1.224,.377,s,P)
    door(-.921,1.146,.753,1.231,.377,s,P)
    for j in range(3):
        box('Side intake',1.294+j*.16,s*1.167,.733,.076,.058,.23,K,.016,.285)
        box('Tail',-2.656,s*(.61+.159*j),.771,.106,.11,.211,T,.021)
    box('Push bar',2.626,s*.589,.666,.192,.102,.765,K,.035,-.065)
    box('Head',2.555,.856*s,.767,.127,.386,.137,H,.035)
    box('Spoiler mount',-2.393,.746*s,1.04,.157,.121,.236,M)
    box('Rocker',-.08,s*1.166,.479,4.401,.099,.061,P)
    disc('Jet',-2.623,.774*s,.344,.146,.219,M,'x')
    disc('Jet core',-2.733,.774*s,.344,.102,.031,J,'x')
    box('Mirror',.991,s*1.089,1.066,.234,.33,.118,S,.052)
    for j in range(5):box('Hood vent',1.647+.111*j,.543*s,1.087-.009*j,.069,.424,.047,K,.017,.114)
pads([-1.854,1.836],.787,.398)
for s in sides:
    box('Headlight recess',2.486,.856*s,.767,.175,.452,.201,K,.045)
    for j in range(4):
        box('Faded patrol check',-1.738-j*.132,1.166*s,.782,.106,.022,.078,A if j%2 else P,.007)
    box('Fascia strip',-2.687,s*.277,.776,.046,.552,.064,S)
    disc('Spotlight housing',1.155,s*.987,1.176,.108,.196,M,'x')
    disc('Spotlight',1.255,s*.987,1.176,.08,.028,H,'x')
# Paint the original panels directly. Subdivide only the broad exposed faces.
tree=P.node_tree
layer=tree.nodes.new('ShaderNodeVertexColor')
layer.layer_name='Spray'
tree.links.new(layer.outputs['Color'],tree.nodes.get('Principled BSDF').inputs['Base Color'])
def respray(name,v):
    x,y,z=v
    blue=S.diffuse_color
    yellow=P.diffuse_color
    if name=='Sprayed bonnet':
        # The spray pass missed the front corner and skipped over a chip by the vent.
        bare=x+.61*y>2.67+.048*sin(32*y) or ((x-1.19)/.33)**2+((y+.56)/.184)**2<1+.25*sin(32*x)
    elif name in ('Door skin','Trunk'):
        u=y if name=='Trunk' else x if y>0 else -x+.18
        edge=.69+.034*sin(13*u)+.014*sin(41*u)
        for start,end,width in [(-.62,.615,.018),(-.49,.645,.027),(.29,.61,.023),(.42,.59,.016),(.47,.637,.011)]:
            if abs(u-start)<width+.006*sin(53*z):
                edge=end
        bare=(z<edge and (-.81<u<-.34 or .18<u<.58)) or ((u+.07)/.14)**2+((z-.85)/.034)**2<1+.36*sin(81*u)
        if name=='Door skin' and x<-.4:
            # A skipped pass below the handle, with long yellow trails.
            edge=.755+.035*sin(31*x+y)+.011*sin(103*x)
            for centre,bottom in [(-1.32,.61),(-1.22,.68),(-1.16,.59),(-.94,.65)]:
                if abs(x-centre)<.018+.19*(z-.59):
                    edge=bottom
            bare=bare or (-1.44<x<-.83+.04*sin(45*z) and z<edge)
        if name=='Trunk' and y<-.58+.12*sin(23*z):
            bare=True
    else:
        bare=False
    tone=blue if bare else yellow
    # Uneven coverage across the hand-sprayed paint.
    fade=0.77+0.21*(sin(132*x+11*y+397*z)*4571%1)
    return tuple(c*fade for c in tone[:3])+(1,)

for ob in list(sc.objects):
    if ob.data.materials[0]!=P: continue
    name=ob.name.partition('.')[0]
    data=ob.data
    if name in ('Door skin','Trunk','Sprayed bonnet'):
        bm=bmesh.new()
        bm.from_mesh(data)
        if name=='Sprayed bonnet':
            # Grid across the flat cap and curved shoulders without displacing them.
            for axis in (0,1):
                normal=Vector((1,0,0) if axis==0 else (0,1,0))
                for i in (range(-7,51) if axis==0 else range(-23,24)):
                    bmesh.ops.bisect_plane(bm,geom=list(bm.verts)+list(bm.edges)+list(bm.faces),
                        plane_co=normal*(i*.05),plane_no=normal,dist=.00001)
        else:
            outer=max(bm.faces,key=lambda f: f.calc_area()*(abs(f.calc_center_median().y) if name=='Door skin' else -f.calc_center_median().x))
            bmesh.ops.subdivide_edges(bm,edges=list(outer.edges),cuts=65,use_grid_fill=True)
        assert all(e.is_manifold for e in bm.edges)
        bm.to_mesh(data)
        bm.free()
    colors=data.color_attributes.new(name='Spray',type='BYTE_COLOR',domain='POINT')
    for v in data.vertices:
        colors.data[v.index].color=respray(name,v.co)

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


for mat in {P,S,M,A,K}:
    grain(mat)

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
    if mat.name not in {"paint_main", "paint_second", "salvage", "steel"}:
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
