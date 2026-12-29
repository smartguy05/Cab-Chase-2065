"""Commercial transport. The output directory selects the model and district."""

import sys
from math import cos, sin, tau
from pathlib import Path

from mathutils import Matrix, Vector

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT), str(ROOT / "civic"), str(ROOT / "police")]
from civic import Workshop
from finish import finish, surface
from highline import OUT, build
from patina import sample_panels, weather
from service import service_finish
from workshop_finish import finish_work, yard

unit = OUT.name
shade = unit.endswith("_shade")
base = unit.split("_")[0]
paint, trim = {
    "kettle": ((0.072, 0.166, 0.155), (0.534, 0.492, 0.371)),
    "kettle_shade": ((0.276, 0.084, 0.039), (0.396, 0.299, 0.169)),
    "skip": ((0.474, 0.226, 0.03), (0.289, 0.038, 0.023)),
    "skip_shade": ((0.082, 0.069, 0.103), (0.061, 0.191, 0.14)),
    "trestle": ((0.153, 0.253, 0.104), (0.466, 0.48, 0.417)),
    "trestle_shade": ((0.052, 0.124, 0.17), (0.313, 0.126, 0.054)),
}[unit]


def tube(h, name, mat, a, b, radius, tip=None, major=False, paired=False):
    if h.far and not major:
        return
    a, b = Vector(a), Vector(b)
    axis = (b - a).normalized()
    u = axis.orthogonal().normalized()
    v = axis.cross(u)
    n = 6 if h.far else 12
    pts = [
        c + (cos(tau * i / n) * u + sin(tau * i / n) * v) * r
        for c, r in [(a, radius), (b, tip or radius)]
        for i in range(n)
    ]
    faces = [(i, (i + 1) % n, n + (i + 1) % n, n + i) for i in range(n)]
    faces.extend([tuple(range(n)), tuple(range(n, 2 * n))])
    for sign in (1, -1) if paired else (1,):
        h.mesh(name, mat, [(x, y * sign, z) for x, y, z in pts], faces, True)


