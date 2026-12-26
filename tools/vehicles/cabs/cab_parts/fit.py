cab=item.split('/')[1]
def load(path):
    before=set(sc.objects)
    bpy.ops.import_scene.gltf(filepath=str(out/(path+'.glb')))
    return list(set(sc.objects)-before)
car=load('damage/'+cab)[0]
print('WEIGHTS',[(k.name,k.value) for k in car.data.shape_keys.key_blocks])
assert all(k.value==0 for k in list(car.data.shape_keys.key_blocks)[1:])
slots=json.loads((out/'signs'/(cab+'.json')).read_text())
for gear in {'hackney':['deco','scanner_lead','plate_flipper'],'brick':['beacon','kickstart_coil','pulse_horn','ejector_cushion'],'comet':['crown','long_burn_tank','grip_fins'],'longboat':['deco','shock_cradle','police_radio']}[cab]:
    for slot in slots[gear]:
        parts=load(('signs/' if gear in ['deco','crown','beacon'] else 'gear/')+gear)
        from mathutils import Euler
        matrix=Matrix.Translation(slot['metres'])@Euler([math.radians(q) for q in slot['xyz_degrees']]).to_matrix().to_4x4()@Matrix.Scale(slot['scale'],4)
        for o in parts:
            if not o.parent:o.matrix_world=matrix@o.matrix_world
bpy.context.view_layer.update()
finish('examples/'+cab,(7 if cab=='brick' else -7,6,3),float(next(r for r in rows if r['id']==cab)['length_m'])*1.21)
