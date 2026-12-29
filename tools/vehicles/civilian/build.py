"""Build the civilian named by the output directory."""

import sys
from math import exp, sin
from pathlib import Path

import bpy
from mathutils import Matrix

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "civic"), str(ROOT / "police")]
sys.path.append(str(ROOT))
from civic import Workshop
from finish import finish, surface
from highline import OUT, build
from patina import sample_panels, weather
from service import panel_samples, service_finish
from workshop_finish import finish_work, yard

unit = OUT.name
base = unit.split("_")[0]
paint, trim = {
    "pip": ((0.458, 0.168, 0.036), (0.68, 0.59, 0.395)),
    "pip_moss": ((0.078, 0.174, 0.122), (0.55, 0.52, 0.38)),
    "hearth": ((0.086, 0.237, 0.318), (0.37, 0.438, 0.45)),
    "hearth_tour": ((0.444, 0.152, 0.076), (0.58, 0.46, 0.3)),
    "regent": ((0.028, 0.042, 0.049), (0.41, 0.347, 0.235)),
    "regent_claret": ((0.119, 0.026, 0.037), (0.416, 0.397, 0.36)),
}[unit]


def wear(h):
    """Chipped contact edges and narrow runoff below joints, in vertex paint."""
    if h.far:
        return
    age = {
        "pip": 0.77,
        "pip_moss": 1,
        "hearth": 0.63,
        "hearth_tour": 0.88,
        "regent": 0.27,
        "regent_claret": 0.31,
    }[unit]
    for obj in bpy.context.scene.objects:
        mesh = obj.data
        colors = mesh.color_attributes.get("Finish")
        if not colors:
            continue
        name = obj.name.partition(".")[0]
        for face in mesh.polygons:
            for index in face.loop_indices:
                x, y, z = mesh.vertices[mesh.loops[index].vertex_index].co
                grit = sin(x * 137 + y * 53 + z * 167) * 43758.5453 % 1
                soot = max(0, 0.72 - z) * 0.84
                if name in ("Rub rail", "Rear sill", "Lift shroud", "Apron"):
                    soot += 0.31 * grit
                if name == "Tub":
                    soot += 0.23 * exp(-(((z - 0.54) / 0.17) ** 2))
                if name == "Drip trail":
                    soot = 0.26 + 0.65 * grit
                chipped = (
                    name in ("Rub rail", "Rear sill", "Apron", "Threshold")
                    and max(map(abs, face.normal)) < 0.96
                    and grit > 1 - 0.62 * age
                )
                c = colors.data[index].color
                for k, dust in enumerate((0.129, 0.088, 0.055)):
                    wash = min(0.87, soot * age)
                    c[k] = (
                        (0.32, 0.285, 0.206)[k]
                        if chipped
                        else c[k] * (1 - wash) + dust * wash
                    )


def seams(h, positions, top, low):
    if h.far:
        return
    for x in positions:
        h.band(
            "Tub", "Joint", h.glass, [(x, low, top), (x + 0.013, low, top)], 0.008, 5
        )
        h.band(
            "Tub",
            "Drip trail",
            h.trim,
            [(x + 0.014, low, 0.17), (x + 0.043, low + 0.28, 0.21)],
            0.009,
            3,
        )
    for x in positions[:-1]:
        h.band(
            "Tub",
            "Pull",
            h.trim,
            [(x + 0.102, 0.69, 1.12), (x + 0.3, 0.67, 1.11)],
            0.033,
        )


def lamp(h, x, y, z, r, mat):
    sign = 1 if x > 0 else -1
    for name, material, depth, scale in [
        ("Bucket", h.glass, 0.025, 1),
        ("Rim", h.trim, 0.052, 0.88),
        ("Lens", mat, 0.068, 0.72),
    ]:
        ends = sorted([x - sign * 0.161, x + sign * depth])
        h.form(
            name,
            material,
            [(u, y, z, r * scale, r * scale) for u in ends],
            True,
            1,
            detail=name == "Rim",
        )


