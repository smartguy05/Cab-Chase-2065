import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from yard import build


def design(ship, h):
    b = ship.block
    p, t, g = h.paint, h.trim, h.glass
    b("Parcel", t, (0, 0, 0.39), (1.61, 1.09, 0.766), 0.091, major=True)
    for x in (-0.41, 0.41):
        b("Harness", g, (x, 0, 0.437), (0.089, 1.15, 0.859), 0.038)
    h.form(
        "Airframe",
        p,
        [
            (-1.33, 0, 0.93, 0.48, 0.168),
            (-0.73, 0, 1.03, 0.71, 0.33),
            (0.68, 0, 1.01, 0.71, 0.34),
            (1.33, 0, 0.93, 0.32, 0.142),
        ],
        power=0.48,
    )
    for x in (-0.82, 0.82):
        b("Spar", g, (x, 0, 0.93), (0.294, 2.51, 0.233), 0.072, major=True)
        h.form(
            "Lift duct",
            g,
            [
                (x - 0.51, 1.21, 0.86, 0.28, 0.201),
                (x, 1.21, 0.93, 0.471, 0.37),
                (x + 0.51, 1.21, 0.87, 0.22, 0.196),
            ],
            True,
            0.76,
        )
        b("Plasma", h.lift, (x, 1.21, 0.61), (0.738, 0.655, 0.173), 0.072, True, True)
        b("Cowl", p, (x, 1.21, 1.176), (0.741, 0.748, 0.235), 0.088, True)
        for dx in (-0.21, 0, 0.21):
            b("Vent", g, (x + dx, 1.21, 1.29), (0.082, 0.54, 0.037), 0.014, True)
    for s in (-1, 1):
        b(
            "Light",
            h.tail if s < 0 else h.head,
            (s * 1.334, 0, 0.948),
            (0.074, 0.54, 0.105),
            0.022,
            major=True,
        )
    b("Scanner", g, (0.21, 0, 1.36), (0.72, 0.77, 0.28), 0.108, major=True)
    b("Port", g, (0.53, 0, 1.369), (0.134, 0.46, 0.127))
    for y in (-0.28, 0.28):
        b("Stripe", t, (-0.62, y, 1.301), (0.788, 0.121, 0.144))


build(
    "skiff",
    design,
    (0.74, 0.76, 0.687),
    (0.91, 0.468, 0.052),
    (0.11, 0.86, 0.66),
    scale=(0.71, 0.35, 0.58),
)
