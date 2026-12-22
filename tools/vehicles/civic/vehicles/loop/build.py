import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from civic import Workshop, build


def design(h):
    shop = Workshop(h)
    block = shop.block
    p, t, g = h.paint, h.trim, h.glass
    shop.pods([-4.83, -1.63, 1.63, 4.83], 1.03, 1.07)
    for y in (0.52, -0.52):
        block("Wiper blade", g, (6.084, y, 1.682), (0.04, 0.78, 0.034), 0)
        block("Wiper foot", t, (6.11, y, 1.61), (0.05, 0.048, 0.173), 0)
    block("Bellows", g, (0, 0, 1.64), (1.52, 2.24, 2.28), 0.2, major=True)
    for x in (-0.42, -0.21, 0, 0.21, 0.42):
        block("Flexible rib", t, (x, 0, 1.64), (0.096, 2.39, 2.43), 0.045)
    for s in (-1, 1):

        def cabin(name, mat, z, width, height, s=s):
            h.form(
                name,
                mat,
                sorted(
                    [
                        (s * 0.5, 0, z, width * 0.92, height * 0.92),
                        (s * 0.94, 0, z, width, height),
                        (s * 5.37, 0, z, width, height),
                        (s * 6.07, 0, z, width * 0.76, height * 0.85),
                    ]
                ),
                power=0.37,
            )

        cabin("Lower saloon", p, 0.99, 1.38, 0.61)
        cabin("Observation gallery", g, 2.09, 1.33, 0.92)
        cabin("Sunshade", t, 2.944, 1.31, 0.163)
        block("Skirt", t, (3.11 * s, 1.31, 1.27), (4.85, 0.22, 0.14), 0.04, True, True)
        block("Lamp mask", g, (s * 6.053, 0, 1.02), (0.165, 2.04, 0.43), 0.075)
        block(
            "Lights",
            h.head if s == 1 else h.tail,
            (s * 6.087, 0.71, 1.04),
            (0.16, 0.5, 0.188),
            0.045,
            True,
            True,
        )
        block("Destination", g, (s * 6.04, 0, 2.61), (0.14, 1.57, 0.34), 0.04)
        for i in range(5):
            block(
                "Route dot",
                h.head,
                (s * 6.11, 0.218 * (i - 2), 2.61),
                (0.046, 0.14, 0.12),
                0,
            )
        block(
            "Door step",
            g,
            (s * 1.57, 1.363, 0.607),
            (1.32, 0.26, 0.132),
            0.05,
            True,
            True,
        )
        block(
            "Air plant", p, (s * 3.34, 0, 3.15), (2.29, 1.32, 0.25), 0.096, major=True
        )
        block("Window spine", t, (s * 6.066, 0, 1.92), (0.054, 0.059, 1.17))
        if h.far:
            continue
        for x in (1.01, 2.14, 3.27, 4.4, 5.38):
            h.band(
                "Observation gallery",
                "Window post",
                t,
                [(s * x - 0.045, -2.5, 3.1), (s * x + 0.045, -2.5, 3.1)],
                0.028,
                8,
            )
        block(
            "Door surround", t, (s * 1.57, 1.347, 1.74), (1.14, 0.118, 2.2), 0.044, True
        )
        for dx in (-0.253, 0.253):
            block(
                "Sliding door",
                g,
                (s * 1.57 + dx, 1.4, 1.74),
                (0.46, 0.068, 2.07),
                0.028,
                True,
            )
        for i in range(8):
            block(
                "Air slot",
                g,
                (s * 3.34 + 0.25 * (i - 3.5), 0, 3.267),
                (0.132, 1.03, 0.05),
                0,
            )
        for x in (2.88, 4.45):
            block(
                "Luggage bay",
                g,
                (x * s, 1.365, 0.888),
                (1.416, 0.083, 0.48),
                0.036,
                True,
            )
            block("Hatch", p, (x * s, 1.395, 0.888), (1.355, 0.067, 0.427), 0.03, True)
            block("Handle", t, (x * s, 1.435, 0.97), (0.31, 0.04, 0.065), 0, True)


build("loop", design, (0.035, 0.157, 0.318), (0.78, 0.485, 0.108), (0.13, 0.92, 1))
