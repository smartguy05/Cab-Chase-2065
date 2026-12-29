"""Build one police airframe and finish using the Civic fleet tooling."""

import sys
from math import exp
from pathlib import Path

import bpy
from mathutils import Matrix

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "civic"))
from civic import Workshop
from finish import finish
from highline import OUT, build

sys.path.insert(0, str(HERE))
sys.path.append(str(HERE.parent))
from service import panel_samples, service_finish
from workshop_finish import finish_work, yard

unit = OUT.name
base = unit.split("_")[0]
damaged = unit.endswith("_damaged")
navy = (0.026, 0.048, 0.078)
white = (0.55, 0.56, 0.53)
silver = (0.31, 0.39, 0.46)
stripe = {
    "wrench_varga": (0.69, 0.32, 0.064),
    "snake_tolliver": (0.64, 0.07, 0.023),
}.get(unit, (0.055, 0.23, 0.44))


def optic(h, x, y, z, radius, lamp):
    """Projector with a concentric iris, facing forward."""
    for name, mat, start, end, scale in [
        ("Socket", h.glass, -0.83, 0.04, 1),
        ("Collar", h.trim, -0.12, 0.12, 0.87),
        ("Iris", h.glass, 0.05, 0.17, 0.77),
        ("Lens", lamp, -0.025, 0.23, 0.62),
        ("Pupil", h.glass, 0.17, 0.26, 0.39),
        ("Focus", lamp, 0.20, 0.28, 0.18),
    ]:
        r = scale * radius
        h.form(
            name,
            mat,
            [(x + radius * t, y, z, r, r) for t in (start, end)],
            power=1,
            detail=name not in ("Socket", "Lens"),
        )


