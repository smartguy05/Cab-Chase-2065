import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from civic import Workshop, build


def design(h):
    shop = Workshop(h)
    block = shop.block
    p, t, g = h.paint, h.trim, h.glass
    shop.chassis(-3.23, 3.23, 1.25)
    shop.pods([-2.03, 1.86], 1.01)
    h.form(
        "Isolation pod",
        p,
        [
            (-3.14, 0, 1.87, 1.07, 0.98),
            (-2.72, 0, 1.88, 1.29, 1.17),
            (0.42, 0, 1.86, 1.27, 1.14),
            (1.46, 0, 1.59, 0.99, 0.74),
        ],
        power=0.34,
    )
    shop.cab(3.23, 1.12, 1.06)
    if not h.far:
        h.band(
            "Isolation pod",
            "Belt",
            t,
            [(-3.13, -1.44, -0.92), (0.52, -1.44, -0.92), (1.36, -1.32, -0.79)],
            0.026,
        )
        for x in (-2.46, 0.41):
            h.band(
                "Isolation pod",
                "Panel joint",
                g,
                [(x, -1.7, 3.86), (x + 0.034, -1.7, 3.86)],
                0.014,
                9,
            )
    block("Medical cross", t, (-1.12, 1.28, 2.18), (1.2, 0.1, 0.32), 0.026, True, True)
    block(
        "Medical cross", t, (-1.12, 1.275, 2.18), (0.34, 0.108, 1.13), 0.025, True, True
    )
    for z in (1.23, 2.55):
        block("Hinge", g, (-3.282, 0.89, z), (0.05, 0.12, 0.186), 0.012, True)
    block("Door pull", g, (-2.25, 1.28, 1.91), (0.24, 0.074, 0.083), 0.016, True)
    block("Stretcher doors", g, (-3.136, 0, 1.88), (0.17, 1.96, 1.88), 0.08, major=True)
    block("Door leaf", p, (-3.23, 0.47, 1.88), (0.092, 0.9, 1.76), 0.042, True)
    block("Port", g, (-3.286, 0.47, 2.38), (0.06, 0.69, 0.45), 0.025, True)
    block("Reflector", t, (-3.282, 0.47, 1.4), (0.046, 0.9, 0.24), 0.01, True)
    block("Latch", g, (-3.29, 0.14, 1.86), (0.093, 0.087, 0.32), 0.023, True)
    block("Medic rail", t, (-1.12, 0.88, 2.92), (3.65, 0.31, 0.2), 0.08, True, True)
    block("Flash", h.tail, (-2.81, 0.88, 3.01), (0.48, 0.32, 0.15), 0.05, True)
    block("Air exchanger", g, (-0.57, 0, 3.04), (1.64, 1.12, 0.19), 0.07, major=True)
    for i in range(7):
        block("Filter blade", p, (-1.25 + 0.215 * i, 0, 3.14), (0.116, 1, 0.06))
    block("Side strobe", h.head, (-2.78, 1.25, 2.22), (0.32, 0.11, 0.15), 0.03, True)


build("pulse", design, (0.72, 0.737, 0.71), (0.018, 0.32, 0.29), (0.08, 0.8, 1))
