import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from civic import Workshop, build


def design(h):
    shop = Workshop(h)
    block, bar = shop.block, shop.bar
    p, t, g = h.paint, h.trim, h.glass
    shop.chassis(-3.89, 3.89, 1.29)
    shop.cab(3.89, 1.19, 1.07)
    shop.pods([-2.75, -0.42, 2.53], 1.12, 0.93)
    block("Flatbed", g, (-1, 0, 1.279), (5.61, 2.58, 0.21), 0.068, major=True)
    block("Turntable", p, (1.08, 0, 1.64), (1.36, 1.75, 0.54), 0.15, major=True)
    block("Bearing", g, (1.03, 0, 1.94), (1.07, 1.33, 0.26), 0.093, major=True)
    bar("Lifting arm", p, (1.08, 0, 2), (-0.65, 0, 3.46), 0.55, major=True)
    bar("Jib", p, (-0.61, 0, 3.45), (-2.97, 0, 3.33), 0.44, major=True)
    bar("Extension", g, (-2.92, 0, 3.33), (-3.56, 0, 3.29), 0.318, major=True)
    bar("Ram", g, (0.6, 0.26, 1.82), (-0.33, 0.26, 2.78), 0.178, True)
    bar("Piston", t, (-0.27, 0.26, 2.72), (-0.83, 0.26, 3.33), 0.119, True)
    for x, z in ((-0.64, 3.43), (1, 2.12), (-3.5, 3.29)):
        block("Pin", g, (x, 0.219, z), (0.42, 0.263, 0.42), 0.09, True)
        block("End stop", t, (x, 0.357, z), (0.22, 0.05, 0.22), 0.021, True)
    bar("Cable", t, (-3.5, 0, 3.29), (-3.5, 0, 2.58), 0.093, major=True)
    block("Grab", p, (-3.5, 0, 2.54), (0.37, 0.85, 0.31), 0.072, major=True)
    bar("Claw", g, (-3.5, 0.31, 2.54), (-3.5, 0.62, 2.12), 0.151, True, True)
    bar("Talon", g, (-3.5, 0.62, 2.12), (-3.5, 0.28, 1.93), 0.146, True, True)
    block("Tool bank", p, (-0.54, 1.036, 1.65), (3.29, 0.51, 0.65), 0.077, True, True)
    if not h.far:
        for x in (-1.62, -0.54, 0.54):
            block("Case", g, (x, 1.285, 1.65), (0.987, 0.08, 0.48), 0.03, True)
            block("Pull", t, (x, 1.337, 1.76), (0.38, 0.058, 0.067), 0.018, True)
        for i in range(6):
            x = -2.79 + i * 0.28
            bar(
                "Hazard chevron",
                g,
                (x, 0.22, 3.18 + i * 0.014),
                (x + 0.177, 0.22, 3.5 + i * 0.014),
                0.092,
                True,
            )
        for i in range(8):
            block("Deck tread", t, (-3.39 + 0.428 * i, 0, 1.389), (0.078, 1.48, 0.044))
        block("Floodlight", h.head, (-3.576, 0, 3.29), (0.099, 0.22, 0.16))


build("gantry", design, (0.72, 0.313, 0.026), (0.39, 0.437, 0.445), (0.22, 0.96, 0.84))
