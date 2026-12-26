ident,title='niner','The Niner'
width,height,length=2.6,2.4,6.4
primary,secondary,accent=('A02822', 'FFE5AE', 'D49B4A')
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
C=M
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
                if k in (1,2):
                    # The front retains the original tram radius.
                    ring.append((-2.16+.04*cos(t),y+(w-.04)*(1 if k==1 else -1)+.04*sin(t),z))
                else:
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
# Ozzie's cut-down Line 9 saloon. Round conductor's cab, brass rails and a folding current collector.
hull('Bumper',[(.158,-2.903,2.947,1.018,.686),(.323,-3.115,3.206,1.299,.935),(.483,-3.141,3.194,1.294,.944)],M)
hull('Tram skirt',[(.429,-3.088,3.114,1.246,.897),(.704,-3.116,3.121,1.265,.901),(1.174,-3.101,3.107,1.258,.896)],P)
hull('Brass belt',[(1.079,-3.129,3.137,1.284,.919),(1.144,-3.131,3.14,1.288,.918)],A)
hull('Saloon windows',[(1.143,-3.056,3.071,1.218,.87),(1.933,-3.028,3.038,1.194,.861)],G)
hull('Clerestory',[(1.87,-3.134,3.152,1.291,.936),(1.978,-3.122,3.143,1.281,.934),(2.091,-2.976,2.988,1.109,.81),(2.139,-2.657,2.672,.912,.76)],S)
sign(2.301,2.138,1.276,.277)
lamp(3.117,0,.789,.226)
box('Destination frame',3.044,0,1.776,.102,1.031,.216,S,.047)
box('Blank destination',3.097,0,1.776,.029,.96,.159,material("destination","FFC051",0,.3,1.55))
# Salvaged front section ends at the last straight window post.
# Bent sheet wraps around the end of the tram and falls to the motor hatch.
salvage=material('salvage','526F68',.14,.83)
def section(x,w,base,top,shoulder):
    return [(x,y,z) for y,z in [(-w+.17,base),(w-.17,base),(w,base+.18),
        (w,top-shoulder),(w-.22,top-.048),(.42*w,top),(-.42*w,top),
        (-w+.22,top-.048),(-w,top-shoulder),(-w,base+.18)]]
shell('Cut frame',[section(x,1.247,.33,2.086,.29) for x in (-2.203,-2.083)],K,.023)
shell('Motor cradle',[section(-3.146,1.012,.277,.88,.21),section(-2.84,1.14,.208,.94,.24),
    section(-2.08,1.23,.181,1.04,.28)],M,.048)
shell('Rear buffer',[section(-3.2215,.947,.31,.612,.095),
    section(-3.06,1.135,.246,.616,.11)],K,.009)
shell('Old depot panel',[section(-3.008,.925,.622,1.552,.26),
    section(-2.82,1.072,.518,1.697,.26),section(-2.221,1.211,.471,1.977,.31),
    section(-2.116,1.222,.47,2.018,.31)],salvage,.021)
# Lap joints and louvers follow the rake of the folded top.
for i in range(5):
    box('Cooling slot',-2.37-.104*i,.238,1.928-.05*i,.066,.814,.056,K,.015,-.452)
    box('Steel lip',-2.35-.104*i,.238,1.946-.05*i,.049,.86,.037,M,.007,-.31)
box('Blanking plate',-3.014,-.461,1.106,.062,.865,.689,P,.017,0,-.065)
box('Overlapping sheet',-3.036,.392,1.098,.069,.944,.683,S,.021,0,.033)
box('Engine hatch',-3.073,.392,1.088,.102,.795,.493,M,.036)
for i in range(5):
    box('Motor grille',-3.129,.392,.945+i*.071,.044,.665,.033,K,.008)
box('Diagonal strap',-3.058,-.464,1.1,.046,.955,.077,M,.008,0,.625)
for s in sides:
    # Tilt a salvaged patch into each narrowing side panel.
    for i,(x,z) in enumerate([(-2.26,1.548),(-2.73,1.313)]):
        disc('Rivet',x,(1.204-.232*abs(x+2.22))*s,z,.036,.086,K,'y',10,.003)
    corners=[(-2.778, .858),(-2.733,1.373),(-2.215,1.62),(-2.216,.83)]
    shell('Splice',[[(x,s*(1.21+.23*(x+2.22)+offset),z) for x,z in corners]
        for offset in (-.023,.017)], P if s<0 else S,.009)
    box('Lamp seat',-3.103,.784*s,.668,.118,.367,.192,K,.048,0,-s*.095)
    box('Aft light',-3.163,.784*s,.668,.076,.294,.107,T,.026,0,-s*.095)
for y in (-.79,-.133,.054,.734):
    for z in (.87,1.353):
        disc('Rivet',-3.044 if y<0 else -3.07,y,z,.027,.037,K,'x',10,.003)