def pip(h):
    shop = Workshop(h)
    b = shop.block
    p, t, g = h.paint, h.trim, h.glass
    h.form(
        "Tub",
        p,
        [
            (-1.573, 0, 0.807, 0.654, 0.366),
            (-1.22, 0, 0.813, 0.883, 0.519),
            (-0.34, 0, 0.81, 0.939, 0.532),
            (0.93, 0, 0.771, 0.911, 0.474),
            (1.59, 0, 0.721, 0.576, 0.284),
        ],
        power=0.51,
    )
    h.drives(-0.042, 0.517, 1.352, 0.278)
    h.form(
        "Cockpit",
        g,
        [
            (-1.373, 0, 1.129, 0.609, 0.18),
            (-0.929, 0, 1.331, 0.817, 0.535),
            (-0.22, 0, 1.354, 0.856, 0.612),
            (0.521, 0, 1.28, 0.802, 0.541),
            (1.168, 0, 1.018, 0.656, 0.131),
        ],
        power=0.472,
    )
    h.form(
        "Cap",
        t,
        [
            (-1.062, 0, 1.769, 0.489, 0.068),
            (-0.585, 0, 1.884, 0.683, 0.094),
            (0.047, 0, 1.887, 0.648, 0.096),
            (0.592, 0, 1.768, 0.41, 0.047),
        ],
        power=0.61,
    )
    b("Rear sill", g, (-1.554, 0, 0.518), (0.252, 1.42, 0.197), 0.079, major=True)
    b("Apron", g, (1.519, 0, 0.526), (0.26, 1.311, 0.169), 0.069, major=True)
    lamp(h, 1.604, 0.456, 0.815, 0.116, h.head)
    lamp(h, -1.517, 0.583, 0.901, 0.124, h.tail)
    b("Boot lid", t, (-1.579, 0, 0.905), (0.108, 0.779, 0.47), 0.045, major=True)
    if h.far:
        return
    b("Grille", g, (1.554, 0, 0.814), (0.118, 1.174, 0.269), 0.043)
    b("Tray", g, (-1.509, 0.573, 0.886), (0.083, 0.328, 0.341), 0.03, True)
    for z in (0.812, 1.061):
        b("Hinge", g, (-1.631, 0.325, z), (0.037, 0.115, 0.039), 0.012, True)
    for x in (-0.671, -0.459, -0.247, -0.035):
        b("Roof rib", g, (x, 0, 1.969), (0.034, 0.817, 0.032), 0.01)
    for i in range(4):
        h.band(
            "Tub",
            "Slot",
            g,
            [(1.223 + i * 0.062, 2.53, 3.61), (1.25 + i * 0.062, 2.53, 3.61)],
            0.012,
        )
    b("Latch", g, (-1.641, 0, 1.024), (0.056, 0.213, 0.044), 0.013)
    for i in range(4):
        b("Slot", g, (-1.633, 0, 0.751 + 0.053 * i), (0.021, 0.537, 0.024), 0.009)
        b("Intake", t, (1.614, 0, 0.72 + 0.056 * i), (0.056, 0.37, 0.024), 0.009)
    h.band(
        "Cockpit", "Pillar", p, [(-0.757, -0.59, 4.17), (-0.577, -0.68, 4.33)], 0.023, 6
    )
    h.band("Cockpit", "Seal", g, [(0.446, -0.85, 3.94), (0.508, -0.82, 3.98)], 0.017, 6)
    h.band(
        "Tub",
        "Rubber",
        g,
        [
            (-1.406, -1.58, -1.03),
            (-0.51, -1.81, -1.24),
            (0.808, -1.64, -1.13),
            (1.395, -1.35, -0.94),
        ],
        0.024,
    )
    seams(h, [-0.699, 0.804], 2.78, -1.47)
    for x in (-1.242, -1.142, -1.042):
        h.band("Tub", "Slot", g, [(x, -0.38, 1.37), (x + 0.048, -0.36, 1.37)], 0.013, 3)
    shop.bar("Stem", g, (0.641, 0.738, 1.196), (0.592, 0.951, 1.298), 0.049, True)
    b("Mirror", p, (0.61, 0.943, 1.33), (0.162, 0.157, 0.127), 0.05, True)
    h.jets(-1.424, 0.511, 0.299, 0.199, 0.12)


