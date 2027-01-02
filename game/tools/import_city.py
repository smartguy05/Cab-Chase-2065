"""Brings what the city is dressed with into Unreal. Run by import_city.sh, inside Unreal's editor. The materials' code is in city_look.py."""
import json
import os
import re
import sys

import unreal

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import city_look
import import_vehicles as lib

ROOT = '/Game/City'
EDIT, ASSETS, TOOLS = lib.EDIT, lib.ASSETS, lib.TOOLS
MID = os.path.join(lib.REPO, 'tools', 'middles')
KIT = os.path.join(lib.REPO, 'tools', 'city_kit')
LOOK = os.path.join(lib.REPO, 'game', 'Saved', 'CityLook')

PLANTS = ('Oak', 'Cherry', 'Poplar', 'Cloud pine', 'Palm', 'Hedge', 'Shrub', 'Flower bed', 'Meadow tuft', 'Ivy', 'Balcony planter', 'Park bench', 'Park lamp', 'Fountain', 'Bandstand')
# A name in the game, its model file, and the part of it, if the file is a library of many. Several parts stay where they are to each other
PIECES = {n: (os.path.join(MID, f'{n}.glb'), None) for n in (
    'flat_clay', 'flat_jade', 'flat_lime', 'balcony', 'awning', 'shutter', 'washing_0', 'washing_1', 'herbs', 'compressor', 'service', 'risers', 'flue', 'blind',
    'lantern', 'bowl_sign', 'streetlamp')}
PIECES.update({n.lower().replace(' ', '_'): (os.path.join(KIT, 'glass_parts.glb'), n) for n in (
    'Curtain', 'Onyx', 'Office', 'Overtime', 'Archive', 'Silver rib', 'Lift spine', 'Stone course', 'Sun fins', 'Cross stay', 'Marble lobby', 'Scanner', 'Landing', 'Glass guard', 'Air return')})
PIECES.update({n.lower().replace(' ', '_'): (os.path.join(KIT, 'glass_parts.glb'), n) for n in ('Annex', 'Exchange', 'Staff', 'Black course')})
# The districts of the Shade. content/tuning.json says under city_look.districts what hangs where
KIT_SHADE = ('Acid strip', 'Apartment', 'Balustrade', 'Basement', 'Black plate', 'Black return', 'Broken sign', 'Catwalk', 'Club', 'Club door', 'Concrete', 'Condenser', 'Damper', 'Drain tile', 'Extractor',
             'Flow main', 'Horizontal feed', 'Karaoke', 'Ladder', 'Lilac lantern', 'Manifold', 'Oxide', 'Pressure bundle', 'Pressure gauge', 'Pump hatch', 'Pump wall', 'Rehearsal', 'Rose lantern', 'Runoff',
             'Service deck', 'Shoring', 'Slack loom', 'Stage door', 'Steam', 'Supply', 'Valve', 'Violet strip', 'Washing', 'Weep')
PIECES.update({n.lower().replace(' ', '_'): (os.path.join(KIT, 'shade_parts.glb'), n) for n in KIT_SHADE})
PIECES.update({f'wall_{n}': (os.path.join(MID, 'alleys', f'{n}.glb'), 'Block 1') for n in ('shade', 'sump', 'kettle', 'glassline', 'halo')})
PIECES.update({n.lower().replace(' ', '_'): (os.path.join(MID, 'alleys', 'clutter.glb'), n) for n in (
    'Air compressor', 'Dustbin', 'Wheeled skip', 'Slat crate', 'Bottle crate', 'Television aerial', 'Receiver dish', 'Twin extractor', 'Cafe chair', 'Safety cone', 'Road bicycle', 'Fern', 'Paint pail')})
PIECES.update({n.lower().replace(' ', '_'): (os.path.join(lib.REPO, 'tools', 'greenery', 'plants.glb'), n) for n in PLANTS})
PIECES.update({f'stop_{n}': (os.path.join(MID, 'stops', f'{n}.glb'), None) for n in ('balcony', 'platform', 'steps', 'tram_platform', 'shelter')})
PEOPLE = ('Hail', 'Office', 'Shopper', 'Student', 'Courier', 'Fitter', 'Rain', 'Runner', 'Vendor', 'Tourist', 'Club', 'Stroll', 'Reader', 'Lunch', 'Listen', 'Rest')
PIECES.update({f'person_{n.lower()}': (os.path.join(lib.REPO, 'tools', 'people', 'crowd.glb'), n) for n in PEOPLE})
PIECES.update({f'find_{n}': (os.path.join(lib.REPO, 'tools', 'finds', f'find_{n}.glb'), None) for n in ('dog', 'cat', 'sign', 'booster')})
PIECES['booth'] = (os.path.join(MID, 'alleys', 'booth.glb'), ('Apron', 'Extraction', 'Intake', 'Track 1', 'Track -1', 'Turntable'))
PIECES.update({f'booth_spray_{n}': (os.path.join(MID, 'alleys', 'booth.glb'), f'Spray {s}') for n, s in (('left', '-1'), ('right', '1'))})
PIECES.update({f'booth_sign_{n}': (os.path.join(MID, 'alleys', 'shop_signs.glb'), f'respray_booth_{n}') for n in (
    [f'{layer}_0{i}' for layer in ('middles', 'glassline', 'shade') for i in (1, 2, 3)] + [f'{layer}_0{i}' for layer in ('sump', 'halo') for i in (1, 2)])})
