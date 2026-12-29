"""Middles taxi firms. Run one directory at a time through run_build.py."""

import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT), str(ROOT / "civic"), str(ROOT / "police")]
from civic import Workshop
from finish import finish, surface
from highline import OUT, build
from patina import sample_panels, weather
from service import service_finish
from workshop_finish import finish_work, yard

unit = OUT.name
coach = unit.startswith("porterfield")
old = unit.endswith(("_jade", "_ochre"))
paint, trim = {
    "dart": ((0.52, 0.165, 0.048), (0.63, 0.562, 0.398)),
    "dart_jade": ((0.048, 0.213, 0.173), (0.45, 0.464, 0.39)),
    "porterfield": ((0.063, 0.138, 0.239), (0.618, 0.562, 0.426)),
    "porterfield_ochre": ((0.499, 0.304, 0.056), (0.157, 0.065, 0.038)),
}[unit]
steel = (0.296, 0.298, 0.267)
black = (0.017, 0.023, 0.026)


def shell(h):
    # Station positions give the coach a short bonnet and an upright rear hatch.
    if coach:
        tub = [
            (-2.68, 0.843, 0.95, 0.413),
            (-2.42, 0.829, 1.126, 0.518),
            (-1.73, 0.797, 1.148, 0.54),
            (1.45, 0.79, 1.142, 0.532),
            (2.29, 0.774, 1.07, 0.452),
            (2.62, 0.74, 0.896, 0.326),
        ]
        glass = [
            (-2.49, 1.426, 0.936, 0.224),
            (-2.212, 1.562, 1.009, 0.537),
            (-1.77, 1.583, 1.022, 0.572),
            (0.82, 1.57, 1.006, 0.557),
            (1.222, 1.543, 0.989, 0.473),
            (1.981, 1.241, 0.916, 0.097),
        ]
        roof = [
            (-2.36, 2.01, 0.84, 0.062),
            (-1.951, 2.099, 0.974, 0.122),
            (0.764, 2.097, 0.956, 0.126),
            (1.264, 1.991, 0.843, 0.059),
        ]
    else:
        tub = [
            (-2.51, 0.773, 0.781, 0.298),
            (-2.187, 0.792, 1.006, 0.434),
            (-1.536, 0.746, 1.051, 0.493),
            (0.822, 0.719, 1.042, 0.478),
            (1.97, 0.664, 0.994, 0.398),
            (2.486, 0.652, 0.819, 0.264),
        ]
        glass = [
            (-2.031, 1.043, 0.806, 0.087),
            (-1.239, 1.314, 0.895, 0.421),
            (-0.738, 1.369, 0.919, 0.51),
            (0.488, 1.341, 0.887, 0.458),
            (1.596, 1.109, 0.785, 0.074),
        ]
        roof = [
            (-1.334, 1.663, 0.715, 0.046),
            (-0.702, 1.809, 0.844, 0.102),
            (0.418, 1.785, 0.813, 0.095),
            (0.83, 1.728, 0.753, 0.065),
        ]
    for name, m, rows, power in [
        ("Body", h.paint, tub, 0.42),
        ("Cockpit", h.glass, glass, 0.38 if coach else 0.54),
        ("Canopy", h.trim, roof, 0.48),
    ]:
        h.form(name, m, [(x, 0, z, w, r) for x, z, w, r in rows], power=power)


