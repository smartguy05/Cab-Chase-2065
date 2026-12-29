"""Build one assembled traffic vehicle and its interchangeable deck load."""

import sys
from math import cos, pi, sin, tau
from pathlib import Path

import bpy
from mathutils import Matrix, Vector

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT), str(ROOT / "civic"), str(ROOT / "police")]
from civic import Workshop
from finish import GLAZING, finish, surface
from highline import OUT, build
from patina import sample_panels, weather
from service import service_finish
from workshop_finish import finish_work, yard

unit = OUT.name
tram = unit.startswith("meridian")
broken = unit == "meridian_wreck"
trim = (0.57, 0.471, 0.292) if tram else (0.486, 0.416, 0.291)
paint = (0.257, 0.039, 0.021) if tram else (0.064, 0.137, 0.161)
palette = {
    "Rim": (0.172, 0.181, 0.177),
    "Brace": (0.211, 0.227, 0.19),
    "Step": (0.275, 0.3, 0.299),
    "Fin": (0.211, 0.227, 0.23),
    "Flange": (0.293, 0.247, 0.191),
    "Intake": (0.1, 0.094, 0.084),
    "Tie point": (0.318, 0.263, 0.171),
    "Amber": (0.82, 0.29, 0.029),
    "Slat": (0.21, 0.236, 0.239),
    "Transom": (0.288, 0.174, 0.065),
    "Rail": (0.114, 0.098, 0.056),
    "Handle": (0.447, 0.304, 0.14),
    "Ink": (0.021, 0.037, 0.028),
    "Winding": (0.201, 0.061, 0.026),
    "Paper edge": (0.232, 0.149, 0.081),
    "Blade rim": (0.136, 0.15, 0.162),
    "Label": (0.34, 0.381, 0.308),
    "Batch plate": (0.612, 0.479, 0.246),
    "Webbing": (0.046, 0.052, 0.041),
    "Transom light": (0.33, 0.209, 0.092),
    "Shoe": (0.354, 0.202, 0.079),
    "Pivot": (0.212, 0.17, 0.11),
    "Spring": (0.277, 0.164, 0.076),
    "Boss": (0.246, 0.177, 0.087),
    "Splint": (0.233, 0.156, 0.096),
    "Stripe": (0.732, 0.342, 0.042),
    "Brass": (0.54, 0.316, 0.114),
    "Canvas": (0.565, 0.47, 0.323),
    "Stave": (0.32, 0.161, 0.071),
    "Melon": (0.193, 0.292, 0.064),
    "Rind": (0.084, 0.153, 0.034),
    "Copper": (0.481, 0.174, 0.06),
    "Clamp ring": (0.193, 0.241, 0.235),
    "Vault": (0.128, 0.164, 0.135),
    "Border": (0.549, 0.361, 0.097),
    "Print": (0.48, 0.067, 0.052),
    "Backing": (0.671, 0.571, 0.403),
    "Server": (0.073, 0.084, 0.101),
    "Grating": (0.021, 0.027, 0.034),
    "Coolant": (0.037, 0.315, 0.324),
    "Patch plate": (0.207, 0.247, 0.216),
    "Window frame": (0.082, 0.074, 0.057),
}
GLAZING.add("Saloon glass")


def turned(h, name, mat, center, axis, profile, major=False, n=16):
    """Revolve axial distance and radius samples around a shaft."""
    if h.far and not major:
        return
    n = 8 if h.far else n
    axis = Vector(axis).normalized()
    u = axis.orthogonal().normalized()
    v = axis.cross(u)
    pts = [
        Vector(center) + axis * s + r * (u * cos(i * tau / n) + v * sin(i * tau / n))
        for s, r in profile
        for i in range(n)
    ]
    faces = [
        (k * n + i, k * n + (i + 1) % n, (k + 1) * n + (i + 1) % n, (k + 1) * n + i)
        for k in range(len(profile) - 1)
        for i in range(n)
    ]
    faces.extend([tuple(range(n)), tuple(range(len(pts) - n, len(pts)))])
    h.mesh(name, mat, pts, faces, True)


class Fittings(Workshop):
    """Keep the segment budget for bodywork, not tiny fittings."""

    def block(
        self, name, mat, at, size, r=0.035, pair=False, major=False, rotation=None
    ):
        if self.h.far and not major:
            return
        if min(size) < 0.135 or name in {
            "Stave",
            "Post",
            "Grating",
            "Bellows",
            "Stanchion",
            "Bolt",
            "Brace",
            "Door recess",
            "Door enamel",
            "Saloon glass",
            "Shutter",
        }:
            r = 0
        super().block(name, mat, at, size, r, pair, major and self.h.far, rotation)

    def pipe(self, name, mat, points, r=0.031, pair=False, n=6):
        if self.h.far:
            return
        pts = list(map(Vector, points))
        vertices = []
        for j, c in enumerate(pts):
            direction = (
                pts[min(j + 1, len(pts) - 1)] - pts[max(0, j - 1)]
            ).normalized()
            if j == 0:
                u = direction.orthogonal().normalized()
            else:
                u = (u - u.dot(direction) * direction).normalized()
            v = direction.cross(u)
            vertices.extend(
                c + r * (u * cos(i * tau / n) + v * sin(i * tau / n)) for i in range(n)
            )
        faces = [
            (k * n + i, k * n + (i + 1) % n, (k + 1) * n + (i + 1) % n, (k + 1) * n + i)
            for k in range(len(pts) - 1)
            for i in range(n)
        ]
        faces.extend([tuple(range(n)), tuple(range(len(vertices) - n, len(vertices)))])
        for sign in (1, -1) if pair else (1,):
            self.h.mesh(
                name, mat, [(x, sign * y, z) for x, y, z in vertices], faces, True
            )

    def shell(self, name, mat, rows, exponent=0.55, major=True):
        """Horizontal rings (height, fore/aft centre, half length, half width).
        Use short flats between rounded corners for a pressed-metal outline."""
        if self.h.far and not major:
            return
        n = 8 if self.h.far else 24

        def power(x):
            return (1 if x >= 0 else -1) * abs(x) ** exponent

        verts = [
            (x + w * power(cos(i * tau / n)), d * power(sin(i * tau / n)), z)
            for z, x, w, d in rows
            for i in range(n)
        ]
        faces = [
            (k * n + i, k * n + (i + 1) % n, (k + 1) * n + (i + 1) % n, (k + 1) * n + i)
            for k in range(len(rows) - 1)
            for i in range(n)
        ]
        faces.extend([tuple(range(n)), tuple(range(len(verts) - n, len(verts)))])
        self.h.mesh(name, mat, verts, faces, True)


