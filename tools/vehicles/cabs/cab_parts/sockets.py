# Attachment references in the cab's local Blender space. +X forward, Z up.
for row in rows:
    cab=row['id']
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=str(out/'signs'/(cab+'.glb')))
    co=[o.matrix_world@v.co for o in bpy.context.scene.objects if o.type=='MESH' for v in o.data.vertices]
    a,b=[Vector(map(fn,zip(*co))) for fn in [min,max]]
    origin=[(a.x+b.x)*.5,0,a.z+.012]
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=str(out/'damage'/(cab+'.glb')))
    car=next(o for o in bpy.context.scene.objects if o.type=='MESH')
    select([car])
    for key in car.data.shape_keys.key_blocks:key.value=0
    bpy.context.view_layer.update()
    bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
    tree=BVHTree.FromObject(car,bpy.context.evaluated_depsgraph_get())
    length,width,height=car.dimensions
    print(cab,length,width,height,car.matrix_world)
    result={}
    def add(name,x,y,z,axis,rotate=(0,0,0),scale=1):
        d=Vector(axis)
        point=tree.ray_cast(Vector((x,y,z))+10*d,-d)[0]
        if point is None:raise Exception((name,cab))
        result.setdefault(name,[]).append(dict(metres=[round(v,5) for v in point-.009*d],xyz_degrees=rotate,scale=round(scale,4)))
    for name in ('deco','crown','beacon','decoy_sign'):
        result[name]=[dict(metres=origin,xyz_degrees=(0,0,0),scale=min(1,(b.y-a.y)/.94))]
    for name in ['smoke_pot','plate_flipper','long_burn_tank','second_wind']:
        add(name,0,0,height*.38,(-1,0,0),(0,-90,0),.74)
    add('grapple_line',length*.323,0,0,(0,0,-1),(180,0,0))
    add('pulse_horn',0,0,height*.36,(1,0,0),(0,0,0),.74)
    for i,name in enumerate(('kickstart_coil','lift_stabiliser','quick_charge_cell','shock_cradle')):
        add(name,length*(.19-.117*i),0,0,(0,0,-1),(180,0,0),.79)
    for i,name in enumerate(('scanner_lead','police_radio','echo_map')):
        add(name,-length*.139,(i-1)*width*.142,0,(0,0,1),scale=.72)
    for s in sides:
        add('wall_clamp',0,0,height*.39,(0,s,0),(-90*s,0,0))
        add('ejector_cushion',0,0,height*.37,(0,s,0),(-90*s,0,0))
        add('grip_fins',-length*.369,width*.299*s,0,(0,0,1),scale=.71)
        add('ghost_lights',0,width*.267*s,0,(0,0,1),scale=.57)
    (out/'signs'/(cab+'.json')).write_text(json.dumps(result,indent=2))
