cab=item.split('/')[1]
folder=models/cab
if cab=='hackney':
    # Recreate the author's loose parts before the original script joins them.
    source=(folder/'build_hackney.py').read_text().split("bpy.ops.object.select_all(action='DESELECT')\nfor o in parts:")[0]
    assert 'save_as_mainfile' not in source
    exec(source,{})
    sc=bpy.context.scene
    for m in bpy.data.materials:
        m.name={'cab_paint':'paint_main','cab_paint_pale':'paint_second','cab_head_glow':'glow_head','cab_tail_glow':'glow_tail','cab_sign_glow':'glow_sign','cab_thruster_glow':'glow_thruster','cab_glass':'glass'}.get(m.name,m.name)
else:
    for mat in list(bpy.data.materials):bpy.data.materials.remove(mat)
    with bpy.data.libraries.load(str(folder/('cab_'+cab+'_body_v01.blend'))) as (src,dst):dst.objects=src.objects
    for o in dst.objects:sc.collection.objects.link(o)
bpy.context.preferences.filepaths.save_version=0
select(list(sc.objects))
bpy.ops.object.convert(target='MESH')
bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
signs=[o for o in sc.objects if o.name.startswith(('Meter foot','Blank fare','Meter frame','sign_'))]
assert len(signs)>=3
(out/'signs').mkdir(exist_ok=True)
glb(out/'signs'/cab,signs)
for o in signs:bpy.data.objects.remove(o,do_unlink=True)
if cab=='hackney':
    K=bpy.data.materials['trim_black']
    C=bpy.data.materials['chrome']
    A=material('wiring','CB5425')
    M=bpy.data.materials['metal']
else:
    K=bpy.data.materials['rubber']
    A=bpy.data.materials['trim']
    M=bpy.data.materials['steel']
    C=bpy.data.materials.get('chrome') or M
parts=list(sc.objects)
# Mark loose doors to swing on their leading hinges.
for ob in parts:
    if ob.name.lower().startswith(('door','handle','latch','folding','grab rail')):
        # Swing a single leaf per side. Keep the other doors and all body seals in place.
        x0,x1={'longboat':(-.55,.53),'niner':(1.01,2.04),'wasp':(.26,1.29),
               'hackney':(.0,.93),'plumbers_special':(-.29,.984)}.get(cab,(-5,5))
        cx=sum(v.co.x for v in ob.data.vertices)/len(ob.data.vertices)
        if not x0<cx<x1 or ob.name.startswith('Door seal'):continue
        vg=ob.vertex_groups.new(name='DoorLeaves')
        vg.add(list(range(len(ob.data.vertices))),1,'REPLACE')
body=join(parts,'Chassis')
if cab=='hackney':
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.uv.smart_project(angle_limit=1.15,island_margin=.002)
    bpy.ops.object.mode_set(mode='OBJECT')
