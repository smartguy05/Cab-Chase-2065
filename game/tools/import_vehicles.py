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


def only(glb, nodes, name):
    """A copy of a model file with only these of its nodes, each straight ahead, for parts that turn or change in the game."""
    with open(glb, 'rb') as f:
        data = f.read()
    size = struct.unpack('<I', data[12:16])[0]
    whole = json.loads(data[20:20 + size])
    whole.pop('animations', None)
    old = whole['nodes']
    kept = [n for n in old if n['name'] in nodes]
    if len(kept) != len(nodes):
        raise RuntimeError(f'{glb} has {[n["name"] for n in old]}, and not all of {nodes}')
    for node in kept:
        node.pop('rotation', None)
        node['children'] = [kept.index(old[c]) for c in node.get('children', []) if old[c] in kept]
        if not node['children']:
            del node['children']
    below = {c for n in kept for c in n.get('children', [])}
    whole['nodes'] = kept
    whole['scenes'][whole.get('scene', 0)]['nodes'] = [i for i in range(len(kept)) if i not in below]
    # Whatever is left out must not come in by itself
    meshes = sorted({n['mesh'] for n in kept if 'mesh' in n})
    looks = sorted({p['material'] for m in meshes for p in whole['meshes'][m]['primitives']})
    for node in kept:
        if 'mesh' in node:
            node['mesh'] = meshes.index(node['mesh'])
    whole['meshes'] = [whole['meshes'][m] for m in meshes]
    whole['materials'] = [whole['materials'][m] for m in looks]
    for mesh in whole['meshes']:
        for part in mesh['primitives']:
            part['material'] = looks.index(part['material'])
    text = json.dumps(whole).encode()
    text += b' ' * (-len(text) % 4)
    rest = data[20 + size:]
    path = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), f'{name}.glb')
    with open(path, 'wb') as f:
        f.write(struct.pack('<4sII', b'glTF', 2, 20 + len(text) + len(rest)) + struct.pack('<I4s', len(text), b'JSON') + text + rest)
    return path


def light_sheet():
    """The material of light that one can see and fly through."""
    path = f'{ROOT}/M_LightSheet'
    if ASSETS.does_asset_exist(path):
        return ASSETS.load_asset(path)
    material = TOOLS.create_asset('M_LightSheet', ROOT, unreal.Material, unreal.MaterialFactoryNew())
    material.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT)
    material.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
    material.set_editor_property('two_sided', True)
    glow = EDIT.create_material_expression(material, unreal.MaterialExpressionVectorParameter, -600, 0)
    glow.set_editor_property('parameter_name', 'Glow')
    power = EDIT.create_material_expression(material, unreal.MaterialExpressionScalarParameter, -600, 200)
    power.set_editor_property('parameter_name', 'GlowPower')
    power.set_editor_property('default_value', 1.0)
    lit = EDIT.create_material_expression(material, unreal.MaterialExpressionMultiply, -300, 100)
    EDIT.connect_material_expressions(glow, '', lit, 'A')
    EDIT.connect_material_expressions(power, '', lit, 'B')
    EDIT.connect_material_property(lit, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    thick = EDIT.create_material_expression(material, unreal.MaterialExpressionScalarParameter, -600, 400)
    thick.set_editor_property('parameter_name', 'Thick')
    thick.set_editor_property('default_value', 0.3)
    EDIT.connect_material_property(thick, '', unreal.MaterialProperty.MP_OPACITY)
    EDIT.recompile_material(material)
    ASSETS.save_loaded_asset(material)
    return material


def surface(glb, look, which='baseColorTexture'):
    """The picture that the paint of a material is multiplied by, or None. Kept once, however many models carry it."""
    if which not in look:
        return None
    whole = header(glb)
    image = whole['images'][whole['textures'][look[which]['index']]['source']]
    view = whole['bufferViews'][image['bufferView']]
    with open(glb, 'rb') as f:
        f.seek(12)
        f.seek(20 + struct.unpack('<I', f.read(4))[0] + 8 + view.get('byteOffset', 0))
        data = f.read(view['byteLength'])
    name = f'T_surface_{hashlib.md5(data).hexdigest()[:8]}'
    folder = f'{ROOT}/Surfaces'
    if not ASSETS.does_asset_exist(f'{folder}/{name}'):
        file = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), name + ('.jpg' if data[:2] == b'\xff\xd8' else '.png'))  # Unreal keeps a JPEG packed, if it is called one
        with open(file, 'wb') as f:
            f.write(data)
        task = unreal.AssetImportTask()
        for key, value in dict(filename=file, destination_path=folder, destination_name=name, automated=True, replace_existing=True, save=True).items():
            task.set_editor_property(key, value)
        TOOLS.import_asset_tasks([task])
        os.remove(file)
        if which != 'baseColorTexture':
            made = ASSETS.load_asset(f'{folder}/{name}')
            made.set_editor_property('srgb', False)
            bumps = which == 'normalTexture'
            made.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_NORMALMAP if bumps else unreal.TextureCompressionSettings.TC_MASKS)
            made.set_editor_property('flip_green_channel', bumps)  # A model file counts up where Unreal counts down
            ASSETS.save_loaded_asset(made)
    found = ASSETS.load_asset(f'{folder}/{name}')
    if not isinstance(found, unreal.Texture2D):
        raise RuntimeError(f'{glb}: its surface picture did not come in')
    return found