def tractor(h, shop):
    b, pipe, shell = shop.block, shop.pipe, shop.shell
    g, p, t = h.glass, h.paint, h.trim
    # Raked split screen, overhanging visor and raised centre spine.
    shell(
        "Cab skirt",
        p,
        [
            (1.121, 5.348, 1.104, 1.382),
            (1.406, 5.346, 1.234, 1.563),
            (1.874, 5.34, 1.193, 1.503),
            (2.023, 5.305, 1.111, 1.411),
        ],
        0.49,
    )
    shell(
        "Cockpit",
        g,
        [
            (1.889, 5.344, 1.105, 1.415),
            (2.147, 5.351, 1.082, 1.435),
            (3.081, 5.048, 0.853, 1.246),
            (3.188, 5.034, 0.772, 1.188),
        ],
        0.53,
    )
    shell(
        "Visor",
        p,
        [
            (3.039, 5.132, 1.043, 1.45),
            (3.133, 5.087, 1.031, 1.486),
            (3.266, 4.996, 0.859, 1.289),
            (3.322, 4.942, 0.642, 1.052),
        ],
        0.584,
    )
    shell(
        "Ram",
        g,
        [
            (0.976, 6.357, 0.151, 1.236),
            (1.135, 6.382, 0.29, 1.604),
            (1.328, 6.359, 0.263, 1.546),
        ],
        0.48,
    )
    b("Lamp recess", g, (6.409, 0.984, 1.624), (0.26, 0.718, 0.356), 0.059, True, True)
    b("Beam", h.head, (6.532, 0.971, 1.669), (0.061, 0.537, 0.094), 0.023, True, True)
    if h.far:
        b("Stack", g, (4.324, 1.317, 2.691), (0.391, 0.371, 1.788), 0, True, True)
        return
    for y in (-0.894, 0, 0.894):
        pipe(
            "Mullion",
            p,
            [
                (6.414 - 0.107 * abs(y), y, 1.913),
                (6.456 - 0.128 * abs(y), y, 2.153),
                (5.892 - 0.112 * abs(y), y * 0.907, 3.109),
            ],
            0.049,
        )
    pipe("Blade", g, [(6.279, 0.072, 2.466), (6.223, 0.784, 2.467)], 0.022, True)
    pipe(
        "Wiper",
        g,
        [(6.45, 0.233, 1.952), (6.403, 0.304, 2.243), (6.254, 0.547, 2.467)],
        0.023,
        True,
    )
    pipe(
        "Cab grab",
        t,
        [
            (4.39, 1.354, 1.692),
            (4.39, 1.546, 1.801),
            (4.39, 1.436, 2.83),
            (4.39, 1.154, 2.964),
        ],
        0.029,
        True,
    )
    pipe(
        "Door post",
        p,
        [(5.252, 1.467, 1.888), (5.234, 1.443, 2.163), (5.108, 1.259, 3.107)],
        0.048,
        True,
    )
    b("Radiator", g, (6.532, 0, 1.643), (0.129, 1.201, 0.53), 0.053)
    for i in range(6):
        b("Slat", t, (6.597, 0, 1.449 + i * 0.074), (0.037, 1.088, 0.023), 0)
    for i in range(3):
        b(
            "Step",
            t,
            (4.945, 1.506, 1.321 + i * 0.154),
            (0.642, 0.213, 0.052),
            0.012,
            True,
        )
        b(
            "Amber",
            t,
            (6.547, 0.831 + i * 0.154, 1.534),
            (0.034, 0.101, 0.052),
            0.01,
            True,
        )
    b("Tow", g, (6.67, 0.719, 1.191), (0.111, 0.266, 0.246), 0.037, True)
    b("Bolt", t, (6.725, 0.719, 1.196), (0.036, 0.122, 0.073), 0, True)
    pipe(
        "Arm",
        g,
        [
            (5.675, 1.192, 2.362),
            (5.913, 1.624, 2.433),
            (5.842, 1.624, 2.852),
            (5.62, 1.176, 2.922),
        ],
        0.032,
        True,
    )
    b("Mirror", g, (5.885, 1.611, 2.629), (0.139, 0.186, 0.347), 0.041, True)
    # Air cleaner and exhaust stacks flank the driver.
    for s in (-1, 1):
        turned(
            h,
            "Air cleaner",
            g,
            (4.307, s * 1.368, 2.46),
            (0, 0, 1),
            [
                (-0.649, 0.163),
                (-0.48, 0.216),
                (0.411, 0.216),
                (0.552, 0.142),
                (0.872, 0.142),
            ],
            n=12,
        )
        for z in (2.037, 2.794, 3.29):
            turned(
                h,
                "Clamp ring",
                t,
                (4.307, s * 1.368, z),
                (0, 0, 1),
                [(-0.04, 0.224), (0.04, 0.224)],
                n=12,
            )
        turned(
            h,
            "Stack",
            g,
            (4.307, s * 1.368, 3.304),
            (0, 0, 1),
            [(0, 0.146), (0.19, 0.148), (0.283, 0.213)],
            n=12,
        )
        turned(
            h,
            "Intake",
            t,
            (4.307, s * 1.368, 3.574),
            (0, 0, 1),
            [(0, 0.228), (0.042, 0.221)],
            n=12,
        )
    b("Cooler", g, (4.901, 0, 3.342), (0.921, 1.525, 0.209), 0.078)
    for i in range(7):
        b("Fin", t, (4.571 + i * 0.109, 0, 3.446), (0.042, 1.392, 0.041), 0)
    for y in (0.316, 0.671, 1.019):
        b("Amber", t, (5.959, y, 3.162), (0.139, 0.177, 0.074), 0.016, True)


def underframe(h, shop):
    if h.far:
        return
    b, pipe = shop.block, shop.pipe
    t, g, p = h.trim, h.glass, h.paint
    for x in (-5.41, 5.41):
        for s in (-1, 1):
            # Tangential inlet shroud and concentric ceramic exhaust.
            turned(
                h,
                "Rotor",
                g,
                (x, 0.848 * s, 0.186),
                (0, 0, 1),
                [(-0.181, 0.621), (-0.118, 0.769), (0.029, 0.783), (0.12, 0.701)],
                n=16,
            )
            turned(
                h,
                "Lift exhaust",
                h.lift,
                (x, 0.848 * s, 0.041),
                (0, 0, 1),
                [(-0.041, 0.529), (0.056, 0.551)],
                n=16,
            )
            turned(
                h,
                "Rotor cap",
                p,
                (x, 0.848 * s, 0.034),
                (0, 0, 1),
                [(-0.034, 0.229), (0.092, 0.373)],
                n=12,
            )
        pipe(
            "Guard",
            p,
            [
                (x - 0.93, 1.46, 0.533),
                (x - 0.638, 1.681, 0.298),
                (x + 0.691, 1.681, 0.298),
                (x + 0.918, 1.46, 0.553),
            ],
            0.047,
            True,
        )
    for x in (-3.45, -1.724, 0, 1.724, 3.45):
        # Gussets carry the lashing rail down to the spine.
        for d in (-1, 1):
            b(
                "Brace",
                t,
                (x + d * 0.281, 1.649, 0.933),
                (0.616, 0.085, 0.057),
                0,
                True,
                rotation=Matrix.Rotation(-d * 0.436, 3, "Y"),
            )
        pipe(
            "Loop",
            g,
            [
                (x - 0.11, 1.617, 1.171),
                (x - 0.09, 1.685, 1.352),
                (x + 0.09, 1.685, 1.352),
                (x + 0.11, 1.617, 1.171),
            ],
            0.026,
            True,
        )
    for i in range(3):
        b(
            "Lamp guard",
            g,
            (-6.537, 1.421, 1.274 + 0.217 * i),
            (0.049, 0.243, 0.038),
            0,
            True,
        )
    pipe(
        "Rear guard",
        t,
        [
            (-6.459, 1.29, 1.02),
            (-6.52, 1.277, 1.928),
            (-6.424, 1.283, 2.007),
            (-6.211, 1.283, 2.007),
            (-6.173, 1.294, 1.504),
        ],
        0.042,
        True,
    )
    b("Winch mount", p, (-6.187, 0, 1.605), (0.399, 1.553, 0.412), 0.051)
    turned(h, "Drum", g, (-6.211, 0, 1.827), (0, 1, 0), [(-0.65, 0.236), (0.65, 0.236)])
    for y in (-0.59, -0.303, 0, 0.303, 0.59):
        turned(
            h,
            "Flange",
            t,
            (-6.211, y, 1.827),
            (0, 1, 0),
            [(-0.034, 0.274), (0.034, 0.274)],
            n=12,
        )
    for y in (-1.119, -0.472, 0.472, 1.119):
        b("Track", g, (-0.95, y, 1.268), (9.824, 0.071, 0.025), 0)


