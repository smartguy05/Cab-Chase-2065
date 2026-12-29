from math import sin

import bpy
from mathutils import Vector


def fogmat(label, density, col, turbulence=False):
    m = bpy.data.materials.new(label)
    m.use_nodes = True
    tree = m.node_tree
    tree.nodes.clear()
    volume = tree.nodes.new("ShaderNodeVolumeScatter")
    volume.inputs["Density"].default_value = density
    volume.inputs["Color"].default_value = (*col, 1)
    out = tree.nodes.new("ShaderNodeOutputMaterial")
    tree.links.new(volume.outputs[0], out.inputs["Volume"])
    if turbulence:
        noise = tree.nodes.new("ShaderNodeTexNoise")
        noise.inputs["Scale"].default_value = 3.4
        noise.inputs["Detail"].default_value = 5
        ramp = tree.nodes.new("ShaderNodeValToRGB")
        ramp.color_ramp.elements[0].position = 0.342
        ramp.color_ramp.elements[1].position = 0.718
        ramp.color_ramp.elements[1].color = (density, density, density, 1)
        tree.links.new(noise.outputs["Fac"], ramp.inputs[0])
        tree.links.new(ramp.outputs[0], volume.inputs["Density"])
    return m


def plumes(sc):
    steam = fogmat("Steam", 0.51, (0.872, 0.89, 0.865), True)
    for i, vent in enumerate(
        [o for o in sc.objects if o.name.startswith("Steam outlet")]
    ):
        for j in range(3):
            bpy.ops.mesh.primitive_uv_sphere_add(
                segments=12,
                ring_count=8,
                location=vent.location
                + Vector((j**2 * 0.919, sin(i + j), 1.161 + j * 3.463)),
            )
            plume = bpy.context.object
            plume.name = f"Steam {i + 1:02}.{j}"
            plume.scale = (
                1.56 + j * 1.056,
                1.512 + j * 0.841,
                2.907 + j * 0.763 + sin(i * 4) * 0.739,
            )
            plume.rotation_euler.y = 0.21 + j * 0.237
            plume.data.materials.append(steam)