def wrench(h):
    shop = Workshop(h)
    b = shop.block
    p, t, g = h.paint, h.trim, h.glass
    h.form(
        "Tub",
        p,
        [
            (-2.48, 0, 0.73, 0.94, 0.43),
            (-2.12, 0, 0.78, 1.12, 0.54),
            (1.54, 0, 0.76, 1.1, 0.5),
            (2.31, 0, 0.72, 0.99, 0.39),
        ],
        power=0.34,
    )
    h.drives(-0.15, 0.78, 2.19, 0.32)
    h.form(
        "Cockpit",
        g,
        [
            (-1.92, 0, 1.22, 0.83, 0.24),
            (-1.43, 0, 1.36, 0.97, 0.46),
            (0.79, 0, 1.39, 0.94, 0.42),
            (1.71, 0, 1.1, 0.88, 0.13),
        ],
        power=0.38,
    )
    b("Brow", t, (-0.29, 0, 1.78), (2.67, 1.82, 0.14), 0.065, major=True)
    b("Beacon base", g, (0.49, 0, 1.86), (0.37, 1.73, 0.1), major=True)
    for s, m in [(1, h.tail), (-1, h.lift)]:
        b("Beacon", m, (0.49, 0.47 * s, 1.927), (0.31, 0.73, 0.146), 0.05, major=True)
    for x in (-1.29, 0.11):
        shop.bar(
            "Window post", t, (x, 0.956, 1.15), (x - 0.09, 0.89, 1.79), 0.083, True
        )
    b("Door armour", t, (-0.17, 1.083, 0.925), (3.48, 0.143, 0.58), 0.06, True, True)
    b("Flash", t, (-0.17, 1.156, 0.773), (3.42, 0.021, 0.102), 0.008, True)
    for x in (-1.49, 0.11):
        b(
            "Door joint",
            g,
            (x, 1.155, 0.92),
            (0.022, 0.052 if damaged else 0.02, 0.52),
            0.004,
            True,
        )
        b("Pull", g, (x + 0.19, 1.16, 1.115), (0.21, 0.04, 0.05), 0.01, True)
    for i in range(3):
        shop.bar(
            "Insignia",
            p,
            (0.57 + 0.18 * i, 1.16, 0.88),
            (0.73 + 0.18 * i, 1.16, 1.11),
            0.062,
            True,
        )
    b("Rub rail", g, (-0.03, 1.09, 0.565), (4.16, 0.22, 0.18), 0.06, True, True)
    b("Ram", g, (2.334, 0, 0.62), (0.26, 2.17, 0.26), 0.065, major=True)
    b("Guard", g, (2.47, 0.56, 0.795), (0.26, 0.13, 0.77), 0.05, True, True)
    b("Cross brace", g, (2.47, 0, 1.039), (0.13, 1.17, 0.102))
    for j in range(4):
        b("Shutter", g, (2.326, 0, 0.74 + 0.07 * j), (0.08, 0.92, 0.039))
    b("Lamp well", g, (2.297, 0.798, 0.907), (0.15, 0.485, 0.275), 0.065, True)
    b(
        "Running light",
        h.head,
        (2.369, 0.798, 0.924),
        (0.067, 0.404, 0.103),
        0.03,
        True,
        True,
    )
    b("Rear sill", g, (-2.47, 0, 0.52), (0.26, 2.04, 0.2), 0.06, major=True)
    b("Tailgate", t, (-2.46, 0, 0.95), (0.12, 1.27, 0.53), 0.05, major=True)
    if not damaged:
        b("Flash", t, (-2.52, 0, 0.79), (0.022, 1.21, 0.105))
    b("Tail latch", g, (-2.538, 0, 1.05), (0.06, 0.42, 0.08))
    b("Tail housing", g, (-2.435, 0.834, 0.935), (0.213, 0.30, 0.66), 0.06, True, True)
    for side in (-1, 1):
        lamp = g if damaged and side < 0 else h.tail
        b(
            "Brake",
            lamp,
            (-2.536, side * 0.834, 0.94),
            (0.064, 0.155, 0.545),
            0.028,
            major=True,
        )
    for i in range(3):
        b(
            "Louvre",
            g,
            (-2.57, 0.834, 0.827 + i * 0.11),
            (0.026, 0.18, 0.026),
            0.006,
            True,
        )
    h.jets(-2.36, 0.776, 0.315, 0.26, 0.152)
    shop.bar("Pivot", g, (-1.68, 0.66, 1.3), (-1.69, 0.79, 1.887), 0.24, major=True)
    shop.bar(
        "Scanner arm", t, (-1.7, 0.79, 1.84), (-0.77, 1.065, 1.696), 0.167, major=True
    )
    b("Scanner", p, (-0.68, 1.023, 1.661), (0.54, 0.343, 0.328), 0.08, major=True)
    optic(h, -0.402, 1.023, 1.661, 0.133, h.head)
    if not h.far:
        for i in range(3):
            x = 1.64 + i * 0.16
            h.band(
                "Tub",
                "Hood vent",
                g,
                [(x, 2.9, 3.88), (x + 0.083, 2.97, 3.95)],
                0.018,
                3,
            )
        for i in range(5):
            b(
                "Cooling vane",
                g,
                (-1.97 + i * 0.158, 1.09, 0.459),
                (0.067, 0.107, 0.207),
                0.015,
                True,
            )
        b("Scanner hinge", g, (-0.684, 1.191, 1.67), (0.197, 0.038, 0.193), 0.015)
        b("Flash", t, (-0.684, 1.21, 1.67), (0.104, 0.017, 0.103), 0.007)
        for i in range(3):
            b("Roof rib", p, (-0.87 + i * 0.23, 0, 1.85), (0.071, 1.51, 0.024), 0.009)
    if unit == "wrench_varga":
        h.form(
            "Loudhailer",
            g,
            [
                (1.37, 0, 1.35, 0.11, 0.11),
                (1.68, 0, 1.35, 0.115, 0.115),
                (1.91, 0, 1.35, 0.244, 0.215),
            ],
            power=0.7,
        )
        h.form(
            "Mouth",
            t,
            [(1.88, 0, 1.35, 0.247, 0.22), (1.945, 0, 1.35, 0.25, 0.222)],
            detail=True,
        )
        b("Grille", g, (1.938, 0, 1.35), (0.044, 0.39, 0.345), 0.017)
        for i in range(-2, 3):
            b("Shutter", t, (1.962, 0, 1.35 + 0.059 * i), (0.016, 0.35, 0.017))