def deck(h):
    shop = Fittings(h)
    b = shop.block
    p, t, g = h.paint, h.trim, h.glass
    b("Deck", p, (-0.055, 0, 1.027), (12.817, 3.29, 0.486), 0.081, major=True)
    b("Keel plate", g, (-0.056, 0, 0.792), (12.447, 2.897, 0.169), 0.054, major=True)
    for x in (-5.41, 5.41):
        if h.far:
            b("Duct", g, (x, 0.852, 0.571), (2.209, 1.592, 0.868), 0.193, True, True)
            b(
                "Thrust",
                h.lift,
                (x, 0.852, 0.135),
                (2.23, 1.621, 0.245),
                0.108,
                True,
                True,
            )
        else:
            for side in (-1, 1):
                turned(
                    h,
                    "Duct",
                    g,
                    (x, 0.852 * side, 0.516),
                    (0, 0, 1),
                    [(-0.34, 0.704), (-0.181, 0.793), (0.196, 0.819), (0.421, 0.706)],
                    n=20,
                )
                # The ceramic skirt hides the downward-facing exhaust in pursuit.
                turned(
                    h,
                    "Ion ribbon",
                    h.lift,
                    (x, 0.852 * side, 0.209),
                    (0, 0, 1),
                    [(-0.071, 0.792), (-0.048, 0.821), (0.071, 0.826)],
                    n=20,
                )
                turned(
                    h,
                    "Hub ring",
                    p,
                    (x, 0.852 * side, 0.365),
                    (0, 0, 1),
                    [(-0.093, 0.816), (0.085, 0.836)],
                    n=20,
                )
                turned(
                    h,
                    "Rim",
                    t,
                    (x, 0.852 * side, 0.526),
                    (0, 0, 1),
                    [(-0.045, 0.816), (0.025, 0.821)],
                    n=20,
                )
        for i in range(5):
            b(
                "Cooling vane",
                t,
                (x - 0.598 + 0.299 * i, 1.646 - 0.079 * (i - 2) ** 2, 0.541),
                (0.103, 0.145, 0.416),
                0.023,
                True,
            )
    b("Rail", g, (-0.11, 1.623, 1.038), (12.618, 0.133, 0.21), 0.025, True, True)
    for x in (-5.252, -3.501, -1.75, 0, 1.75, 3.501, 5.252):
        b("Marker", h.tail, (x, 1.692, 1.05), (0.202, 0.033, 0.068), 0.014, True)
        b("Tie point", t, (x, 1.571, 1.221), (0.287, 0.213, 0.145), 0.037, True)
    for x in (-3.672, -1.839, 0, 1.839, 3.672):
        b("Belly plate", p, (x, 0, 0.712), (1.747, 2.011, 0.092), 0.023)
        b("Latch", t, (x, 0.827, 0.663), (0.262, 0.113, 0.031), 0.01, True)
    b("Conduit", g, (0, 1.251, 0.702), (9.061, 0.134, 0.131), 0.042, True)
    b("Rear sill", g, (-6.436, 0, 0.905), (0.348, 3.301, 0.475), 0.061, major=True)
    b("Towing plate", t, (-6.607, 0, 0.896), (0.067, 0.77, 0.298), 0.023)
    b("Recess", g, (-6.64, 0, 0.886), (0.042, 0.452, 0.143), 0.011)
    for i in range(4):
        b(
            "Stripe",
            t,
            (-6.607, 0.607 + 0.174 * i, 0.915),
            (0.036, 0.093, 0.37),
            0.009,
            True,
            rotation=Matrix.Rotation(0.402, 3, "X"),
        )
    b(
        "Light housing",
        p,
        (-6.273, 1.414, 1.291),
        (0.421, 0.338, 1.36),
        0.07,
        True,
        True,
    )
    b("Brake", h.tail, (-6.492, 1.413, 1.507), (0.071, 0.192, 0.712), 0.024, True, True)
    b("Backstop", g, (-6.181, 0, 1.447), (0.19, 2.871, 0.277), 0.045, major=True)
    tractor(h, shop)
    underframe(h, shop)


def flour(h):
    b = Fittings(h).block
    g, t = h.glass, h.trim
    for x in (-3.467, -0.997, 1.473):
        c = (x, 0, 1.73)
        turned(
            h,
            "Canvas",
            t,
            c,
            (0, 0, 1),
            [(-0.323, 0.759), (0.113, 1.131), (1.432, 1.124), (1.781, 0.777)],
            True,
            24,
        )
        for z in (0.113, 1.39):
            turned(
                h,
                "Clamp ring",
                g,
                c,
                (0, 0, 1),
                [(z - 0.061, 1.158), (z + 0.061, 1.158)],
                n=24,
            )
        turned(h, "Cap", h.paint, c, (0, 0, 1), [(1.73, 0.483), (1.939, 0.463)], True)
        for y in (-0.735, 0.735):
            b("Saddle foot", g, (x, y, 1.602), (1.578, 0.351, 0.411), 0.052, major=True)
        b("Stripe", t, (x, 1.115, 2.603), (0.686, 0.074, 0.247), 0.02, True)
    b("Header", g, (-1, 1.268, 1.647), (7.817, 0.142, 0.149), 0.049, True, True)
    for x in (-3.467, -0.997, 1.473):
        b("Valve", h.paint, (x, 1.178, 1.653), (0.194, 0.55, 0.218), 0.04, True, True)


def melons(h):
    b = Fittings(h).block
    for x in (-4.567, -2.177, 0.213, 2.603):
        b("Bin", h.glass, (x, 0, 1.702), (2.287, 2.725, 0.556), 0.06, major=True)
        for z in (1.798, 2.117, 2.436):
            b("Stave", h.trim, (x, 1.323, z), (2.279, 0.132, 0.226), 0.026, True, True)
            b("Stave", h.trim, (x - 1.081, 0, z), (0.134, 2.721, 0.226), 0.021)
        for dx in (-1.038, 1.038):
            b(
                "Post",
                h.glass,
                (x + dx, 1.377, 2.047),
                (0.141, 0.116, 1.262),
                0.024,
                True,
                True,
            )
        if h.far:
            b("Melon", h.trim, (x, 0, 2.32), (2.217, 2.613, 1.602), major=True)
            continue
        for i in range(3):
            for j in range(4):
                c = (
                    x + (i - 1) * 0.68,
                    (j - 1.5) * 0.635,
                    2.302 + 0.021 * sin(i + 3 * j + x),
                )
                turned(
                    h,
                    "Melon" if (j + i) % 3 else "Rind",
                    h.trim,
                    c,
                    (0, 0, 1),
                    [(-0.422, 0.17), (-0.126, 0.312), (0.181, 0.321), (0.417, 0.133)],
                    n=8,
                )
        for i in range(2):
            for j in range(3):
                c = (
                    x + (i - 0.5) * 0.666,
                    (j - 1) * 0.64,
                    2.776 + 0.023 * cos(i + j + x),
                )
                turned(
                    h,
                    "Melon" if (i + j) % 2 else "Rind",
                    h.trim,
                    c,
                    (0, 0, 1),
                    [(-0.391, 0.189), (-0.186, 0.321), (0.151, 0.319), (0.385, 0.101)],
                    n=8,
                )
        for dx in (-0.719, 0.719):
            b("Webbing", h.glass, (x + dx, 0, 3.026), (0.066, 2.206, 0.079), 0.018)
            Fittings(h).bar(
                "Webbing",
                h.glass,
                (x + dx, 1.081, 3.026),
                (x + dx, 1.342, 2.429),
                0.066,
                True,
            )