# Without its own rail: the line has one
PIECES['stop_west'] = (os.path.join(MID, 'stops', 'west.glb'), ('Barrel roof and seats', 'Cantilever pair', 'Left luggage', 'Transfer deck', 'West platform fittings'))
PIECES['tram_rail'] = (os.path.join(MID, 'stops', 'overhead.glb'), None)
PIECES.update({f'stall_{n}': (os.path.join(MID, 'market', f'{n}.glb'), None) for n in ('fish', 'pots', 'fruit', 'flowers', 'spices', 'lamps', 'watches', 'radios')})
PIECES.update({n.lower().replace(' ', '_'): (os.path.join(MID, 'routes', 'signs.glb'), n) for n in ('Lane frame', 'Limit 80', 'Limit 110', 'Limit 140')})
PIECES['star'] = (os.path.join(MID, 'landmarks', 'star.glb'), None)
PIECES['tram_wreck'] = (os.path.join(MID, 'stops', 'broken_end.glb'), None)


def node(material, kind, x, y, **values):
    made = EDIT.create_material_expression(material, kind, x, y)
    for name, value in values.items():
        made.set_editor_property(name, value)
    return made


def code(material, text, inputs, extra=()):
    """A piece of code in a material. inputs: name to (node, its output). extra: more things that it works out, name to kind."""
    kinds = unreal.CustomMaterialOutputType
    made = node(material, unreal.MaterialExpressionCustom, -400, 0, code=text, output_type=kinds.CMOT_FLOAT3)
    ins, outs = [], []
    for name in inputs:
        one = unreal.CustomInput()
        one.set_editor_property('input_name', name)
        ins.append(one)
    for name, kind in extra:
        one = unreal.CustomOutput()
        one.set_editor_property('output_name', name)
        one.set_editor_property('output_type', kinds.CMOT_FLOAT3 if kind == 3 else kinds.CMOT_FLOAT1)
        outs.append(one)
    made.set_editor_property('inputs', ins)
    if outs:
        made.set_editor_property('additional_outputs', outs)
    for name, (source, pin) in inputs.items():
        if not EDIT.connect_material_expressions(source, pin, made, name):
            raise RuntimeError(f'{material.get_name()} cannot use {name}')
    return made


def metres(material):
    """Where something is in the world, in metres."""
    at = node(material, unreal.MaterialExpressionWorldPosition, -1200, 0)
    less = node(material, unreal.MaterialExpressionMultiply, -1000, 0, const_b=0.01)
    EDIT.connect_material_expressions(at, '', less, 'A')
    return less


def pixel(material):
    """About how wide a pixel is there, in metres. It smooths what is too small to see."""
    far = node(material, unreal.MaterialExpressionPixelDepth, -1200, 300)
    less = node(material, unreal.MaterialExpressionMultiply, -1000, 300, const_b=0.01 * 0.0011)
    EDIT.connect_material_expressions(far, '', less, 'A')
    return less


def fresh(name, *usages):
    path = f'{ROOT}/{name}'
    if ASSETS.does_asset_exist(path):
        material = ASSETS.load_asset(path)
        EDIT.delete_all_material_expressions(material)
    else:
        material = TOOLS.create_asset(name, ROOT, unreal.Material, unreal.MaterialFactoryNew())
    for usage in (unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES, unreal.MaterialUsage.MATUSAGE_NANITE):
        EDIT.set_base_material_usage(material, usage)
    return material


def finish(material, made):
    kinds = unreal.MaterialProperty
    for pin, prop in (('return', kinds.MP_BASE_COLOR), ('Emit', kinds.MP_EMISSIVE_COLOR), ('Smooth', kinds.MP_ROUGHNESS), ('Metal', kinds.MP_METALLIC)):
        if not EDIT.connect_material_property(made, pin, prop) and not (pin == 'return' and EDIT.connect_material_property(made, '', prop)):
            raise RuntimeError(f'{material.get_name()} does not give {pin}')
    EDIT.recompile_material(material)
    ASSETS.save_loaded_asset(material)
    unreal.log(f'CabImport: {material.get_name()} is ready')


MORE = (('Emit', 3), ('Smooth', 1), ('Metal', 1))


def picture(file, name, size, masks=False):
    task = unreal.AssetImportTask()
    for key, value in dict(filename=os.path.join(LOOK, file), destination_path=f'{ROOT}/Pictures', destination_name=name, automated=True, replace_existing=True, save=True).items():
        task.set_editor_property(key, value)
    TOOLS.import_asset_tasks([task])
    made = ASSETS.load_asset(f'{ROOT}/Pictures/{name}')
    if not isinstance(made, unreal.Texture2D):
        raise RuntimeError(f'{file} did not come in')
    if masks:
        made.set_editor_property('srgb', False)
        made.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_ALPHA)
    # Not every picture has sides that are powers of two, so it is stretched to one that small copies can be made of
    made.set_editor_property('power_of_two_mode', unreal.TexturePowerOfTwoSetting.STRETCH_TO_POWER_OF_TWO)
    made.set_editor_property('max_texture_size', size)
    ASSETS.save_loaded_asset(made)
    return made


def custom(material, index, usual, y):
    return node(material, unreal.MaterialExpressionPerInstanceCustomData, -1000, y, data_index=index, const_default_value=usual)