def parent(name='M_Vehicle', bumps=None, wear=None):
    """The material of everything. With bumps and wear, two pictures to begin with, it is the one for places with such maps."""
    path = f'{ROOT}/{name}'
    if ASSETS.does_asset_exist(path):
        material = ASSETS.load_asset(path)  # Changed in place, because every vehicle that is already here uses it
        EDIT.delete_all_material_expressions(material)
    else:
        material = TOOLS.create_asset(name, ROOT, unreal.Material, unreal.MaterialFactoryNew())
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
        plain = add(unreal.MaterialExpressionScalarParameter, y, parameter_name=name, default_value=value)
        if wear and name != 'Specular':
            both = add(unreal.MaterialExpressionMultiply, y + 50)
            if name == 'Metal':
                worn = add(unreal.MaterialExpressionTextureSampleParameter2D, 1000, parameter_name='Wear', texture=wear, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
            EDIT.connect_material_expressions(plain, '', both, 'A')
            EDIT.connect_material_expressions(worn, 'B' if name == 'Metal' else 'G', both, 'B')
            plain = both
        EDIT.connect_material_property(plain, '', prop)
    if bumps:
        shape = add(unreal.MaterialExpressionTextureSampleParameter2D, 1200, parameter_name='Bumps', texture=bumps, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        EDIT.connect_material_property(shape, 'RGB', unreal.MaterialProperty.MP_NORMAL)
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
        wear, bumps = surface(glb, look, 'metallicRoughnessTexture'), surface(glb, one, 'normalTexture')
        if wear and bumps:
            there = f'{ROOT}/M_Place'
            EDIT.set_material_instance_parent(instance, ASSETS.load_asset(there) if ASSETS.does_asset_exist(there) else parent('M_Place', bumps, wear))
            EDIT.set_material_instance_texture_parameter_value(instance, 'Wear', wear)
            EDIT.set_material_instance_texture_parameter_value(instance, 'Bumps', bumps)
        else:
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
        if one.get('alphaMode') == 'BLEND':
            EDIT.set_material_instance_scalar_parameter_value(instance, 'Thick', 0.18)  # The road behind it must stay easy to see
        ASSETS.save_loaded_asset(instance)
        made[re.sub(r'\W', '_', name)] = instance
    return made


def bring(glb, folder, name, damaged, base, solid=False, nanite=True):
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
    mesh.set_editor_property('build_nanite', nanite and not damaged)  # Hundreds of these fly at once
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
    # surface() brings in each picture once, for every model that carries it. These copies are used by nothing
    for path in ASSETS.list_assets(folder):
        if isinstance(ASSETS.load_asset(path), unreal.Texture):
            ASSETS.delete_asset(path)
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
    # What watches the streets. A camera turns on its mount, and a gate has a sheet of light, so these come in parts
    kit = os.path.join(VEHICLES, 'police', 'equipment')
    watch = [('camera_mount', 'camera_idle', ['Mount'])]
    watch += [(f'camera_head_{state}', f'camera_{state}', ['Pan', 'Pan assembly', 'Tilt', 'Tilt assembly']) for state in ('idle', 'detected')]
    watch += [(f'gate_{wide}_{state}{part}', f'gate_{wide}_{state}', [node]) for wide in (12, 16) for state in ('calm', 'warning', 'alarm') for part, node in (('', 'Mount'), ('_sheet', 'Curtain'))]
    for name, file, nodes in watch:
        if wanted(name):
            light = name.endswith('_sheet')
            part = only(os.path.join(kit, f'{file}.glb'), nodes, name)
            bring(part, f'{ROOT}/Police/{name}', f'SM_{name}', False, light_sheet() if light else base, nanite=not light)
            os.remove(part)
    # Landmarks and other places. They do not move, and cabs fly between their parts
    for name in ('ladle', 'last_call', 'stacks'):
        if wanted(name):
            bring(os.path.join(REPO, 'tools', 'middles', 'landmarks', f'{name}.glb'), f'/Game/Places/{name}', f'SM_{name}', False, base, True)
    # The garage: its walls are plain boxes from solids.json, so the model itself is only to look at
    for name in ('garage', 'office'):
        if wanted(f'last_call_{name}'):
            bring(os.path.join(REPO, 'tools', 'middles', 'last_call', f'{name}.glb'), f'/Game/Places/last_call_{name}', f'SM_last_call_{name}', False, base)
    if set(asked) - set(known):
        raise RuntimeError(f'There is no vehicle called {", ".join(sorted(set(asked) - set(known)))}')
    unreal.log('CabImport: all done')


try:
    main()
except Exception as problem:
    unreal.log_error(f'CabImport failed: {problem}')
    raise
