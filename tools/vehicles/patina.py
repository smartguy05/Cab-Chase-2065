"""Shade fleet repairs. Dent dimensions and seam positions are in local metres."""

from math import exp, sin

import bmesh
import bpy


def sample_panels(cuts):
    """Provide enough samples for dents on originally flat sheet metal."""
    for obj in bpy.context.scene.objects:
        count = cuts.get(obj.name.partition(".")[0])
        if not count:
            continue
        bm = bmesh.new()
        bm.from_mesh(obj.data)
        bmesh.ops.subdivide_edges(
            bm, edges=list(bm.edges), cuts=count, use_grid_fill=True
        )
        bm.to_mesh(obj.data)
        bm.free()


def weather(dents, panels, seams):
    """Displace fittings with their skin, then stain the painted metal only."""
    for obj in bpy.context.scene.objects:
        mesh = obj.data
        name = obj.name.partition(".")[0]
        attr = mesh.color_attributes.get("Finish")
        levels = []
        for vertex in mesh.vertices:
            x, y, z = vertex.co
            depth = 0
            for cx, cy, cz, rx, ry, rz, amount in dents:
                r = (
                    ((x - cx) / rx) ** 2
                    + ((y - cy) / ry) ** 2
                    + ((z - cz + 0.13 * (x - cx)) / rz) ** 2
                )
                if r < 6:
                    # A shallow ridge of pushed metal around a creased centre.
                    dent = exp(-r) - 0.16 * exp(-((r - 1.75) ** 2) * 2)
                    vertex.co.y -= amount * dent * (1 if cy > 0 else -1)
                    depth = max(depth, dent)
            if name not in panels:
                continue
            fleck = sin(x * 112.76 + y * 15.31 + z * 41.3) * 41673.29 % 1
            sill = panels[name]
            edge = sill + 0.041 * sin(13 * x + 3 * y) + 0.022 * sin(27 * x + 13 * y)
            scale = max(0, 1 - abs(z - edge) / 0.119)
            for sx, top, length in seams:
                drop = (top - z) / length
                if 0 < drop < 1:
                    span = 0.096 * (1 - drop) + 0.015
                    scale = max(
                        scale, exp(-(((x - sx + 0.014 * sin(z * 15)) / span) ** 2))
                    )
            levels.append((max(depth, scale), fleck))
        if attr and levels:
            for i, loop in enumerate(mesh.loops):
                strength, fleck = levels[loop.vertex_index]
                strength = min(1, max(0, strength * 1.65 + fleck * 0.53 - 0.45))
                rust = (
                    0.083 + 0.19 * fleck,
                    0.024 + 0.046 * fleck,
                    0.009 + 0.011 * fleck,
                )
                if fleck > 0.94 and strength > 0.74:
                    rust = (0.29, 0.24, 0.188)
                color = attr.data[i].color
                for j in range(3):
                    color[j] = color[j] * (1 - strength) + rust[j] * strength
        mesh.update()