def hearth(h):
    shop = Workshop(h)
    b = shop.block
    p, t, g = h.paint, h.trim, h.glass
    h.form(
        "Tub",
        p,
        [
            (-2.346, 0, 0.744, 0.867, 0.395),
            (-2.082, 0, 0.747, 0.976, 0.477),
            (-0.78, 0, 0.743, 1.001, 0.482),
            (1.38, 0, 0.724, 0.992, 0.445),
            (2.314, 0, 0.67, 0.883, 0.325),
        ],
        power=0.397,
    )
    h.drives(-0.041, 0.638, 2.082, 0.29)
    h.form(
        "Cockpit",
        g,
        [
            (-1.823, 0, 1.153, 0.762, 0.1),
            (-1.195, 0, 1.342, 0.872, 0.449),
            (0.387, 0, 1.326, 0.862, 0.447),
            (1.376, 0, 1.041, 0.804, 0.113),
        ],
        power=0.422,
    )
    b("Brow", p, (-0.413, 0, 1.753), (1.922, 1.582, 0.137), 0.057, major=True)
    b("Rear sill", g, (-2.334, 0, 0.485), (0.226, 1.875, 0.156), 0.059, major=True)
    b("Apron", g, (2.315, 0, 0.47), (0.226, 1.889, 0.183), 0.071, major=True)
    b("Rub rail", g, (-0.02, 0.981, 0.632), (3.952, 0.085, 0.104), 0.026, True, True)
    b("Lamp tray", g, (2.308, 0, 0.797), (0.125, 1.796, 0.247), 0.052, major=True)
    b(
        "Low beam",
        h.head,
        (2.371, 0.66, 0.812),
        (0.054, 0.368, 0.119),
        0.027,
        True,
        True,
    )
    b("Rear bezel", g, (-2.324, 0.723, 0.849), (0.147, 0.401, 0.492), 0.053, True, True)
    for j in range(3):
        b(
            "Brake",
            h.tail,
            (-2.404, 0.605 + j * 0.117, 0.857),
            (0.036, 0.083, 0.373),
            0.014,
            True,
            True,
        )
    if unit == "hearth_tour":
        for x in (-1.074, 0.234):
            b("Carrier", g, (x, 0, 1.85), (0.09, 1.651, 0.086), 0.019, major=True)
        for y, name, height in [(0.358, "Case A", 0.39), (-0.358, "Case B", 0.303)]:
            b(
                name,
                t,
                (-0.419, y, 1.872 + height / 2),
                (1.598, 0.698, height),
                0.075,
                major=True,
            )
            b(
                "Lid seal",
                g,
                (-0.419, y, 1.868 + height * 0.63),
                (1.603, 0.703, 0.022),
                0.008,
            )
            b(
                "Handle",
                g,
                (-1.226, y, 1.868 + height * 0.4),
                (0.051, 0.251, 0.044),
                0.01,
            )
            for x in (-0.941, 0.108):
                b(
                    "Tie down",
                    g,
                    (x, y, 1.855 + height / 2),
                    (0.056, 0.714, height + 0.07),
                    0.023,
                    major=True,
                )
    if h.far:
        return
    for x, w in [(-1.22, 0.147), (-0.398, 0.096), (0.377, 0.061)]:
        h.band(
            "Cockpit", "Pillar", p, [(x, -1.22, 4.86), (x + w, -1.22, 4.86)], 0.023, 6
        )
    seams(h, [-1.304, -0.358, 1.076], 2.981, -1.125)
    h.band(
        "Tub", "Threshold", t, [(-1.968, -2.351, -1.893), (1.889, -2.404, -1.95)], 0.021
    )
    for i in range(4):
        b("Grille", t, (2.362, 0, 0.73 + 0.044 * i), (0.044, 0.82, 0.019), 0.007)
    b("Boot seal", g, (-2.35, 0, 0.826), (0.061, 0.988, 0.367), 0.024)
    b("Boot panel", p, (-2.375, 0, 0.826), (0.038, 0.925, 0.31), 0.015)
    b("Latch", t, (-2.402, 0, 0.908), (0.03, 0.238, 0.061), 0.009)
    shop.bar("Stem", g, (0.923, 0.791, 1.081), (0.867, 1.025, 1.201), 0.059, True)
    b("Mirror", g, (0.871, 1.029, 1.201), (0.167, 0.18, 0.119), 0.042, True)
    h.jets(-2.174, 0.631, 0.277, 0.211, 0.13)


