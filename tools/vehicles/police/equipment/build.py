"""Build police optics and scanner portals. Geometry in metres, forward +X."""

import sys
from math import cos, radians, sin, tan, tau
from pathlib import Path

import bmesh
import bpy
from mathutils import Matrix, Vector

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path[:0] = [str(ROOT), str(ROOT / "civic")]
from finish import surface
from workshop_finish import road_film


def material(name, rgb, light=0, alpha=1, film=False):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    s = surface(m)
    s["Base Color"].default_value = (*rgb, 1)
    s["Metallic"].default_value = 0.12
    s["Roughness"].default_value = 0.79 if name != "Optical glass" else 0.23
    s["Alpha"].default_value = alpha
    if light:
        s["Emission Color"].default_value = (*rgb, 1)
        s["Emission Strength"].default_value = light
    if film:
        tree = m.node_tree
        tex = tree.nodes.new("ShaderNodeTexImage")
        tex.image = film
        mix = tree.nodes.new("ShaderNodeMix")
        mix.data_type = "RGBA"
        mix.blend_type = "MULTIPLY"
        mix.inputs[0].default_value = 1
        mix.inputs[7].default_value = (*rgb, 1)
        tree.links.new(tex.outputs["Color"], mix.inputs[6])
        tree.links.new(mix.outputs[2], s["Base Color"])
    return m


def pivot(name, at, parent=None):
    o = bpy.data.objects.new(name, None)
    sc.collection.objects.link(o)
    o.parent = parent
    o.location = at
    o.empty_display_size = 0.08
    return o


def key(o, axis, frames):
    for f, degrees in frames:
        o.rotation_euler[axis] = radians(degrees)
        o.keyframe_insert("rotation_euler", index=axis, frame=f)


def part(name, pts, faces, m, bevel=0):
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(pts, [], faces)
    bm = bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
    if bevel:
        bmesh.ops.bevel(
            bm,
            geom=list(bm.edges),
            offset=bevel,
            segments=2,
            affect="EDGES",
            clamp_overlap=True,
        )
    bm.to_mesh(mesh)
    bm.free()
    mesh.materials.append(m)
    uv = mesh.uv_layers.new(name="Enamel")
    for face in mesh.polygons:
        axis = max(range(3), key=lambda i: abs(face.normal[i]))
        for i in face.loop_indices:
            x, y, z = mesh.vertices[mesh.loops[i].vertex_index].co
            uv.data[i].uv = (
                (y if axis == 0 else x) / tile,
                (y if axis == 2 else z) / tile,
            )
    ob = bpy.data.objects.new(name, mesh)
    sc.collection.objects.link(ob)
    ob.parent = group
    return ob


def loft(name, rings, m, b=0):
    n = len(rings[0])
    k = n * (len(rings) - 1)
    faces = [tuple(range(n)), tuple(range(k, k + n))]
    for i in range(k):
        j = i + 1 if (i + 1) % n else i + 1 - n
        faces.append((i, j, j + n, i + n))
    return part(name, [point for ring in rings for point in ring], faces, m, b)


def box(name, at, dims, m, b=0, angle=0):
    rot = Matrix.Rotation(radians(angle), 3, "X")
    x, y, z = (v / 2 for v in dims)
    return loft(
        name,
        [
            [
                Vector(at) + rot @ Vector((i * x, j * y, k * z))
                for i, j in [(1, 1), (-1, 1), (-1, -1), (1, -1)]
            ]
            for k in (-1, 1)
        ],
        m,
        b,
    )


def turn(name, at, axis, profile, m, n=32):
    a = Vector(axis).normalized()
    u = a.orthogonal().normalized()
    v = a.cross(u)
    return loft(
        name,
        [
            [
                Vector(at) + d * a + r * (u * cos(i * tau / n) + v * sin(i * tau / n))
                for i in range(n)
            ]
            for d, r in profile
        ],
        m,
    )


X, Y, Z = (1, 0, 0), (0, 1, 0), (0, 0, 1)


def disc(name, at, axis, r, l, m, n=24):
    turn(name, at, axis, [(-l / 2, r), (l / 2, r)], m, n)