def livery(h):
    b = Workshop(h).block
    p, t, g = h.paint, h.trim, h.glass
    x, z = (0.352, 2.214) if coach else (-0.149, 1.898)
    b("Sign foot", g, (x, 0, z), (0.486, 1.01, 0.102), 0.041, major=True)
    b(
        "Fare lantern",
        h.head,
        (x, 0, z + 0.137),
        (0.348, 0.911, 0.22),
        0.067,
        major=True,
    )
    b("Sign cap", p, (x, 0, z + 0.251), (0.331, 0.886, 0.043), 0.019, major=True)
    for y in (0.412, 0.326):
        b("Lantern guard", g, (x, y, z + 0.136), (0.356, 0.028, 0.217), 0.009, True)
    if h.far:
        b(
            "Belt",
            t,
            (0, 1.135 if coach else 1.025, 0.922 if coach else 0.851),
            (3.71 if coach else 3.21, 0.065, 0.147),
            0,
            True,
            True,
        )
        return

    # Apply the checks to the curved body, following its section edges.
    def strip(name, m, a, c, lo, hi, offset):
        h.band("Body", name, m, [(a, lo, hi), (c, lo, hi)], offset, 1)

    strip("Belt", t, -2.404, 2.371, 0.055, 0.667, 0.017)
    for i in range(34):
        a = -2.38 + i * 0.139
        lo = 0.081 if i % 2 else 0.35
        strip("Check", g, a, a + 0.138, lo, lo + 0.268, 0.023)
    strip("Rub rail", g, -2.367, 2.267, -1.08, -0.771, 0.035)
    strip("Sill bead", t, -2.293, 2.21, -0.93, -0.871, 0.043)
    strip("Waist", t, -2.298, 2.119, 1.77, 1.93, 0.014)
    for a in [-2.201, -1.493, -0.105, 1.164] if coach else [-1.335, -0.314, 0.626]:
        h.band(
            "Cockpit",
            "Window spine",
            p,
            [(a, -1.75, 4.08), (a + 0.086, -1.75, 4.08)],
            0.022,
            7,
        )
        h.band(
            "Body", "Door seam", g, [(a, -1.62, 2.5), (a + 0.018, -1.62, 2.5)], 0.019, 5
        )
    for a in [-1.314, 0.106] if coach else [-1.203, -0.153]:
        strip("Pull", g, a, a + 0.245, 1.092, 1.48, 0.045)
        strip("Grip", t, a + 0.017, a + 0.211, 1.17, 1.389, 0.052)
    a = 1.44 if coach else 1.081
    h.band(
        "Cockpit",
        "Screen divider",
        g,
        [(a - 0.195, 4.935, 4.999), (a + 0.42, 4.935, 4.999)],
        0.016,
    )
    h.band(
        "Cockpit",
        "Wiper",
        g,
        [(a + 0.21, 2.175, 4.892), (a + 0.248, 2.175, 4.892)],
        0.022,
        6,
    )
    y = 1.11 if coach else 1.011
    z = 1.399 if coach else 1.242
    Workshop(h).bar(
        "Stalk", g, (a, y - 0.188, z - 0.142), (a - 0.101, y + 0.066, z), 0.059, True
    )
    b("Mirror", p, (a - 0.121, y + 0.063, z), (0.134, 0.217, 0.128), 0.052, True)
    b("Mirror glass", g, (a - 0.182, y + 0.063, z), (0.028, 0.171, 0.092), 0.01, True)