def scuffs(h):
    if h.far:
        return
    # Brush marks taper along the direction of travel. Older cars expose primer.
    old = unit in ("pip_moss", "hearth_tour")
    if base == "regent":
        h.band(
            "Tub",
            "Bare metal",
            h.trim,
            [(-2.9, -1.44, -1.411), (-2.68, -1.46, -1.39), (-2.42, -1.48, -1.45)],
            0.008,
        )
        return
    j = -0.8 if base == "pip" else -0.51
    for x, length, offset in [
        (-0.59, 0.63, 0.02),
        (-0.39, 0.72, 0.21),
        (0.46, 0.419, 0.08),
        (-0.96, 0.216, 0.38),
    ]:
        a = j + offset
        h.band(
            "Tub",
            "Primer",
            h.trim,
            [
                (x, a, a + 0.021),
                (x + 0.26 * length, a - 0.047, a + 0.124),
                (x + 0.62 * length, a + 0.047, a + 0.14),
                (x + length, a + 0.09, a + 0.11),
            ],
            0.012,
        )
        if old:
            h.band(
                "Tub",
                "Bare metal",
                h.trim,
                [
                    (x + 0.12 * length, a + 0.004, a + 0.03),
                    (x + 0.38 * length, a + 0.017, a + 0.095),
                    (x + 0.91 * length, a + 0.105, a + 0.125),
                ],
                0.016,
            )
    if base == "pip":
        for x in (-1.242, -1.142, -1.042):
            h.band(
                "Tub",
                "Oxide",
                h.trim,
                [
                    (x, -0.47, -0.331),
                    (x + 0.017, -1.38, -0.29),
                    (x + 0.056, -0.93, -0.31),
                    (x + 0.07, -0.456, -0.321),
                ],
                0.011,
            )
    else:
        for x in (-1.68, 1.46):
            h.band(
                "Tub",
                "Oxide",
                h.trim,
                [(x, -1.62, -1.21), (x + 0.16, -1.8, -1.14), (x + 0.43, -1.42, -1.32)],
                0.01,
            )