box('Window divider',3.041,0,1.511,.077,.063,.761,S)
for s in sides:
    for a in (.29,.765,1.253):
        x=(2.176+.864*cos(a))
        y=s*(.343+.864*sin(a))
        disc('Curved bay post',x,y,1.524,.053,.797,S)
    lamp(3.026,s*.717,.753,.101)
    box('Step',1.527,s*1.24,.408,1.112,.173,.075,A)
    for j in sides:
        x=1.527+j*.239
        box('Folding door',x,s*1.263,1.171,.467,.072,1.412,S,.032)
        box('Door glass',x,s*1.303,1.533,.352,.036,.582,G)
        box('Door panel',x,s*1.298,.795,.357,.036,.51,P)
        disc('Grab rail',x-j*.157,s*1.322,1.112,.021,.386,A)
for j in range(-3,4):
    box('Fender tooth',3.168,j*.137,.371,.103,.07,.298,K,.02)
for s in sides:
    for x in (-.976,-.332,.332,.976,2.139):
        box('Window frame',x,1.204*s,1.513,.085,.082,.782,S)
    for j in range(3):
        box('Fluting',0,1.263*s,.646+j*.094,2.025,.032,.033,A)
    box('Skirt trim',0,1.26*s,.522,4.321,.04,.041,S)
    box('Pickup base',-.753,.516*s,2.142,2.235,.126,.11,M)
    for t in sides:
        box('Collector arm',-.753+t*.484,.516*s,2.282,1.049,.066,.059,A,.013,.222*t)
        disc('Pivot',-.753+t*.951,.516*s,2.197,.077,.158,K,'y')

box('Contact shoe',-.753,0,2.398,.173,1.487,.071,K)
pads([-2.186,0,2.186],.851,.429)
for s in sides:
    if s==1:
        box('Rain visor',3.062,0,1.875,.319,1.409,.043,P,.018,-.071)
    for x in (-2.186,0,2.186):
        disc('Lift flange',x,.851*s,.192,.46,.074,K)
# Aged enamel. Sample the existing broad faces more closely for vertex paint.
for mat in (P,S,salvage):
    tree=mat.node_tree
    layer=tree.nodes.new('ShaderNodeVertexColor')
    layer.layer_name='Patina'
    tree.links.new(layer.outputs['Color'],tree.nodes.get('Principled BSDF').inputs['Base Color'])
for ob in list(sc.objects):
    data=ob.data
    mat=data.materials[0]
    if mat not in (P,S,salvage): continue
    name=ob.name.partition('.')[0]
    if name in ('Tram skirt','Clerestory','Old depot panel','Splice','Blanking plate','Overlapping sheet'):
        bm=bmesh.new()
        bm.from_mesh(data)
        # Slice along the large faces without rounding the folded edges.
        axes=(0,1) if name=='Clerestory' else (1,2) if name in ('Blanking plate','Overlapping sheet') else (0,2)
        for axis in axes:
            normal=Vector((int(axis==0),int(axis==1),int(axis==2)))
            low=min(v.co[axis] for v in bm.verts)
            high=max(v.co[axis] for v in bm.verts)
            step=.075 if name=='Clerestory' else .061
            for j in range(1,int((high-low)/step)):
                bmesh.ops.bisect_plane(bm,geom=list(bm.verts)+list(bm.edges)+list(bm.faces),
                    plane_co=normal*(low+j*step),plane_no=normal,dist=.0001)
        assert all(e.is_manifold for e in bm.edges)
        bm.to_mesh(data)
        bm.free()
    colors=data.color_attributes.new(name='Patina',type='BYTE_COLOR',domain='POINT')
    for v in data.vertices:
        x,y,z=v.co
        speck=sin(x*233.7+y*84.75+z*37.3)*43758.54%1
        stain=.035+.10*speck
        if name=='Clerestory':
            d=min(abs(abs(y)-.516)+max(0,abs(x+.753)-1.09),abs(x+2.16))
            stain+=max(0,1-5*d)*(.24+.5*speck)+max(0,1-abs(z-1.872)*23)*.23
        if name=='Tram skirt':
            stain+=max(0,1-(z-.429)*3)*(.27+.36*speck)
            d=min(abs(x-a) for a in (-2.16,-.976,-.332,.332,.976))
            stain+=max(0,1-14*d)*(.22+.27*speck)
        if x<-2.16:
            stain+=.12+.19*speck
            if name=='Old depot panel':
                stain+=max(0,1-abs(y-.238)*2)*max(0,1-abs(x+2.62)*2.6)*.45
        stain=min(.93,stain)
        dirt=(.062,.032,.013)
        colors.data[v.index].color=tuple(c*(1-stain)+dust*stain for c,dust in zip(mat.diffuse_color,dirt))+(1,)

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
