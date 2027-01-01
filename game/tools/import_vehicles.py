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


def only(glb, nodes, name, at_origin=False):
    """A copy of a model file with only these of its nodes, each straight ahead, for parts that turn or change in the game.
    at_origin also takes away where a library shows them. Without nodes, all of them as they are, but standing still: Unreal leaves out what moves."""
    with open(glb, 'rb') as f:
        data = f.read()
    size = struct.unpack('<I', data[12:16])[0]
    whole = json.loads(data[20:20 + size])
    whole.pop('animations', None)
    old = whole['nodes']
    kept = [n for n in old if nodes is None or n['name'] in nodes]
    if nodes is not None and len(kept) != len(nodes):
        raise RuntimeError(f'{glb} has {[n["name"] for n in old]}, and not all of {nodes}')
    for node in kept:
        if nodes is not None:
            node.pop('rotation', None)
        if at_origin:
            node.pop('translation', None)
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
        if which not in ('baseColorTexture', 'emissiveTexture'):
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


REPAINT = """
float Shade = saturate(max(Worn.r, max(Worn.g, Worn.b)) / max(PaintLight, 0.01));
float3 Out = lerp(Own, Paint * Shade, Repaint);
// A pattern over it. From one side over the roof to the other, V runs on without a break
if (Pattern > 0.5)
{
    float3 P = Place - Middle;
    float U = P.x, V = P.z - abs(P.y), Soft = max(fwidth(U) + fwidth(V), 0.05), On = 0, Cm = PatternCm;
    #define LINE(d) (1 - smoothstep(-Soft * 0.5, Soft * 0.5, d))
    #define ONE(a) frac(sin(dot(a, float2(127.1, 311.7))) * 43758.5453)
    if (Pattern < 1.5)
    {
        // Checks
        float2 Q = float2(U, V) / Cm, Near = abs(frac(Q) - 0.5);
        float Which = fmod(abs(floor(Q.x) + floor(Q.y)), 2);
        On = Which;
    }
    else if (Pattern < 2.5)
    {
        // Two stripes from the nose over the roof to the tail
        On = LINE(abs(abs(P.y) - Cm * 0.95) - Cm * 0.5);
    }
    else if (Pattern < 3.5)
    {
        // Flames that begin at the nose. Each tongue has its own length
        float Row = V / Cm + 0.35 * sin(U * 0.035) + 0.2 * sin(U * 0.09 + 2), Cell = floor(Row), In = abs(frac(Row) - 0.5) * 2;
        float Long = Half.x * (0.55 + 0.95 * ONE(float2(Cell, 3)));
        On = LINE((Half.x - U) - Long * (1 - pow(In, 1.7)) - Half.x * 0.22);
    }
    else if (Pattern < 4.5)
    {
        // Tracks of a circuit, with a pad where one ends
        float2 Q = float2(U, V) / Cm, Cell = floor(Q), F = (frac(Q) - 0.5) * Cm;
        float Right = ONE(Cell + 0.5), Left = ONE(Cell + float2(-0.5, 0.5)), Up = ONE(Cell + float2(0.5, 77.5)), Down = ONE(Cell + float2(0.5, 76.5));
        float D = 1e3, Ends = 0;
        if (Right > 0.45) { D = min(D, max(abs(F.y), -F.x)); Ends += 1; }
        if (Left > 0.45) { D = min(D, max(abs(F.y), F.x)); Ends += 1; }
        if (Up > 0.55) { D = min(D, max(abs(F.x), -F.y)); Ends += 1; }
        if (Down > 0.55) { D = min(D, max(abs(F.x), F.y)); Ends += 1; }
        On = LINE(D - Cm * 0.055);
        if (Ends == 1) On = max(On, LINE(abs(length(F) - Cm * 0.16) - Cm * 0.05));
    }
    else if (Pattern < 5.5)
    {
        // Rain that ran down and left its traces
        float Row = floor(U / Cm), In = abs(frac(U / Cm) - 0.5) * 2, Own2 = ONE(float2(Row, 9)), Along = frac(V / (Cm * (9 + 9 * Own2)) + ONE(float2(Row, 5)));
        On = step(0.35, Own2) * LINE((In - 0.75 * sqrt(saturate(Along * 1.6)) * step(Along, 0.62)) * Cm * 0.5);
    }
    else if (Pattern < 6.5)
    {
        // Diamonds, as on cards: the Velvet Table
        float2 Q = abs(frac(float2(U, V) / Cm) - 0.5), R = abs(frac(float2(U, V) / Cm + 0.5) - 0.5);
        On = max(LINE((Q.x + Q.y * 0.7 - 0.3) * Cm), LINE((R.x + R.y * 0.7 - 0.12) * Cm));
    }
    else if (Pattern < 7.5)
    {
        // Lines of music with notes on them: the Brass Choir
        float S = Cm * 0.12, Row = floor(V / Cm), Y = (frac(V / Cm) - 0.5) * Cm;
        if (abs(Y) < 2.5 * S) On = LINE(abs(frac(Y / S + 0.5) - 0.5) * S - S * 0.1);
        float W = Cm * 0.42, Cell = floor(U / W), X = (frac(U / W) - 0.5) * W, At = (floor(ONE(float2(Cell, Row)) * 5) - 2) * S;
        if (ONE(float2(Cell, Row + 31)) > 0.3)
        {
            On = max(On, LINE(length(float2(X * 0.75, Y - At)) - S * 0.58));
            On = max(On, LINE(max(abs(X - S * 0.68) - S * 0.12, abs(Y - At - S * 1.5) - S * 1.5)));
        }
    }
    else if (Pattern < 8.5)
    {
        // Runners with leaves on both sides: the Understory
        float Row = V / Cm + 0.2 * sin(U * 6.2832 / (Cm * 3)), In = (frac(Row) - 0.5) * Cm, W = Cm * 0.42, Side = fmod(abs(floor(U / W)), 2) * 2 - 1;
        float2 L = float2((frac(U / W) - 0.5) * W, (In - Side * Cm * 0.19) * Side), Q = float2(L.x + L.y, L.y - L.x) * 0.7071;
        On = max(LINE(abs(In) - Cm * 0.035), LINE((length(Q / float2(0.2, 0.085)) / Cm - 1) * Cm * 0.085));
    }
    else
    {
        // Waves that lie over each other: the Lowtide
        float R = Cm * 0.5, H = Cm * 0.25, Row = floor(V / H);
        for (int k = 0; k < 4; ++k)
        {
            float J = Row - 3 + k, D = length(float2((frac(U / Cm + 0.5 * fmod(abs(J), 2)) - 0.5) * Cm, V - J * H));
            if (D > R) continue;
            On = max(LINE(abs(D - R * 0.9) - R * 0.08), max(LINE(abs(D - R * 0.58) - R * 0.08), LINE(D - R * 0.27)));
            break;
        }
    }
    #undef LINE
    #undef ONE
    Out = lerp(Out, Ink * Shade, saturate(On));
}
Out = lerp(Out, ShiftTo * Shade, Shift * Side);
// Rust in patches that stay where they are on the cab
float Patch = 0, Much = 0.55;
float3 At = Place * 0.035;
for (int i = 0; i < 4; ++i)
{
    float3 C = floor(At), F = frac(At);
    F = F * F * (3 - 2 * F);
    float4 N;
    float2 Two = float2(0, 1);
    #define RND(o) frac(sin(dot(C + o, float3(12.9898, 78.233, 37.719))) * 43758.5453)
    float A = lerp(lerp(RND(Two.xxx), RND(Two.yxx), F.x), lerp(RND(Two.xyx), RND(Two.yyx), F.x), F.y);
    float B = lerp(lerp(RND(Two.xxy), RND(Two.yxy), F.x), lerp(RND(Two.xyy), RND(Two.yyy), F.x), F.y);
    #undef RND
    Patch += Much * lerp(A, B, F.z);
    Much *= 0.5;
    At *= 2.3;
}
float Rusty = smoothstep(1.0 - 0.65 * Rust, 1.1 - 0.65 * Rust, Patch) * step(0.001, Rust);
return lerp(Out, lerp(float3(0.10, 0.028, 0.01), float3(0.20, 0.06, 0.015), Patch), Rusty);
"""