def coils(h):
    """Three hollow lift coils, wound across the bed and chocked at the base."""
    b = Fittings(h).block
    for x in (-4.071, -0.968, 2.135):
        b("Cradle", h.glass, (x, 0, 1.611), (2.368, 2.761, 0.391), 0.055, major=True)
        for y, width, r, inner, name in [
            (0, 1.846, 1.149, 0.624, "Copper"),
            (-0.986, 0.221, 1.213, 0.563, "Clamp ring"),
            (0.986, 0.221, 1.213, 0.563, "Clamp ring"),
        ]:
            n = 9 if h.far else 28
            rings = [
                (y - width / 2, inner),
                (y - width / 2, r),
                (y + width / 2, r),
                (y + width / 2, inner),
            ]
            pts = [
                (x + radius * cos(i * tau / n), yc, 2.688 + radius * sin(i * tau / n))
                for yc, radius in rings
                for i in range(n)
            ]
            faces = [
                (
                    j * n + i,
                    j * n + (i + 1) % n,
                    ((j + 1) % 4) * n + (i + 1) % n,
                    ((j + 1) % 4) * n + i,
                )
                for i in range(n)
                for j in range(4)
            ]
            h.mesh(name, h.trim, pts, faces, False)
        for dx in (-0.939, 0.939):
            b(
                "Chock",
                h.paint,
                (x + dx, 0, 1.827),
                (0.312, 2.511, 0.71),
                0.045,
                rotation=Matrix.Rotation(-0.51 if dx > 0 else 0.51, 3, "Y"),
            )
        for j in range(8):
            a = tau * j / 8
            b(
                "Bolt",
                h.glass,
                (x + 0.878 * cos(a), 1.1, 2.688 + 0.878 * sin(a)),
                (0.125, 0.083, 0.125),
                0.019,
                True,
            )
        for y in (-0.614, 0, 0.614):
            b("Collar", h.glass, (x, y, 3.819), (1.019, 0.099, 0.061), 0.014)


def cash(h):
    b = Fittings(h).block
    p, t, g = h.paint, h.trim, h.glass
    b("Vault", t, (-0.984, 0, 2.466), (9.452, 2.783, 2.127), 0.224, major=True)
    for x in (-5.344, -3.166, -0.984, 1.198, 3.376):
        b("Rib", g, (x, 0, 2.475), (0.226, 2.925, 2.251), 0.091, major=True)
        for z in (1.81, 3.108):
            b("Stud", t, (x, 1.471, z), (0.131, 0.061, 0.126), 0.013, True)
    for j in range(4):
        x = -4.258 + 2.182 * j
        b("Plate", p, (x, 1.393, 2.466), (1.886, 0.127, 1.44), 0.055, True)
        b("Border", t, (x, 1.46, 2.922), (1.741, 0.021, 0.064), 0.008, True)
        b("Seal", g, (x, 1.466, 2.056), (0.426, 0.062, 0.16), 0.012, True)
    turned(
        h,
        "Vault rim",
        g,
        (-5.643, 0, 2.467),
        (1, 0, 0),
        [(-0.163, 0.973), (0.08, 0.973)],
        True,
        24,
    )
    turned(
        h,
        "Border",
        t,
        (-5.77, 0, 2.467),
        (1, 0, 0),
        [(-0.079, 0.851), (0.04, 0.851)],
        n=24,
    )
    turned(
        h,
        "Vault",
        t,
        (-5.82, 0, 2.467),
        (1, 0, 0),
        [(-0.057, 0.76), (0.037, 0.76)],
        n=24,
    )
    for i in range(3):
        b(
            "Lock bar",
            g,
            (-5.889, 0, 2.467),
            (0.053, 1.348, 0.085),
            0.016,
            rotation=Matrix.Rotation(pi * i / 3, 3, "X"),
        )
    turned(
        h, "Boss", p, (-5.924, 0, 2.467), (1, 0, 0), [(-0.071, 0.247), (0.105, 0.244)]
    )


def billboard(h):
    b = Fittings(h).block
    g, t = h.glass, h.trim
    c = (-0.997, 0, 2.661)
    turned(h, "Print", t, c, (1, 0, 0), [(-4.16, 1.111), (4.16, 1.111)], True, 32)
    turned(h, "Spindle", g, c, (1, 0, 0), [(-4.849, 0.297), (4.849, 0.297)], True)
    for x in (-5.476, 3.482):
        b("Yoke", h.paint, (x, 0, 2.134), (0.33, 1.498, 1.445), 0.066, major=True)
        turned(
            h,
            "Clamp ring",
            t,
            (x, 0, 2.661),
            (1, 0, 0),
            [(-0.226, 0.504), (0.226, 0.504)],
            True,
            24,
        )
    for x in (-5.143, 3.149):
        turned(
            h,
            "Backing",
            t,
            (x, 0, 2.661),
            (1, 0, 0),
            [(-0.038, 1.107), (0.038, 1.107)],
            n=32,
        )
    for x in (-4.588, -2.59, 1.51, 2.587):
        turned(
            h,
            "Strap",
            g,
            (x, 0, 2.661),
            (1, 0, 0),
            [(-0.068, 1.128), (0.068, 1.128)],
            True,
            32,
        )
    for i in range(4):
        x = -2.16 + i * 0.34
        turned(
            h,
            "Backing",
            t,
            (x, 0, 2.661),
            (1, 0, 0),
            [(-0.091, 1.118), (0.091, 1.118)],
            n=32,
        )
    b("Lower bar", g, (-0.997, 1.014, 2.147), (8.277, 0.174, 0.149), 0.031, True)


def servers(h):
    b = Fittings(h).block
    t, g = h.trim, h.glass
    for j in range(5):
        x = -4.813 + 1.911 * j
        b("Server", t, (x, 0, 2.534), (1.821, 2.458, 2.238), 0.107, major=True)
        b("Coolant", t, (x, 0, 3.604), (1.683, 2.538, 0.153), 0.029, major=True)
        for i in range(7):
            z = 1.799 + i * 0.244
            b("Grating", t, (x, 1.237, z), (1.469, 0.064, 0.167), 0.021, True)
            if i % 2 == 0:
                b(
                    "Status",
                    h.lift,
                    (x - 0.537, 1.272, z),
                    (0.217, 0.025, 0.033),
                    0.009,
                    True,
                )
        b("Condenser", g, (x, 0, 3.727), (1.223, 1.927, 0.128), 0.036)
        for y in (-0.486, 0.486):
            turned(
                h,
                "Fan rim",
                t,
                (x, y, 3.777),
                (0, 0, 1),
                [(-0.043, 0.428), (0.052, 0.428)],
            )
            turned(h, "Fan", g, (x, y, 3.805), (0, 0, 1), [(0, 0.359), (0.057, 0.359)])
    b("Coolant", t, (-1, 1.322, 1.612), (9.712, 0.149, 0.147), 0.049, True, True)
    for x in (-5.647, -3.846, -1.935, -0.024, 1.887, 3.68):
        b("Feed", g, (x, 1.284, 2.44), (0.159, 0.166, 2.024), 0.026, True, True)
    for z in (1.915, 2.321, 2.727, 3.133):
        b("Coupling", t, (-5.753, 0, z), (0.104, 1.812, 0.193), 0.028)