def regent(h):
    b = Workshop(h).block
    p, t, g = h.paint, h.trim, h.glass
    h.form(
        "Tub",
        p,
        [
            (-3.433, 0, 0.71, 0.854, 0.33),
            (-2.98, 0, 0.751, 1.093, 0.486),
            (-1.456, 0, 0.773, 1.141, 0.494),
            (1.751, 0, 0.734, 1.103, 0.439),
            (3.167, 0, 0.689, 0.988, 0.356),
            (3.421, 0, 0.702, 0.713, 0.311),
        ],
        power=0.416,
    )
    h.drives(-0.14, 0.748, 2.985, 0.301)
    h.form(
        "Cockpit",
        g,
        [
            (-2.684, 0, 1.105, 0.792, 0.104),
            (-1.935, 0, 1.308, 0.962, 0.397),
            (0.756, 0, 1.279, 0.928, 0.417),
            (1.878, 0, 1.068, 0.79, 0.083),
        ],
        power=0.458,
    )
    h.form(
        "Roof",
        p,
        [
            (-2.24, 0, 1.582, 0.702, 0.068),
            (-1.728, 0, 1.682, 0.842, 0.088),
            (0.534, 0, 1.678, 0.809, 0.077),
            (0.981, 0, 1.596, 0.736, 0.055),
        ],
        power=0.471,
    )
    h.form(
        "Haunch",
        p,
        [
            (-3.39, 0.883, 1.021, 0.129, 0.269),
            (-2.83, 0.953, 1.036, 0.21, 0.309),
            (-2.397, 0.963, 1.033, 0.184, 0.278),
            (-1.593, 0.994, 1.028, 0.114, 0.11),
        ],
        True,
        0.46,
    )
    b("Rear sill", g, (-3.401, 0, 0.54), (0.202, 1.809, 0.18), 0.056, major=True)
    b("Rear inset", g, (-3.414, 0, 0.894), (0.101, 1.814, 0.218), 0.039, major=True)
    b("Brake", h.tail, (-3.467, 0, 0.928), (0.039, 1.738, 0.054), 0.014, major=True)
    b("Grille shell", t, (3.412, 0, 0.71), (0.141, 1.055, 0.616), 0.059, major=True)
    b("Grille well", g, (3.471, 0, 0.713), (0.066, 0.954, 0.527), 0.026, major=True)
    b("Lens base", g, (3.312, 0.739, 0.792), (0.137, 0.451, 0.202), 0.049, True, True)
    b("Lamp", h.head, (3.38, 0.738, 0.814), (0.057, 0.401, 0.058), 0.019, True, True)
    if h.far:
        return
    for i in range(-7, 8):
        b("Fin", t, (3.509, i * 0.059, 0.711), (0.038, 0.019, 0.481), 0.008)
    h.band(
        "Tub",
        "Coachline",
        t,
        [
            (-3.31, 0.35, 0.713),
            (-2.274, 0.256, 0.479),
            (1.227, 0.281, 0.494),
            (3.273, 0.571, 1.033),
        ],
        0.013,
    )
    h.band(
        "Tub", "Threshold", t, [(-3.04, -2.072, -1.866), (2.987, -2.146, -1.963)], 0.015
    )
    h.band(
        "Haunch",
        "Cap rail",
        t,
        [(-3.37, 2.511, 3.61), (-2.78, 2.982, 3.618), (-1.74, 3.471, 3.794)],
        0.015,
        3,
    )
    for x, w in [(-2.234, 0.38), (-1.294, 0.071), (-0.143, 0.156), (0.772, 0.061)]:
        h.band(
            "Cockpit",
            "Post trim",
            p,
            [(x, -1.14, 4.892), (x + w, -1.14, 4.893)],
            0.016,
            6,
        )
    seams(h, [-1.527, -0.082, 1.42], 2.671, -1.709)
    h.jets(-3.167, 0.721, 0.277, 0.247, 0.112)
    for i in range(5):
        b("Diffuser", g, (-3.251, (i - 2) * 0.146, 0.365), (0.357, 0.044, 0.194), 0.014)
    b("Plate recess", g, (-3.437, 0, 0.7), (0.058, 0.564, 0.122), 0.016)
    b(
        "Hood spine",
        t,
        (2.618, 0, 1.103),
        (1.602, 0.042, 0.042),
        0.012,
        rotation=Matrix.Rotation(0.085, 3, "Y"),
    )


