import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from yard import build


def design(ship, h):
    b = ship.block
    p, t, g = h.paint, h.trim, h.glass
    ship.deck(21, 5.25, [-16.43, -6.44, 6.44, 16.43])
    b("Warehouse", p, (0, 0, 4.94), (36.4, 9.24, 2.68), 0.45, major=True)
    b("Sorting spine", t, (-0.67, 0, 6.98), (34.62, 4.08, 2.22), 0.392, major=True)
    b("Control", p, (-10.44, 0, 8.66), (5.47, 4.28, 4.51), 0.42, major=True)
    ship.bridge(-10.45, 10.81, 3.42)
    for x in (-16.45, -10, -3.55, 2.9, 9.35, 15.8):
        b("Flight deck", g, (x, 5.08, 6.19), (6.33, 6.66, 0.43), 0.121, True, True)
        b("Launch pad", p, (x, 5.58, 6.45), (5.77, 4.98, 0.21), 0.065, True)
        b("Paint", t, (x, 8.32, 6.18), (5.94, 0.37, 0.27), 0.054, True)
        b("Hangar", g, (x, 4.596, 4.92), (5.27, 0.226, 1.83), 0.087, True)
        for z in (4.33, 4.64, 4.95, 5.26, 5.57):
            b("Steel", t, (x, 4.71, z), (4.87, 0.087, 0.12), 0, True)
        for dx in (-2.19, 2.19):
            b("Runway", t, (x + dx, 5.61, 6.56), (0.23, 4.49, 0.036), 0, True)
            b(
                "Landing light",
                h.head,
                (x + dx, 8.503, 6.18),
                (0.42, 0.077, 0.127),
                0,
                True,
            )
            ship.bar(
                "Brace", p, (x + dx, 4.26, 3.85), (x + dx, 7.93, 6.12), 0.253, True
            )
        for y in (3.87, 7.29):
            b("Runway", t, (x, y, 6.56), (4.48, 0.201, 0.037), 0, True)
        if x > -8:
            b("Belt", g, (x, 0, 8.08), (4.77, 3.06, 0.28), 0.08)
            for i in range(7):
                b("Steel", t, (x - 1.92 + 0.64 * i, 0, 8.24), (0.215, 2.86, 0.11), 0)
    b("Door", g, (-18.22, 0, 4.86), (0.28, 7.71, 2.16), 0.071)
    for i in range(7):
        b("Salt", t, (-18.37, 0, 4.06 + 0.27 * i), (0.092, 7.1, 0.108), 0)


build(
    "apiary",
    design,
    (0.16, 0.25, 0.33),
    (0.91, 0.468, 0.052),
    (0.11, 0.86, 0.66),
    scale=(1, 0.81, 1),
)
