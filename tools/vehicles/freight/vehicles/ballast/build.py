import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from yard import build


def design(ship, h):
    b = ship.block
    p, t, g = h.paint, h.trim, h.glass
    # The three hopper mouths flare out past the outboard trusses.
    ship.deck(16.55, 4.24, [-13.13, -2.77, 10.11])
    for x in (-11.3, -2.85, 5.6):
        levels = [(3.48, 2.3, 2.56), (5.82, 3.06, 4.49), (9.27, 3.99, 5.63)]
        corners = [
            (x + a * l, bside * w, z)
            for z, l, w in levels
            for a, bside in [(-1, -1), (1, -1), (1, 1), (-1, 1)]
        ]
        faces = [
            (i + j, i + (j + 1) % 4, i + 4 + (j + 1) % 4, i + 4 + j)
            for i in (0, 4)
            for j in range(4)
        ]
        h.mesh("Hopper", p, corners, faces + [(0, 1, 2, 3), (8, 9, 10, 11)], False)
        b("Steel", t, (x, 0, 9.29), (8.18, 11.61, 0.44), 0.135, major=True)
        b("Rubber", g, (x, 0, 9.54), (7.51, 10.78, 0.21), 0.06)
        for i in range(4):
            b("Shutter", t, (x - 2.77 + 1.84 * i, 0, 9.69), (1.77, 10.43, 0.23), 0.053)
        for dx in (-2.7, -1.35, 0, 1.35, 2.7):
            ship.bar("Steel", t, (x + dx, 4.31, 5.42), (x + dx, 5.65, 9.26), 0.21, True)
        b("Bulk rail", t, (x, 4.76, 5.41), (8.52, 0.7, 0.64), 0.07, True, True)
        for side in (-1, 1):
            ship.bar(
                "Brace", t, (x, 4.86, 5.49), (x + side * 3.7, 5.87, 9.4), 0.32, True
            )
        b("Brass", t, (x, 5.11, 5.51), (0.95, 0.137, 0.71), 0.023, True)
    for x in (-14.64, -6.94, 1.55, 9.02):
        ship.bar("Support", g, (x, 3.61, 3.31), (x, 4.82, 5.62), 0.51, True, True)
    b("Tower", t, (12.14, 0, 6.32), (4.36, 6.72, 5.49), 0.273, major=True)
    for z in (4.63, 5.24, 5.85, 6.46, 7.07, 7.68):
        b("Grille", g, (14.31, 0, z), (0.21, 4.79, 0.23))
    for x in (-14, -10, -6, -2, 2, 5, 8):
        b("Corner", h.tail, (x, 5.782, 9.29), (0.51, 0.18, 0.163), 0.043, True)
    ship.bridge(12.18, 8.91, 4.32)
    ship.rail(12.14, 3.09, 9.03, 4.23)


build(
    "ballast",
    design,
    (0.353, 0.104, 0.051),
    (0.649, 0.369, 0.081),
    (0.92, 0.523, 0.138),
)