def looks():
    """The materials."""
    white = ASSETS.load_asset('/Engine/EngineResources/WhiteSquareTexture')
    # Walls. How large its box is, a number of its own and what kind it is come with each box
    wall = fresh('M_Wall')
    at, px = metres(wall), pixel(wall)
    local = node(wall, unreal.MaterialExpressionTransformPosition, -1000, 100, transform_source_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD,
                 transform_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_INSTANCE)
    EDIT.connect_material_expressions(node(wall, unreal.MaterialExpressionWorldPosition, -1200, 100), '', local, '')
    share = node(wall, unreal.MaterialExpressionMultiply, -800, 100, const_b=0.01)
    EDIT.connect_material_expressions(local, '', share, 'A')
    whole = node(wall, unreal.MaterialExpressionAdd, -700, 100, const_b=0.5)
    EDIT.connect_material_expressions(share, '', whole, 'A')
    two = node(wall, unreal.MaterialExpressionAppendVector, -800, 500)
    EDIT.connect_material_expressions(custom(wall, 0, 20, 500), '', two, 'A')
    EDIT.connect_material_expressions(custom(wall, 1, 20, 600), '', two, 'B')
    normal = node(wall, unreal.MaterialExpressionVertexNormalWS, -1000, 700)
    up = node(wall, unreal.MaterialExpressionComponentMask, -800, 700, r=False, g=False, b=True, a=False)
    EDIT.connect_material_expressions(normal, '', up, '')
    tags = picture('graffiti.png', 'T_graffiti', 4096)
    sheet = node(wall, unreal.MaterialExpressionTextureObjectParameter, -1000, 900, parameter_name='Tags', texture=tags)
    has = node(wall, unreal.MaterialExpressionScalarParameter, -1000, 1000, parameter_name='HasTags', default_value=1.0)
    finish(wall, code(wall, city_look.WALL, dict(L=(whole, ''), Size=(two, ''), Seed=(custom(wall, 2, 0.5, 800), ''), Kind=(custom(wall, 3, 0, 850), ''), W=(at, ''), Up=(up, ''),
                                                 Px=(px, ''), T=(node(wall, unreal.MaterialExpressionTime, -1000, 1100), ''), Tags=(sheet, ''), HasTags=(has, '')), MORE))
    mural = fresh('M_Mural')
    mural.set_editor_property('blend_mode', unreal.BlendMode.BLEND_MASKED)
    made = code(mural, city_look.MURAL, dict(UV=(node(mural, unreal.MaterialExpressionTextureCoordinate, -1000, 0), ''), Which=(custom(mural, 0, 0, 300), ''),
                                             Sheet=(node(mural, unreal.MaterialExpressionTextureObjectParameter, -1000, 500, parameter_name='Sheet', texture=picture('murals.png', 'T_murals', 2048)), '')), MORE + (('Mask', 1),))
    if not EDIT.connect_material_property(made, 'Mask', unreal.MaterialProperty.MP_OPACITY_MASK):
        raise RuntimeError('M_Mural has no edge')
    finish(mural, made)
    park = fresh('M_Park')
    kinds = unreal.MaterialPositionTransformSource
    local = node(park, unreal.MaterialExpressionTransformPosition, -1000, 100, transform_source_type=kinds.TRANSFORMPOSSOURCE_WORLD, transform_type=kinds.TRANSFORMPOSSOURCE_INSTANCE)
    EDIT.connect_material_expressions(node(park, unreal.MaterialExpressionWorldPosition, -1200, 100), '', local, '')
    share = node(park, unreal.MaterialExpressionMultiply, -800, 100, const_b=0.01)
    EDIT.connect_material_expressions(local, '', share, 'A')
    whole = node(park, unreal.MaterialExpressionAdd, -700, 100, const_b=0.5)
    EDIT.connect_material_expressions(share, '', whole, 'A')
    two = node(park, unreal.MaterialExpressionAppendVector, -800, 500)
    EDIT.connect_material_expressions(custom(park, 0, 40, 500), '', two, 'A')
    EDIT.connect_material_expressions(custom(park, 1, 40, 600), '', two, 'B')
    up = node(park, unreal.MaterialExpressionComponentMask, -800, 700, r=False, g=False, b=True, a=False)
    EDIT.connect_material_expressions(node(park, unreal.MaterialExpressionVertexNormalWS, -1000, 700), '', up, '')
    finish(park, code(park, city_look.PARK, dict(L=(whole, ''), Size=(two, ''), W=(metres(park), ''), Up=(up, '')), MORE))
    ground = fresh('M_Ground')
    finish(ground, code(ground, city_look.GROUND, dict(W=(metres(ground), ''), Px=(pixel(ground), '')), MORE))
    stream = fresh('M_Stream')
    stream.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
    kinds = unreal.MaterialPositionTransformSource
    local = node(stream, unreal.MaterialExpressionTransformPosition, -1000, 100, transform_source_type=kinds.TRANSFORMPOSSOURCE_WORLD, transform_type=kinds.TRANSFORMPOSSOURCE_INSTANCE)
    world = node(stream, unreal.MaterialExpressionWorldPosition, -1200, 100)
    EDIT.connect_material_expressions(world, '', local, '')
    share = node(stream, unreal.MaterialExpressionMultiply, -800, 100, const_b=0.01)
    EDIT.connect_material_expressions(local, '', share, 'A')
    along = node(stream, unreal.MaterialExpressionTransform, -1000, 250, transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_INSTANCE,
                 transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    EDIT.connect_material_expressions(node(stream, unreal.MaterialExpressionConstant3Vector, -1200, 250, constant=unreal.LinearColor(1, 0, 0, 0)), '', along, '')
    number = lambda name, usual, y: (node(stream, unreal.MaterialExpressionScalarParameter, -1000, y, parameter_name=name, default_value=usual), '')
    pivot = node(stream, unreal.MaterialExpressionTransformPosition, -1000, 0, transform_source_type=kinds.TRANSFORMPOSSOURCE_INSTANCE, transform_type=kinds.TRANSFORMPOSSOURCE_WORLD)
    EDIT.connect_material_expressions(node(stream, unreal.MaterialExpressionConstant3Vector, -1200, 0, constant=unreal.LinearColor(0, 0, 0, 0)), '', pivot, '')
    moves = code(stream, city_look.STREAM_MOVE, dict(L=(share, ''), Pivot=(pivot, ''), D=(along, ''), W=(world, ''), Cam=(node(stream, unreal.MaterialExpressionCameraPositionWS, -1000, 350), ''),
                                                     Start=(custom(stream, 0, 0, 450), ''), Speed=(custom(stream, 1, 20, 550), ''), Long=(custom(stream, 2, 100, 650), ''),
                                                     LightM=number('LightM', 7, 750), NearM=number('NearM', 800, 850), T=(node(stream, unreal.MaterialExpressionTime, -1000, 950), '')))
    glows = code(stream, city_look.STREAM_GLOW, dict(D=(along, ''), Eye=(node(stream, unreal.MaterialExpressionCameraVectorWS, -1000, 1050), ''), Power=number('GlowPower', 6, 1150)))
    for made, prop in ((moves, unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET), (glows, unreal.MaterialProperty.MP_EMISSIVE_COLOR)):
        if not EDIT.connect_material_property(made, '', prop):
            raise RuntimeError('M_Stream has a loose end')
    EDIT.recompile_material(stream)
    ASSETS.save_loaded_asset(stream)
    unreal.log('CabImport: M_Stream is ready')
    board_paint(white)


def board_paint():
    """The paint of billboards. Which of them the police use is in a table, WantedTable, by the number of the board."""
    white = ASSETS.load_asset('/Engine/EngineResources/WhiteSquareTexture')
    board = fresh('M_Board')
    two = node(board, unreal.MaterialExpressionAppendVector, -800, 500)
    EDIT.connect_material_expressions(custom(board, 2, 20, 500), '', two, 'A')
    EDIT.connect_material_expressions(custom(board, 3, 14, 600), '', two, 'B')
    finish(board, code(board, city_look.BOARD, dict(
        UV=(node(board, unreal.MaterialExpressionTextureCoordinate, -1000, 0), ''), State=(custom(board, 0, 0, 300), ''), Board=(custom(board, 4, 0, 350), ''), Seed=(custom(board, 1, 0.5, 400), ''), Shape=(two, ''), Px=(pixel(board), ''),
        T=(node(board, unreal.MaterialExpressionTime, -1000, 700), ''), Power=(node(board, unreal.MaterialExpressionScalarParameter, -1000, 800, parameter_name='Power', default_value=2.2), ''),
        **{f'InkColour{n}': (node(board, unreal.MaterialExpressionVectorParameter, -1000, 900, parameter_name=f'InkColour{n}', default_value=unreal.LinearColor(1, 1, 1, 1)), '') for n in ('', '2')},
        **{f'{kind}{n}': (node(board, unreal.MaterialExpressionTextureObjectParameter, -1000, 1000, parameter_name=f'{kind}{n}', texture=white), '') for kind in ('Picture', 'Words') for n in ('', '2')},
        CabLight=(node(board, unreal.MaterialExpressionVectorParameter, -1000, 1200, parameter_name='CabLight', default_value=unreal.LinearColor(0, 0, 1, 0)), ''),
        **{kind: (node(board, unreal.MaterialExpressionTextureObjectParameter, -1000, 1300, parameter_name=kind, texture=white), '') for kind in ('CabPaint', 'CabWay', 'WantedWords')},
        WantedTable=(node(board, unreal.MaterialExpressionTextureObjectParameter, -1000, 1400, parameter_name='WantedTable', texture=ASSETS.load_asset('/Engine/EngineResources/Black')), '')), MORE))


def puff():
    """Smoke and fire of cabs."""
    made = fresh('M_Puff')
    made.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
    made.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT)
    far = node(made, unreal.MaterialExpressionMultiply, -800, 900, const_b=0.01)
    EDIT.connect_material_expressions(node(made, unreal.MaterialExpressionPixelDepth, -1000, 900), '', far, 'A')
    look = code(made, city_look.PUFF, dict(
        N=(node(made, unreal.MaterialExpressionVertexNormalWS, -1000, 0), ''), V=(node(made, unreal.MaterialExpressionCameraVectorWS, -1000, 150), ''),
        Heat=(custom(made, 0, 0, 300), ''), Thick=(custom(made, 1, 0.5, 400), ''), Seed=(custom(made, 2, 1, 500), ''), T=(node(made, unreal.MaterialExpressionTime, -1000, 600), ''),
        Power=(node(made, unreal.MaterialExpressionScalarParameter, -1000, 700, parameter_name='GlowPower', default_value=1.7), ''), Far=(far, '')), (('Opacity', 1),))
    for pin, prop in (('return', unreal.MaterialProperty.MP_EMISSIVE_COLOR), ('Opacity', unreal.MaterialProperty.MP_OPACITY)):
        if not EDIT.connect_material_property(look, pin, prop):
            raise RuntimeError(f'M_Puff does not give {pin}')
    EDIT.recompile_material(made)
    ASSETS.save_loaded_asset(made)
    unreal.log('CabImport: M_Puff is ready')


