import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from yard import build


def design(ship, h):
    b = ship.block
    p, t, g = h.paint, h.trim, h.glass
    # End tractors carry the load by its roof corners.
    for s in (-1, 1):
        x = s * 10.36
        b("Tractor", p, (x, 0, 2.82), (5.28, 6.38, 4.69), 0.63, major=True)
        ship.engine(x, 3.13)
        b("Yoke", g, (s * 8.89, 0, 5.84), (2.34, 6.09, 4.15), 0.23, major=True)
        b("Mask", g, (s * 13, 0, 2.36), (0.26, 5.7, 1.17), 0.11)
        b(
            "Lights",
            h.head if s == 1 else h.tail,
            (s * 13.08, 1.97, 2.42),
            (0.34, 1.25, 0.38),
            0.075,
            True,
            True,
        )
        for z in (1.98, 2.24, 2.5, 2.76):
            b("Radiator", t, (13.14 * s, 0, z), (0.09, 2.27, 0.074), 0)
        for z in (3.62, 4.08, 4.44):
            b("Side louvre", g, (s * 10.46, 3.176, z), (3.5, 0.123, 0.232), 0.044, True)
    ship.belly(14, 1.49, 0.803)
    ship.bridge(10.19, 5.08, 3.26)
    b("Cold store", t, (0, 0, 3.45), (14.86, 5.47, 5.34), 0.23, major=True)
    b("Carrier", p, (0, 2.03, 6.61), (18.8, 1.14, 1.33), 0.22, True, True)
    b("Track", g, (0, 2.56, 6.7), (15, 0.21, 0.4), 0.056, True)
    for x in (-6.94, -2.32, 2.32, 6.94):
        b("Latch beam", g, (x, 0, 6.99), (0.68, 6.04, 0.72), 0.087, major=True)
        b("Clamp", p, (x, 2.777, 3.93), (0.56, 0.58, 6.52), 0.094, True, True)
        b("Lock", g, (x, 2.931, 1.2), (0.86, 0.58, 0.76), 0.134, True)
        b("Catch", h.head, (x, 3.22, 1.21), (0.39, 0.08, 0.107), 0, True)
    for x in (-4.62, 0, 4.62):
        b("Seal", g, (x, 2.724, 3.38), (3.74, 0.15, 4.34), 0.047, True)
        b("Door", t, (x, 2.788, 3.38), (3.54, 0.133, 4.12), 0.027, True)
        for i in range(8):
            b("Steel", g, (x, 2.851, 1.66 + i * 0.471), (3.49, 0.046, 0.058), 0, True)
        for dx in (-1.46, 1.46):
            b("Latch", t, (x + dx, 2.904, 3.38), (0.075, 0.125, 3.92), 0.015, True)
        b("Air plant", g, (x, 0, 6.51), (3.28, 2.52, 1.17), 0.174)
        for i in range(6):
            b("Blade", p, (x - 1.14 + 0.46 * i, 0, 7.09), (0.25, 2.29, 0.131))
    b("Power unit", p, (-10.49, 0, 6.216), (3.12, 5.81, 2.45), 0.16, major=True)
    for z in (5.45, 5.85, 6.25, 6.65, 7.05):
        b("Filter", g, (-12.034, 0, z), (0.19, 4.79, 0.214))
    ship.rail(-10.36, 2.56, 7.42, 2.8)


build("porter", design, (0.71, 0.226, 0.035), (0.57, 0.598, 0.558), scale=(1.17, 1, 1))