def kettle(h):
    shop = Workshop(h)
    b = shop.block
    p, t, g = h.paint, h.trim, h.glass
    h.form(
        "Body",
        p,
        [
            (-2.641, 0, 1.36, 0.993, 0.937),
            (-2.289, 0, 1.457, 1.15, 1.139),
            (0.379, 0, 1.451, 1.15, 1.139),
            (0.73, 0, 1.326, 1.08, 0.99),
        ],
        power=0.42,
    )
    h.form(
        "Nose",
        p,
        [
            (0.31, 0, 0.85, 1.08, 0.533),
            (1.837, 0, 0.806, 1.104, 0.528),
            (2.632, 0, 0.871, 0.912, 0.438),
        ],
        power=0.335,
    )
    h.form(
        "Cockpit",
        g,
        [
            (0.46, 0, 1.65, 0.997, 0.76),
            (1.147, 0, 1.695, 1.049, 0.735),
            (1.907, 0, 1.633, 0.979, 0.622),
            (2.49, 0, 1.249, 0.859, 0.247),
        ],
        power=0.365,
    )
    h.form(
        "Roof",
        t,
        [
            (-2.607, 0, 2.316, 0.894, 0.104),
            (-2.158, 0, 2.51, 1.051, 0.158),
            (0.45, 0, 2.502, 1.059, 0.156),
            (1.577, 0, 2.297, 0.824, 0.07),
        ],
        power=0.335,
    )
    shop.pods([-1.746, 1.519], 0.793, 0.674)
    b("Rear sill", g, (-2.635, 0, 0.519), (0.284, 2.183, 0.223), 0.073, major=True)
    b("Apron", g, (2.597, 0, 0.609), (0.246, 1.942, 0.229), 0.075, major=True)
    b("Door", t, (-2.624, 0.452, 1.48), (0.145, 0.878, 1.618), 0.052, True, True)
    b("Brake", h.tail, (-2.685, 0.962, 0.977), (0.117, 0.139, 0.566), 0.039, True, True)
    b("Lights", h.head, (2.582, 0.592, 0.971), (0.179, 0.413, 0.134), 0.048, True, True)
    for x in (-2.242, 0.29):
        b("Hatch frame", g, (x, 1.135, 1.518), (0.103, 0.139, 1.505), 0.035, True, True)
    b(
        "Serving panel",
        t,
        (-0.976, 1.181, 1.535),
        (2.479, 0.069, 1.341),
        0.028,
        True,
        True,
    )
    b("Drip edge", p, (-0.961, 1.18, 2.218), (2.711, 0.192, 0.089), 0.034, True, True)
    tube(
        h, "Flue", g, (-1.802, 0.582, 2.333), (-1.802, 0.582, 3.145), 0.182, major=True
    )
    tube(
        h, "Cap", t, (-1.802, 0.582, 3.074), (-1.802, 0.582, 3.209), 0.224, 0.209, True
    )
    if shade:
        b(
            "Boiler",
            g,
            (-0.711, -0.431, 2.695),
            (1.412, 0.851, 0.581),
            0.111,
            major=True,
        )
        tube(
            h,
            "Pipe",
            t,
            (-1.768, 0.584, 2.85),
            (-1.236, -0.29, 2.85),
            0.081,
            major=True,
        )
        for i in range(6):
            b(
                "Fin",
                g,
                (-1.24 + i * 0.204, -0.431, 2.897),
                (0.051, 0.899, 0.335),
                0.021,
            )
    if h.far:
        return
    b("Surround", g, (2.591, 0.601, 0.954), (0.119, 0.491, 0.214), 0.026, True)
    b("Grille", g, (2.623, 0, 0.886), (0.079, 0.706, 0.335), 0.024)
    b("Step", g, (0.976, 1.061, 0.493), (0.91, 0.227, 0.103), 0.017, True)
    b("Sill", g, (1.185, 1.086, 1.315), (1.042, 0.072, 0.054), 0.011, True)
    for z in (0.78, 1.168):
        b("Hinge", g, (0.667, 1.085, z), (0.117, 0.061, 0.043), 0.011, True)
    b("Door catch", g, (0.943, 1.101, 1.154), (0.23, 0.053, 0.059), 0.014, True)
    shop.bar("Mirror arm", g, (1.78, 0.971, 1.496), (1.946, 1.219, 1.719), 0.042, True)
    b("Mirror", g, (1.97, 1.217, 1.759), (0.11, 0.142, 0.283), 0.035, True)
    for x in (-2.103, -1.585, -1.07, -0.555, -0.047):
        b("Top hinge", g, (x, 1.219, 2.138), (0.179, 0.038, 0.058), 0.011, True)
    for j in range(5):
        b(
            "Vent",
            g,
            (-1.901, 1.219, 1.446 + 0.078 * j),
            (0.304, 0.037, 0.032),
            0.008,
            True,
        )
    for j in range(6):
        b("Roof seam", g, (-1.883 + j * 0.41, 0, 2.659), (0.036, 1.763, 0.028), 0.009)
    h.band("Nose", "Joint", g, [(1.688, -1.04, 2.977), (1.706, -1.04, 2.977)], 0.011, 5)
    h.band("Nose", "Joint", g, [(0.789, -1.04, 2.977), (0.807, -1.04, 2.977)], 0.011, 5)
    h.band(
        "Cockpit", "Divider", p, [(1.223, -1.41, 4.57), (1.311, -1.41, 4.57)], 0.027, 7
    )
    h.band("Cockpit", "Mullion", g, [(1.433, 4.934, 5), (2.451, 4.921, 5)], 0.014)
    h.band("Cockpit", "Wiper", g, [(2.243, 2.17, 4.76), (2.281, 2.17, 4.76)], 0.021, 5)
    for j in range(4):
        b("Intake", g, (2.623, 0, 0.772 + j * 0.078), (0.097, 0.614, 0.04), 0.015)
        b(
            "Slot",
            g,
            (-2.699, 0.459, 1.702 + j * 0.105),
            (0.033, 0.564, 0.052),
            0.014,
            True,
        )
    for z in (0.88, 2.072):
        b("Hinge", g, (-2.698, 0.818, z), (0.067, 0.206, 0.121), 0.018, True)
    tube(
        h, "Pin", g, (-2.701, 0.162, 0.752), (-2.701, 0.162, 2.173), 0.034, paired=True
    )
    b("Latch", g, (-2.728, 0.209, 1.341), (0.083, 0.331, 0.079), 0.023, True)
    b("Serving rail", g, (-0.952, 1.215, 0.918), (2.661, 0.094, 0.105), 0.029, True)
    for x in (-2.043, 0.093):
        b("Clip", g, (x, 1.222, 1.105), (0.103, 0.073, 0.21), 0.019, True)
    # Keep the serving hatch clear for the localised company decal.
    for z in (2.691, 2.935):
        tube(h, "Band", t, (-1.802, 0.582, z), (-1.802, 0.582, z + 0.054), 0.201)