def snake(h):
    shop = Workshop(h)
    b = shop.block
    p, t, g = h.paint, h.trim, h.glass
    h.form(
        "Keel",
        p,
        [
            (-2.894, 0, 0.562, 0.54, 0.373),
            (-2.23, 0, 0.626, 0.91, 0.467),
            (-0.9, 0, 0.62, 0.88, 0.487),
            (1.03, 0, 0.58, 0.711, 0.373),
            (2.67, 0, 0.512, 0.444, 0.216),
            (3, 0, 0.52, 0.246, 0.118),
        ],
        power=0.55,
    )
    h.form(
        "Cockpit",
        g,
        [
            (-2.17, 0, 1, 0.45, 0.15),
            (-1.22, 0, 1.055, 0.673, 0.417),
            (-0.37, 0, 1.042, 0.624, 0.39),
            (1.39, 0, 0.796, 0.365, 0.081),
        ],
        power=0.73,
    )
    h.drives(-0.511, 0.489, 2.08, 0.289)
    h.form(
        "Blade",
        t,
        [
            (-2.86, 0.74, 0.668, 0.186, 0.312),
            (-2.24, 0.824, 0.657, 0.269, 0.386),
            (-0.45, 0.834, 0.623, 0.206, 0.274),
            (1.66, 0.573, 0.521, 0.13, 0.154),
            (2.886, 0.306, 0.51, 0.068, 0.067),
        ],
        True,
        0.48,
    )
    h.form(
        "Rudder",
        p,
        [
            (-2.93, 0.836, 1.55, 0.045, 0.15),
            (-2.67, 0.84, 1.197, 0.084, 0.439),
            (-2.26, 0.849, 1.021, 0.108, 0.39),
            (-1.13, 0.846, 0.809, 0.117, 0.101),
        ],
        True,
        0.39,
    )
    b("Strobe rail", g, (-0.987, 0, 1.45), (0.23, 1.014, 0.084), 0.03, major=True)
    for s, m in [(1, h.tail), (-1, h.lift)]:
        b(
            "Strobe",
            m,
            (-0.987, s * 0.256, 1.512),
            (0.2, 0.478, 0.081),
            0.031,
            major=True,
        )
    b("Tail mask", g, (-2.881, 0, 0.614), (0.13, 1.748, 0.48), 0.05, major=True)
    if damaged:
        b(
            "Tail sweep",
            h.tail,
            (-2.95, 0.31, 0.762),
            (0.079, 1.056, 0.081),
            0.034,
            major=True,
        )
    else:
        b(
            "Tail sweep",
            h.tail,
            (-2.95, 0, 0.762),
            (0.079, 1.676, 0.081),
            0.034,
            major=True,
        )
    b("Slit", h.head, (2.9, 0.252, 0.518), (0.175, 0.205, 0.09), 0.03, True, True)
    if h.far:
        b("Flash", t, (-1.61, 1.01, 0.62), (1.87, 0.096, 0.187), 0.02, True, True)
        return
    for i in range(3):
        x = 1.43 + i * 0.22
        h.band(
            "Keel",
            "Nose chevron",
            t,
            [(x, 3.1, 3.46), (x + 0.207, 4.43, 4.997), (x + 0.307, 4.95, 4.998)],
            0.014,
            3,
        )
    h.jets(-2.927, 0.474, 0.475, 0.363, 0.212)
    h.band(
        "Blade",
        "Flash",
        t,
        [
            (-2.84, -0.78, 0.96),
            (-1.69, -1.35, 0.36),
            (0.6, -1.71, -0.47),
            (2.71, -0.52, -0.36),
        ],
        0.012,
        4,
    )
    h.band("Blade", "Vent", g, [(-2.57, 0.95, 2.81), (-1.63, 0.81, 2.24)], 0.016, 4)
    for i in range(6):
        x = -2.49 + 0.14 * i
        h.band(
            "Blade", "Shutter", t, [(x, 0.94, 2.48), (x + 0.05, 0.97, 2.48)], 0.032, 3
        )
    h.band(
        "Blade",
        "Running light",
        h.head,
        [(1.74, 0.49, 0.73), (2.86, 0.24, 1.78)],
        0.017,
    )
    h.band(
        "Rudder",
        "Flash",
        t,
        [(-2.901, 0.16, 2.52), (-2.63, 1.58, 3), (-1.64, 1.81, 2.5)],
        0.01,
        3,
    )
    h.band(
        "Cockpit", "Window post", t, [(-1.56, -0.21, 5), (-1.47, -0.18, 5)], 0.016, 6
    )
    h.band(
        "Cockpit",
        "Seal",
        p,
        [(-2.06, -0.67, 0.43), (-0.47, -1.33, -0.6), (1.22, -0.81, -0.49)],
    )
    h.band("Keel", "Flash", t, [(0.11, -4.58, -3.76), (2.91, -4.98, -3.39)], 0.012)
    for i in range(3):
        x = 0.34 + i * 0.249
        h.band(
            "Blade", "Insignia", p, [(x, 0.66, 3.61), (x + 0.132, 0.71, 3.68)], 0.021, 4
        )
    for i in range(5):
        b("Diffuser", g, (-2.719, (i - 2) * 0.125, 0.226), (0.461, 0.043, 0.21))
    b("Chin", g, (2.82, 0, 0.411), (0.321, 0.58, 0.073))