def fittings(h):
    b = Workshop(h).block
    p, t, g = h.paint, h.trim, h.glass
    front, rear = (2.62, -2.68) if coach else (2.486, -2.51)
    b(
        "Front bumper",
        g,
        (front - 0.013, 0, 0.542),
        (0.196, 1.957, 0.147),
        0.058,
        major=True,
    )
    b(
        "Rear sill",
        g,
        (rear + 0.017, 0, 0.537),
        (0.198, 1.951, 0.148),
        0.052,
        major=True,
    )
    for end in (front + 0.081, rear - 0.075):
        b("Rub strip", t, (end, 0, 0.56), (0.027, 1.816, 0.038), 0.009)
    b("Plate recess", g, (rear - 0.014, 0, 0.784), (0.083, 0.635, 0.199), 0.031)
    b("Plate", t, (rear - 0.059, 0, 0.788), (0.019, 0.48, 0.124), 0.007)
    b("Latch", g, (rear - 0.041, 0, 0.967), (0.095, 0.249, 0.047))
    if coach:
        b("Grille rim", t, (2.628, 0, 0.841), (0.116, 0.931, 0.511), 0.052, major=True)
        b("Grille", g, (2.683, 0, 0.841), (0.032, 0.842, 0.445), 0.013)
        for i in range(9):
            b("Blade", t, (2.702, 0.084 * (i - 4), 0.846), (0.018, 0.023, 0.41), 0.006)
        b(
            "Lamp seat",
            g,
            (2.589, 0.717, 0.83),
            (0.145, 0.473, 0.334),
            0.059,
            True,
            True,
        )
        for y in (0.618, 0.812):
            h.form(
                "Headlight",
                h.head,
                [(2.63, y, 0.851, 0.092, 0.093), (2.694, y, 0.851, 0.083, 0.083)],
                True,
                1,
            )
        b(
            "Tail housing",
            g,
            (-2.668, 0.852, 0.958),
            (0.153, 0.229, 0.738),
            0.056,
            True,
            True,
        )
        b(
            "Brake",
            h.tail,
            (-2.744, 0.852, 0.968),
            (0.052, 0.14, 0.615),
            0.025,
            True,
            True,
        )
        for z in (0.835, 1.102):
            b("Lens guard", g, (-2.768, 0.852, z), (0.023, 0.194, 0.037), 0.009, True)
        b("Rear visor", p, (-2.309, 0, 2.038), (0.331, 1.893, 0.086), 0.034, major=True)
        for i in range(4):
            b(
                "Roof rib",
                t,
                (-0.963, 0.201 + i * 0.185, 2.197 - i * 0.011),
                (1.883, 0.049, 0.073),
                0.018,
                True,
            )
    else:
        b("Mouth", g, (2.493, 0, 0.731), (0.079, 0.964, 0.219), 0.039, major=True)
        for i in range(3):
            b("Slat", t, (2.536, 0, 0.666 + i * 0.061), (0.029, 0.849, 0.02), 0.007)
        b(
            "Lamp seat",
            g,
            (2.444, 0.716, 0.793),
            (0.151, 0.463, 0.193),
            0.053,
            True,
            True,
        )
        b(
            "Headlight",
            h.head,
            (2.519, 0.721, 0.809),
            (0.043, 0.376, 0.089),
            0.018,
            True,
            True,
        )
        b(
            "Tail housing",
            g,
            (-2.489, 0.614, 0.901),
            (0.115, 0.567, 0.243),
            0.048,
            True,
            True,
        )
        for z in (0.849, 0.957):
            b(
                "Brake",
                h.tail,
                (-2.547, 0.617, z),
                (0.045, 0.501, 0.054),
                0.02,
                True,
                True,
            )
        b("Boot lip", p, (-2.296, 0, 1.146), (0.172, 1.828, 0.091), 0.039, major=True)
    if not h.far:
        h.jets(rear + 0.045, 0.724, 0.406, 0.249, 0.153)
        h.lift_fins(-1.88)
        for i in range(4):
            x = -2.21 + i * 0.092
            h.band(
                "Body",
                "Louvre",
                g,
                [(x, -0.651, -0.148), (x + 0.046, -0.651, -0.148)],
                0.027,
            )


