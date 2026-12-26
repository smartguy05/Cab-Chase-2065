name=item.split('/')[1]
path=repo/'tools/vehicles/highline/vehicles'/name/(name+'.glb')
bpy.ops.import_scene.gltf(filepath=str(path))
obs=[o for o in sc.objects if o.type=='MESH']
select(obs)
bpy.ops.object.parent_clear(type='CLEAR_KEEP_TRANSFORM')
for o in list(sc.objects):
    if o.type!='MESH':bpy.data.objects.remove(o,do_unlink=True)
bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
car=join(obs,'Impounded '+name)
bpy.context.view_layer.update()
l,w,h=car.dimensions
for m in car.data.materials:
    if 'glow' in m.name:
        b=m.node_tree.nodes.get('Principled BSDF')
        if b:b.inputs['Emission Strength'].default_value=0
for v in car.data.vertices:
    p=v.co
    impact=max(0,1-(p-Vector((l*.42,w*.22,h*.41))).length/(w*.75))
    p.x-=impact*(.47+.13*sin(p.z*27))
    p.z+=impact*.21*sin(p.x*15)
    if p.x<-.32*l:p.z*=.84+.1*cos(p.y*7)
    p.z+=.095
car.data.update()
tree=BVHTree.FromObject(car,bpy.context.evaluated_depsgraph_get())
for x in [-.218*l,.119*l]:
    box('Boot',x,0,.082,.352,w+.324,.161,M,.039)
    for s in sides:
        y=s*(w*.5+.068)
        box('Yard clamp',x,y,h*.251,.29,.154,h*.523,P,.048)
        disc('Lock',x,y+s*.088,h*.345,.104,.06,K,'y')
        disc('Keyway',x,y+s*.124,h*.345,.065,.042,A,'y',6)
        for j in range(3):box('Warning',x,y+s*.081,.194+j*.081,.231,.013,.041,K,.005,.188)
    # Run striped impound tape between uprights over the highest part of the shell.
    top=max([tree.ray_cast((x,y,5),(0,0,-1))[0].z for y in np.linspace(-w*.46,w*.46,51) if tree.ray_cast((x,y,5),(0,0,-1))[0] is not None]+[h*.512])
    for s in sides:
        box('Ratchet',x,s*(w*.5-.073),h*.5,.326,.444,.094,P)
        box('Binding',x,s*(w*.5-.09),(top+h*.5)/2,.153,.025,top-h*.5+.065,P)
    box('Tape',x,0,top+.024,.153,w-.142,.022,P)
    for y in np.arange(-w*.5+.19,w*.5-.13,.142):
        box('Stripe',x,y,top+.037,.156,.068,.008,K,.002)
finish('yard/'+name,(6,7,3))