def drip(h):
    from math import cos, sin, tau

    def shell(name, mat, rings):
        n = 12 if h.far else 40
        pts = [
            (r * cos(i * tau / n), r * sin(i * tau / n), z)
            for z, r in rings
            for i in range(n)
        ]
        faces = []
        for j in range(len(rings) - 1):
            for i in range(n):
                a, b = j * n + i, j * n + (i + 1) % n
                faces.append((a, b, b + n, a + n))
        faces.extend([tuple(range(n)), tuple(range(len(pts) - n, len(pts)))])
        h.mesh(name, mat, pts, faces, True)

    p, t, g = h.paint, h.trim, h.glass
    shell(
        "Drop",
        p,
        [
            (0.016, 0.068),
            (0.064, 0.165),
            (0.146, 0.263),
            (0.264, 0.331),
            (0.354, 0.32),
            (0.431, 0.227),
        ],
    )
    shell(
        "Canopy",
        t,
        [(0.297, 0.311), (0.32, 0.385), (0.36, 0.4), (0.411, 0.359), (0.455, 0.242)],
    )
    shell("Beacon", h.lift, [(0.44, 0.196), (0.478, 0.166), (0.5, 0.102)])
    shell("Levitation ring", h.lift, [(0, 0.06), (0.028, 0.112), (0.072, 0.148)])
    optic(h, 0.354, 0, 0.235, 0.159, h.head)
    b = Workshop(h).block
    b("Rear socket", g, (-0.32, 0, 0.236), (0.094, 0.321, 0.121), 0.043, major=True)
    b("Brake", h.tail, (-0.369, 0, 0.235), (0.032, 0.262, 0.048), 0.014, major=True)
    if h.far:
        return
    shell("Flash", t, [(0.325, 0.378), (0.338, 0.398), (0.355, 0.403), (0.367, 0.386)])
    shell("Gasket", g, [(0.409, 0.342), (0.425, 0.337), (0.432, 0.293)])
    shell("Filter blade", g, [(0.052, 0.133), (0.067, 0.178), (0.085, 0.181)])
    for i in range(12):
        a = i * tau / 12
        b(
            "Fastener",
            g,
            (0.292 * cos(a), 0.292 * sin(a), 0.44),
            (0.024, 0.024, 0.023),
            0.007,
        )
    for i in range(3):
        x = (i - 1) * 0.063
        b(
            "Insignia",
            t,
            (x, 0.322, 0.232),
            (0.027, 0.023, 0.086),
            0.006,
            True,
            rotation=Matrix.Rotation(0.36, 3, "Y"),
        )
    for i in range(5):
        b(
            "Shutter",
            g,
            (-0.247 - i * 0.014, 0, 0.128 + i * 0.02),
            (0.043, 0.159, 0.009),
            0.002,
        )