def coach(h, sign, name, mat, rows, major=True):
    """Sweep a flared cross section around a curved observation platform.
    Rows give height, half-width and distance from the coupling to the nose."""
    if h.far and not major:
        return
    n = 4 if h.far else 16
    verts = []
    # Closely spaced stations on the flanks support the damaged car's creases.
    stations = (
        [0.72, 4.65, 5.56]
        if h.far
        else [0.72, 1.02, 1.86, 2.44, 3.1, 3.72, 4.26, 4.73, 5.09, 5.4, 5.56]
    )
    for z, w, l in rows:
        xy = [(0.526, -w * 0.75)] + [(u, -w) for u in stations]
        xy += [
            (5.56 + (l - 5.56) * sin(pi * i / n), -w * cos(pi * i / n))
            for i in range(1, n)
        ]
        xy += [(u, w) for u in reversed(stations)] + [(0.526, w * 0.75)]
        verts.extend((sign * u, y, z) for u, y in xy)
    count = len(xy)
    faces = [
        (
            k * count + i,
            k * count + (i + 1) % count,
            (k + 1) * count + (i + 1) % count,
            (k + 1) * count + i,
        )
        for k in range(len(rows) - 1)
        for i in range(count)
    ]
    faces.extend([tuple(range(count)), tuple(range(len(verts) - count, len(verts)))])
    h.mesh(name, mat, verts, faces, True)


