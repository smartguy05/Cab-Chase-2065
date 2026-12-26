ident,title='longboat','Longboat'
width,height,length=2.4,2.0,8.0
primary,secondary,accent=('F9EAD3', '371C38', 'D8A452')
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
P=material('paint_main',primary,.06,.52)
S=material('paint_second',secondary,.075,.73)
M=material('steel','586376',.68,.61)
C=material('chrome','CED6DB',.79,.41)
K=material('rubber','151923',.03,.88)
G=material('glass','132339',.16,.24)
A=material('trim',accent,.67,.39)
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
# Retired wedding limousine. A continuous champagne belt links the passenger doors to lyre fins.
hull('Bumper',[(.16,-3.68,3.55,.887,.58),(.28,-3.906,3.84,1.071,.55),(.53,-3.981,3.99,1.158,.54),(.633,-3.91,3.916,1.136,.53)],S)
hull('Gold belt',[(.535,-3.975,3.99,1.162,.54),(.579,-3.956,3.973,1.166,.54)],A)
hull('Coachwork',[(.563,-3.87,3.93,1.134,.497),(.715,-3.94,3.949,1.176,.524),(1.012,-3.878,3.908,1.146,.52),(1.103,-3.751,3.775,1.085,.51),(1.14,-3.415,3.612,.938,.54)],P)
hull('Privacy glass',[(1.059,-3.283,2.832,1.073,.456),(1.388,-2.96,2.419,1.012,.429),(1.737,-2.521,1.869,.9,.387)],G)
hull('Vinyl roof',[(1.674,-2.688,2.032,.941,.408),(1.744,-2.557,1.913,.912,.383),(1.797,-2.309,1.711,.79,.36)],S)
sign(.977,1.799,.95,.232)
for s in sides:
    for x in (-2.269,-1.069,.042,1.196):
        door(x,1.132,.843,1.06,.476,s,P)
    for x in (-2.102,-1.668,-.495,.609,1.566):
        box('Pillar',x,s*.986,1.393,.101,.084,.635,S,.025,0,s*.248)
        box('Gilt post',x,s*1.025,1.394,.034,.022,.602,A,.008,0,s*.248)
    box('Coach line',-.11,1.139*s,1.042,6.477,.07,.043,A)
    box('Sill',0,1.075*s,.309,6.69,.087,.054,C)
    hull('Swept fin',[(.6,-3.97,-2.166,.152,.141),(1.032,-4,-2.441,.171,.15),(1.371,-3.995,-3.727,.081,.078)],P,.989*s)
    box('Ruby blade',-3.987,s*.989,.989,.066,.107,.634,T,.03)
    for y in (.66,.844):lamp(3.896 if y<.8 else 3.843,s*y,.851,.094)
    box('Garnish',-3.935,.395*s,.883,.089,.787,.031,A)
    box('Reverse slit',-3.938,s*.477,.712,.039,.482,.052,T)
    box('Mirror stem',1.953,s*1.084,1.124,.057,.325,.052,A)
    box('Mirror',1.966,s*1.239,1.153,.213,.18,.108,S,.047)
box('Grille surround',3.948,0,.825,.118,1.057,.58,A,.057)
box('Radiator',4.006,0,.824,.039,.988,.523,K)
for j in range(-9,10):box('Reed',4.028,j*.049,.825,.04,.019,.493,C)
for t,x in [(1,4.053),(-1,-3.948)]:
    for y in (-.071,.071):disc('Wedding seals',x,y,.887,.093,.032,A,'x')
    disc('Cameo',x+.019*t,0,.887,.062,.033,S,'x')
pads([-3.04,-.315,2.933],.769,.39)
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

pitch=.074
panels={'Door skin':(0,2),'Coachwork':(0,),'Vinyl roof':(0,),'Bumper':(0,)}
def weather(name,x,y,z,fleck,base):
    dirt=.01+.025*fleck
    if name=='Door skin':
        # The rear passenger door has seen the most use.
        centre=min((-2.269,-1.069,.042,1.196),key=lambda v:abs(v-x))
        if centre==-2.269 and y>0: base=(.854,.752,.582)
        dirt+=max(0,1-abs(x-centre+.329)*5)*max(0,1-abs(z-.949)*8)*.225
        dirt+=max(0,.719-z)*(.41+fleck*.54)
    if name in ('Bumper','Sill'):
        dirt+=max(0,.52-z)*(.2+.35*fleck)
    if name in ('Gilt post','Gold belt','Garnish'):
        dirt+=.11*fleck
    return mix(base,(.097,.054,.038),dirt)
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