def fittings(h):
    """Seals, catches and replaceable sections at service access points."""
    if h.far:
        return
    shop = Workshop(h)
    b = shop.block
    g, t = h.glass, h.trim
    if base == "wrench":
        h.band("Cockpit", "Gasket", g, [(0.83, 4.94, 5), (1.695, 4.92, 5)], 0.014)
        for x in (-1.72, -0.44, 1.39):
            for z in (0.87, 1.096):
                b("Rivet", g, (x, 1.154, z), (0.039, 0.018, 0.039), 0.007, True)
        for x in (-1.39, 0.19):
            for z in (0.897, 1.085):
                b("Hinge", g, (x, 1.157, z), (0.112, 0.046, 0.058), 0.009, True)
                b("Pin", t, (x, 1.182, z), (0.03, 0.027, 0.083), 0.008, True)
        for z in (0.58, 0.954):
            b("Bumper pad", g, (2.597, 0.56, z), (0.04, 0.114, 0.24), 0.016, True)
        for x in (1.915, 2.19):
            b(
                "Catch",
                g,
                (x, 0.385, 1.177 if x < 2 else 1.13),
                (0.089, 0.078, 0.067),
                0.01,
                True,
            )
        shop.bar("Wiper arm", g, (1.68, 0.714, 1.206), (1.50, 0.448, 1.42), 0.039, True)
        shop.bar(
            "Wiper blade", g, (1.505, 0.71, 1.412), (1.505, 0.071, 1.412), 0.035, True
        )
        b("Recess", g, (-2.52, 0, 0.934), (0.025, 0.48, 0.095), 0.01)
        for i in range(5):
            b(
                "Lens divider",
                g,
                (0.49, 0.2 + i * 0.132, 1.927),
                (0.315, 0.012, 0.144),
                0.005,
                True,
            )
    elif base == "snake":
        h.band(
            "Cockpit", "Gasket", g, [(-0.29, -0.13, 5), (-0.247, -0.13, 5)], 0.013, 7
        )
        h.band("Cockpit", "Gasket", g, [(-0.279, 4.89, 5), (1.355, 4.83, 5)], 0.011)
        for x in (-1.48, 0.156, 1.53):
            h.band(
                "Blade",
                "Joint",
                g,
                [(x, -2.5, 3.71), (x + 0.021, -2.5, 3.71)],
                0.019,
                7,
            )
        for x in (-1.36, -0.11, 1.42):
            h.band("Blade", "Latch", t, [(x, 0.9, 1.49), (x + 0.085, 0.9, 1.49)], 0.019)
        for i in range(3):
            b("Intake", g, (2.992, 0, 0.475 + i * 0.043), (0.027, 0.391, 0.019), 0.005)
        for i in range(4):
            b(
                "Lens divider",
                g,
                (-0.987, 0.104 + i * 0.105, 1.51),
                (0.206, 0.012, 0.09),
                0.003,
                True,
            )
    else:
        from math import cos, sin, tau

        for i in range(12):
            a = (i + 0.5) * tau / 12
            rot = Matrix.Rotation(a, 3, "Z")
            b(
                "Cooling slot",
                g,
                (0.377 * cos(a), 0.377 * sin(a), 0.39),
                (0.02, 0.087, 0.018),
                0.004,
                rotation=rot,
            )
            b(
                "Screw",
                g,
                (0.381 * cos(a), 0.381 * sin(a), 0.394),
                (0.02, 0.015, 0.022),
                0.003,
                rotation=rot,
            )
        for i in range(8):
            a = i * tau / 8
            b(
                "Rivet",
                t,
                (0.362, 0.132 * cos(a), 0.235 + 0.132 * sin(a)),
                (0.026, 0.013, 0.013),
                0.003,
            )
        h.form(
            "Objective",
            g,
            [
                (0.385, 0, 0.235, 0.072, 0.072),
                (0.396, 0, 0.235, 0.062, 0.062),
                (0.403, 0, 0.235, 0.025, 0.025),
            ],
            power=1,
        )
        h.form(
            "Reflection",
            h.head,
            [(0.393, 0.031, 0.261, 0.011, 0.011), (0.401, 0.031, 0.261, 0.008, 0.008)],
            power=1,
            detail=True,
        )