def rod(a, b, r, m):
    disc(
        "Conduit",
        (Vector(a) + Vector(b)) / 2,
        Vector(b) - Vector(a),
        r,
        (Vector(a) - Vector(b)).length + 0.006,
        m,
        10,
    )


def mount(camera):
    global group
    if camera:
        box("Wall shoe", (-0.446, 0, -0.12), (0.058, 0.269, 0.388), navy, 0.016)
        for s in (-1, 1):
            for z in (-0.264, 0.024):
                disc("Anchor", (-0.41, 0.093 * s, z), X, 0.016, 0.021, steel, 6)
            rod((-0.412, 0.05 * s, -0.254), (-0.19, 0.05 * s, -0.105), 0.022, steel)
        box("Bracket", (-0.209, 0, -0.076), (0.46, 0.132, 0.088), navy, 0.013)
        rod((-0.407, 0, -0.198), (0, 0, -0.093), 0.019, rubber)
    disc("Mount plate", (0, 0, -0.033), Z, 0.14, 0.056, navy)
    disc("Bearing", (0, 0, -0.002), Z, 0.107, 0.036, steel)
    yaw = pivot("Pan", (0, 0, 0))
    group = yaw
    disc("Turntable", (0, 0, 0.032), Z, 0.124, 0.045, rubber)
    box("Yoke", (0, 0, 0.071), (0.152, 0.402, 0.064), navy, 0.019)
    for s in (-1, 1):
        y = 0.184 * s
        box("Arm", (0, y, 0.195), (0.119, 0.041, 0.265), navy, 0.017)
        box("Inset", (0, y * 1.1, 0.17), (0.062, 0.011, 0.134), steel, 0.005)
        disc("Trunnion", (0, y, 0.32), Y, 0.078, 0.091, steel)
        disc("Motor", (0, s * 0.223, 0.32), Y, 0.063, 0.041, navy)
        disc("Pin", (0, s * 0.244, 0.32), Y, 0.021, 0.014, steel, 8)
    group = pivot("Tilt", (0, 0, 0.32), yaw)
    key(yaw, 2, [(1, -32), (73, 32), (145, -32)])
    key(group, 1, [(1, 8), (37, 18), (73, 8), (109, 14), (145, 8)])
    sc.frame_end = 145


