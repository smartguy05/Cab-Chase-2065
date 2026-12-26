primary,secondary,accent='E89A21','136260','DB9959'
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
P=material('paint_main',primary,.42,.27)
S=material('paint_second',secondary,.35)
M=material('steel','586376',.8,.36)
C=material('chrome','CED6DB',.9,.2)
K=material('rubber','151923',.1,.5)
G=material('glass','132339',.48,.125)
A=material('trim',accent,.6,.26)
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
    assert name.endswith(('Scuff','Breach')) or all(e.is_manifold for e in bm.edges),name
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
import numpy as np
from mathutils import Quaternion
def rod(name,a,b,r,m):
    p,q=Vector(a),Vector(b)
    ob=disc(name,0,0,0,r,(q-p).length,m,n=16,b=.002)
    ob.data.transform(Matrix.Translation((p+q)/2)@(q-p).to_track_quat('Z','Y').to_matrix().to_4x4())
    return ob
def ball(name,x,y,z,a,b,c,m):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=32,ring_count=16)
    o=bpy.context.object
    o.name=name
    o.data.transform(Matrix.Translation((x,y,z))@Matrix.Diagonal(Vector((a,b,c,1))))
    o.data.materials.append(m)
    for p in o.data.polygons:p.use_smooth=True
    return o
def select(obs):
    bpy.ops.object.select_all(action='DESELECT')
    for ob in obs:ob.select_set(True)
    bpy.context.view_layer.objects.active=obs[0]
def join(obs,name):
    select(obs)
    if len(obs)>1:bpy.ops.object.join()
    ob=bpy.context.object
    ob.name=name
    ob.data.name=name
    return ob
def glb(path,obs):
    select(obs)
    bpy.ops.export_scene.gltf(filepath=str(path)+'.glb',use_selection=True,export_morph_normal=False,export_morph_tangent=False,export_try_sparse_sk=True,export_animation_mode='ACTIVE_ACTIONS')
def finish(name,pos=(-5,6,3),size=None,preview=None,fbx=True):
    dest=out/name
    dest.parent.mkdir(exist_ok=True,parents=True)
    obs=list(sc.objects)
    for o in obs:
        if o.data.shape_keys and not o.data.shape_keys.animation_data:
            for k in o.data.shape_keys.key_blocks:k.value=0.0
    bpy.context.view_layer.update()
    select(obs)
    if not name.startswith('examples/'):
        bpy.ops.wm.save_as_mainfile(filepath=str(dest)+'.blend',compress=True)
        glb(dest,obs)
        if fbx:bpy.ops.export_scene.fbx(filepath=str(dest)+'.fbx',use_selection=True,mesh_smooth_type='FACE',axis_forward='X',axis_up='Z',apply_unit_scale=True)
    if preview:preview()
    bpy.context.view_layer.update()
    corners=[o.matrix_world@Vector(c) for o in obs for c in o.bound_box]
    low,high=[Vector(map(fn,zip(*corners))) for fn in (min,max)]
    centre=(low+high)*.5
    extent=max(high-low)
    w=bpy.data.worlds.new('Studio')
    sc.world=w
    w.use_nodes=True
    bg=w.node_tree.nodes.get('Background')
    bg.inputs[0].default_value=(.205,.242,.307,1)
    bg.inputs[1].default_value=.65
    for p,power in [((-2,2,3),153),((2,-1,2),216),((0,-3,1),76),((2,3,1),65)]:
        l=bpy.data.lights.new('Softbox','AREA')
        l.energy=power*extent**2
        l.size=extent*1.45
        ob=bpy.data.objects.new('Softbox',l)
        sc.collection.objects.link(ob)
        ob.location=centre+Vector(p)*extent
        ob.rotation_euler=(-Vector(p)).to_track_quat('-Z','Y').to_euler()
    cam=bpy.data.objects.new('Review',bpy.data.cameras.new('Review'))
    sc.collection.objects.link(cam)
    sc.camera=cam
    cam.data.type='ORTHO'
    cam.location=centre+Vector(pos)*extent
    cam.rotation_euler=(-Vector(pos)).to_track_quat('-Z','Y').to_euler()
    coords=[cam.rotation_euler.to_matrix().transposed()@(v-centre) for v in corners]
    cam.data.ortho_scale=size or max(max(abs(v.x),abs(v.y)*1.45) for v in coords)*2.08
    sc.render.engine='CYCLES'
    sc.cycles.samples=5
    sc.cycles.use_denoising=True
    sc.render.resolution_x=840
    sc.render.resolution_y=580
    sc.render.resolution_percentage=100
    sc.render.filepath=str(dest)+'.png'
    bpy.ops.render.render(write_still=True)