def beam():
    """The searchlight of the police, in smog. Smog does not hide it, so it can be seen coming."""
    made = fresh('M_Beam')
    made.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
    made.set_editor_property('blend_mode', unreal.BlendMode.BLEND_ADDITIVE)
    made.set_editor_property('two_sided', True)
    made.set_editor_property('use_translucency_vertex_fog', False)
    kinds = unreal.MaterialPositionTransformSource
    local = node(made, unreal.MaterialExpressionTransformPosition, -1000, 100, transform_source_type=kinds.TRANSFORMPOSSOURCE_WORLD, transform_type=kinds.TRANSFORMPOSSOURCE_LOCAL)
    EDIT.connect_material_expressions(node(made, unreal.MaterialExpressionWorldPosition, -1200, 100), '', local, '')
    away = []
    for kind, y in ((unreal.MaterialExpressionPixelDepth, 300), (unreal.MaterialExpressionSceneDepth, 400)):
        less = node(made, unreal.MaterialExpressionMultiply, -800, y, const_b=0.01)
        EDIT.connect_material_expressions(node(made, kind, -1000, y), '', less, 'A')
        away.append((less, ''))
    number = lambda name, usual, y: (node(made, unreal.MaterialExpressionScalarParameter, -1000, y, parameter_name=name, default_value=usual), '')
    look = code(made, city_look.BEAM, dict(
        L=(local, ''), W=(metres(made), ''), N=(node(made, unreal.MaterialExpressionPixelNormalWS, -1000, 0), ''), V=(node(made, unreal.MaterialExpressionCameraVectorWS, -1000, 200), ''),
        Far=away[0], Behind=away[1], T=(node(made, unreal.MaterialExpressionTime, -1000, 500), ''),
        Long=number('Long', 120, 600), Most=number('Most', 120, 700), Glows=number('Glows', 300, 800), Power=number('GlowPower', 0.35, 900)))
    if not EDIT.connect_material_property(look, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR):
        raise RuntimeError('M_Beam has a loose end')
    EDIT.recompile_material(made)
    ASSETS.save_loaded_asset(made)
    unreal.log('CabImport: M_Beam is ready')