def meridian(h):
    shop = Fittings(h)
    b, pipe = shop.block, shop.pipe
    p, t, g = h.paint, h.trim, h.glass
    b("Gangway", g, (0, 0, 1.523), (1.493, 2.103, 2.391), 0.116, major=True)
    for j in range(6):
        b("Bellows", g, (-0.458 + j * 0.184, 0, 1.57), (0.089, 2.352, 2.463), 0.036)
    for sign in (1, -1):
        x = sign * 3.49
        coach(
            h,
            sign,
            "Lower saloon",
            p,
            [
                (0.206, 1.04, 6.237),
                (0.435, 1.319, 6.589),
                (0.731, 1.398, 6.779),
                (1.224, 1.415, 6.762),
                (1.391, 1.342, 6.693),
            ],
        )
        coach(
            h,
            sign,
            "Saloon glass",
            g,
            [
                (1.291, 1.344, 6.659),
                (1.633, 1.367, 6.681),
                (2.371, 1.306, 6.471),
                (2.547, 1.25, 6.425),
            ],
        )
        coach(
            h,
            sign,
            "Cornice",
            t,
            [(2.407, 1.295, 6.433), (2.503, 1.444, 6.712), (2.658, 1.462, 6.76)],
        )
        coach(
            h,
            sign,
            "Roof cap",
            p,
            [
                (2.609, 1.483, 6.775),
                (2.701, 1.473, 6.779),
                (2.836, 1.236, 6.544),
                (2.947, 0.759, 6.124),
            ],
        )
        coach(
            h, sign, "Brass", t, [(1.252, 1.432, 6.787), (1.317, 1.429, 6.758)], False
        )
        coach(h, sign, "Bumper", g, [(0.442, 1.37, 6.69), (0.618, 1.453, 6.852)], False)
        coach(h, sign, "Brass", t, [(0.634, 1.399, 6.77), (0.669, 1.414, 6.787)], False)
        b("Undertray", g, (x, 0, 0.301), (5.61, 2.209, 0.359), 0.112, major=True)
        b("Lift", h.lift, (x, 0.874, 0.114), (4.56, 0.281, 0.228), 0.057, True, True)
        # Directional centre lantern, flanked by smaller marker lights.
        lens = h.head if sign > 0 else h.tail
        turned(
            h,
            "Lamp shell",
            g,
            (6.716 * sign, 0, 0.96),
            (sign, 0, 0),
            [(-0.121, 0.291), (0.117, 0.281), (0.161, 0.237)],
            True,
            16,
        )
        turned(
            h,
            "Brass",
            t,
            (6.849 * sign, 0, 0.96),
            (sign, 0, 0),
            [(0, 0.25), (0.046, 0.24)],
            n=20,
        )
        turned(
            h,
            "Lamp",
            lens,
            (6.871 * sign, 0, 0.96),
            (sign, 0, 0),
            [(-0.061, 0.207), (0.033, 0.191), (0.074, 0.123)],
            True,
            16,
        )
        b(
            "Route panel",
            g,
            (6.654 * sign, 0, 2.565),
            (0.264, 1.101, 0.281),
            0.081,
            major=True,
        )
        for dx in (-1.791, 1.791):
            u = x + dx
            b("Truck base", g, (u, 0, 2.946), (1.422, 1.758, 0.177), 0.055, major=True)
            b("Brass", t, (u, 0.394, 3.565), (1.36, 0.222, 0.138), 0.029, True, True)
            for d in (-1, 1):
                shop.bar(
                    "Suspension",
                    p,
                    (u + 0.626 * d, 0.421, 2.941),
                    (u + 0.23 * d, 0.398, 3.637),
                    0.153,
                    True,
                    True,
                )
                for s in (-1, 1):
                    turned(
                        h,
                        "Wheel",
                        g,
                        (u + d * 0.438, s * 0.387, 3.62),
                        (0, s, 0),
                        [(-0.161, 0.267), (0.098, 0.267), (0.136, 0.289)],
                        False,
                        12,
                    )
                    turned(
                        h,
                        "Boss",
                        t,
                        (u + d * 0.438, s * 0.511, 3.62),
                        (0, s, 0),
                        [(-0.014, 0.169), (0.062, 0.135)],
                        False,
                        10,
                    )
                    turned(
                        h,
                        "Axle",
                        g,
                        (u + d * 0.438, s * 0.56, 3.62),
                        (0, s, 0),
                        [(-0.025, 0.081), (0.059, 0.073)],
                        False,
                        8,
                    )
            b(
                "Guide shoe",
                g,
                (u, 0.342, 3.761),
                (1.203, 0.167, 0.292),
                0.054,
                True,
                True,
            )
            for z in (3.087, 3.18, 3.273):
                b("Spring", t, (u, 0.477, z), (0.901, 0.139, 0.051), 0, True)
        if h.far:
            continue
        for i in range(5):
            if broken and sign < 0:
                continue
            b(
                "Insulator",
                g,
                (x + (i - 2) * 0.298, 0, 2.976),
                (0.131, 1.464, 0.32),
                0.037,
            )
        pipe(
            "Power lead",
            g,
            [
                (sign * 1.752, 0.699, 2.968),
                (sign * 2.273, 1.127, 2.916),
                (sign * 4.683, 1.127, 2.916),
                (sign * 5.335, 0.71, 2.968),
            ],
            0.044,
            True,
        )
        # Three tall windows with radiused transoms and a pair of double doors.
        for i in range(4):
            u = sign * (1.759 + 0.881 * i)
            b("Stanchion", p, (u, 1.345, 1.902), (0.094, 0.103, 1.221), 0.014, True)
            b("Brass", t, (u, 1.397, 2.339), (0.133, 0.036, 0.116), 0, True)
        for i in range(3):
            u = sign * (2.199 + 0.881 * i)
            pipe(
                "Brass",
                t,
                [
                    (u - 0.414, 1.357, 1.311),
                    (u - 0.407, 1.343, 2.204),
                    (u - 0.299, 1.343, 2.323),
                    (u + 0.294, 1.343, 2.323),
                    (u + 0.406, 1.343, 2.211),
                    (u + 0.411, 1.357, 1.311),
                ],
                0.024,
                True,
                5,
            )
            b("Transom", t, (u, 1.341, 2.082), (0.836, 0.061, 0.049), 0, True)
            b("Inset", g, (u, 1.407, 0.942), (0.746, 0.04, 0.422), 0, True)
            b("Panel enamel", p, (u, 1.424, 0.942), (0.693, 0.028, 0.362), 0, True)
        for u in (1.191 * sign, 4.977 * sign):
            b("Door recess", g, (u, 1.386, 1.329), (1.029, 0.122, 2.236), 0.035, True)
            for d in (-0.24, 0.24):
                b(
                    "Door enamel",
                    p,
                    (u + d, 1.451, 0.79),
                    (0.441, 0.053, 0.994),
                    0.017,
                    True,
                )
                b(
                    "Saloon glass",
                    g,
                    (u + d, 1.454, 1.869),
                    (0.393, 0.04, 0.931),
                    0.015,
                    True,
                )
                pipe(
                    "Handle",
                    t,
                    [
                        (u + d, 1.451, 0.91),
                        (u + d, 1.512, 0.961),
                        (u + d, 1.512, 1.263),
                        (u + d, 1.451, 1.313),
                    ],
                    0.022,
                    True,
                    5,
                )
            b("Brass", t, (u, 1.463, 1.373), (0.037, 0.048, 2.147), 0.01, True)
            b("Step", g, (u, 1.367, 0.223), (1.109, 0.317, 0.137), 0.041, True)
            b("Brass", t, (u, 1.516, 0.266), (1.077, 0.052, 0.046), 0, True)
        # Windshield ribs follow the curved nose instead of crossing the glass.
        for a in (0.32, 0.89, 1.385):
            pipe(
                "Pilot rib",
                p,
                [
                    (sign * (5.56 + length * cos(a)), w * sin(a), z)
                    for z, w, length in [
                        (1.259, 1.392, 1.184),
                        (1.633, 1.379, 1.125),
                        (2.382, 1.317, 0.923),
                        (2.516, 1.37, 0.976),
                    ]
                ],
                0.048,
                True,
            )
        pipe(
            "Blade",
            g,
            [(sign * 6.618, 0.043, 1.884), (sign * 6.567, 0.367, 1.884)],
            0.024,
            True,
        )
        pipe(
            "Wiper",
            g,
            [
                (sign * 6.707, 0.281, 1.274),
                (sign * 6.659, 0.251, 1.592),
                (sign * 6.601, 0.237, 1.884),
            ],
            0.024,
            True,
        )
        b(
            "Marker",
            lens,
            (6.494 * sign, 0.887, 0.912),
            (0.146, 0.224, 0.109),
            0.027,
            True,
        )
        b("Coupler", g, (6.634 * sign, 0, 0.342), (0.579, 0.493, 0.227), 0.042)
        b("Socket", t, (6.919 * sign, 0, 0.344), (0.093, 0.296, 0.142), 0.017)
        pipe(
            "Rail",
            t,
            [
                (sign * 5.561, 1.38, 0.852),
                (sign * 5.914, 1.437, 0.871),
                (sign * 6.341, 1.216, 0.856),
                (sign * 6.476, 0.971, 0.869),
            ],
            0.041,
            True,
        )
        for u in (2.101, 3.098, 4.001):
            b(
                "Lift housing",
                g,
                (u * sign, 1.114, 0.317),
                (0.823, 0.286, 0.362),
                0.059,
                True,
            )
            for j in range(3):
                b(
                    "Cooling vane",
                    t,
                    (u * sign + 0.184 * (j - 1), 1.255, 0.312),
                    (0.061, 0.061, 0.221),
                    0,
                    True,
                )
        b("Display rim", t, (6.781 * sign, 0, 2.573), (0.045, 1.019, 0.229), 0)
        b("Route display", g, (6.807 * sign, 0, 2.571), (0.033, 0.934, 0.16), 0)

        # Inset door panels, brass tread nosings and platform grab rails.
        for u in (1.191 * sign, 4.977 * sign):
            for d in (-0.24, 0.24):
                b("Frame", g, (u + d, 1.481, 0.648), (0.317, 0.026, 0.522), 0, True)
                b(
                    "Inset enamel",
                    p,
                    (u + d, 1.495, 0.65),
                    (0.271, 0.016, 0.464),
                    0,
                    True,
                )
                b(
                    "Transom",
                    t,
                    (u + d, 1.472, 2.131),
                    (0.421, 0.095 if broken else 0.03, 0.038),
                    0,
                    True,
                )
                b("Shoe", t, (u + d, 1.477, 0.346), (0.428, 0.035, 0.087), 0, True)
            pipe(
                "Handle",
                t,
                [
                    (u - 0.483, 1.423, 0.721),
                    (u - 0.483, 1.523, 0.833),
                    (u - 0.483, 1.523, 1.888),
                    (u - 0.483, 1.436, 1.992),
                ],
                0.026,
                True,
            )
        for j in range(7):
            b(
                "Brass",
                t,
                (sign * (1.994 + j * 0.366), 1.421, 1.209),
                (0.034, 0.105 if broken else 0.027, 0.039),
                0,
                True,
            )
        for u in (x - 1.791, x + 1.791):
            # Hoses and copper spring packs on the overhead carriage.
            pipe(
                "Air hose",
                g,
                [
                    (u - 0.53, 0.419, 3.587),
                    (u - 0.732, 0.552, 3.389),
                    (u - 0.61, 0.641, 3.113),
                    (u - 0.338, 0.611, 2.986),
                ],
                0.031,
                True,
            )
            turned(
                h,
                "Pivot",
                t,
                (u, 0, 3.056),
                (0, 0, 1),
                [(-0.06, 0.304), (0.294, 0.284)],
                n=10,
            )
            for d in (-1, 1):
                b(
                    "Spring clip",
                    g,
                    (u + d * 0.246, 0.558, 3.202),
                    (0.089, 0.112, 0.313),
                    0,
                    True,
                )
            b("Flange", t, (u, 0.351, 3.833), (1.047, 0.207, 0.08), 0, True)
        pipe(
            "Air hose",
            g,
            [
                (sign * 6.521, 0.273, 0.479),
                (sign * 6.648, 0.387, 0.21),
                (sign * 6.408, 0.648, 0.163),
                (sign * 6.123, 0.687, 0.335),
            ],
            0.046,
            True,
        )
        pipe(
            "Brass",
            t,
            [
                (sign * 6.568, 0.562, 1.238),
                (sign * 6.806, 0.346, 1.231),
                (sign * 6.871, 0, 1.282),
                (sign * 6.806, -0.346, 1.231),
                (sign * 6.568, -0.562, 1.238),
            ],
            0.028,
        )
        for j in range(3):
            b(
                "Intake",
                g,
                (sign * 6.618, 0.621, 0.827 + j * 0.081),
                (0.092, 0.287, 0.038),
                0,
                True,
                rotation=Matrix.Rotation(0.429 * sign, 3, "Z"),
            )
        for j in range(4):
            b(
                "Rib",
                g,
                (sign * (2.306 + j * 0.516), 0.719, 2.939),
                (0.042, 0.642, 0.078),
                0,
                True,
            )
        if not broken:
            # Amber clerestory panes above the dark saloon windows.
            for j in (0, 1, 2):
                u = sign * (2.199 + 0.881 * j)
                b("Transom light", t, (u, 1.331, 2.181), (0.69, 0.018, 0.116), 0, True)
        elif sign < 0:
            pipe(
                "Loose cable",
                g,
                [
                    (-5.419, 1.13, 2.832),
                    (-5.854, 1.437, 2.787),
                    (-5.982, 1.462, 2.244),
                    (-5.661, 1.494, 1.343),
                    (-5.783, 1.513, 0.786),
                ],
                0.029,
            )
            for j in range(3):
                shop.bar(
                    "Splint",
                    t,
                    (-2.953, -1.313, 1.457 + j * 0.2),
                    (-1.978, -1.373, 1.633 + j * 0.24),
                    0.094,
                )
    if broken:
        b(
            "Patch plate",
            t,
            (-3.594, 1.403, 1.773),
            (1.087, 0.095, 1.097),
            0.023,
            major=True,
            rotation=Matrix.Rotation(0.138, 3, "Y"),
        )
        shop.bar(
            "Strut", g, (-4.901, 1.417, 0.648), (-2.871, 1.42, 2.588), 0.118, major=True
        )
        shop.bar("Strut", g, (-4.519, 1.438, 2.472), (-2.83, 1.437, 1.163), 0.087)
        for i in range(3):
            shop.bar(
                "Loose pipe",
                g,
                (-5.9 + i * 0.27, -1.316, 0.518),
                (-5.62 + i * 0.3, -1.358, 0.066),
                0.051,
            )
        for j in range(3):
            b(
                "Patch plate",
                t,
                (2.341 + j * 0.91, -1.376, 1.816),
                (0.782, 0.107, 0.67),
                0.019,
                rotation=Matrix.Rotation(0.12 * (-1) ** j, 3, "Y"),
            )