def optics(camera):
    global group
    mount(camera)
    if camera:
        box("Recorder", (-0.041, 0, 0), (0.528, 0.306, 0.271), cream, 0.049)
        box("Rear seal", (-0.274, 0, 0), (0.043, 0.318, 0.283), rubber, 0.017)
        box("Rear armour", (-0.307, 0, 0), (0.06, 0.311, 0.277), navy, 0.023)
        box("Shade", (0.018, 0, 0.151), (0.711, 0.377, 0.039), navy, 0.014)
        for s in (-1, 1):
            box(
                "Drip lip", (0.018, s * 0.18, 0.127), (0.706, 0.018, 0.047), navy, 0.007
            )
            for i in range(6):
                box(
                    "Vent",
                    (-0.244 + i * 0.022, s * 0.153, -0.013),
                    (0.01, 0.008, 0.116),
                    rubber,
                    0.002,
                )
            box("ID band", (0.122, s * 0.153, 0.015), (0.061, 0.008, 0.218), navy)
            box("Tally", (0.124, s * 0.159, 0.026), (0.024, 0.011, 0.105), signal)
        for y in (-0.136, 0.136):
            box("Pressed rib", (-0.031, y, 0.171), (0.495, 0.017, 0.012), navy, 0.005)
            for x in (-0.297, 0.272):
                disc("Hood fastener", (x, y, 0.171), Z, 0.012, 0.006, steel, 6)
        box("Front bezel", (0.216, 0, 0), (0.06, 0.304, 0.269), navy, 0.021)
        for x, r, l, m in [
            (0.243, 0.117, 0.03, rubber),
            (0.273, 0.102, 0.039, steel),
            (0.308, 0.096, 0.061, rubber),
            (0.339, 0.075, 0.012, signal),
            (0.348, 0.069, 0.011, glass),
            (0.354, 0.041, 0.006, rubber),
            (0.36, 0.028, 0.008, glass),
        ]:
            disc("Objective", (x, 0, 0), X, r, l, m, 40)
        for i in range(3):
            disc("Focus grip", (0.291 + i * 0.015, 0, 0), X, 0.101, 0.006, navy, 40)
        for s in (-1, 1):
            for z in (-0.087, 0.087):
                disc("Fastener", (0.247, 0.121 * s, z), X, 0.009, 0.009, steel, 6)
        box("Detection lamp", (0.249, 0, 0.118), (0.02, 0.122, 0.017), signal, 0.004)
    else:
        turn(
            "Heat sink",
            (0, 0, 0),
            X,
            [
                (-0.226, 0.083),
                (-0.211, 0.115),
                (-0.144, 0.145),
                (0.054, 0.15),
                (0.109, 0.177),
            ],
            navy,
            48,
        )
        for i in range(6):
            disc(
                "Fin",
                (-0.191 + i * 0.022, 0, 0),
                X,
                0.139 + 0.004 * i,
                0.009,
                steel,
                36,
            )
        turn(
            "Reflector",
            (0, 0, 0),
            X,
            [(0.05, 0.149), (0.104, 0.187), (0.167, 0.193), (0.185, 0.175)],
            cream,
            48,
        )
        for x, r, l, m in [
            (0.104, 0.19, 0.016, navy),
            (0.177, 0.194, 0.027, navy),
            (0.191, 0.173, 0.016, steel),
            (0.2, 0.159, 0.015, rubber),
            (0.209, 0.148, 0.01, signal),
        ]:
            disc("Lamp rim", (x, 0, 0), X, r, l, m, 48)
        for i in range(12):
            a = i * tau / 12
            disc(
                "Dog screw",
                (0.196, 0.182 * cos(a), 0.182 * sin(a)),
                X,
                0.006,
                0.014,
                steel,
                6,
            )
        for z in (-0.086, 0, 0.086):
            w = (0.147**2 - z * z) ** 0.5
            rod((0.218, -w, z), (0.218, w, z), 0.004, navy)
        # Layered translucent frusta give the beacon a visible core in GLB viewers.
        group = pivot("Beam", (0.215, 0, 0), group)
        for i, angle in enumerate((10, 7, 4)):
            haze = material("Mist " + str(i), (0.59, 0.75, 1), 1.3, 0.055)
            cone = turn(
                "Beam shell",
                (0, 0, 0),
                X,
                [
                    (0, 0.14 - i * 0.022),
                    (120, 0.14 - i * 0.022 + 120 * tan(radians(angle))),
                ],
                haze,
                40,
            )
            # Fade the cone at range, preserving the physical aperture.
            attr = cone.data.color_attributes.new(
                name="Fade", type="FLOAT_COLOR", domain="POINT"
            )
            for v, c in zip(cone.data.vertices, attr.data):
                c.color = (1, 1, 1, 0.039 * (1 - v.co.x / 120))
            node = haze.node_tree.nodes.new("ShaderNodeVertexColor")
            node.layer_name = "Fade"
            haze.node_tree.links.new(node.outputs["Color"], surface(haze)["Base Color"])
            haze.node_tree.links.new(node.outputs["Alpha"], surface(haze)["Alpha"])
        lamp = bpy.data.lights.new("Searchlight", "SPOT")
        lamp.energy = 140
        lamp.spot_size = radians(20)
        lamp.spot_blend = 0.32
        lamp.use_custom_distance = True
        lamp.cutoff_distance = 120
        ob = bpy.data.objects.new("Searchlight", lamp)
        sc.collection.objects.link(ob)
        ob.parent = group
        ob.rotation_euler.y = radians(-90)