def bubble():
    """What the Bubble puts round a cab: seen best at its edge, like soap."""
    made = fresh('M_Bubble')
    made.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
    made.set_editor_property('blend_mode', unreal.BlendMode.BLEND_ADDITIVE)
    number = lambda name, usual, y: (node(made, unreal.MaterialExpressionScalarParameter, -1000, y, parameter_name=name, default_value=usual), '')
    look = code(made, '''
float Edge = pow(1 - saturate(abs(dot(normalize(N), normalize(V)))), 3);
float Wave = 0.75 + 0.25 * sin(P.z * 5 + P.x * 2 + T * 2.2);
float3 Colour = lerp(float3(0.05, 0.75, 1), float3(0.55, 0.35, 1), 0.5 + 0.5 * sin(Edge * 6 + T));
return Colour * (Edge * Wave * 1.1 * Strength + Flash * (0.25 + Edge * 4));
''', dict(
        N=(node(made, unreal.MaterialExpressionPixelNormalWS, -1000, 0), ''), V=(node(made, unreal.MaterialExpressionCameraVectorWS, -1000, 200), ''), P=(metres(made), ''),
        T=(node(made, unreal.MaterialExpressionTime, -1000, 500), ''), Strength=number('Strength', 1, 600), Flash=number('Flash', 0, 700)))
    if not EDIT.connect_material_property(look, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR):
        raise RuntimeError('M_Bubble has a loose end')
    EDIT.recompile_material(made)
    ASSETS.save_loaded_asset(made)
    unreal.log('CabImport: M_Bubble is ready')


def plate():
    """What hangs in the air behind words. Seen through, so that no board ever hides traffic or a wall."""
    made = fresh('M_Plate')
    made.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
    made.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT)
    colour = node(made, unreal.MaterialExpressionConstant3Vector, -400, 0, constant=unreal.LinearColor(0.004, 0.008, 0.012, 1))
    dark = node(made, unreal.MaterialExpressionScalarParameter, -400, 200, parameter_name='Dark', default_value=0.88)
    ends = unreal.MaterialProperty
    if not (EDIT.connect_material_property(colour, '', ends.MP_EMISSIVE_COLOR) and EDIT.connect_material_property(dark, '', ends.MP_OPACITY)):
        raise RuntimeError('M_Plate has a loose end')
    made.set_editor_property('used_with_instanced_static_meshes', True)
    EDIT.recompile_material(made)
    ASSETS.save_loaded_asset(made)
    unreal.log('CabImport: M_Plate is ready')
    # Letters that give light, as bright as it takes to read them by day. The engine's own are only lit
    if ASSETS.does_asset_exist('/Game/City/M_Letters'):
        ASSETS.delete_asset('/Game/City/M_Letters')
    letters = ASSETS.duplicate_asset('/Engine/EngineMaterials/DefaultTextMaterialOpaque', '/Game/City/M_Letters')
    source = EDIT.get_material_property_input_node(letters, ends.MP_BASE_COLOR)
    out = EDIT.get_material_property_input_node_output_name(letters, ends.MP_BASE_COLOR)
    letters.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
    letters.set_editor_property('two_sided', False)  # From behind they were the wrong way round
    bright = node(letters, unreal.MaterialExpressionMultiply, -200, 400)
    power = node(letters, unreal.MaterialExpressionScalarParameter, -400, 500, parameter_name='GlowPower', default_value=2.5)
    if not (source and EDIT.connect_material_expressions(source, out, bright, 'A') and EDIT.connect_material_expressions(power, '', bright, 'B') and EDIT.connect_material_property(bright, '', ends.MP_EMISSIVE_COLOR)):
        raise RuntimeError('M_Letters has a loose end')
    EDIT.recompile_material(letters)
    ASSETS.save_loaded_asset(letters)
    unreal.log('CabImport: M_Letters is ready')


