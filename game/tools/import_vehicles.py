"""Brings the vehicle models of tools/vehicles into Unreal. Run by import_vehicles.sh, inside Unreal's editor.

Cabs come as a body whose damage can be switched on place by place, and their roof sign. Every other vehicle is one
still shape. All use one material, M_Vehicle, with the colours and the surface picture of the model file. Models that
share a picture share it here too.
"""
import hashlib
import json
import os
import re
import struct
import sys

import unreal

ROOT = '/Game/Vehicles'
SOLID_TRIS = 5000
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
EDIT = unreal.MaterialEditingLibrary
ASSETS = unreal.EditorAssetLibrary
REPO = os.path.abspath(os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), '..'))
VEHICLES = os.path.join(REPO, 'tools', 'vehicles')


def header(path):
    with open(path, 'rb') as f:
        data = f.read(20)
        return json.loads(f.read(struct.unpack('<I', data[12:16])[0]))


def surface(glb, look):
    """The picture that the paint of a material is multiplied by, or None. Kept once, however many models carry it."""
    if 'baseColorTexture' not in look:
        return None
    whole = header(glb)
    image = whole['images'][whole['textures'][look['baseColorTexture']['index']]['source']]
    view = whole['bufferViews'][image['bufferView']]
    with open(glb, 'rb') as f:
        f.seek(12)
        f.seek(20 + struct.unpack('<I', f.read(4))[0] + 8 + view.get('byteOffset', 0))
        data = f.read(view['byteLength'])
    name = f'T_surface_{hashlib.md5(data).hexdigest()[:8]}'
    folder = f'{ROOT}/Surfaces'
    if not ASSETS.does_asset_exist(f'{folder}/{name}'):
        file = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), f'{name}.png')
        with open(file, 'wb') as f:
            f.write(data)
        task = unreal.AssetImportTask()
        for key, value in dict(filename=file, destination_path=folder, destination_name=name, automated=True, replace_existing=True, save=True).items():
            task.set_editor_property(key, value)
        TOOLS.import_asset_tasks([task])
        os.remove(file)
    found = ASSETS.load_asset(f'{folder}/{name}')
    if not isinstance(found, unreal.Texture2D):
        raise RuntimeError(f'{glb}: its surface picture did not come in')
    return found


