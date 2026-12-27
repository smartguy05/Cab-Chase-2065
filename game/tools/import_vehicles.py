"""Brings the vehicle models of tools/vehicles into Unreal. Run by import_vehicles.sh, inside Unreal's editor.

Cabs come as a body whose damage can be switched on place by place, and their roof sign. Every other vehicle is one
still shape. All use one material, M_Vehicle, with the colours of the model file.
"""
import json
import os
import struct
import sys

import unreal

ROOT = '/Game/Vehicles'
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
EDIT = unreal.MaterialEditingLibrary
ASSETS = unreal.EditorAssetLibrary
REPO = os.path.abspath(os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), '..'))
VEHICLES = os.path.join(REPO, 'tools', 'vehicles')


def header(path):
    with open(path, 'rb') as f:
        data = f.read(20)
        return json.loads(f.read(struct.unpack('<I', data[12:16])[0]))


def parent():
    path = f'{ROOT}/M_Vehicle'
    if ASSETS.does_asset_exist(path):
        ASSETS.delete_asset(path)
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
    EDIT.connect_material_property(both, '', unreal.MaterialProperty.MP_BASE_COLOR)
    for name, y, prop, value in (('Metal', 300, unreal.MaterialProperty.MP_METALLIC, 0.0), ('Rough', 400, unreal.MaterialProperty.MP_ROUGHNESS, 0.5)):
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
        instance = TOOLS.create_asset(f'MI_{name}', folder, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        EDIT.set_material_instance_parent(instance, base)
        r, g, b, _ = look.get('baseColorFactor', [1, 1, 1, 1])
        EDIT.set_material_instance_vector_parameter_value(instance, 'Colour', unreal.LinearColor(r, g, b, 1))
        EDIT.set_material_instance_scalar_parameter_value(instance, 'Metal', look.get('metallicFactor', 1))
        EDIT.set_material_instance_scalar_parameter_value(instance, 'Rough', look.get('roughnessFactor', 1))
        r, g, b = one.get('emissiveFactor', [0, 0, 0])
        EDIT.set_material_instance_vector_parameter_value(instance, 'Glow', unreal.LinearColor(r, g, b, 1))
        strength = one.get('extensions', {}).get('KHR_materials_emissive_strength', {}).get('emissiveStrength', 1)
        EDIT.set_material_instance_scalar_parameter_value(instance, 'GlowPower', strength)
        ASSETS.save_loaded_asset(instance)
        made[name] = instance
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
        called = str(slot.get_editor_property('imported_material_slot_name'))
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
    base = ASSETS.load_asset(there) if asked and ASSETS.does_asset_exist(there) else parent()
    parts = os.path.join(VEHICLES, 'cabs', 'cab_parts')
    for file in sorted(os.listdir(os.path.join(parts, 'damage'))):
        if file.endswith('.glb') and wanted(file[:-4]):
            cab = file[:-4]
            bring(os.path.join(parts, 'damage', file), f'{ROOT}/Cabs/{cab}/Body', f'SK_{cab}', True, base)
            bring(os.path.join(parts, 'signs', file), f'{ROOT}/Cabs/{cab}/Sign', f'SM_{cab}_sign', False, base)
    # Other people's cabs. One in ten vehicles is a cab
    if wanted('other_hackney'):
        bring(os.path.join(VEHICLES, 'cabs', 'hackney', 'cab_hackney_body_v01.glb'), f'{ROOT}/Traffic/other_hackney', 'SM_other_hackney', False, base)
    for pack in ('civic', 'freight', 'highline'):
        for vehicle in sorted(os.listdir(os.path.join(VEHICLES, pack, 'vehicles'))):
            if not wanted(vehicle):
                continue
            about = os.path.join(VEHICLES, pack, 'vehicles', vehicle)
            with open(os.path.join(about, 'vehicle.json')) as f:
                sheet = json.load(f)
            bring(os.path.join(about, sheet['model']), f'{ROOT}/Traffic/{vehicle}', f'SM_{vehicle}', False, base, sheet['kind'] == 'giant')
    if set(asked) - set(known):
        raise RuntimeError(f'There is no vehicle called {", ".join(sorted(set(asked) - set(known)))}')
    unreal.log('CabImport: all done')


try:
    main()
except Exception as problem:
    unreal.log_error(f'CabImport failed: {problem}')
    raise