def glow():
    """The lit landmarks of the Sump. Smog does not hide them, or nobody would find the way."""
    made = fresh('M_Glow')
    made.set_editor_property('disable_depth_test', True)
    made.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
    made.set_editor_property('blend_mode', unreal.BlendMode.BLEND_ADDITIVE)
    made.set_editor_property('use_translucency_vertex_fog', False)
    away = []
    for kind, y in ((unreal.MaterialExpressionPixelDepth, 300), (unreal.MaterialExpressionSceneDepth, 400)):
        less = node(made, unreal.MaterialExpressionMultiply, -800, y, const_b=0.01)
        EDIT.connect_material_expressions(node(made, kind, -1000, y), '', less, 'A')
        away.append((less, ''))
    number = lambda name, usual, y: (node(made, unreal.MaterialExpressionScalarParameter, -1000, y, parameter_name=name, default_value=usual), '')
    look = code(made, city_look.GLOW, dict(
        N=(node(made, unreal.MaterialExpressionPixelNormalWS, -1000, 0), ''), V=(node(made, unreal.MaterialExpressionCameraVectorWS, -1000, 200), ''), Far=away[0], Behind=away[1],
        Colour=(node(made, unreal.MaterialExpressionVectorParameter, -1000, 500, parameter_name='Colour', default_value=unreal.LinearColor(0, 1, 1, 1)), ''),
        Near=number('Near', 25, 700), Seen=number('Seen', 300, 800), Power=number('GlowPower', 0.5, 900)))
    if not EDIT.connect_material_property(look, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR):
        raise RuntimeError('M_Glow has a loose end')
    EDIT.recompile_material(made)
    ASSETS.save_loaded_asset(made)
    unreal.log('CabImport: M_Glow is ready')


def gas():
    """The sea of gas outside the city, which the fans keep there. It lies on everything, so nobody sees the ground."""
    made = fresh('M_Gas')
    look = code(made, '''
struct FWaves
{
    float Hash(float2 P) { return frac(sin(dot(P, float2(127.1, 311.7))) * 43758.5453); }
    float Soft(float2 P)
    {
        float2 I = floor(P), F = frac(P);
        F = F * F * (3 - 2 * F);
        return lerp(lerp(Hash(I), Hash(I + float2(1, 0)), F.x), lerp(Hash(I + float2(0, 1)), Hash(I + float2(1, 1)), F.x), F.y);
    }
    float Cloud(float2 P) { return Soft(P) * 0.5 + Soft(P * 2.1 + 7) * 0.25 + Soft(P * 4.3 + 3) * 0.16 + Soft(P * 9.1) * 0.09; }
} Its;
float2 P = W.xy / 260;
float2 Bent = P + 1.3 * float2(Its.Cloud(P * 0.7 + T * 0.010), Its.Cloud(P * 0.7 + 31 - T * 0.008));
float Much = smoothstep(0.25, 0.78, Its.Cloud(Bent + T * 0.02));
return lerp(float3(0.016, 0.010, 0.004), float3(0.12, 0.072, 0.028), Much);
''', dict(W=(metres(made), ''), T=(node(made, unreal.MaterialExpressionTime, -1000, 500), '')))
    rough = node(made, unreal.MaterialExpressionConstant, -400, 300, r=1.0)
    none = node(made, unreal.MaterialExpressionConstant, -400, 400, r=0.0)
    for pin, prop in ((look, unreal.MaterialProperty.MP_BASE_COLOR), (rough, unreal.MaterialProperty.MP_ROUGHNESS), (none, unreal.MaterialProperty.MP_SPECULAR)):
        if not EDIT.connect_material_property(pin, '', prop):
            raise RuntimeError('M_Gas has a loose end')
    EDIT.recompile_material(made)
    ASSETS.save_loaded_asset(made)
    unreal.log('CabImport: M_Gas is ready')


def water():
    """The Falls. Seen from both sides, because a way leads behind them."""
    made = fresh('M_Water')
    made.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
    made.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT)
    made.set_editor_property('two_sided', True)
    away = []
    for kind, y in ((unreal.MaterialExpressionPixelDepth, 300), (unreal.MaterialExpressionSceneDepth, 400)):
        less = node(made, unreal.MaterialExpressionMultiply, -800, y, const_b=0.01)
        EDIT.connect_material_expressions(node(made, kind, -1000, y), '', less, 'A')
        away.append((less, ''))
    look = code(made, city_look.WATER, dict(
        W=(metres(made), ''), U=(node(made, unreal.MaterialExpressionTextureCoordinate, -1000, 100), ''), Far=away[0], Behind=away[1], T=(node(made, unreal.MaterialExpressionTime, -1000, 500), ''),
        Seed=(node(made, unreal.MaterialExpressionScalarParameter, -1000, 600, parameter_name='Seed', default_value=1), ''),
        **{name: (node(made, unreal.MaterialExpressionScalarParameter, -1000, y, parameter_name=name, default_value=usual), '') for name, usual, y in (('Wide', 57, 800), ('Tall', 368, 900), ('Lip', 18, 1000))},
        Power=(node(made, unreal.MaterialExpressionScalarParameter, -1000, 700, parameter_name='GlowPower', default_value=1), '')), (('Opacity', 1),))
    for pin, prop in (('return', unreal.MaterialProperty.MP_EMISSIVE_COLOR), ('Opacity', unreal.MaterialProperty.MP_OPACITY)):
        if not EDIT.connect_material_property(look, pin, prop):
            raise RuntimeError(f'M_Water does not give {pin}')
    EDIT.recompile_material(made)
    ASSETS.save_loaded_asset(made)
    unreal.log('CabImport: M_Water is ready')