def parent():
    path = f'{ROOT}/M_Vehicle'
    if ASSETS.does_asset_exist(path):
        material = ASSETS.load_asset(path)  # Changed in place, because every vehicle that is already here uses it
        EDIT.delete_all_material_expressions(material)
    else:
        material = TOOLS.create_asset('M_Vehicle', ROOT, unreal.Material, unreal.MaterialFactoryNew())
    for usage in (unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH, unreal.MaterialUsage.MATUSAGE_MORPH_TARGETS, unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES, unreal.MaterialUsage.MATUSAGE_NANITE):
        EDIT.set_base_material_usage(material, usage)
    material.set_editor_property('two_sided', True)

    def add(kind, y, **values):
        node = EDIT.create_material_expression(material, kind, -600, y)
        for name, value in values.items():
            node.set_editor_property(name, value)
        return node
    colour = add(unreal.MaterialExpressionVectorParameter, 0, parameter_name='Colour', default_value=unreal.LinearColor(1, 1, 1, 1))
    worn = add(unreal.MaterialExpressionVertexColor, 200)
    both = add(unreal.MaterialExpressionMultiply, 100)
    EDIT.connect_material_expressions(colour, '', both, 'A')
    EDIT.connect_material_expressions(worn, '', both, 'B')
    picture = add(unreal.MaterialExpressionTextureSampleParameter2D, -200, parameter_name='Surface', texture=ASSETS.load_asset('/Engine/EngineResources/WhiteSquareTexture'))
    painted = add(unreal.MaterialExpressionMultiply, 0)
    EDIT.connect_material_expressions(both, '', painted, 'A')
    EDIT.connect_material_expressions(picture, 'RGB', painted, 'B')
    EDIT.connect_material_property(painted, '', unreal.MaterialProperty.MP_BASE_COLOR)
    for name, y, prop, value in (('Metal', 300, unreal.MaterialProperty.MP_METALLIC, 0.0), ('Rough', 400, unreal.MaterialProperty.MP_ROUGHNESS, 0.5),
                                 ('Specular', 800, unreal.MaterialProperty.MP_SPECULAR, 0.5)):
        EDIT.connect_material_property(add(unreal.MaterialExpressionScalarParameter, y, parameter_name=name, default_value=value), '', prop)
    glow = add(unreal.MaterialExpressionVectorParameter, 500, parameter_name='Glow', default_value=unreal.LinearColor(0, 0, 0, 1))
    power = add(unreal.MaterialExpressionScalarParameter, 700, parameter_name='GlowPower', default_value=1.0)
    lit = add(unreal.MaterialExpressionMultiply, 600)
    EDIT.connect_material_expressions(glow, '', lit, 'A')
    EDIT.connect_material_expressions(power, '', lit, 'B')
    EDIT.connect_material_property(lit, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    EDIT.recompile_material(material)
    ASSETS.save_loaded_asset(material)
    return material


def colours(glb, folder, base):
    made = {}
    for one in header(glb).get('materials', []):
        name = one['name']
        look = one.get('pbrMetallicRoughness', {})
        instance = TOOLS.create_asset('MI_' + re.sub(r'\W', '_', name), folder, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        EDIT.set_material_instance_parent(instance, base)
        r, g, b, _ = look.get('baseColorFactor', [1, 1, 1, 1])
        EDIT.set_material_instance_vector_parameter_value(instance, 'Colour', unreal.LinearColor(r, g, b, 1))
        picture = surface(glb, look)
        if picture:
            EDIT.set_material_instance_texture_parameter_value(instance, 'Surface', picture)
        EDIT.set_material_instance_scalar_parameter_value(instance, 'Metal', look.get('metallicFactor', 1))
        EDIT.set_material_instance_scalar_parameter_value(instance, 'Rough', look.get('roughnessFactor', 1))
        # A model file counts from 0 to 1 where Unreal counts to 0.5. Too much, and the sky turns dark paint grey
        dull = one.get('extensions', {}).get('KHR_materials_specular', {}).get('specularFactor', 1)
        EDIT.set_material_instance_scalar_parameter_value(instance, 'Specular', dull / 2)
        r, g, b = one.get('emissiveFactor', [0, 0, 0])
        EDIT.set_material_instance_vector_parameter_value(instance, 'Glow', unreal.LinearColor(r, g, b, 1))
        strength = one.get('extensions', {}).get('KHR_materials_emissive_strength', {}).get('emissiveStrength', 1)
        EDIT.set_material_instance_scalar_parameter_value(instance, 'GlowPower', strength)
        ASSETS.save_loaded_asset(instance)
        made[re.sub(r'\W', '_', name)] = instance
    return made


def bring(glb, folder, name, damaged, base, solid=False):
    """One model file as one mesh called name. damaged keeps its damage shapes. solid lets cabs fly between its parts."""
    if ASSETS.does_directory_exist(folder):
        ASSETS.delete_directory(folder)
    pipeline = unreal.InterchangeGenericAssetsPipeline()
    pipeline.set_editor_property('use_source_name_for_asset', False)
    common = pipeline.get_editor_property('common_meshes_properties')
    mesh = pipeline.get_editor_property('mesh_pipeline')
    common.set_editor_property('convert_statics_with_morph_targets_to_skeletals', damaged)
    mesh.set_editor_property('combine_static_meshes_behavior', unreal.InterchangeCombineStaticMeshesBehavior.ALL)
    mesh.set_editor_property('combine_skeletal_meshes_behavior', unreal.InterchangeCombineSkeletalMeshesBehavior.BY_SKELETON)
    mesh.set_editor_property('import_morph_targets', damaged)
    mesh.set_editor_property('build_nanite', not damaged)  # Hundreds of these fly at once
    mesh.set_editor_property('create_physics_asset', False)
    mesh.set_editor_property('collision', False)
    material = pipeline.get_editor_property('material_pipeline')
    material.set_editor_property('import_materials', False)
    stack = unreal.InterchangePipelineStackOverride()
    stack.add_pipeline(pipeline)
    task = unreal.AssetImportTask()
    for key, value in dict(filename=glb, destination_path=folder, automated=True, replace_existing=True, save=False, options=stack).items():
        task.set_editor_property(key, value)
    TOOLS.import_asset_tasks([task])
    kind = unreal.SkeletalMesh if damaged else unreal.StaticMesh
    found = [a for a in (ASSETS.load_asset(p) for p in ASSETS.list_assets(folder)) if isinstance(a, kind)]
    if len(found) != 1:
        raise RuntimeError(f'{glb} gave {len(found)} meshes instead of 1')
    looks = colours(glb, folder, base)
    whole = found[0]
    ASSETS.rename_loaded_asset(whole, f'{folder}/{name}')
    whole = ASSETS.load_asset(f'{folder}/{name}')
    slots = whole.get_editor_property('materials' if damaged else 'static_materials')
    changed = []
    for slot in slots:
        called = re.sub(r'\W', '_', str(slot.get_editor_property('imported_material_slot_name')))
        if called not in looks:
            raise RuntimeError(f'{glb}: nothing is called {called}, only {sorted(looks)}')
        slot.set_editor_property('material_interface', looks[called])
        changed.append(slot)
    whole.set_editor_property('materials' if damaged else 'static_materials', changed)
    if damaged:
        shapes = sorted(str(s) for s in whole.get_all_morph_target_names())
        wanted = sorted(n for m in header(glb)['meshes'] for n in m['extras']['targetNames'])
        if shapes != wanted:
            raise RuntimeError(f'{glb}: damage shapes {shapes} instead of {wanted}')
    if solid:
        # What cabs crash into is a simpler copy. Every triangle of a big model would make each look for a way slow
        tris = sum(header(glb)['accessors'][p['indices']]['count'] // 3 for m in header(glb)['meshes'] for p in m['primitives'])
        if tris > SOLID_TRIS:
            fine = whole.get_editor_property('nanite_settings')
            fine.set_editor_property('fallback_target', unreal.NaniteFallbackTarget.PERCENT_TRIANGLES)
            fine.set_editor_property('fallback_percent_triangles', SOLID_TRIS / tris)
            whole.set_editor_property('nanite_settings', fine)  # This builds the mesh again
            unreal.log(f'CabImport: {name} has {tris} triangles, and a copy of {whole.get_num_triangles(0)} to crash into')
        whole.get_editor_property('body_setup').set_editor_property('collision_trace_flag', unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    ASSETS.save_directory(folder, only_if_is_dirty=False)
    size = whole.get_bounds().box_extent * 2
    unreal.log(f'CabImport: {name} {size.x:.0f} x {size.y:.0f} x {size.z:.0f} cm, {len(changed)} materials')


def main():
    asked = os.environ.get('CAB_VEHICLES', '').split()
    known = []

    def wanted(name):
        known.append(name)
        return not asked or name in asked
    there = f'{ROOT}/M_Vehicle'
    base = ASSETS.load_asset(there) if ASSETS.does_asset_exist(there) else None
    if not asked or not base or 'Specular' not in [str(n) for n in EDIT.get_scalar_parameter_names(base)]:
        base = parent()
    parts = os.path.join(VEHICLES, 'cabs', 'cab_parts')
    for file in sorted(os.listdir(os.path.join(parts, 'damage'))):
        if file.endswith('.glb') and wanted(file[:-4]):
            cab = file[:-4]
            bring(os.path.join(parts, 'damage', file), f'{ROOT}/Cabs/{cab}/Body', f'SK_{cab}', True, base)
            bring(os.path.join(parts, 'signs', file), f'{ROOT}/Cabs/{cab}/Sign', f'SM_{cab}_sign', False, base)
    # Other people's cabs. One in ten vehicles is a cab
    if wanted('other_hackney'):
        bring(os.path.join(VEHICLES, 'cabs', 'hackney', 'cab_hackney_body_v01.glb'), f'{ROOT}/Traffic/other_hackney', 'SM_other_hackney', False, base)
    for pack in ('civic', 'civilian', 'commercial', 'freight', 'highline', 'rivals', 'transit'):
        if not os.path.isdir(os.path.join(VEHICLES, pack, 'vehicles')):
            continue
        for vehicle in sorted(os.listdir(os.path.join(VEHICLES, pack, 'vehicles'))):
            # Trams wait for their tracks
            if vehicle.startswith('meridian') or not wanted(vehicle):
                continue
            about = os.path.join(VEHICLES, pack, 'vehicles', vehicle)
            with open(os.path.join(about, 'vehicle.json')) as f:
                sheet = json.load(f)
            bring(os.path.join(about, sheet['model']), f'{ROOT}/Traffic/{vehicle}', f'SM_{vehicle}', False, base, sheet['kind'] == 'giant')
    # Varga's Wrench and Tolliver's Snake wait until they fly
    for unit in ('wrench', 'snake', 'drip'):
        for name in (unit, f'{unit}_damaged'):
            if wanted(name):
                bring(os.path.join(VEHICLES, 'police', 'vehicles', name, f'{name}.glb'), f'{ROOT}/Police/{name}', f'SM_{name}', False, base)
    # Landmarks and other places. They do not move, and cabs fly between their parts
    for name in ('ladle', 'last_call', 'stacks'):
        if wanted(name):
            bring(os.path.join(REPO, 'tools', 'middles', 'landmarks', f'{name}.glb'), f'/Game/Places/{name}', f'SM_{name}', False, base, True)
    if set(asked) - set(known):
        raise RuntimeError(f'There is no vehicle called {", ".join(sorted(set(asked) - set(known)))}')
    unreal.log('CabImport: all done')


try:
    main()
except Exception as problem:
    unreal.log_error(f'CabImport failed: {problem}')
    raise