def repaint(add, own, worn):
    """New paint over the colours of the model, as light and dark as they were. With Repaint at 0 nothing changes."""
    node = add(unreal.MaterialExpressionCustom, -500, code=REPAINT, output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    into = {'Own': own, 'Worn': worn}
    for y, name in enumerate(('Paint', 'ShiftTo', 'Ink', 'Middle', 'Half')):
        into[name] = add(unreal.MaterialExpressionVectorParameter, -600 - 150 * y, parameter_name=name, default_value=unreal.LinearColor(1, 1, 1, 1))
    for y, (name, value) in enumerate((('PaintLight', 1.0), ('Repaint', 0.0), ('Shift', 0.0), ('Rust', 0.0), ('Pattern', 0.0), ('PatternCm', 20.0))):
        into[name] = add(unreal.MaterialExpressionScalarParameter, -900 - 100 * y, parameter_name=name, default_value=value)
    into['Side'] = add(unreal.MaterialExpressionFresnel, -1300, exponent=1.6, base_reflect_fraction=0.0)
    into['Place'] = add(unreal.MaterialExpressionTransformPosition, -1400, transform_source_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD, transform_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_LOCAL)
    EDIT.connect_material_expressions(add(unreal.MaterialExpressionWorldPosition, -1500), '', into['Place'], '')
    inputs = []
    for name in into:
        one = unreal.CustomInput()
        one.set_editor_property('input_name', name)
        inputs.append(one)
    node.set_editor_property('inputs', inputs)
    for name, source in into.items():
        if not EDIT.connect_material_expressions(source, '', node, name):
            raise RuntimeError(f'The paint cannot use {name}')
    return node


def usual_paint(glb, name):
    """The middle one of the colours that a model has where it is painted."""
    whole = header(glb)
    with open(glb, 'rb') as f:
        data = f.read()
    start = 28 + struct.unpack('<I', data[12:16])[0]
    found = []
    for part in (p for m in whole['meshes'] for p in m['primitives']):
        if whole['materials'][part['material']]['name'] != name or 'COLOR_0' not in part['attributes']:
            continue
        colour = whole['accessors'][part['attributes']['COLOR_0']]
        view = whole['bufferViews'][colour['bufferView']]
        kind, size, most = {5126: ('f', 4, 1), 5121: ('B', 1, 255), 5123: ('H', 2, 65535)}[colour['componentType']]
        step = view.get('byteStride', size * int(colour['type'][3:]))
        first = start + view.get('byteOffset', 0) + colour.get('byteOffset', 0)
        found += [tuple(c / most for c in struct.unpack_from('<3' + kind, data, first + i * step)) for i in range(colour['count'])]
    found.sort(key=max)
    return found[len(found) // 2] if found else (1, 1, 1)


def paintable(glb, name, instance):
    """Lets the garage paint this part of a cab. It looks the same until then."""
    there = f'{ROOT}/M_CabPaint'
    EDIT.set_material_instance_parent(instance, ASSETS.load_asset(there) if ASSETS.does_asset_exist(there) else parent('M_CabPaint', paint=True))
    look = next(m for m in header(glb)['materials'] if m['name'] == name).get('pbrMetallicRoughness', {})
    usual = usual_paint(glb, name)
    EDIT.set_material_instance_scalar_parameter_value(instance, 'PaintLight', max(usual))
    r, g, b = (u * f for u, f in zip(usual, look.get('baseColorFactor', [1, 1, 1])))
    EDIT.set_material_instance_vector_parameter_value(instance, 'Paint', unreal.LinearColor(r, g, b, 1))


# How much of their own light these places give. The camera opens up in the dark of the Shade, where full light turns white
# What comes in from another file than its name says. tools/pipeworks/outlet.py makes this one
CUT = {'junction': 'junction_cut'}
DIMMED = {'tiger': 0.55, 'bins': 0.5, 'mile': 0.5, 'organ': 0.6, 'seven': 0.6, 'mouth': 0.6, 'junction': 0.6, 'duct': 0.6, 'rim': 0.6, 'press': 0.6, 'press_left': 0.6, 'press_right': 0.6, 'drain_mail': 0.5, 'heart': 0.4, 'heart_wheel': 0.3, 'heart_crosshead': 0.4}


def parent(name='M_Vehicle', bumps=None, wear=None, paint=False, age=None, shines=None):
    """The material of everything. With bumps and wear, two pictures to begin with, it is the one for places with such maps.
    With paint, it is the one for the parts of a cab that the garage can paint. age changes the paint and the light of parts of the city.
    With shines, a picture to begin with, it glows in the colours of a picture, such as painted silk with lamps in it."""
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
    if paint:
        painted = repaint(add, painted, worn)
    if age:
        painted = age(material, painted, 'paint')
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
    if shines:
        shown = add(unreal.MaterialExpressionTextureSampleParameter2D, 1400, parameter_name='Shines', texture=shines)
        both = add(unreal.MaterialExpressionMultiply, 650)
        EDIT.connect_material_expressions(lit, '', both, 'A')
        EDIT.connect_material_expressions(shown, 'RGB', both, 'B')
        lit = both
    if age:
        lit = age(material, lit, 'light')
    EDIT.connect_material_property(lit, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    EDIT.recompile_material(material)
    ASSETS.save_loaded_asset(material)
    return material


def colours(glb, folder, base, place='M_Place'):
    made = {}
    for one in header(glb).get('materials', []):
        name = one['name']
        look = one.get('pbrMetallicRoughness', {})
        instance = TOOLS.create_asset('MI_' + re.sub(r'\W', '_', name), folder, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        wear, bumps = surface(glb, look, 'metallicRoughnessTexture'), surface(glb, one, 'normalTexture')
        shines = surface(glb, one, 'emissiveTexture')
        if wear and bumps:
            kind = f'{place}Shines' if shines else place
            there = f'{ROOT}/{kind}'
            EDIT.set_material_instance_parent(instance, ASSETS.load_asset(there) if ASSETS.does_asset_exist(there) else parent(kind, bumps, wear, shines=shines))
            if shines:
                EDIT.set_material_instance_texture_parameter_value(instance, 'Shines', shines)
            EDIT.set_material_instance_texture_parameter_value(instance, 'Wear', wear)
            EDIT.set_material_instance_texture_parameter_value(instance, 'Bumps', bumps)
        elif shines:
            there = f'{ROOT}/M_Shines'
            EDIT.set_material_instance_parent(instance, ASSETS.load_asset(there) if ASSETS.does_asset_exist(there) else parent('M_Shines', shines=shines))
            EDIT.set_material_instance_texture_parameter_value(instance, 'Shines', shines)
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
        EDIT.set_material_instance_scalar_parameter_value(instance, 'GlowPower', strength * DIMMED.get(folder.split('/')[-1], 0.6 if re.search('/(gate|alley|room|hide|den)_', folder) else 1))
        if one.get('alphaMode') == 'BLEND':
            EDIT.set_material_instance_scalar_parameter_value(instance, 'Thick', 0.18)  # The road behind it must stay easy to see
        if name.startswith('paint_') and '/Cabs/' in folder:
            paintable(glb, name, instance)
        ASSETS.save_loaded_asset(instance)
        made[re.sub(r'\W', '_', name)] = instance
    return made


def bring(glb, folder, name, damaged, base, solid=False, nanite=True, place='M_Place'):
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
    looks = colours(glb, folder, base, place)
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
    if wanted('paint') and asked:
        # Only the paint of the cabs that are already here, after a change of the code above
        parent('M_CabPaint', paint=True)
        for file in sorted(f for f in os.listdir(os.path.join(parts, 'damage')) if f.endswith('.glb')):
            for name in (m['name'] for m in header(os.path.join(parts, 'damage', file))['materials'] if m['name'].startswith('paint_')):
                instance = ASSETS.load_asset(f'{ROOT}/Cabs/{file[:-4]}/Body/MI_{name}')
                paintable(os.path.join(parts, 'damage', file), name, instance)
                EDIT.update_material_instance(instance)
                ASSETS.save_loaded_asset(instance)
                unreal.log(f'CabImport: {file[:-4]} {name} can be painted')
    for file in sorted(os.listdir(os.path.join(parts, 'damage'))):
        if file.endswith('.glb') and wanted(file[:-4]):
            cab = file[:-4]
            bring(os.path.join(parts, 'damage', file), f'{ROOT}/Cabs/{cab}/Body', f'SK_{cab}', True, base)
            bring(os.path.join(parts, 'signs', file), f'{ROOT}/Cabs/{cab}/Sign', f'SM_{cab}_sign', False, base)
    # What can be fitted to them. Where it sits is in content/gear.json
    for file in sorted(os.listdir(os.path.join(parts, 'gear'))):
        if file.endswith('.glb') and (wanted(f'gear_{file[:-4]}') or 'gear' in asked):
            still = only(os.path.join(parts, 'gear', file), None, file[:-4])
            bring(still, f'{ROOT}/Gear/{file[:-4]}', f'SM_gear_{file[:-4]}', False, base)
            os.remove(still)
    known.append('gear')
    # Other people's cabs. One in ten vehicles is a cab
    if wanted('other_hackney'):
        bring(os.path.join(VEHICLES, 'cabs', 'hackney', 'cab_hackney_body_v01.glb'), f'{ROOT}/Traffic/other_hackney', 'SM_other_hackney', False, base)
    for pack in ('civic', 'civilian', 'commercial', 'freight', 'highline', 'metro', 'rivals', 'transit'):
        if not os.path.isdir(os.path.join(VEHICLES, pack, 'vehicles')):
            continue
        for vehicle in sorted(os.listdir(os.path.join(VEHICLES, pack, 'vehicles'))):
            # The wreck of Line 9 does not fly
            if vehicle == 'meridian_wreck' or not wanted(vehicle):
                continue
            about = os.path.join(VEHICLES, pack, 'vehicles', vehicle)
            with open(os.path.join(about, 'vehicle.json')) as f:
                sheet = json.load(f)
            bring(os.path.join(about, sheet['model']), f'{ROOT}/Traffic/{vehicle}', f'SM_{vehicle}', False, base, sheet['kind'] == 'giant')
    for name in ('edge_wall', 'edge_corner', 'edge_fan', 'edge_pile_a', 'edge_pile_b'):
        if wanted(name):
            bring(os.path.join(os.path.dirname(VEHICLES), 'edge', f'{name}.glb'), f'{ROOT.replace("Vehicles", "Places")}/{name}', f'SM_{name}', False, base, name != 'edge_fan')
    # Out of the city. A tram is called Meridian too
    for ship in ('meridian', 'foundry'):
        if wanted(f'airship_{ship}'):
            bring(os.path.join(VEHICLES, 'airships', 'vehicles', ship, f'{ship}.glb'), f'{ROOT}/Traffic/airship_{ship}', f'SM_airship_{ship}', False, base, True)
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
    for name in ('stopped_clock', 'line_9_memorial', 'big_scale', 'tuna', 'lantern_net'):
        if wanted(name):
            bring(os.path.join(REPO, 'tools', 'middles', 'landmarks', f'{name}.glb'), f'/Game/Places/{name}', f'SM_{name}', False, base, name != 'lantern_net')
    for folder, name in (('harbor', 'terminal'), ('lantern_row', 'tiger'), ('lantern_row', 'bins'), ('lantern_row', 'mile'), ('pipeworks', 'organ'), ('pipeworks', 'seven'), ('pipeworks', 'mouth'), ('pipeworks', 'junction'), ('middles/alleys', 'duct'), ('middles/alleys', 'rim')):
        if wanted(name):
            bring(os.path.join(REPO, 'tools', folder, f'{CUT.get(name, name)}.glb'), f'/Game/Places/{name}', f'SM_{name}', False, base, name != 'mile')
    for file, name, hard in (('drain', 'drain', True), ('drain', 'drain_mail', False), ('overflow', 'weir', True), ('overflow', 'culvert', True), ('overflow', 'culvert_wet', False), ('linen', 'linen', False), ('linen', 'linen_mail', False)):
        if wanted(name):
            part = only(os.path.join(REPO, 'tools', 'pipeworks', f'{file}.glb'), [name], name)
            bring(part, f'/Game/Places/{name}', f'SM_{name}', False, base, hard)
            os.remove(part)
    # The wheel of the Heart turns and its crosshead goes up and down, so they come by themselves
    for name, nodes in (('heart', ['Pressure vessels', 'Ram housings']), ('heart_wheel', ['Flywheel']), ('heart_crosshead', ['Crosshead'])):
        if wanted(name):
            part = only(os.path.join(REPO, 'tools', 'pipeworks', 'heart.glb'), nodes, name)
            bring(part, f'/Game/Places/{name}', f'SM_{name}', False, base, name == 'heart')
            os.remove(part)
    for name, nodes in (('press', ['Ram guides']), ('press_left', ['Jaw L']), ('press_right', ['Jaw R'])):
        if wanted(name):
            part = only(os.path.join(REPO, 'tools', 'middles', 'alleys', 'press.glb'), nodes, name)
            bring(part, f'/Game/Places/{name}', f'SM_{name}', False, base)
            os.remove(part)
    # The alleys: doors with leaves that move, frames and linings of slots, lamps of forks, and what hangs across
    parts = {f'gate_{n}': (n, ['Housing'], True) for n in ('loading', 'velvet', 'deposit', 'strainer')}
    parts.update({f'gate_{n}_{side}': (n, [f'Slide {s}'], False) for n in ('loading', 'velvet') for side, s in (('left', '-1'), ('right', '1'))})
    parts.update({f'gate_{n}_up': (n, ['Vertical'], False) for n in ('deposit', 'strainer')})
    for n in ('fish', 'boiler'):
        parts.update({f'alley_{n}': (n, ['Portal'], True), f'alley_{n}_lamp': (n, ['Signal'], False)})
    parts.update({f'alley_{n}': (n, ['End 1', 'End -1', 'Gallery 1', 'Gallery -1'], True) for n in ('stairs', 'signal', 'fins')})
    for n in ('kitchen', 'tickets', 'canteen', 'tiger', 'ballroom', 'arcade', 'lilies'):
        parts[f'room_{n}'] = ('../../rooms/rooms', [n], False)
    parts.update({'alley_hedge': ('../../rooms/rooms', ['hedge'], True), 'alley_lawn': ('../../rooms/rooms', ['lawn'], False), 'alley_maze': ('maze', ['Clipped yew', 'Urn'], True)})
    for n in ('slot', 'cat'):
        parts.update({f'alley_{n}': (n, ['Gauge'], True), f'alley_{n}_liner': (n, ['Left liner', 'Right liner'], False)})
    parts.update({'alley_shutter': ('shutter', ['Blind end'], True), 'washing_line': ('washing', ['Laundry cord'], False), 'festoon': ('festoon', ['Festival'], False)})
    parts.update({f'washing_{i}': ('washing', [f'Laundry {i}'], False) for i in range(1, 6)})
    parts.update({f'canvas_{side}': ('market', [f'Canvas {s}'], False) for side, s in (('left', 'L'), ('right', 'R'))})
    # Only those walls of the zigzags that alleys.py found room for
    with open(os.path.join(REPO, 'game', 'Grey', 'alleys.json')) as f:
        for name in (row[0] for row in json.load(f)['rails']):
            n, leg, side = name.split('_')
            parts[name] = (n, [f'Leg {leg} side {"1" if side == "right" else "-1"}'], False)
    face = ['Display rails', 'Enamel', 'Left enamel', 'Smile']
    parts.update({'smile': ('smiles', face + ['Replaceable tooth'], False), 'smile_gold': ('smiles', face + ['Backing', 'Gold cap'], True)})
    # Hiding places. The towers have plain walls of their own in the game
    for n, file, nodes in (('deck', 'gantry', ['Deck']), ('gantry', 'gantry', ['Deck', 'Crown']), ('signal', 'signal_deck', ['Deck', 'Crown']), ('canopy', 'canopy', ['Deck', 'Crown']), ('laundry', 'laundry_shelf', ['Deck', 'Crown']),
                           ('cradle', 'cradle', ['Deck', 'Hoists']), ('letter', 'letter_o', ['Deck', 'Marquee']), ('grille', 'grille', ['Flange', 'Service plinth', 'Service tag', 'Steam outlet grille']),
                           ('burst', 'burst', ['Flange', 'Service plinth', 'Service tag', 'Steam outlet breach'])):
        parts[f'hide_{n}'] = (file, nodes, True)
    for n in ('soup', 'shareholder', 'carriage'):
        parts[f'hide_{n}'] = (n, None, False)
    for n in ('choir', 'velvet', 'plumbing', 'cousin', 'tidemark'):
        parts.update({f'den_{n}{side}': ('../../rooms/dens', [f'den_{n}{side}'], False) for side in ('', '_left', '_right')})
    # The fronts of the side streets: with the name of each, and one of each kind without
    with open(os.path.join(REPO, 'game', 'Grey', 'streets.json')) as f:
        for name in sorted({row[0] for row in json.load(f)['models']}):
            if name.startswith(('scene_', 'market_', 'lock_')):
                continue  # These come from files of their own
            parts[f'alley_{name}'] = ('../../rooms/stops', [name], True) if name.startswith('stop_') else (f"../../rooms/{'zigzags' if name[0] == 'z' else 'sump'}", [name], False) if name.startswith(('zig_', 'sump_')) else (name, None, False)
    for n, file in (('terrace', 'glassline/party_terrace'), ('guests', 'glassline/guests'), ('posy', 'glassline/posys_door'), ('bank', 'middles/bank/shut')):
        parts[f'alley_scene_{n}'] = (f'../../{file}', None, n != 'guests')
    for n in ('fish', 'pots', 'fruit', 'lamps', 'watches', 'spices', 'radios', 'flowers', 'gate'):
        parts[f'alley_market_{n}'] = (f'../../middles/market/{n}', None, True)
    parts.update({f'alley_lock_{n}': ('../../rooms/locks', [f'lock_{n}'], False) for n in ('mast', 'ring', 'gate_low', 'gate_high', 'crown')})
    parts['alley_market_cables'] = ('../../middles/market/market', ['Catenaries'], False)  # Lanterns and flags give way
    parts.update({f'alley_market_{n}': ('../../rooms/market', [f'market_{n}'], True) for n in ('upper', 'north')})
    parts.update({f'alley_falls_{n}': ('../../rooms/falls', [f'falls_{n}'], True) for n in ('main', 'basin')})
    parts.update({f'sight_{n}': ('../../rooms/sights', [f'sight_{n}'], False) for n in ('whale', 'sundial', 'council', 'dome', 'stairs', 'orangery', 'needle', 'needle_tip', 'golden_door', 'blank', 'promise', 'wheel', 'wheel_stand', 'soap_arm', 'balance', 'kiss', 'plumb')})
    parts.update({f'sight_{n}': ('../../rooms/lifts', [n], False) for n in ('lift_rail', 'lift_stop')})
    parts.update({f'sight_shaft_{n}': ('../../rooms/shafts', [f'shaft_{n}'], False) for n in ('posts', 'ring', 'gate', 'foot', 'top')})
    parts['sight_curtain'] = ('../../rooms/curtain', ['sight_curtain'], False)
    parts.update({'freight_lift': ('../routes/freight_lift', ['Carriage', 'Lift machinery'], False)})
    parts.update({f'freight_door_{s}{k}': ('../routes/freight_lift', [f'Door {s}{k}'], False) for s in 'LR' for k in (1, 2, 3)})
    parts.update({f'sight_drop_{n}': ('../../rooms/drop', [f'drop_{n}'], False) for n in ('crown', 'glass', 'mid', 'shade', 'sump', 'broken', 'landing', *(f'figure_{k}' for k in range(10)))})
    parts['grapple_hook'] = ('../../vehicles/cabs/cab_parts/gear/grapple_line', ['Hook stem', 'Fluke', 'Fluke.001', 'Barb', 'Barb.001'], False)
    parts['hide_rank'] = ('../stops/cab_rank', None, False)
    for name, (file, nodes, hard) in parts.items():
        if wanted(name):
            glb = os.path.join(REPO, 'tools', 'middles', 'alleys', f'{file}.glb')
            if nodes is None:
                bring(glb, f'/Game/Places/{name}', f'SM_{name}', False, base, hard)
                continue
            part = only(glb, nodes, name)
            bring(part, f'/Game/Places/{name}', f'SM_{name}', False, base, hard)
            os.remove(part)
    # The garage: its walls are plain boxes from solids.json, so the model itself is only to look at
    for name in ('garage', 'office'):
        if wanted(f'last_call_{name}'):
            bring(os.path.join(REPO, 'tools', 'middles', 'last_call', f'{name}.glb'), f'/Game/Places/last_call_{name}', f'SM_last_call_{name}', False, base)
    if set(asked) - set(known):
        raise RuntimeError(f'There is no vehicle called {", ".join(sorted(set(asked) - set(known)))}')
    unreal.log('CabImport: all done')


if not os.environ.get('CAB_AS_LIBRARY'):  # import_city.py uses what is above
    try:
        main()
    except Exception as problem:
        unreal.log_error(f'CabImport failed: {problem}')
        raise