def detail(h):
    b = Workshop(h).block
    p, t, g = h.paint, h.trim, h.glass
    if coach:
        # The long-roof cars have a luggage rack behind the lamp.
        for x in (-1.797, -0.297):
            b(
                "Rack foot",
                g,
                (x, 0.688, 2.208),
                (0.169, 0.104, 0.182),
                0.025,
                True,
                True,
            )
            b("Crossbar", g, (x, 0, 2.275), (0.091, 1.589, 0.087), 0.017, major=True)
        b(
            "Side rail",
            t,
            (-1.04, 0.762, 2.327),
            (1.819, 0.061, 0.077),
            0.021,
            True,
            True,
        )
        for y in (0.129, 0.412):
            b(
                "Slat",
                g,
                (-1.046, y, 2.288),
                (1.742, 0.064, 0.056),
                0.013,
                True,
                old and h.far,
            )
        if old:
            for name, y, w, z in [
                ("Leather", 0.346, 0.595, 0.293),
                ("Canvas", -0.3, 0.633, 0.411),
            ]:
                b(name, t, (-1.021, y, 2.308 + z / 2), (1.195, w, z), 0.086, major=True)
                for x in (-1.403, -0.639):
                    b(
                        "Strap",
                        g,
                        (x, y, 2.308 + z / 2),
                        (0.059, w + 0.022, z + 0.027),
                        0.012,
                        major=True,
                    )
                    b("Buckle", t, (x, y, 2.321 + z), (0.089, 0.117, 0.024), 0.008)
    if h.far:
        return
    # Windscreen surround slopes forward along the raked glass.
    a, e = (1.206, 1.929) if coach else (0.739, 1.55)
    h.band("Cockpit", "A pillar", p, [(a, 1.41, 2.164), (e, 1.37, 2.24)], 0.027, 3)
    h.band("Cockpit", "Windscreen seal", g, [(a, 2.156, 2.29), (e, 2.24, 2.36)], 0.023)
    h.band(
        "Body",
        "Bonnet seam",
        g,
        [(e, 2.717, 2.776), (2.54 if coach else 2.452, 2.482, 2.55)],
        0.009,
    )
    h.band(
        "Body",
        "Bonnet bead",
        t,
        [(e, 4.905, 4.999), (2.57 if coach else 2.453, 4.912, 4.999)],
        0.015,
    )
    for i in range(5):
        x = e + 0.046 + i * 0.048
        h.band(
            "Body", "Air slot", g, [(x, 3.174, 3.881), (x + 0.024, 3.174, 3.881)], 0.012
        )
    for x in [-2.176, 2.062]:
        h.band(
            "Body", "Marker", t, [(x, 1.041, 1.435), (x + 0.131, 1.041, 1.435)], 0.027
        )
    if coach:
        b("Rear handle", t, (-2.713, 0, 1.143), (0.084, 0.452, 0.041), 0.013)
        for z in (0.773, 1.115):
            b("Hinge", g, (-2.681, 0.662, z), (0.079, 0.149, 0.073), 0.013, True)
    else:
        for i in range(5):
            x = -1.826 + i * 0.081
            h.band(
                "Cockpit", "Heater", g, [(x, 2.231, 5), (x + 0.009, 2.231, 5)], 0.008, 6
            )


def design(h):
    shell(h)
    h.drives(-0.074, 0.849 if coach else 0.761, 2.436 if coach else 2.267, 0.312)
    livery(h)
    fittings(h)
    detail(h)
    if old and not h.far:
        sample_panels({"Body": 1})
    finish(
        h,
        trim,
        {
            "Check": black,
            "Leather": (0.195, 0.054, 0.023),
            "Canvas": (0.219, 0.238, 0.166),
            "Marker": (0.605, 0.207, 0.029),
            "Blade": steel,
            "Grip": steel,
            "Rub strip": steel,
            "Slat": steel,
            "Sill bead": steel,
            "Door seam": black,
        },
    )
    service_finish(h, unit)
    finish_work(h, old)
    if old and not h.far:
        weather(
            [
                (-1.535, 1.102, 0.748, 0.352, 0.311, 0.245, 0.088),
                (0.741, -1.05, 0.672, 0.284, 0.269, 0.218, 0.058),
            ],
            {
                "Body": 0.57,
                "Rub rail": 0.519,
                "Rear sill": 0.509,
                "Front bumper": 0.493,
            },
            [(-1.47, 1.125, 0.544), (0.633, 1.057, 0.481)],
        )
    for key in ("Base Color", "Emission Color"):
        surface(h.lift)[key].default_value = (0.049, 0.408, 0.354, 1)
        surface(h.head)[key].default_value = (0.935, 0.709, 0.367, 1)
    surface(h.lift)["Emission Strength"].default_value = 2.55
    surface(h.head)["Emission Strength"].default_value = 1.51


build(unit, design, paint, trim, (0.049, 0.408, 0.354), tall=True, preview=yard)
