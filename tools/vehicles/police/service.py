"""Finishes for patrol craft in daily use. Linear colour throughout."""

from math import exp

import bmesh
import bpy
from finish import surface
from mathutils import noise

# Sample wear on broad panels without altering the silhouette or distant model.
CUTS = {
    "Tub": 1,
    "Door armour": 3,
    "Brow": 2,
    "Tailgate": 2,
    "Blade": 1,
    "Keel": 1,
    "Canopy": 2,
    "Drop": 2,
    "Rub rail": 2,
}


def panel_samples(h):
    if h.far:
        return
    for obj in bpy.context.scene.objects:
        cuts = CUTS.get(obj.name.partition(".")[0])
        if not cuts:
            continue
        bm = bmesh.new()
        bm.from_mesh(obj.data)
        bmesh.ops.subdivide_edges(
            bm, edges=list(bm.edges), cuts=cuts, use_grid_fill=True
        )
        bm.to_mesh(obj.data)
        bm.free()


def service_finish(h, base):
    if h.far:
        for mat, rough, metal in [
            (h.paint, 0.91, 0.04),
            (h.trim, 0.87, 0.13),
            (h.glass, 0.47, 0.05),
        ]:
            inputs = surface(mat)
            inputs["Roughness"].default_value = rough
            inputs["Metallic"].default_value = metal
            inputs["Specular IOR Level"].default_value = (
                0.22 if mat == h.glass else 0.14
            )
        surface(h.glass)["Base Color"].default_value = (0.012, 0.024, 0.032, 1)
        for mat, colour, energy in [
            (h.head, (0.87, 0.89, 0.81), 0.72),
            (h.tail, (0.67, 0.017, 0.009), 0.56),
            (h.lift, (0.043, 0.228, 0.47), 0.46),
        ]:
            inputs = surface(mat)
            for key in ("Base Color", "Emission Color"):
                inputs[key].default_value = (*colour, 1)
            inputs["Emission Strength"].default_value = energy
            inputs["Roughness"].default_value = 0.55
        # Use the same vertex paint path for the navy enamel as for the trim.
        tree = h.paint.node_tree
        attr = tree.nodes.new("ShaderNodeVertexColor")
        attr.layer_name = "Finish"
        tree.links.new(attr.outputs["Color"], surface(h.paint)["Base Color"])
    for obj in bpy.context.scene.objects:
        mesh = obj.data
        name = obj.name.partition(".")[0]
        mat = mesh.materials[0]
        if mat == h.paint:
            c = surface(mat)["Base Color"].default_value[:3]
            attr = mesh.color_attributes.new(
                name="Finish", type="BYTE_COLOR", domain="CORNER"
            )
            for sample in attr.data:
                sample.color = (*c, 1)
        elif mat == h.trim:
            attr = mesh.color_attributes["Finish"]
        else:
            continue
        if h.far:
            continue
        weather = []
        for v in mesh.vertices:
            x, _, z = v.co
            pos = v.co * (3.2 if base == "drip" else 1)
            mottling = noise.fractal(pos * 3.7, 1, 2, 4)
            grit = noise.noise(pos * 47)
            # Dirt builds up in the slipstream under the belt line and aft of vents.
            dirt = max(0, 1 - pos.z) * 0.33 + 0.11 * mottling
            if name == "Door armour":
                dirt += 0.37 * exp(-(((z - 0.69) / 0.12) ** 2))
            if name == "Blade" and x < -1.65:
                dirt += 0.25 * max(0, 1 - abs(z - 0.71) * 4)
            v_weight = 1 + 0.24 * mottling + 0.14 * grit - dirt
            weather.append((v_weight, grit, dirt))
        for poly in mesh.polygons:
            bevel = max(map(abs, poly.normal)) < 0.96
            for i in poly.loop_indices:
                weight, grit, dirt = weather[mesh.loops[i].vertex_index]
                c = attr.data[i].color
                scuff = (
                    bevel
                    and name
                    in {
                        "Guard",
                        "Ram",
                        "Rub rail",
                        "Rear sill",
                        "Door armour",
                        "Canopy",
                    }
                    and grit > 0.27
                )
                for k, earth in enumerate((0.095, 0.067, 0.042)):
                    c[k] = max(
                        0, c[k] * weight + earth * max(dirt, 0) + (0.13 if scuff else 0)
                    )


def preview(scene):
    """Diffuse hangar light. Only the inspection scene includes the floor."""
    scene.world.color = (0.205, 0.226, 0.253)
    scene.cycles.samples = 14
    for obj in scene.objects:
        if obj.type == "LIGHT":
            obj.data.size = 6
            obj.data.size_y = 3.3
            obj.data.energy *= 0.88 if obj.location.y > 0 else 0.42
            obj.data.color = (1, 0.91, 0.81) if obj.location.x < 0 else (0.88, 0.94, 1)
    radius = max(
        v.co.x for obj in scene.objects if obj.type == "MESH" for v in obj.data.vertices
    )
    bpy.ops.mesh.primitive_plane_add(size=120, location=(0, 0, -radius * 0.12))
    floor = bpy.data.materials.new("Hangar")
    floor.use_nodes = True
    surface(floor)["Base Color"].default_value = (0.104, 0.119, 0.129, 1)
    surface(floor)["Roughness"].default_value = 0.96
    bpy.context.object.data.materials.append(floor)