def design(h):
    {"wrench": wrench, "snake": snake, "drip": drip}[base](h)
    fittings(h)
    panel_samples(h)
    finish(
        h,
        white,
        {
            "Flash": stripe,
            "Collar": silver,
            "Guard": silver,
            "Window post": navy,
            "Gasket": (0.011, 0.014, 0.018),
            "Latch": silver,
            "Rivet": (0.13, 0.145, 0.15),
            "Objective": (0.004, 0.017, 0.021),
        },
    )
    service_finish(h, base)
    finish_work(h, damaged)
    if damaged:
        # Crush the starboard bow in a shared field so trim follows the panels.
        length = {"wrench": 5.2, "snake": 6, "drip": 0.8}[base]
        width = {"wrench": 2.4, "snake": 2.2, "drip": 0.8}[base]
        for obj in bpy.context.scene.objects:
            mesh = obj.data
            for v in mesh.vertices:
                x, y, z = v.co
                # Crumple the opposite rear quarter, carrying all fittings with it.
                aft = min(1, max(0, -x - 1.19)) * min(1, max(0, 0.19 - y))
                if base == "wrench":
                    # Keep the rigid roof and glazing seated above the impact.
                    aft *= min(1, max(0, (1.61 - z) / 0.45))
                    v.co.x += 0.41 * aft
                    v.co.z -= 0.44 * aft * max(0, z - 0.29)
                    v.co.y += 0.15 * aft
                elif base == "snake":
                    fold = max(0, z - 0.93) * aft
                    v.co.y += 0.79 * fold
                    v.co.z -= 0.85 * fold + 0.14 * aft * z
                    v.co.x += 0.21 * aft
                impact = exp(
                    -(((x / length - 0.47) / 0.145) ** 2)
                    - ((y / width - 0.29) / 0.225) ** 2
                )
                v.co.x -= length * 0.085 * impact
                v.co.y -= width * 0.067 * impact
                v.co.z *= 1 - 0.21 * impact
            colors = mesh.color_attributes.get("Finish")
            if colors:
                for i, loop in enumerate(mesh.loops):
                    x, y, _ = mesh.vertices[loop.vertex_index].co
                    if base != "drip" and x < -1.24 and y < -0.11:
                        c = colors.data[i].color
                        scorch = min(1, (-x - 1.24) * 1.6, (-y - 0.11) * 2.6)
                        c[:3] = [
                            v * (1 - scorch) + w * scorch
                            for v, w in zip(c[:3], (0.045, 0.026, 0.017))
                        ]
                    if x > length * 0.25 and y > 0:
                        c = colors.data[i].color
                        c[:3] = [v * 0.23 for v in c[:3]]


build(
    unit,
    design,
    navy if not damaged else (0.04, 0.052, 0.075),
    white,
    (0.005, 0.29, 1),
    tall=True,
    preview=yard,
)
