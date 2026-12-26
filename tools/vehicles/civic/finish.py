"""Civic fleet finishes. Preserve the six traffic slots via glTF vertex colours."""

import bpy
from wear import prepare, stain

GLAZING = {"Cockpit", "Observation gallery", "Port", "Sliding door"}
STEEL = {
    "Rail bolt",
    "A post",
    "Wiper arm",
    "Cooling vane",
    "Center seal",
    "Windscreen mullion",
    "Piston",
    "Ram",
    "Hydraulic",
    "Compaction tooth",
    "Roller",
    "Fork",
    "Fastener",
    "Grab",
    "Ladder rung",
    "Shutter",
    "Flexible rib",
    "Safety rail",
    "Post",
    "Latch",
    "Nozzle",
    "Cable",
    "Pin",
    "Pull",
    "Window spine",
    "Window post",
    "Deck tread",
    "Gasket",
    "Filter blade",
    "Orifice",
}
SCUFFED = {
    "Rub rail",
    "Rear sill",
    "Lift duct",
    "Chute",
    "Fork",
    "Door step",
    "Flatbed",
    "Claw",
    "Talon",
}


def surface(mat):
    return next(n for n in mat.node_tree.nodes if n.type == "BSDF_PRINCIPLED").inputs


def grain(mat):
    """Fine pitting on enamel and rolled steel, in metres. No displaced geometry."""
    tree = mat.node_tree
    bsdf = next(n for n in tree.nodes if n.type == "BSDF_PRINCIPLED")
    coords = tree.nodes.new("ShaderNodeTexCoord")
    coords.location = (-960, -420)
    noise = tree.nodes.new("ShaderNodeTexNoise")
    noise.location = (-730, -420)
    noise.inputs["Scale"].default_value = 54
    noise.inputs["Detail"].default_value = 4
    noise.inputs["Roughness"].default_value = 0.68
    tree.links.new(coords.outputs["Object"], noise.inputs["Vector"])
    bump = tree.nodes.new("ShaderNodeBump")
    bump.location = (-450, -420)
    bump.inputs["Strength"].default_value = 0.52
    bump.inputs["Distance"].default_value = 0.0028
    tree.links.new(noise.outputs["Fac"], bump.inputs["Height"])
    tree.links.new(bump.outputs["Normal"], bsdf.inputs["Normal"])


def finish(h, accent, palette=None):
    # The same materials serve both levels. Only set up their nodes once.
    if h.far:
        for mat, metal, rough in [
            (h.paint, 0.025, 0.82),
            (h.trim, 0.20, 0.76),
            (h.glass, 0.11, 0.28),
        ]:
            inputs = surface(mat)
            inputs["Metallic"].default_value = metal
            inputs["Roughness"].default_value = rough
        grain(h.paint)
        grain(h.trim)
        surface(h.glass)["Base Color"].default_value = (0.021, 0.045, 0.061, 1)
        for mat, energy in [(h.head, 2.1), (h.tail, 1.65), (h.lift, 1.65)]:
            surface(mat)["Emission Strength"].default_value = energy
        tree = h.trim.node_tree
        colour = tree.nodes.new("ShaderNodeVertexColor")
        colour.layer_name = "Finish"
        colour.location = (-550, 300)
        tree.links.new(colour.outputs["Color"], surface(h.trim)["Base Color"])

    paint = tuple(surface(h.paint)["Base Color"].default_value[:3])
    for obj in bpy.context.scene.objects:
        name = obj.name.partition(".")[0]
        mesh = obj.data
        mat = mesh.materials[0]
        if name in GLAZING:
            continue
        replacement = prepare(mesh, name, h.far, paint)
        if replacement is not None:
            color = replacement
        elif palette and name in palette:
            color = palette[name]
        elif name in STEEL:
            color = (0.26, 0.285, 0.29)
        elif mat == h.glass:
            color = (0.043, 0.054, 0.061)
        elif mat == h.trim:
            color = accent
        else:
            continue
        mesh.materials[0] = h.trim
        colors = mesh.color_attributes.new(
            name="Finish", type="BYTE_COLOR", domain="CORNER"
        )
        for poly in mesh.polygons:
            # Exposed chamfers polish up. Lower edges collect road grime.
            worn = name in SCUFFED and max(map(abs, poly.normal)) < 0.95
            for index in poly.loop_indices:
                pos = mesh.vertices[mesh.loops[index].vertex_index].co
                dirt = max(0, 1.35 - pos.z) * 0.25
                colors.data[index].color = (
                    *(
                        c * (1 - dirt) + (0.091 if worn else 0)
                        for c in stain(name, pos, color)
                    ),
                    1,
                )


def preview(scene):
    """Studio approximation of the game's lighting pass, added after export."""
    scene.world.color = (0.085, 0.107, 0.14)
    # Keep the studio lights outside long vehicles such as the articulated bus.
    radius = max(
        abs(v.co.x) for o in scene.objects if o.type == "MESH" for v in o.data.vertices
    )
    scale = max(1.0, radius / 4.6)
    for obj in scene.objects:
        if obj.type == "LIGHT":
            obj.location *= scale
            # Broad skylight, cool fill and a narrow warm edge.
            if obj.location.x < 0:
                obj.data.color = (1.0, 0.78, 0.56)
                obj.data.energy *= 0.88 * scale**2
            else:
                obj.data.color = (0.67, 0.82, 1)
                obj.data.energy *= 0.64 * scale**2
            obj.data.size_y = 3.5
    for mat in bpy.data.materials:
        if mat.name not in {"paint_main", "paint_second", "glass"}:
            continue
        tree = mat.node_tree
        normal = tree.nodes.new("ShaderNodeNewGeometry").outputs["Normal"]
        dot = tree.nodes.new("ShaderNodeVectorMath")
        dot.operation = "DOT_PRODUCT"
        dot.inputs[1].default_value = (0.26, -0.32, 0.91)
        tree.links.new(normal, dot.inputs[0])
        ramp = tree.nodes.new("ShaderNodeValToRGB")
        ramp.color_ramp.interpolation = "CONSTANT"
        stops = ramp.color_ramp.elements
        stops[0].color = (0.45, 0.49, 0.56, 1)
        stops[1].position = 0.61
        stops.new(0.12).color = (0.79, 0.82, 0.86, 1)
        tree.links.new(dot.outputs["Value"], ramp.inputs[0])
        base = surface(mat)["Base Color"]
        mix = tree.nodes.new("ShaderNodeMixRGB")
        mix.blend_type = "MULTIPLY"
        mix.inputs[0].default_value = 1
        if base.is_linked:
            tree.links.new(base.links[0].from_socket, mix.inputs[1])
        else:
            mix.inputs[1].default_value = base.default_value
        tree.links.new(ramp.outputs["Color"], mix.inputs[2])
        tree.links.new(mix.outputs[0], base)
    scene.render.use_freestyle = True
    sets = scene.view_layers[0].freestyle_settings.linesets
    ink = sets[0] if sets else sets.new("Outline")
    ink.select_crease = False
    ink.linestyle = bpy.data.linestyles.new("Civic ink")
    ink.linestyle.thickness = 1.05
    ink.linestyle.color = (0.009, 0.015, 0.023)
    ink.linestyle.alpha = 0.76