def skip(h):
    shop = Workshop(h)
    b = shop.block
    p, t, g = h.paint, h.trim, h.glass
    h.form(
        "Spine",
        p,
        [
            (-1.318, 0, 0.476, 0.199, 0.206),
            (-0.804, 0, 0.529, 0.317, 0.248),
            (-0.171, 0, 0.453, 0.264, 0.229),
            (0.569, 0, 0.519, 0.207, 0.244),
            (0.924, 0, 0.759, 0.251, 0.277),
        ],
        power=0.61,
    )
    for x in (-0.941, 1.032):
        h.form(
            "Fan",
            g,
            [
                (x - 0.513, 0, 0.267, 0.163, 0.142),
                (x, 0, 0.246, 0.379, 0.211),
                (x + 0.43, 0, 0.258, 0.147, 0.121),
            ],
            power=0.69,
        )
        h.form(
            "Lift",
            h.lift,
            [
                (x - 0.392, 0, 0.089, 0.117, 0.047),
                (x, 0, 0.085, 0.289, 0.085),
                (x + 0.365, 0, 0.096, 0.123, 0.051),
            ],
            power=0.6,
        )
        if not h.far:
            for d in (-0.23, -0.12, -0.01, 0.1):
                shop.bar(
                    "Fin",
                    t,
                    (x + d, 0.294, 0.133),
                    (x + d + 0.075, 0.34, 0.321),
                    0.046,
                    True,
                )
    tube(h, "Fork", g, (1.081, 0, 0.261), (0.599, 0, 1.253), 0.09, 0.065, True)
    b(
        "Fairing",
        p,
        (0.891, 0, 0.911),
        (0.321, 0.495, 0.467),
        0.125,
        major=True,
        rotation=Matrix.Rotation(-0.38, 3, "Y"),
    )
    b("Beam", h.head, (1.031, 0, 0.966), (0.104, 0.328, 0.068), 0.036, major=True)
    b("Saddle", g, (-0.172, 0, 0.742), (0.893, 0.441, 0.161), 0.071, major=True)
    b("Carrier", g, (-0.954, 0, 0.802), (0.923, 0.847, 0.134), 0.04, major=True)
    b("Cooler", t, (-0.987, 0, 1.191), (0.856, 0.885, 0.711), 0.088, major=True)
    b("Lip", p, (-0.987, 0, 1.515), (0.908, 0.93, 0.115), 0.041, major=True)
    b("Brake", h.tail, (-1.417, 0, 0.812), (0.078, 0.652, 0.071), 0.022, major=True)
    b("Catch plate", g, (-1.42, 0, 1.398), (0.054, 0.243, 0.159), 0.018)
    b("Buckle", t, (-1.456, 0, 1.395), (0.038, 0.146, 0.065), 0.011)
    for x in (-1.284, -0.701):
        b("Strap", g, (x, 0.442, 1.188), (0.069, 0.037, 0.691), 0.017, True)
    tube(h, "Nozzle", g, (-1.267, 0, 0.375), (-1.467, 0, 0.366), 0.206, 0.155)
    tube(h, "Exhaust", h.lift, (-1.388, 0, 0.369), (-1.481, 0, 0.367), 0.113, 0.097)
    tube(h, "Bars", g, (0.588, -0.413, 1.214), (0.588, 0.413, 1.214), 0.031, major=True)
    tube(h, "Step", g, (0.031, -0.39, 0.359), (0.031, 0.39, 0.359), 0.048)
    if shade:
        b(
            "Pannier",
            p,
            (-0.843, 0.391, 0.624),
            (0.662, 0.408, 0.399),
            0.059,
            True,
            True,
        )
        b("Lock", g, (-0.84, 0.591, 0.671), (0.174, 0.04, 0.106), 0.013, True)
        b(
            "Shield",
            t,
            (0.81, 0, 1.217),
            (0.077, 0.531, 0.331),
            0.032,
            major=True,
            rotation=Matrix.Rotation(-0.42, 3, "Y"),
        )
    else:
        tube(
            h,
            "Mirror stalk",
            g,
            (0.589, 0.321, 1.21),
            (0.706, 0.406, 1.398),
            0.014,
            paired=True,
        )
        b("Mirror", t, (0.707, 0.402, 1.409), (0.065, 0.097, 0.086), 0.026, True)

    # A seated courier with hips above the saddle, knees forward and feet on the pegs.
    # Oval sections follow the rider's posture. Narrow cuffs and compressed
    # folds at elbows and knees keep the silhouette legible from the side.
    def cloth(name, mat, start, end, r1, r2, paired=True):
        if h.far:
            tube(h, name, mat, start, end, r1, r2, True, paired)
            return
        start, end = Vector(start), Vector(end)
        axis = (end - start).normalized()
        u = Vector((0, 1, 0)).cross(axis).normalized()
        v = axis.cross(u)
        torso = name == "Jacket"
        profile = (
            [
                (0, 0.8),
                (0.09, 1.04),
                (0.17, 1.01),
                (0.22, 0.88),
                (0.31, 0.92),
                (0.51, 0.94),
                (0.68, 1.04),
                (0.83, 1.08),
                (0.94, 0.94),
                (1, 0.61),
            ]
            if torso
            else [
                (-0.12, 0.46),
                (-0.055, 0.85),
                (0.03, 1),
                (0.26, 1.015),
                (0.56, 0.92),
                (0.66, 0.97),
                (0.72, 0.89),
                (0.79, 1.02),
                (0.94, 0.92),
                (1.055, 0.62),
            ]
        )
        n = 14
        pts = []
        for s, k in profile:
            r = (r1 * (1 - s) + r2 * s) * k
            for j in range(n):
                a = tau * j / n
                pts.append(
                    start.lerp(end, s)
                    + r * (u * cos(a) * (0.724 if torso else 1) + v * sin(a))
                )
        faces = [
            (i * n + j, i * n + (j + 1) % n, (i + 1) * n + (j + 1) % n, (i + 1) * n + j)
            for i in range(len(profile) - 1)
            for j in range(n)
        ]
        faces.extend([tuple(range(n)), tuple(range(len(pts) - n, len(pts)))])
        for sign in (1, -1) if paired else (1,):
            h.mesh(name, mat, [(x, y * sign, z) for x, y, z in pts], faces, True)

    cloth("Trouser", g, (-0.208, 0.117, 0.914), (0.267, 0.244, 0.734), 0.128, 0.103)
    cloth("Shin", g, (0.257, 0.241, 0.782), (0.009, 0.281, 0.429), 0.104, 0.073)
    b("Boot", g, (0.082, 0.286, 0.424), (0.309, 0.157, 0.144), 0.059, True, True)
    cloth("Jacket", p, (-0.186, 0, 0.825), (0.117, 0, 1.389), 0.187, 0.231, False)
    tube(h, "Waist", g, (-0.172, 0, 0.86), (-0.134, 0, 0.927), 0.185, 0.188)
    tube(h, "Reflector", t, (0.055, 0, 1.249), (0.079, 0, 1.296), 0.182, 0.191)
    cloth("Sleeve", p, (0.066, 0.134, 1.344), (0.188, 0.311, 1.083), 0.105, 0.081)
    cloth("Forearm", p, (0.149, 0.304, 1.083), (0.538, 0.329, 1.207), 0.086, 0.06)
    cloth("Cuff", g, (0.447, 0.323, 1.172), (0.511, 0.324, 1.196), 0.074, 0.071)
    b("Glove", g, (0.568, 0.33, 1.218), (0.166, 0.126, 0.119), 0.048, True, True)
    tube(h, "Collar", g, (0.109, 0, 1.344), (0.205, 0, 1.53), 0.13, 0.106, True)
    h.form(
        "Helmet",
        t,
        [
            (0.066, 0, 1.588, 0.068, 0.069),
            (0.192, 0, 1.59, 0.15, 0.174),
            (0.345, 0, 1.562, 0.143, 0.166),
            (0.427, 0, 1.51, 0.082, 0.079),
        ],
        power=0.82,
    )
    h.form(
        "Cockpit",
        g,
        [
            (0.241, 0, 1.617, 0.151, 0.046),
            (0.384, 0, 1.587, 0.136, 0.081),
            (0.449, 0, 1.547, 0.067, 0.043),
        ],
        power=0.66,
    )
    if not h.far:
        tube(
            h,
            "Radio",
            g,
            (0.201, 0.128, 1.547),
            (0.201, 0.183, 1.547),
            0.045,
            paired=True,
        )
        b("Knee pad", t, (0.303, 0.242, 0.744), (0.138, 0.179, 0.17), 0.056, True)
        b("Reflector", t, (-0.994, 0.446, 1.242), (0.451, 0.022, 0.083), 0.01, True)

    if not h.far:
        # Exposed struts, heat shields and the courier's protective gear.
        tube(
            h,
            "Damper",
            g,
            (1.05, 0.143, 0.247),
            (0.723, 0.143, 0.876),
            0.044,
            paired=True,
        )
        tube(
            h,
            "Piston",
            t,
            (0.883, 0.143, 0.584),
            (0.669, 0.143, 1.065),
            0.027,
            paired=True,
        )
        for z in (0.541, 0.588, 0.636):
            x = 1.05 - (z - 0.247) * 0.52
            tube(
                h,
                "Clamp ring",
                g,
                (x, 0.143, z),
                (x - 0.012, 0.143, z + 0.023),
                0.056,
                paired=True,
            )
        shop.bar("Frame", g, (-1.091, 0.256, 0.665), (0.37, 0.191, 0.427), 0.067, True)
        shop.bar(
            "Frame", g, (-0.761, 0.231, 0.434), (-0.564, 0.278, 0.784), 0.069, True
        )
        tube(
            h,
            "Motor",
            g,
            (-0.567, 0.109, 0.479),
            (-0.567, 0.335, 0.479),
            0.161,
            paired=True,
        )
        tube(
            h,
            "Motor cap",
            t,
            (-0.567, 0.329, 0.479),
            (-0.567, 0.348, 0.479),
            0.109,
            paired=True,
        )
        b("Lamp recess", g, (1.012, 0, 0.962), (0.117, 0.37, 0.112), 0.021)
        b("Skid plate", g, (1.436, 0, 0.255), (0.082, 0.296, 0.178), 0.032)
        for j in range(4):
            b("Rake", t, (1.481, 0, 0.193 + 0.039 * j), (0.019, 0.211, 0.013), 0.005)
        for y in (0.093, 0.168):
            b("Protector", g, (1.077, y, 0.966), (0.017, 0.013, 0.103), 0.004, True)
        h.band(
            "Helmet",
            "Gasket",
            g,
            [(0.139, 0.112, 0.412), (0.298, 0.334, 0.645), (0.391, 0.699, 0.973)],
            0.009,
        )
        b("Chin vent", g, (0.417, 0, 1.492), (0.032, 0.119, 0.034), 0.009)
        h.band("Fan", "Band", t, [(1.094, -1.85, 3.78), (1.151, -1.85, 3.78)], 0.014, 6)
        for j in range(5):
            b("Louvre", g, (1.025, 0, 0.813 + j * 0.022), (0.145, 0.294, 0.012), 0.004)
        for z in (1.019, 1.371):
            b("Case rail", g, (-0.987, 0.445, z), (0.851, 0.027, 0.029), 0.007, True)
        for x in (-1.38, -0.596):
            b("Edge guard", g, (x, 0.414, 1.162), (0.061, 0.074, 0.629), 0.015, True)
        b("Rear pocket", g, (-1.413, 0, 1.118), (0.079, 0.583, 0.26), 0.031)
        for y in (-0.239, 0.239):
            b("Latch", t, (-1.456, y, 1.222), (0.034, 0.056, 0.078), 0.009)
        b("Sole", g, (0.079, 0.288, 0.369), (0.306, 0.156, 0.044), 0.012, True)
        tube(
            h,
            "Elbow",
            g,
            (0.189, 0.368, 1.109),
            (0.187, 0.401, 1.108),
            0.073,
            paired=True,
        )
        tube(
            h,
            "Arm band",
            t,
            (0.342, 0.318, 1.144),
            (0.369, 0.319, 1.153),
            0.084,
            paired=True,
        )
        tube(h, "Helmet rim", g, (0.215, 0, 1.443), (0.222, 0, 1.466), 0.137)
        for j in range(3):
            b(
                "Knuckle",
                g,
                (0.587 + 0.031 * j, 0.329, 1.234),
                (0.024, 0.113, 0.063),
                0.009,
                True,
            )