def age(material, source, which):
    """Dirt and broken lights for a piece, by how far down it is."""
    mine = node(material, unreal.MaterialExpressionPerInstanceRandom, -1000, 1500)
    into = dict(Own=(source, ''), W=(metres(material), ''), Mine=(mine, ''))
    if which == 'light':
        into['T'] = (node(material, unreal.MaterialExpressionTime, -1000, 1600), '')
    return code(material, city_look.AGED_PAINT if which == 'paint' else city_look.AGED_LIGHT, into)


def parents(glb):
    """The materials of pieces: without and with pictures of bumps."""
    base = lib.parent('M_CityPiece', age=age)
    for one in lib.header(glb)['materials']:
        look = one.get('pbrMetallicRoughness', {})
        wear, bumps = lib.surface(glb, look, 'metallicRoughnessTexture'), lib.surface(glb, one, 'normalTexture')
        if wear and bumps:
            lib.parent('M_CityPlace', bumps, wear, age=age)
            break
    return base


def person_moves(material, source, which):
    """The paint of a person stays as it is. The person moves a little."""
    if which == 'paint':
        kinds, ways = unreal.MaterialPositionTransformSource, unreal.MaterialVectorCoordTransform
        local = node(material, unreal.MaterialExpressionTransformPosition, -1000, 1500, transform_source_type=kinds.TRANSFORMPOSSOURCE_WORLD, transform_type=kinds.TRANSFORMPOSSOURCE_INSTANCE)
        EDIT.connect_material_expressions(node(material, unreal.MaterialExpressionWorldPosition, -1200, 1500), '', local, '')
        middle = node(material, unreal.MaterialExpressionTransformPosition, -1000, 1600, transform_source_type=kinds.TRANSFORMPOSSOURCE_INSTANCE, transform_type=kinds.TRANSFORMPOSSOURCE_WORLD)
        EDIT.connect_material_expressions(node(material, unreal.MaterialExpressionConstant3Vector, -1200, 1600, constant=unreal.LinearColor(0, 0, 0, 0)), '', middle, '')
        less = node(material, unreal.MaterialExpressionMultiply, -800, 1600, const_b=0.01)
        EDIT.connect_material_expressions(middle, '', less, 'A')
        into = dict(L=(local, ''), O=(less, ''), T=(node(material, unreal.MaterialExpressionTime, -1000, 1900), ''))
        for name, way, y in (('AX', unreal.LinearColor(1, 0, 0, 0), 1700), ('AY', unreal.LinearColor(0, 1, 0, 0), 1800)):
            side = node(material, unreal.MaterialExpressionTransform, -1000, y, transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_INSTANCE, transform_type=ways.TRANSFORM_WORLD)
            EDIT.connect_material_expressions(node(material, unreal.MaterialExpressionConstant3Vector, -1200, y, constant=way), '', side, '')
            into[name] = (side, '')
        # Each of a crowd walks or stands by themselves, and so does a passenger, who is no instance
        walks = node(material, unreal.MaterialExpressionAdd, -800, 2000)
        EDIT.connect_material_expressions(node(material, unreal.MaterialExpressionPerInstanceCustomData, -1000, 2000, data_index=0, const_default_value=0), '', walks, 'A')
        EDIT.connect_material_expressions(node(material, unreal.MaterialExpressionScalarParameter, -1000, 2100, parameter_name='Walk', default_value=0, use_custom_primitive_data=True, primitive_data_index=0), '', walks, 'B')
        into['Walk'] = (walks, '')
        if not EDIT.connect_material_property(code(material, city_look.PERSON_MOVE, into), '', unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET):
            raise RuntimeError('M_Person has a loose end')
    return source


def people():
    """The material of people, and everybody who is already here gets it."""
    made = lib.parent('M_Person', age=person_moves)
    done = 0
    for name in (n for n in PIECES if n.startswith('person_')):
        for path in ASSETS.list_assets(f'{ROOT}/Pieces/{name}') if ASSETS.does_directory_exist(f'{ROOT}/Pieces/{name}') else []:
            one = ASSETS.load_asset(path)
            if isinstance(one, unreal.MaterialInstanceConstant):
                EDIT.set_material_instance_parent(one, made)
                ASSETS.save_loaded_asset(one, False)  # Unreal does not see that it changed
                done += 1
    unreal.log(f'CabImport: M_Person is ready, for {done} people')
    return made