def gate(width, state):
    half = width / 2
    for s in (-1, 1):
        y = s * (half + 0.48)
        box("Pylon", (0, y, 0), (1.01, 0.82, 9.22), navy, 0.119)
        box("Armour", (0.449, y, 0), (0.18, 0.59, 7.99), cream, 0.061)
        box(
            "Projector rail",
            (0, s * (half + 0.071), 0),
            (0.648, 0.128, 8.03),
            rubber,
            0.027,
        )
        box("Emitter", (0, s * (half + 0.019), 0), (0.094, 0.034, 8.02), signal)
        for i in range(8):
            z = i - 3.5
            box("Shutter", (0.558, y, z), (0.085, 0.512, 0.914), navy, 0.024)
            box("Signal bar", (0.608, y, z), (0.044, 0.184, 0.759), signal, 0.014)
            for d in (-1, 1):
                disc(
                    "Stud", (0.611, y + d * 0.193, z + 0.337), X, 0.034, 0.037, steel, 6
                )
        for d in (-1, 1):
            z = 4.51 * d
            box("Corner block", (0, y, z), (1.49, 1.268, 0.986), navy, 0.101)
            box("Cover", (0.729, y, z), (0.111, 1.073, 0.759), steel, 0.041)
            disc("Iris socket", (0.803, y, z), X, 0.364, 0.174, rubber)
            disc("Scanner", (0.904, y, z), X, 0.29, 0.089, signal)
            disc("Eye", (0.955, y, z), X, 0.208, 0.096, glass)
            for j in (-1, 1):
                box(
                    "Fin",
                    (0, y + s * 0.71, z + j * 0.194),
                    (1.02, 0.184, 0.128),
                    steel,
                    0.025,
                )
        rod((-0.38, y + 0.466 * s, 4.15), (-0.38, y + 0.466 * s, -4.15), 0.065, steel)
        box("Spine", (0, 0, s * 4.34), (0.835, width + 0.31, 0.602), navy, 0.075)
        box("Strip", (0.406, 0, s * 4.17), (0.071, width, 0.102), signal, 0.022)
        for i in range(width):
            u = -half + i + 0.5
            box("Panel", (0.438, u, s * 4.457), (0.088, 0.955, 0.313), cream, 0.026)
            for offset in (-0.28, 0.28):
                box(
                    "Louvre",
                    (0.486, u + offset, s * 4.46),
                    (0.032, 0.181, 0.061),
                    rubber,
                )
            rod((0, u - 0.5, s * 4.58), (0, u, s * 4.958), 0.051, steel)
            rod((0, u, s * 4.958), (0, u + 0.5, s * 4.58), 0.051, steel)
        rod((0, -half, s * 4.934), (0, half, s * 4.934), 0.084, navy)
    box("Signal housing", (0.529, 0, 4.56), (0.442, 3.672, 0.938), navy, 0.107)
    box("Display", (0.759, 0, 4.56), (0.056, 3.411, 0.743), rubber, 0.028)
    for j in (-1, 0, 1):
        if state == "alarm":
            for d in (-1, 1):
                box("Cross", (0.807, j, 4.56), (0.036, 0.801, 0.102), signal, 0, d * 45)
        elif state == "warning":
            for d in (-1, 1):
                box(
                    "Caution",
                    (0.807, j + d * 0.167, 4.56),
                    (0.034, 0.645, 0.108),
                    signal,
                    0,
                    -d * 57,
                )
        else:
            for d in (-1, 1):
                box(
                    "Proceed",
                    (0.807, j + d * 0.203, 4.56),
                    (0.034, 0.521, 0.108),
                    signal,
                    0,
                    d * 32,
                )
    veil = material("Light curtain", colors[state], 0.8, 0.105)
    box("Scanner sheet", (0, 0, 0), (0.009, width, 8), veil)
    for i in range(-7, 8):
        box("Scan line", (0, 0, i * 0.5), (0.014, width, 0.013), veil)


colors = {
    "calm": (0.057, 0.771, 0.653),
    "warning": (1, 0.387, 0.03),
    "alarm": (1, 0.024, 0.009),
    "idle": (0.078, 0.494, 0.851),
    "detected": (1, 0.043, 0.014),
    "beam": (0.823, 0.91, 1),
}