def trestle(h):
    shop = Workshop(h)
    b = shop.block
    p, t, g = h.paint, h.trim, h.glass
    b("Chassis", g, (0, 0, 0.694), (8.769, 2.593, 0.554), 0.137, major=True)
    b("Box", t, (-1.106, 0, 2.263), (6.408, 2.933, 2.748), 0, major=True)
    b("Roof rim", p, (-1.106, 0, 3.648), (6.542, 3.053, 0.137), 0.046, major=True)
    b("Rail", p, (-1.083, 1.441, 1.012), (6.498, 0.188, 0.235), 0.042, True, True)
    for x in (-4.229, 2.016):
        b("Corner post", g, (x, 1.446, 2.287), (0.202, 0.149, 2.69), 0.023, True, True)
    b("Chin", p, (3.315, 0, 1.171), (2.334, 2.843, 0.803), 0.169, major=True)
    h.form(
        "Cockpit",
        g,
        [
            (2.212, 0.479, 2.081, 0.786, 0.731),
            (2.563, 0.479, 2.16, 0.938, 0.898),
            (3.787, 0.479, 2.111, 0.89, 0.83),
            (4.421, 0.479, 1.743, 0.778, 0.351),
        ],
        power=0.393,
    )
    b("Sunshade", p, (3.056, 0.479, 3.023), (1.904, 1.911, 0.197), 0.079, major=True)
    b("Plant", g, (3.162, -0.897, 1.932), (1.762, 0.972, 1.131), 0.116, major=True)
    tube(
        h,
        "Filter",
        t,
        (2.821, -0.918, 2.363),
        (2.821, -0.918, 3.066),
        0.316,
        major=True,
    )
    tube(
        h,
        "Filter cap",
        p,
        (2.821, -0.918, 3.019),
        (2.821, -0.918, 3.139),
        0.369,
        0.297,
        True,
    )
    b("Fender", g, (4.412, 0, 0.801), (0.326, 2.991, 0.304), 0.076, major=True)
    b(
        "Light housing",
        g,
        (4.417, 1.021, 1.241),
        (0.251, 0.67, 0.362),
        0.059,
        True,
        True,
    )
    b("Beam", h.head, (4.537, 1.021, 1.256), (0.077, 0.495, 0.141), 0.042, True, True)
    b("Gate", g, (-4.319, 0, 2.261), (0.164, 2.784, 2.59), 0.036, major=True)
    b("Tail lift", p, (-4.421, 0, 0.905), (0.323, 2.977, 0.563), 0.051, major=True)
    b("Brake", h.tail, (-4.573, 1.104, 1.121), (0.079, 0.562, 0.163), 0.028, True, True)
    b("Upright", g, (-4.427, 1.338, 2.194), (0.227, 0.149, 2.411), 0.028, True, True)
    # Twin vectored lift bells. Recess a dark throat inside each luminous ring.
    for name, mat, start, end, r, tip, major in [
        ("Vector duct", g, 3.64, 4.28, 0.39, 0.51, True),
        ("Bell collar", p, 4.21, 4.42, 0.523, 0.472, True),
        ("Ion ring", h.lift, 4.39, 4.56, 0.444, 0.405, True),
        ("Throat", g, 4.52, 4.59, 0.297, 0.282, True),
        ("Hub", t, 4.56, 4.63, 0.153, 0.098, False),
    ]:
        tube(
            h,
            name,
            mat,
            (-start, 1.078, 0.544),
            (-end, 1.078, 0.544),
            r,
            tip,
            major,
            True,
        )
    for x in (-3.093, -1.24, 3.139):
        b("Pod", g, (x, 1.079, 0.416), (1.709, 0.888, 0.641), 0.176, True, True)
        b("Plasma", h.lift, (x, 1.079, 0.118), (1.387, 0.713, 0.236), 0.091, True, True)
        for i in range(4):
            b(
                "Cooling vane",
                t,
                (x - 0.433 + i * 0.274, 1.516, 0.429),
                (0.07, 0.102, 0.324),
                0.022,
                True,
            )
    if shade:
        b("Patch", p, (-2.822, 1.473, 2.456), (1.507, 0.069, 1.223), 0.024, major=True)
        for x in (-3.411, -2.23):
            for z in (2.001, 2.946):
                b("Fastener", t, (x, 1.515, z), (0.071, 0.044, 0.074), 0.019)
        for x in (-3.983, -0.998):
            shop.bar(
                "Brace rail",
                g,
                (x, -1.481, 1.083),
                (x + 2.759, -1.481, 3.627),
                0.153,
                major=True,
            )
        b("Coolant", p, (1.939, -0.883, 3.563), (0.749, 1.02, 0.673), 0.09, major=True)
    if h.far:
        return
    b("Lower cab", p, (4.331, 0.475, 1.733), (0.258, 1.605, 0.433), 0.067, major=True)
    b("Vent tray", g, (4.456, 0.474, 1.716), (0.051, 1.241, 0.253), 0.016)
    for i in range(3):
        b("Louvre", p, (4.482, 0.474, 1.629 + 0.074 * i), (0.037, 1.184, 0.032), 0.009)
    b("Door lower", p, (3.071, 1.351, 1.621), (1.655, 0.162, 0.289), 0.037)
    for y in (-0.285, 1.251):
        shop.bar("A pillar", p, (4.391, y, 1.856), (3.792, y, 2.97), 0.111, major=True)
        shop.bar("Rail cap", g, (4.414, y, 1.959), (3.831, y, 2.971), 0.038)
    shop.bar("Centre seal", g, (4.441, 0.459, 1.946), (3.862, 0.459, 2.992), 0.043)
    for x in (2.482, 3.346):
        b("Hinge", g, (x, 1.439, 1.626), (0.084, 0.029, 0.162), 0.012)
    # Ribbed roof, rolled panel seams, and a bolted subframe below the load floor.
    for j in range(12):
        b("Roof rib", g, (-3.99 + j * 0.52, 0, 3.713), (0.042, 2.877, 0.028), 0.009)
    for j in range(8):
        x = -3.798 + j * 0.73
        b("Rivet", t, (x, 1.534, 0.974), (0.036, 0.019, 0.036), 0.007, True)
        b("Runner", g, (x, 1.466, 3.406), (0.022, 0.021, 0.378), 0.005, True)
    for j in range(4):
        b(
            "Casing",
            g,
            (0.048 + j * 0.337, 1.301, 0.68),
            (0.169, 0.088, 0.39),
            0.013,
            True,
        )
    b("Toolbox", p, (1.128, 1.296, 0.611), (1.264, 0.25, 0.511), 0.036, True)
    b("Lock", g, (1.119, 1.429, 0.705), (0.229, 0.038, 0.071), 0.011, True)
    b("Weatherstrip", g, (3.073, 1.387, 1.689), (1.326, 0.089, 0.067), 0.017)
    b("Door post", g, (2.761, 1.397, 2.194), (0.057, 0.065, 1.134), 0.015)
    for y in (0.047, 0.951):
        b("Cab lamp", h.head, (4.009, y, 3.03), (0.041, 0.167, 0.039), 0.012)
    for x in (-3.486, -2.529, -1.728, -0.718, 0.35, 1.359):
        b("Latch", g, (x, 1.535, 1.018), (0.108, 0.041, 0.191), 0.013, True)
    for i in range(13):
        b("Shutter", t, (-4.401, 0, 1.241 + i * 0.176), (0.068, 2.547, 0.163), 0.019)
    b("Handle", g, (-4.459, 0, 1.436), (0.084, 0.597, 0.089), 0.019)
    for i in range(7):
        b("Radiator", g, (4.484, 0, 1.013 + 0.062 * i), (0.08, 1.155, 0.04), 0.014)
        b("Slat", t, (3.697 - i * 0.153, -1.383, 1.966), (0.059, 0.071, 0.72), 0.013)
    for x in (-3.873, -2.686, -1.499, -0.312, 0.875, 1.796):
        b("Marker", h.tail, (x, 1.534, 1.019), (0.162, 0.03, 0.092), 0.011, True)
    for x in (-1.766, 1.192):
        b("Rib", p, (x, 1.476, 2.363), (0.079, 0.093, 2.514), 0.022, True)
    b("Glass seal", p, (3.571, 0.484, 2.176), (0.096, 1.831, 1.56), 0.032)
    shop.bar("Wiper blade", g, (4.307, -0.126, 2.266), (4.307, 1.057, 2.266), 0.052)
    shop.bar("Wiper arm", g, (4.456, 1.137, 1.967), (4.307, 0.632, 2.266), 0.057)
    for z in (2.551, 2.83):
        tube(h, "Band", g, (2.821, -0.918, z), (2.821, -0.918, z + 0.062), 0.339)
    for i in range(3):
        b("Step", t, (2.688, 1.416, 0.917 + i * 0.203), (0.738, 0.177, 0.084), 0.023)
    for i in range(4):
        b(
            "Stripe",
            p,
            (-4.586, (i - 1.5) * 0.294, 0.906),
            (0.033, 0.138, 0.352),
            0.011,
            rotation=Matrix.Rotation(0.41, 3, "X"),
        )

    for y in (0.928, 1.209):
        b(
            "Clearance lamp",
            h.tail,
            (-4.368, y, 3.642),
            (0.077, 0.181, 0.074),
            0.018,
            True,
        )
    for z in (1.651, 2.987):
        b("Catch", g, (-4.453, 1.185, z), (0.083, 0.289, 0.122), 0.018, True)
        b("Pin", t, (-4.492, 1.127, z), (0.041, 0.065, 0.194), 0.015, True)
    for x in (-4.222, -1.766, 1.192, 2.017):
        for z in (1.292, 3.39):
            b("Fastener", t, (x, 1.521, z), (0.062, 0.034, 0.068), 0.009, True)
    for x in (2.612, 3.247):
        b("Latch", g, (x, 1.419, 1.369), (0.153, 0.045, 0.066), 0.013)
    shop.bar("Mirror arm", g, (3.816, 1.32, 2.019), (4.065, 1.51, 2.356), 0.057)
    b("Mirror", g, (4.065, 1.513, 2.389), (0.114, 0.147, 0.33), 0.046)
    if shade:
        for j in (0, 1, 2):
            b(
                "Salvage",
                p,
                (-4.439, 0.72, 1.241 + j * 0.176),
                (0.019, 0.741, 0.149),
                0.007,
            )
    else:
        for j in range(3):
            shop.bar(
                "Dispatch",
                p,
                (-1.077 + 0.46 * j, 1.47, 2.196),
                (-0.69 + 0.46 * j, 1.47, 2.739),
                0.174,
                True,
            )