def wreck(h):
    from math import exp

    for mat in (h.head, h.tail, h.lift):
        inputs = surface(mat)
        inputs["Emission Strength"].default_value = 0
        inputs["Base Color"].default_value = (0.031, 0.028, 0.024, 1)
    if not h.far:
        weather(
            [
                (-4.77, 1.37, 0.877, 0.65, 0.556, 0.664, 0.393),
                (3.423, -1.395, 0.904, 0.72, 0.463, 0.532, 0.239),
            ],
            {
                "Lower saloon": 0.598,
                "Cornice": 2.562,
                "Patch plate": 1.444,
                "Door enamel": 0.381,
                "Undertray": 0.179,
                "Roof cap": 2.741,
                "Hanger": 3.397,
            },
            [(x, 1.346, 0.873) for x in (-6, -4.8, -2.238, 1.818, 3.548, 5.733)],
        )
    # Buckle the rear car and fold the rear suspension into its roof.
    for o in bpy.context.scene.objects:
        for v in o.data.vertices:
            x, _, z = v.co
            crush = exp(-(((x + 5.43) / 1.268) ** 2))
            v.co.z -= crush * max(0, z - 1.052) * 0.266
            v.co.y += crush * (z - 1.5) * 0.142
            v.co.x += crush * max(z - 2.72, 0) * 0.272
        o.data.update()