bpy.context.view_layer.update()
count=len(body.data.vertices)
faces=[p.vertices[:] for p in body.data.polygons]
tree=BVHTree.FromObject(body,bpy.context.evaluated_depsgraph_get())
length,width,height=body.dimensions
zones={'front':(1,0,0),'rear':(-1,0,0),'left':(0,1,0),'right':(0,-1,0),'roof':(0,0,1),'underside':(0,0,-1)}
# Sample the actual exterior at each vertex. Project scratches and broken skin trim onto the contour.
targets={}
for zone,d in zones.items():
    normal=Vector(d)
    u=Vector((0,1,0)) if d[0] else Vector((1,0,0))
    v=Vector((0,0,1)) if not d[2] else Vector((0,1,0))
    centre=Vector((0,0,height*.43))
    if d[1] and cab=='comet':centre.z=.548
    if d[1]:centre.x={'wasp':-1.24,'brick':1.64,'comet':1.07,'niner':1.46}.get(cab,.35)
    if d[0]:centre.y=width*.12
    if d[2]:centre.x=-.28
    radius=min(width*.19,.43)
    def project(a,b,h):
        p=centre+radius*(u*a+v*b)
        q=tree.ray_cast(p+normal*10,-normal)[0]
        if q is None:q=tree.find_nearest(p)[0]
        return q+normal*h
    targets[zone]=(normal,project(0,0,0),radius)
    def strip(stage,points,half,m,h):
        vs=[]
        for a,b in points:
            vs.extend([project(a,b-half,h),project(a,b+half,h)])
        if u.cross(v).dot(normal)>0:vs.reverse() # reverse pairs below
        if u.cross(v).dot(normal)>0:vs=[vs[j^1] for j in range(len(vs))]
        obj=mesh(zone+'_'+stage,vs,[(j,j+1,j+3,j+2) for j in range(0,len(vs)-2,2)],m)
        vg=obj.vertex_groups.new(name=zone+'_'+stage)
        vg.add(list(range(len(vs))),1,'REPLACE')
    for j in range(5):
        strip('Scuff',[(a,a*.37+j*.103-.21+.021*sin(13*a+j)) for a in np.linspace(-.91+j*.065,.88-j*.102,32)],.016 if j%2 else .029,C,.008)
    for j in range(16):
        b=(j-7.5)*.05
        strip('Breach',[(a,b) for a in np.linspace(-.66+.062*sin(j*3),.66+.058*cos(j*5),44)],.026,K,.016)
    for b in (-.39,.39,-.19,.19):
        strip('Breach',[(a,b+.016*sin(a*7)) for a in np.linspace(-.685,.685,44)],.034,M,.024)
    for j in (-1,1):
        strip('Breach',[(a,.11*j*cos(a*6)) for a in np.linspace(-.63,.63,44)],.025,A,.032)
    for b in (-.43,.43):
        strip('Breach',[(a,b+.034*sin(a*29)) for a in np.linspace(-.71,.71,44)],.032,C,.029)
# Join the patches into the mesh. Each stage is additive.
body=join([body]+[o for o in sc.objects if o!=body],cab+'_damage')
verts=body.data.vertices
coords=np.empty(len(verts)*3,dtype='f')
verts.foreach_get('co',coords)
coords=coords.reshape(-1,3)
groups={g.index:g.name for g in body.vertex_groups}
labels=np.array([groups[v.groups[0].group] if v.groups else '' for v in verts])
base=coords.copy()
for zone,(n,c,r) in targets.items():
    mask=np.char.startswith(labels,zone+'_')
    base[mask]-=.107*np.array(n)
verts.foreach_set('co',base.ravel())
body.shape_key_add(name='Basis')
def key(name,values):
    k=body.shape_key_add(name=name,from_mix=False)
    k.data.foreach_set('co',np.ascontiguousarray(values,dtype='f').ravel())
for zone,(n,c,r) in targets.items():
    n=np.array(n)
    for stage in ['Scuff','Breach']:
        tmp=base.copy()
        mask=labels==zone+'_'+stage
        tmp[mask]=coords[mask]
        key(zone+'_'+stage,tmp)
    q=coords-np.array(c)
    radial=np.linalg.norm(q,axis=1)
    falloff=np.clip(1-radial/(r*2.55),0,1)**1.4
    depth=.102 if cab=='brick' else .245
    moved=base-(depth*falloff*(1+.19*np.sin(q[:,0]*23+q[:,1]*19)))[:,None]*n
    moved[count:]=base[count:]
    bent=BVHTree.FromPolygons(moved[:count].tolist(),faces)
    normal=Vector(n)
    for i in np.where(np.char.startswith(labels,zone+'_'))[0]:
        p=Vector(coords[i])
        start=p+normal*3
        before=tree.ray_cast(start,-normal)[0]
        after=bent.ray_cast(start,-normal)[0]
        if before and after:moved[i]+=np.array(after-before)
    key(zone+'_Dent',moved)
    if zone in ('left','right'):
        mask=(labels=='DoorLeaves') & (coords@n>0)
        if mask.any():
            x=coords[mask,0]
            hinge=x.max()
            gap=(hinge-x)*min(.39,.48/max(.01,hinge-x.min()))
            tmp=base.copy()
            tmp[mask,1]+=gap*n[1]
            tmp[mask,2]-=gap*.294
            key(zone+'_LooseDoor',tmp)
def review():
    for k in body.data.shape_keys.key_blocks:
        if k.name.startswith(('left_','rear_','roof_')):k.value=1
finish('damage/'+cab,(-6,7,4),length*1.25,review,False)