def build(name, state, width=0):
    global group, sc, navy, cream, rubber, steel, glass, signal, tile
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0
    sc = bpy.context.scene
    sc.render.fps = 24
    group = None
    tile = 2.34 if width else 0.376
    film = road_film(True)
    navy = material("Patrol enamel", (0.041, 0.087, 0.132), film=film)
    cream = material("Bone enamel", (0.628, 0.619, 0.545), film=film)
    steel = material("Cast alloy", (0.262, 0.274, 0.271), film=film)
    rubber = material("Graphite", (0.019, 0.026, 0.029))
    glass = material("Optical glass", (0.012, 0.047, 0.063))
    signal = material("Indicator", colors[state], 3.2)
    if width:
        gate(width, state)
    else:
        optics(state != "beam")
    sc.frame_set(1)
    path = HERE / name
    bpy.ops.wm.save_as_mainfile(filepath=str(path) + ".blend", compress=True)
    # Collapse rigid parts in the runtime file only. Keep the light curtain
    # separate from metalwork so it can be switched off independently.
    batches = {}
    for obj in sc.objects:
        if obj.type == "MESH":
            key = (obj.parent, obj.data.materials[0].name == "Light curtain")
            batches.setdefault(key, []).append(obj)
    for (parent, curtain), parts in batches.items():
        bpy.ops.object.select_all(action="DESELECT")
        for obj in parts:
            obj.select_set(True)
        bpy.context.view_layer.objects.active = parts[0]
        bpy.ops.object.join()
        parts[0].name = (
            "Curtain" if curtain else (parent.name + " assembly" if parent else "Mount")
        )
    bpy.ops.export_scene.gltf(
        filepath=str(path) + ".glb", export_lights=True, export_animation_mode="SCENE"
    )
    preview(name, state, width)


def preview(name, state, width):
    sc.frame_set(24 if state != "detected" else 7)
    sc.world = bpy.data.worlds.new("Twilight")
    sc.world.use_nodes = True
    bg = next(n for n in sc.world.node_tree.nodes if n.type == "BACKGROUND")
    bg.inputs[0].default_value = (0.128, 0.184, 0.243, 1)
    bg.inputs[1].default_value = 0.49
    if state == "beam":
        bpy.data.objects["Searchlight"].data.energy = 0
    size = width + 5.8 if width else (1.64 if state == "beam" else 1.74)
    target = Vector(
        (0, 0, 0)
        if width
        else ((0.166, 0, 0.17) if state == "beam" else (-0.04, 0, 0.172))
    )
    for pos, power in [
        ((1.5, -0.75, 1.8), 83),
        ((-0.76, 1, 1.14), 47),
        ((1, 0.75, -0.31), 13),
    ]:
        lamp = bpy.data.lights.new("Softbox", "AREA")
        lamp.energy = power * size**2
        lamp.size = size * 1.21
        ob = bpy.data.objects.new("Softbox", lamp)
        sc.collection.objects.link(ob)
        ob.location = target + Vector(pos) * size
        ob.rotation_euler = (-Vector(pos)).to_track_quat("-Z", "Y").to_euler()
    cam = bpy.data.objects.new("Inspection", bpy.data.cameras.new("Review"))
    sc.collection.objects.link(cam)
    sc.camera = cam
    cam.data.type = "ORTHO"
    cam.data.ortho_scale = size
    direction = Vector((1, -0.23, 0.09) if width else (0.78, -1, 0.43))
    cam.location = target + direction * size * 1.65
    cam.rotation_euler = (-direction).to_track_quat("-Z", "Y").to_euler()
    sc.render.engine = "CYCLES"
    sc.cycles.samples = 8
    sc.cycles.use_denoising = True
    sc.render.resolution_x = 1200
    sc.render.resolution_y = 800
    if "--motion" in sys.argv:
        sc.render.resolution_x = 600
        sc.render.resolution_y = 400
        sc.cycles.samples = 4
        sc.render.use_persistent_data = True
        for i in range(48):
            sc.frame_set(1 + i * 3)
            sc.render.filepath = str(HERE / f"view_{name}_{i:02d}.png")
            bpy.ops.render.render(write_still=True)
        return
    sc.render.filepath = str(HERE / f"view_{name}.png")
    bpy.ops.render.render(write_still=True)


jobs = {
    "searchlight": ("beam", 0),
    "camera_idle": ("idle", 0),
    "camera_detected": ("detected", 0),
}
jobs.update(
    {f"gate_{w}_{s}": (s, w) for w in (12, 16) for s in ("calm", "warning", "alarm")}
)
for job in sys.argv[sys.argv.index("--") + 1 :] or jobs:
    if job == "--motion":
        continue
    if "--motion" in sys.argv:
        bpy.ops.wm.open_mainfile(filepath=str(HERE / f"{job}.blend"))
        sc = bpy.context.scene
        preview(job, *jobs[job])
    else:
        build(job, *jobs[job])
