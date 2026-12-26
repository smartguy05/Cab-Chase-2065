import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from civic import Workshop, build


def design(h):
    shop = Workshop(h)
    block, bar = shop.block, shop.bar
    p, t, g = h.paint, h.trim, h.glass
    shop.chassis(-4.26, 4.69, 1.42)
    shop.pods([-3.02, -0.6, 2.59], 1.14, 0.99)
    shop.cab(4.69, 1.24, 1.16)
    h.form(
        "Compactor",
        p,
        [
            (-3.94, 0, 2.03, 1.34, 1.14),
            (-3.21, 0, 2.1, 1.47, 1.39),
            (1.57, 0, 2.1, 1.47, 1.39),
            (2.02, 0, 2.03, 1.27, 1.17),
        ],
        power=0.52,
    )
    block("Hopper rim", t, (-3.97, 0, 2.13), (0.39, 2.74, 2.23), 0.18, major=True)
    block("Throat", g, (-4.18, 0, 2.12), (0.17, 2.39, 1.86), 0.08, major=True)
    block("Packer", p, (-4.25, 0, 2.65), (0.18, 2.16, 0.72), 0.07)
    for i in range(7):
        block("Compaction tooth", t, (-4.33, (i - 3) * 0.31, 2.32), (0.12, 0.176, 0.29))
    block("Chute", g, (-4.37, 0, 1.16), (0.78, 2.38, 0.21), 0.082, major=True)
    for z in (1.39, 1.62, 1.85):
        block("Roller", p, (-4.28, 0, z), (0.17, 1.86, 0.156), 0.06)
    bar("Bin lifter", t, (-3.71, 1.22, 2.8), (-4.49, 1.26, 1.02), 0.205, True, True)
    bar("Hydraulic", g, (-3.46, 1.31, 1.22), (-4.1, 1.28, 2.06), 0.147, True)
    block("Fork", t, (-4.52, 1.19, 1.08), (0.68, 0.19, 0.148), 0.03, True, True)
    block("Roof light", h.lift, (-3.87, 0.91, 3.19), (0.33, 0.54, 0.164), 0.055, True)
    if not h.far:
        for x in (-3.18, -2.06, -0.94, 0.18, 1.3):
            h.band(
                "Compactor",
                "Structural hoop",
                g,
                [(x, -2.1, 5.01), (x + 0.144, -2.1, 5.01)],
                0.05,
                12,
            )
        for x in (-2.92, -1.8, -0.68, 0.44):
            block(
                "Reinforcement",
                t,
                (x + 0.338, 1.47, 2.04),
                (0.7, 0.117, 0.158),
                0.03,
                True,
            )
        for i in range(6):
            block(
                "Intake",
                h.lift,
                (1.81, 1.394, 1.49 + i * 0.135),
                (0.35, 0.123, 0.063),
                0.018,
                True,
            )
        block("Repair", t, (-1.46, -1.447, 2.58), (0.61, 0.09, 0.32))
        for x in (-1.7, -1.22):
            block("Fastener", g, (x, -1.496, 2.58), (0.072, 0.04, 0.072))


build("baler", design, (0.057, 0.211, 0.119), (0.73, 0.36, 0.055), (0.025, 1, 0.57))
