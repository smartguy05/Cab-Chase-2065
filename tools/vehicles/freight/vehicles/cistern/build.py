import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from yard import build


def design(ship, h):
    b = ship.block
    p, t, g = h.paint, h.trim, h.glass
    ship.deck(19, 4.12, [-14.68, -3.56, 9.91])
    h.form(
        "Reservoir",
        p,
        [
            (-17.58, 0, 7.12, 1.94, 1.94),
            (-16.84, 0, 7.12, 3.28, 3.28),
            (-14.98, 0, 7.12, 3.92, 3.92),
            (9.7, 0, 7.12, 3.92, 3.92),
            (11.61, 0, 7.12, 3.38, 3.38),
            (12.58, 0, 7.12, 1.62, 1.62),
        ],
        power=1,
    )
    for x in (-14.04, -8.63, -3.22, 2.19, 7.6):
        h.form(
            "Strap",
            g,
            [(x, 0, 7.12, 4.01, 4.01), (x + 0.45, 0, 7.12, 4.01, 4.01)],
            power=1,
        )
        b("Saddle", t, (x + 0.22, 3.16, 4.49), (0.59, 1.45, 1.67), 0.05, True)
        b("Gauge", g, (x + 0.23, 3.975, 6.38), (0.88, 0.34, 1.66), 0.077, True)
        b("Sight glass", h.lift, (x + 0.23, 4.16, 6.39), (0.17, 0.069, 1.08), 0, True)
    b("Feed pipe", t, (-2.66, 3.819, 7.34), (28.53, 0.57, 0.55), 0.23, True, True)
    b("Steel", t, (-2.66, 3.768, 8.25), (27.85, 0.356, 0.31), 0.118, True)
    b("Catwalk", g, (-2.89, 0, 10.72), (25.46, 1.57, 0.92), 0.072, major=True)
    if h.far:
        b("Catwalk guard", g, (-2.84, 0, 11.38), (24.86, 1.39, 1.44), major=True)
    ship.rail(-2.84, 0.72, 11.15, 24.86)
    for x in (-12.1, -6.71, -1.3, 4.11):
        b("Pump", t, (x, 0, 11.34), (1.51, 1.16, 0.5), 0.16)
        b("Cap", g, (x, 0, 11.64), (0.91, 0.82, 0.15))
    for i, (radius, mat) in enumerate(
        [(1.97, g), (1.67, t), (1.36, g), (0.87, p), (0.57, g)]
    ):
        x = -17.57 - i * 0.14
        h.form(
            "Pressure door",
            mat,
            [(x, 0, 7.12, radius, radius), (x + 0.39, 0, 7.12, radius, radius)],
            power=1,
            detail=True,
        )
    for z in (4.54, 5.24, 5.94, 6.64, 7.34, 8.04):
        b("Ladder rung", t, (-17.92, 0, z), (0.24, 1.42, 0.107), 0)
    b("Ladder", g, (-17.91, 0.63, 6.09), (0.21, 0.15, 4.83), 0.03, True)
    b("Pump room", t, (14.28, 0, 5.11), (4.44, 6.98, 2.94), 0.47, major=True)
    ship.bridge(14.7, 6.46, 3.92)
    for x in (13, 13.58, 14.16, 14.74, 15.32):
        b("Intake", g, (x, 3.477, 5.16), (0.32, 0.16, 1.79), 0.048, True)


build("cistern", design, (0.59, 0.658, 0.672), (0.016, 0.32, 0.37), (0.17, 0.91, 0.71))