def secure(h):
    """Payload-specific fittings. Their geometry travels with the removable pallet."""
    if h.far:
        return
    shop = Fittings(h)
    b, pipe = shop.block, shop.pipe
    p, t, g = h.paint, h.trim, h.glass
    if unit == "span_flour":
        # Manholes, pneumatic feed lines, service ladder and safety walk.
        for x in (-3.467, -0.997, 1.473):
            for z, r in [(2.061, 1.139), (2.915, 1.133), (3.573, 0.482)]:
                turned(
                    h, "Rim", t, (x, 0, z), (0, 0, 1), [(-0.023, r), (0.023, r)], n=24
                )
            turned(
                h,
                "Access lid",
                g,
                (x, 0, 3.668),
                (0, 0, 1),
                [(-0.041, 0.365), (0.049, 0.366)],
            )
            pipe(
                "Handle",
                t,
                [
                    (x - 0.156, 0, 3.713),
                    (x - 0.135, 0, 3.808),
                    (x + 0.135, 0, 3.808),
                    (x + 0.156, 0, 3.713),
                ],
            )
            pipe(
                "Air pipe",
                p,
                [
                    (x + 0.38, 0, 3.595),
                    (x + 0.576, 0, 3.612),
                    (x + 0.681, 0.687, 3.519),
                    (x + 0.711, 1.178, 3.141),
                    (x + 0.684, 1.228, 1.682),
                ],
                0.053,
                True,
            )
            for dx in (-0.599, 0.599):
                pipe(
                    "Tank strap",
                    g,
                    [
                        (x + dx, 0.677, 3.347),
                        (x + dx, 0.961, 3.145),
                        (x + dx, 0.982, 1.814),
                        (x + dx, 0.784, 1.463),
                    ],
                    0.04,
                    True,
                )
            turned(
                h,
                "Valve wheel",
                t,
                (x, 1.449, 1.694),
                (0, 1, 0),
                [(-0.065, 0.129), (0.019, 0.133)],
                n=12,
            )
        for s in (-1, 1):
            pipe(
                "Ladder rail",
                t,
                [
                    (-4.83, 0.337 * s, 1.453),
                    (-4.83, 0.337 * s, 3.228),
                    (-4.533, 0.337 * s, 3.459),
                    (-4.011, 0.337 * s, 3.45),
                ],
                0.047,
            )
        for j in range(7):
            b("Rung", g, (-4.83, 0, 1.596 + 0.259 * j), (0.083, 0.721, 0.047), 0)
        b("Pump", p, (3.268, 0, 1.843), (0.872, 1.348, 0.814), 0.141)
        for y in (-0.456, 0, 0.456):
            turned(
                h,
                "Coupling",
                t,
                (3.261, y, 2.111),
                (0, 0, 1),
                [(0, 0.15), (0.341, 0.157)],
                n=10,
            )
        pipe(
            "Hose",
            g,
            [
                (3.251, 0.48, 2.312),
                (3.338, 0.992, 2.309),
                (3.313, 1.284, 2.09),
                (3.122, 1.284, 1.636),
                (2.719, 1.268, 1.643),
            ],
            0.076,
            True,
        )
    elif unit == "span_melons":
        for x in (-4.567, -2.177, 0.213, 2.603):
            for y in (-0.69, 0, 0.69):
                pipe(
                    "Webbing",
                    g,
                    [
                        (x - 1.091, y, 2.493),
                        (x - 0.836, y, 2.874),
                        (x - 0.419, y, 3.169),
                        (x + 0.368, y, 3.167),
                        (x + 0.899, y, 2.856),
                        (x + 1.086, y, 2.443),
                    ],
                    0.024,
                )
            for dx in (-1.038, 1.038):
                for z in (1.8, 2.434):
                    b("Bolt", t, (x + dx, 1.438, z), (0.072, 0.033, 0.074), 0, True)
            for dx in (-0.719, 0.719):
                b(
                    "Tie buckle",
                    t,
                    (x + dx, 1.374, 2.41),
                    (0.156, 0.058, 0.197),
                    0.017,
                    True,
                )
            b("Batch plate", t, (x, 1.393, 2.123), (0.625, 0.024, 0.171), 0, True)
            for j in range(4):
                b(
                    "Ink",
                    g,
                    (x - 0.158 + 0.087 * j, 1.407, 2.127),
                    (0.026 + 0.01 * (j % 2), 0.014, 0.097),
                    0,
                    True,
                )
            # Raised end boards and diagonal timber bracing.
            for z in (1.8, 2.12, 2.44):
                b("Stave", t, (x + 1.081, 0, z), (0.129, 2.666, 0.221), 0)
            shop.bar(
                "Stave", t, (x - 1.138, -1.144, 1.671), (x - 1.138, 1.147, 2.503), 0.123
            )
    elif unit == "span_coils":
        for x in (-4.071, -0.968, 2.135):
            for side in (-1, 1):
                # Thin open hoops leave a clear bore.
                for r in (0.641, 1.079):
                    pipe(
                        "Copper",
                        t,
                        [
                            (
                                x + r * cos(j * tau / 30),
                                side * 1.092,
                                2.688 + r * sin(j * tau / 30),
                            )
                            for j in range(31)
                        ],
                        0.028,
                        n=5,
                    )
            for y in (-0.771, -0.452, -0.179, 0.179, 0.452, 0.771):
                pipe(
                    "Winding",
                    t,
                    [
                        (
                            x + 1.147 * cos(j * pi / 18),
                            y,
                            2.688 + 1.147 * sin(j * pi / 18),
                        )
                        for j in range(19)
                    ],
                    0.021,
                    n=4,
                )
            for dx in (-1.019, 1.019):
                shop.bar(
                    "Stripe",
                    t,
                    (x + dx * 1.23, 1.15, 1.48),
                    (x + dx * 0.74, 1.062, 2.343),
                    0.099,
                    True,
                )
    elif unit == "span_billboard":
        for x in (-5.476, 3.482):
            for s in (-1, 1):
                shop.bar(
                    "Brace", t, (x, s * 1.303, 1.449), (x, s * 0.384, 2.752), 0.144
                )
                b("Bearing foot", g, (x, s * 1.147, 1.532), (0.588, 0.494, 0.19), 0.051)
        for x in (-5.162, 3.16):
            for r in (0.628, 0.778, 0.966):
                pipe(
                    "Paper edge",
                    t,
                    [
                        (
                            x + 0.028 * (1 if x > 0 else -1),
                            r * cos(j * tau / 36),
                            2.661 + r * sin(j * tau / 36),
                        )
                        for j in range(37)
                    ],
                    0.024,
                    n=4,
                )
        for x in (-4.588, -2.59, 1.51, 2.587):
            b("Cam lock", t, (x, 1.137, 2.641), (0.243, 0.112, 0.371), 0.038, True)
            b("Lock", g, (x, 1.208, 2.621), (0.163, 0.07, 0.189), 0.019, True)
            pipe(
                "Webbing",
                g,
                [(x, 0.643, 1.431), (x, 1.039, 1.722), (x, 1.154, 2.553)],
                0.044,
                True,
            )
        # A projecting tail of paper curls back under the clamp.
        for j in range(9):
            x = -4.225 + j * 0.795
            b("Clip", p, (x, 1.094, 2.147), (0.214, 0.092, 0.201), 0.024, True)
    elif unit == "span_cash":
        for i in range(4):
            x = -4.258 + 2.182 * i
            shop.shell(
                "Armour",
                p,
                [
                    (3.422, x, 0.992, 1.312),
                    (3.671, x, 0.836, 1.18),
                    (3.759, x, 0.53, 0.854),
                ],
                0.45,
            )
            for y in (-0.362, 0.362):
                b("Lock vent", g, (x, y, 3.753), (0.78, 0.089, 0.042), 0)
            for dx in (-0.731, 0.731):
                b("Latch", g, (x + dx, 1.458, 2.486), (0.117, 0.074, 0.639), 0, True)
                for z in (2.201, 2.75):
                    b("Bolt", t, (x + dx, 1.503, z), (0.075, 0.034, 0.071), 0, True)
        for j in range(12):
            a = tau * j / 12
            turned(
                h,
                "Bolt",
                g,
                (-5.849, 0.817 * cos(a), 2.467 + 0.817 * sin(a)),
                (1, 0, 0),
                [(-0.048, 0.049), (0.031, 0.051)],
                n=8,
            )
        for z in (1.927, 2.986):
            b("Hinge", t, (-5.784, 1.004, z), (0.251, 0.657, 0.149), 0.038)
            turned(
                h,
                "Pin",
                g,
                (-5.876, 1.183, z),
                (0, 0, 1),
                [(-0.178, 0.091), (0.179, 0.091)],
                n=10,
            )
        pipe(
            "Border",
            t,
            [
                (-6.018, 0.529 * cos(j * tau / 32), 2.467 + 0.529 * sin(j * tau / 32))
                for j in range(33)
            ],
            0.036,
        )
        for j in range(3):
            a = tau * j / 3
            shop.bar(
                "Border",
                t,
                (-6.018, 0, 2.467),
                (-6.018, 0.532 * cos(a), 2.467 + 0.532 * sin(a)),
                0.065,
            )
    elif unit == "span_servers":
        for j in range(5):
            x = -4.813 + 1.911 * j
            for y in (-0.486, 0.486):
                for i in range(6):
                    a = tau * i / 6
                    b(
                        "Blade rim",
                        t,
                        (x + 0.171 * cos(a), y + 0.171 * sin(a), 3.866),
                        (0.299, 0.113, 0.029),
                        0,
                        rotation=Matrix.Rotation(a + 0.39, 3, "Z"),
                    )
                turned(
                    h,
                    "Spindle",
                    g,
                    (x, y, 3.871),
                    (0, 0, 1),
                    [(-0.026, 0.092), (0.035, 0.094)],
                    n=10,
                )
            for dx in (-0.714, 0.714):
                pipe(
                    "Coolant",
                    t,
                    [
                        (x + dx, 1.322, 1.622),
                        (x + dx, 1.393, 2.745),
                        (x + dx, 1.306, 3.354),
                        (x + dx, 1.064, 3.592),
                    ],
                    0.044,
                    True,
                )
            for z in (1.879, 2.367, 2.855, 3.344):
                b("Label", t, (x + 0.391, 1.272, z), (0.271, 0.031, 0.053), 0, True)
        for i in range(4):
            z = 1.915 + 0.406 * i
            pipe(
                "Hose",
                g,
                [
                    (-5.789, 0.68, z),
                    (-5.866, 0.748, z - 0.106),
                    (-5.865, 0.47, z - 0.235),
                    (-5.795, 0.129, z - 0.143),
                    (-5.772, 0.115, z),
                ],
                0.033,
                True,
            )


def design(h):
    if tram:
        meridian(h)
    else:
        deck(h)
    if unit.startswith("span_"):
        before = set(bpy.context.scene.objects)
        b = Fittings(h).block
        b(
            "Pallet",
            h.glass,
            (-0.984, 0, 1.365),
            (9.867, 2.988, 0.223),
            0.041,
            major=True,
        )
        {
            "flour": flour,
            "melons": melons,
            "coils": coils,
            "cash": cash,
            "billboard": billboard,
            "servers": servers,
        }[unit[5:]](h)
        secure(h)
        payload = set(bpy.context.scene.objects) - before
    if broken and not h.far:
        sample_panels({"Door enamel": 1, "Patch plate": 2})
    finish(h, trim, palette)
    service_finish(h, unit)
    if broken:
        for obj in bpy.context.scene.objects:
            attr = obj.data.color_attributes.get("Finish")
            if attr:
                for point in attr.data:
                    r, g, b, _ = point.color
                    point.color = (
                        0.56 * r + 0.028,
                        0.58 * g + 0.023,
                        0.54 * b + 0.019,
                        1,
                    )
    finish_work(h, broken)
    if not tram:
        lamp = surface(h.lift)
        for key in ("Base Color", "Emission Color"):
            lamp[key].default_value = (0.064, 0.49, 0.41, 1)
        lamp["Emission Strength"].default_value = 3.4
    if broken:
        wreck(h)
    if unit.startswith("span_"):
        for obj in bpy.context.scene.objects:
            obj.select_set(obj in payload)
        suffix = "_simple" if h.far else ""
        bpy.ops.export_scene.gltf(
            filepath=str(OUT / ("load" + suffix + ".glb")), use_selection=True
        )


build(unit, design, paint, trim, (0.091, 0.332, 0.295), tall=True, preview=yard)
