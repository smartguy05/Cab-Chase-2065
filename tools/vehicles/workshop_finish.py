"""Packed dirt maps for working vehicles, and daylight inspection lighting."""

import bpy
import numpy as np
from finish import surface
from mathutils import Vector


def road_film(heavy):
    """Seamless runoff, paint pits and tool scratches. One tile spans 1.6 m."""
    n = 1024
    rng = np.random.default_rng(2165)

    def field(cols, rows):
        grid = rng.standard_normal((rows, cols))

        def resample(a):
            x = np.arange(n) * len(a) / n
            j = x.astype(int)
            f = (x - j)[:, None]
            return a[j] * (1 - f) + a[(j + 1) % len(a)] * f

        return resample(resample(grid).T).T

    dust = field(7, 6) * 0.037 + field(31, 31) * 0.058 + field(110, 83) * 0.056
    streaks = np.maximum(0, field(213, 7) + field(19, 15) * 0.55 - 0.72)
    grain = rng.standard_normal((n, n))
    pits = np.maximum(0, field(242, 307) + grain * 0.51 + dust * 3 - 1.22)
    marks = np.maximum(0, field(9, 460) + grain * 0.18 - 1.64)
    dirt = (
        0.22 + dust + 0.118 * streaks + 0.24 * pits + 0.23 * marks + 0.037 * grain
    ) * (0.62 if heavy else 0.42)
    pixels = np.ones((n, n, 4), np.float32)
    for i, weight in enumerate((0.93, 1, 1.08)):
        pixels[:, :, i] = np.clip(1 - dirt * weight, 0.055, 1)
    image = bpy.data.images.new("Road film", width=n, height=n, alpha=False)
    image.pixels.foreach_set(pixels.ravel())
    image.pack()
    return image


def finish_work(h, heavy):
    if h.far:
        for mat in (h.glass, h.paint, h.trim, h.head, h.tail, h.lift):
            bsdf = surface(mat)
            bsdf["Roughness"].default_value = 0.66 if mat == h.glass else 0.96
            bsdf["Specular IOR Level"].default_value = 0.095
            bsdf["Metallic"].default_value = 0.015
        for mat, energy in [(h.head, 0.24), (h.tail, 0.28), (h.lift, 0.21)]:
            surface(mat)["Emission Strength"].default_value = energy
        return
    film = road_film(heavy)
    for obj in bpy.context.scene.objects:
        mesh = obj.data
        if mesh.materials[0] not in (h.trim, h.paint):
            continue
        uv = mesh.uv_layers.new(name="Surface")
        for poly in mesh.polygons:
            axis = max(range(3), key=lambda i: abs(poly.normal[i]))
            for idx in poly.loop_indices:
                co = mesh.vertices[mesh.loops[idx].vertex_index].co
                uv.data[idx].uv = (
                    co[1 if axis == 0 else 0] / 1.6,
                    co[1 if axis == 2 else 2] / 1.6,
                )
    for mat in (h.trim, h.paint):
        tree = mat.node_tree
        base = surface(mat)["Base Color"]
        layer = base.links[0].from_socket
        tex = tree.nodes.new("ShaderNodeTexImage")
        tex.image = film
        tex.location = (-870, 640)
        mult = tree.nodes.new("ShaderNodeMix")
        mult.data_type = "RGBA"
        mult.blend_type = "MULTIPLY"
        mult.inputs[0].default_value = 1
        mult.location = (-270, 480)
        tree.links.new(tex.outputs["Color"], mult.inputs[6])
        tree.links.new(layer, mult.inputs[7])
        tree.links.new(mult.outputs[2], base)


def yard(scene):
    """Simulate a large overcast sky with a raking late afternoon key."""
    for lamp in list(scene.objects):
        if lamp.type == "LIGHT":
            bpy.data.objects.remove(lamp, do_unlink=True)
    scene.world.use_nodes = True
    background = next(
        node for node in scene.world.node_tree.nodes if node.type == "BACKGROUND"
    )
    background.inputs["Color"].default_value = (0.69, 0.81, 1, 1)
    background.inputs["Strength"].default_value = 1.12
    scene.cycles.samples = 12
    scene.view_settings.look = "AgX - Medium High Contrast"
    sun = bpy.data.lights.new("Afternoon", "SUN")
    sun.energy = 2.9
    sun.angle = 0.32
    sun.color = (1, 0.896, 0.748)
    key = bpy.data.objects.new("Sun", sun)
    scene.collection.objects.link(key)
    key.rotation_euler = (
        Vector((-0.78, -0.48, -0.96)).to_track_quat("-Z", "Y").to_euler()
    )
    radius = max(
        v.co.x for obj in scene.objects if obj.type == "MESH" for v in obj.data.vertices
    )
    bpy.ops.mesh.primitive_plane_add(size=2000, location=(0, 0, -radius * 0.087))
    floor = bpy.data.materials.new("Concrete")
    floor.use_nodes = True
    tree = floor.node_tree
    coords = tree.nodes.new("ShaderNodeTexCoord")
    stone = tree.nodes.new("ShaderNodeTexNoise")
    stone.inputs["Scale"].default_value = 2.5
    stone.inputs["Detail"].default_value = 9
    stone.inputs["Roughness"].default_value = 0.81
    tree.links.new(coords.outputs["Object"], stone.inputs["Vector"])
    ramp = tree.nodes.new("ShaderNodeValToRGB")
    low, high = ramp.color_ramp.elements
    low.position, high.position = 0.29, 0.72
    low.color = (0.071, 0.074, 0.077, 1)
    high.color = (0.156, 0.154, 0.146, 1)
    tree.links.new(stone.outputs["Fac"], ramp.inputs[0])
    tree.links.new(ramp.outputs[0], surface(floor)["Base Color"])
    surface(floor)["Roughness"].default_value = 1
    bpy.context.object.data.materials.append(floor)