def design(h):
    {"kettle": kettle, "skip": skip, "trestle": trestle}[base](h)
    if not h.far:
        sample_panels(
            {
                "Serving panel": 5,
                "Door": 3,
                "Cooler": 6,
                "Pannier": 3,
                "Box": 18,
                "Rail": 2,
                "Shutter": 0,
            }
        )
    finish(
        h,
        trim,
        {
            "Jacket": (0.085, 0.103, 0.091),
            "Sleeve": (0.105, 0.116, 0.097),
            "Forearm": (0.081, 0.092, 0.086),
            "Knee pad": (0.035, 0.039, 0.04),
            "Reflector": (0.466, 0.382, 0.159),
            "Helmet": (0.178, 0.186, 0.16),
            "Band": (0.212, 0.203, 0.186),
            "Rake": (0.131, 0.139, 0.131),
            "Motor cap": (0.152, 0.142, 0.131),
            "Piston": (0.33, 0.319, 0.298),
            "Helmet rim": (0.016, 0.014, 0.012),
            "Arm band": (0.431, 0.357, 0.108),
            "Pin": (0.219, 0.206, 0.175),
            "Clip": (0.123, 0.147, 0.139),
        },
    )
    service_finish(h, base)
    if shade and not h.far and base == "trestle":
        weather(
            [
                (0.221, 1.46, 1.884, 0.684, 0.455, 0.398, 0.239),
                (-3.393, 1.46, 1.402, 0.392, 0.383, 0.241, 0.175),
                (-2.134, -1.466, 2.365, 0.55, 0.29, 0.441, 0.182),
            ],
            {
                "Box": 1.212,
                "Corner post": 1.189,
                "Rail": 0.923,
                "Shutter": 1.419,
                "Patch": 1.946,
                "Tail lift": 0.688,
                "Pod": 0.258,
                "Chin": 0.872,
                "Upright": 1.19,
            },
            [
                (-1.809, 3.62, 1.271),
                (1.147, 3.625, 0.826),
                (-3.948, 3.594, 1.827),
                (-2.877, 1.956, 0.817),
            ],
        )
    if shade and not h.far and base == "skip":
        weather(
            [
                (-1.105, 0.434, 1.142, 0.164, 0.143, 0.127, 0.079),
                (-0.803, -0.425, 1.24, 0.172, 0.141, 0.153, 0.087),
            ],
            {
                "Cooler": 0.946,
                "Carrier": 0.795,
                "Pannier": 0.528,
                "Spine": 0.451,
                "Fork": 0.489,
                "Fan": 0.268,
            },
            [(-0.715, 1.41, 0.39), (-1.23, 1.49, 0.34)],
        )
    if shade and not h.far and base == "kettle":
        weather(
            [
                (-1.663, 1.18, 1.341, 0.321, 0.349, 0.221, 0.054),
                (-1.795, -1.18, 1.627, 0.285, 0.39, 0.25, 0.055),
            ],
            {
                "Body": 0.684,
                "Serving panel": 1.087,
                "Door": 0.834,
                "Rear sill": 0.53,
                "Apron": 0.57,
                "Flue": 2.733,
                "Hatch frame": 0.963,
                "Lift duct": 0.257,
                "Cooling vane": 0.268,
            },
            [(-2.046, 1.232, 0.39), (0.091, 1.24, 0.45), (-1.78, 2.156, 0.62)],
        )
    for key in ("Base Color", "Emission Color"):
        surface(h.lift)[key].default_value = (
            *((0.39, 0.114, 0.027) if shade else (0.063, 0.227, 0.19)),
            1,
        )

    finish_work(h, shade)
    if base == "trestle":
        surface(h.lift)["Emission Strength"].default_value = 5.0


build(unit, design, paint, trim, (0.063, 0.227, 0.19), tall=True, preview=yard)
