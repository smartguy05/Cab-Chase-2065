import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from civic import Workshop, build


def design(h):
    shop = Workshop(h)
    block, bar = shop.block, shop.bar
    p, t, g = h.paint, h.trim, h.glass
    shop.chassis(-4.14, 4.14, 1.45)
    shop.cab(4.14, 1.34, 1.34)
    shop.pods([-2.89, 0.06, 2.82], 1.21, 1.04)
    h.form(
        "Foam vessel",
        p,
        [
            (-4.14, 0.76, 1.98, 0.45, 0.52),
            (-3.65, 0.76, 1.98, 0.74, 0.91),
            (1.48, 0.76, 1.98, 0.74, 0.91),
            (1.97, 0.76, 1.98, 0.48, 0.54),
        ],
        True,
        0.96,
    )
    for x in (-3.48, -1.19, 1.16):
        h.form(
            "Tank strap",
            t,
            [(x, 0.76, 1.98, 0.777, 0.952), (x + 0.152, 0.76, 1.98, 0.777, 0.952)],
            True,
            0.96,
            True,
        )
    for i, (m, r) in enumerate([(g, 0.47), (t, 0.369), (g, 0.26), (h.tail, 0.128)]):
        block(
            "Coupler",
            m,
            (-4.134 - i * 0.051, 0.76, 1.98),
            (0.15, 2 * r, 2 * r),
            0.073,
            True,
            i == 0,
        )
    block("Pipe bridge", g, (-0.75, 0, 2.66), (4.8, 0.75, 0.41), 0.108, major=True)
    block("Monitor pivot", t, (-0.64, 0, 2.995), (0.96, 0.87, 0.36), 0.128, major=True)
    bar("Elbow", p, (-0.64, 0, 3.08), (-0.27, 0, 3.48), 0.44, major=True)
    bar("Water cannon", g, (-0.46, 0, 3.43), (2.55, 0, 3.62), 0.307, major=True)
    bar("Jacket", p, (-0.28, 0, 3.46), (1.38, 0, 3.56), 0.4, major=True)
    bar("Nozzle", t, (2.29, 0, 3.6), (2.68, 0, 3.63), 0.44, major=True)
    block("Orifice", g, (2.694, 0, 3.63), (0.061, 0.31, 0.31))
    block("Pipe", t, (-0.69, 1.44, 1.81), (5.4, 0.14, 0.145), 0.05, True, True)
    if not h.far:
        for x in (-2.35, 0.04):
            block("Valve housing", g, (x, 0.77, 2.866), (0.62, 0.49, 0.12), 0.04, True)
            block("Filler cap", t, (x, 0.77, 2.93), (0.4, 0.37, 0.09), 0.031, True)
        bar("Safety rail", t, (-3.41, 0.76, 3.08), (1.24, 0.76, 3.08), 0.064, True)
        for x in (-3.41, -1.12, 1.23):
            bar("Post", t, (x, 0.76, 2.83), (x, 0.76, 3.09), 0.071, True)
        for x in (-2.34, 0.05):
            block("Locker", g, (x, 1.43, 1.22), (1.61, 0.25, 0.88), 0.09, True)
            for i in range(6):
                block(
                    "Shutter",
                    t,
                    (x, 1.553, 0.938 + i * 0.116),
                    (1.46, 0.061, 0.093),
                    0.017,
                    True,
                )
        for i in range(5):
            block("Ladder rung", t, (-4.15, 0, 1.18 + 0.31 * i), (0.11, 0.96, 0.081))
        block(
            "Access ladder", g, (-4.147, 0.381, 1.77), (0.124, 0.092, 1.71), 0.024, True
        )


build("deluge", design, (0.54, 0.033, 0.021), (0.65, 0.67, 0.64), (0.1, 0.67, 1))