def boards():
    with open(os.path.join(LOOK, 'billboards.json')) as f:
        about = json.load(f)
    # What is on the back: the next one of the same shape. Easter eggs are on no back, because each hangs in one layer only
    with open(os.path.join(lib.REPO, 'content', 'billboards.json')) as f:
        eggs = {one['id'] for one in json.load(f)['easter_eggs']}
    backs, pictures = {}, {name: (picture(f'{name}.jpg', f'T_{name}', 1024), picture(f'{name}_words.png', f'T_{name}_words', 1024, True)) for name in about}
    wanted = {wide: picture(f'wanted_{kind}_words.png', f'T_wanted_{kind}_words', 1024, True) for wide, kind in ((True, 'wide'), (False, 'tall'))}
    for shape in {one['wide'] for one in about.values()}:
        ring = [n for n, one in about.items() if one['wide'] == shape and n not in eggs]
        backs.update({n: ring[(ring.index(n) + 1) % len(ring)] if n in ring else ring[len(n) % len(ring)] for n, one in about.items() if one['wide'] == shape})
    for name, one in about.items():
        path = f'{ROOT}/Boards/MI_{name}'
        made = ASSETS.load_asset(path) if ASSETS.does_asset_exist(path) else TOOLS.create_asset(f'MI_{name}', f'{ROOT}/Boards', unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        EDIT.set_material_instance_parent(made, ASSETS.load_asset(f'{ROOT}/M_Board'))
        EDIT.set_material_instance_texture_parameter_value(made, 'WantedWords', wanted[one['wide']])
        for its, n in ((name, ''), (backs[name], '2')):
            EDIT.set_material_instance_texture_parameter_value(made, f'Picture{n}', pictures[its][0])
            EDIT.set_material_instance_texture_parameter_value(made, f'Words{n}', pictures[its][1])
            dark = about[its]['ink'] == 'dark'
            EDIT.set_material_instance_vector_parameter_value(made, f'InkColour{n}', unreal.LinearColor(*((0.01, 0.01, 0.012) if dark else (1, 0.97, 0.9)), 1))
        ASSETS.save_loaded_asset(made)
    unreal.log(f'CabImport: {len(about)} billboards')


def share():
    """One paint for all pieces of the kit that have it. With a copy for each piece the graphics card had 157 to go through instead of 24."""
    seen, done = {}, 0
    for name, (glb, _) in PIECES.items():
        whole = ASSETS.load_asset(f'{ROOT}/Pieces/{name}/SM_{name}') if glb.startswith(KIT) and ASSETS.does_asset_exist(f'{ROOT}/Pieces/{name}/SM_{name}') else None
        if not whole:
            continue
        paints = {re.sub(r'\W', '_', m['name']): (m.get('emissiveFactor'), {k: v for k, v in m.get('pbrMetallicRoughness', {}).items() if k.endswith('Factor')}) for m in lib.header(glb)['materials']}
        slots, old = [], []
        for slot in whole.get_editor_property('static_materials'):
            mine = slot.get_editor_property('material_interface')
            kind, there = mine.get_name(), f'{ROOT}/Pieces/kit/{mine.get_name()}'
            if seen.setdefault(kind, paints[kind[3:]]) != paints[kind[3:]]:
                raise RuntimeError(f'{name}: {kind} is not the same paint everywhere')
            if not ASSETS.does_asset_exist(there):
                ASSETS.duplicate_asset(mine.get_path_name().split('.')[0], there)
            if mine.get_path_name().split('.')[0] != there:
                old.append(mine.get_path_name().split('.')[0])
                slot.set_editor_property('material_interface', ASSETS.load_asset(there))
            slots.append(slot)
        if old:
            whole.set_editor_property('static_materials', slots)
            ASSETS.save_loaded_asset(whole, False)
            for one in old:
                ASSETS.delete_asset(one)
            done += len(old)
    # Mirror images in every pipe cost the graphics card 1 ms of its 16. Only glass and polished stone keep them
    for kind, (_, look) in seen.items():
        made, rough = ASSETS.load_asset(f'{ROOT}/Pieces/kit/{kind}'), look.get('roughnessFactor', 1)
        # Those with a picture of their wear multiply it. It is 0.35 on average
        worn = kind in ('MI_bronze', 'MI_foundry')
        if not re.search('glass|glazing|Polished_basalt', kind):
            EDIT.set_material_instance_scalar_parameter_value(made, 'Rough', 1.6 if worn else max(rough, 0.55))
        EDIT.update_material_instance(made)
        ASSETS.save_loaded_asset(made, False)
    unreal.log(f'CabImport: {len(seen)} paints for the kit, {done} copies gone')


def main():
    asked = os.environ.get('CAB_CITY', '').split()
    wrong = set(asked) - set(PIECES) - {'looks', 'board_paint', 'boards', 'puff', 'beam', 'bubble', 'glow', 'water', 'gas', 'plate', 'people', 'share'}
    if wrong:
        raise RuntimeError(f'There is no piece called {", ".join(sorted(wrong))}')
    if not asked or 'looks' in asked:
        looks()
    if not asked or 'looks' in asked or 'board_paint' in asked:
        board_paint()
    if not asked or 'boards' in asked:
        boards()
    if not asked or 'puff' in asked:
        puff()
    if not asked or 'beam' in asked:
        beam()
    if not asked or 'bubble' in asked:
        bubble()
    if not asked or 'glow' in asked:
        glow()
    if not asked or 'water' in asked:
        water()
    if not asked or 'gas' in asked:
        gas()
    if not asked or 'plate' in asked:
        plate()
    person = people() if not asked or 'people' in asked or any(n.startswith('person_') for n in asked) else None
    names = [n for n in PIECES if not asked or n in asked]
    there = f'{lib.ROOT}/M_CityPiece'
    if names or 'looks' in asked:
        base = parents(PIECES['wall_sump'][0]) if not asked or 'looks' in asked or not ASSETS.does_asset_exist(there) else ASSETS.load_asset(there)
    for name in names:
        glb, part = PIECES[name]
        file = lib.only(glb, list(part), name) if isinstance(part, tuple) else lib.only(glb, [part], name, True) if part else glb
        lib.bring(file, f'{ROOT}/Pieces/{name}', f'SM_{name}', False, person if name.startswith('person_') else base, place='M_CityPlace')
        if part:
            os.remove(file)
    if 'share' in asked or any(PIECES[n][0].startswith(KIT) for n in names):
        share()
    unreal.log('CabImport: all done')


try:
    main()
except Exception as problem:
    unreal.log_error(f'CabImport failed: {problem}')
    raise
