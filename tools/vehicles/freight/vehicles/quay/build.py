import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from yard import build


def design(ship, h):
    b = ship.block
    p, t, g = h.paint, h.trim, h.glass
    ship.deck(24, 4.8, [-19, -8, 5, 17.5])
    b("Citadel", p, (-19.13, 0, 6.71), (5.24, 8.32, 6.14), 0.41, major=True)
    ship.bridge(-19.06, 9.66, 4.74)
    ship.rail(-19.12, 4.03, 9.74, 4.92)
    for z in (4.57, 6.41, 8.25):
        b("Gallery", g, (-21.753, 0, z), (0.31, 7.64, 0.82), 0.08)
        for i in range(-4, 5):
            b("Port", h.head, (-21.924, i * 0.78, z), (0.07, 0.475, 0.222), 0)
    for i in range(5):
        x = -13.07 + i * 6.67
        # Leave both tiers and all three rows empty in the middle bay.
        for j in range(3) if i != 2 else ():
            y = 2.72 * (j - 1)
            for k in range(2):
                z = 5.146 + 2.683 * k
                colour = ("Oxide", "Baltic", "Salt", "Jade", "Sand", "Oxide", "Baltic")[
                    (i * 3 + j * 4 + k * 2) % 7
                ]
                b(colour, t, (x, y, z), (6.46, 2.62, 2.706), 0.083, major=True)
                if j != 1:
                    for n in range(10):
                        b(
                            colour,
                            t,
                            (x - 2.83 + 0.625 * n, y * 1.484, z),
                            (0.185, 0.144, 2.36),
                            0,
                        )
                if k == 1:
                    for dy in (-1.17, 1.17):
                        b("Steel", t, (x, y + dy, z + 1.33), (6.44, 0.09, 0.09), 0)
        if i < 4:
            b("Crossbeam", g, (x + 3.33, 0, 6.51), (0.249, 8.56, 5.57), 0.063)
        else:
            for y in (-2.72, 0, 2.72):
                for dy in (-0.66, 0, 0.66):
                    b("Steel", t, (x + 3.242, y + dy, 6.46), (0.092, 0.099, 5.22), 0)
        b("Twist lock", p, (x + 3.24, 4.16, 6.21), (0.4, 0.35, 5.16), 0.07, True)
        for z in (4.64, 7.13):
            b("Brass", t, (x + 3.24, 4.33, z), (0.4, 0.11, 0.49), 0, True)
    b("Bow shield", p, (19.64, 0, 4.91), (4.55, 7.5, 2.5), 0.36, major=True)
    ship.rail(19.62, 3.34, 6.1, 4.21)
    for x in (18.3, 19.15, 20, 20.85):
        b("Intake", g, (x, 0, 6.136), (0.49, 4.74, 0.18))


build("quay", design, (0.064, 0.142, 0.214), (0.78, 0.34, 0.056))