def hardware(h):
    if h.far:
        return
    # Wipers follow the actual windscreen curvature. Keep the contacts below eye level.
    b = Workshop(h).block
    g, t = h.glass, h.trim
    front = {"pip": 0.929, "hearth": 1.108, "regent": 1.572}[base]
    h.band(
        "Cockpit",
        "Wiper blade",
        g,
        [(front, 1.98, 4.77), (front + 0.028, 1.99, 4.77)],
        0.02,
        5,
    )
    h.band(
        "Cockpit",
        "Wiper arm",
        g,
        [(front, 3.21, 3.32), (front + 0.172, 2.33, 2.44)],
        0.029,
    )
    if base == "pip":
        b("Boot handle", g, (-1.641, 0, 1.032), (0.028, 0.33, 0.039), 0.007)
        for y in (0.26, 0.477):
            b("Bumper pad", g, (1.643, y, 0.535), (0.058, 0.074, 0.211), 0.016, True)
        for x in (-0.61, 0.723):
            h.band(
                "Tub", "Rivet", t, [(x, 0.174, 0.362), (x + 0.032, 0.172, 0.362)], 0.019
            )
        h.band(
            "Cockpit", "Spine", h.paint, [(0.52, 4.941, 5), (1.149, 4.888, 5)], 0.014
        )
        for x in (-1.253, -1.113):
            h.band(
                "Cockpit",
                "Louvre",
                g,
                [(x, 0.22, 3.62), (x + 0.033, 0.21, 3.72)],
                0.019,
                5,
            )
    elif base == "hearth":
        for i in range(4):
            x = 1.456 + i * 0.089
            h.band(
                "Tub", "Intake", g, [(x, 3.26, 4.32), (x + 0.034, 3.26, 4.32)], 0.009, 3
            )
        for x in (-1.88, -1.37, -0.13, 1.31, 1.83):
            b("Rivet", t, (x, 1.024, 0.632), (0.034, 0.017, 0.034), 0.007, True)
        b(
            "Reverse light",
            h.head,
            (-2.365, 0.532, 0.572),
            (0.061, 0.194, 0.051),
            0.015,
            True,
        )
        for y in (0.13, 0.32):
            b("Bumper pad", g, (2.397, y, 0.467), (0.094, 0.073, 0.205), 0.023, True)
    else:
        h.band(
            "Cockpit",
            "Edge",
            t,
            [
                (-2.28, -0.34, -0.18),
                (-1.592, -0.63, -0.48),
                (0.788, -0.56, -0.36),
                (1.526, -0.23, -0.04),
            ],
            0.018,
        )
        for x in (-2.697, -2.602, -2.507):
            h.band(
                "Haunch",
                "Intake",
                g,
                [(x, 0.31, 2.11), (x + 0.032, 0.31, 2.11)],
                0.011,
                3,
            )
        b("Fog lamp", h.head, (3.301, 0.741, 0.579), (0.094, 0.273, 0.036), 0.011, True)
        for x in (2.089, 2.232, 2.375):
            h.band(
                "Tub", "Fin", t, [(x, 0.79, 1.73), (x + 0.033, 0.796, 1.74)], 0.023, 3
            )


def design(h):
    {"pip": pip, "hearth": hearth, "regent": regent}[base](h)
    hardware(h)
    scuffs(h)
    if unit == "pip_moss" and not h.far:
        sample_panels({"Boot lid": 4, "Tub": 2})
    else:
        panel_samples(h)
    finish(
        h,
        trim,
        {
            "Rivet": (0.22, 0.23, 0.214),
            "Bare metal": (0.51, 0.459, 0.371),
            "Oxide": (0.121, 0.046, 0.018),
            "Primer": (0.172, 0.109, 0.053),
            "Boot lid": (0.245, 0.309, 0.291) if unit == "pip_moss" else paint,
            "Drip trail": (0.134, 0.066, 0.032),
            "Latch": (0.06, 0.064, 0.059),
            "Rim": (0.344, 0.33, 0.284),
            "Case A": (0.211, 0.079, 0.036),
            "Case B": (0.259, 0.353, 0.287),
        },
    )
    service_finish(h, base)
    wear(h)
    if unit == "pip_moss" and not h.far:
        weather(
            [
                (0.36, 0.9, 0.87, 0.27, 0.29, 0.157, 0.116),
                (-0.71, -0.87, 0.786, 0.34, 0.31, 0.175, 0.113),
            ],
            {"Tub": 0.612, "Boot lid": 0.724, "Rear sill": 0.53, "Rubber": 0.489},
            [(-1.22, 0.94, 0.46), (-0.685, 1.14, 0.52), (0.8, 1.088, 0.489)],
        )
    if base == "regent":
        surface(h.paint)["Roughness"].default_value = 0.72
    for key in ("Base Color", "Emission Color"):
        surface(h.lift)[key].default_value = (0.061, 0.388, 0.315, 1)

    finish_work(h, unit == "pip_moss")


build(
    unit,
    design,
    paint,
    trim,
    (0.061, 0.388, 0.315),
    tall=True,
    preview=yard,
)
