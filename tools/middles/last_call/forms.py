"""Cross sections for turned, stamped and bent parts. All dimensions in metres."""

from math import cos, pi, sin, tau

from frontage import mesh
from mathutils import Matrix, Vector


def loft(rows, material, cap=True):
    n = len(rows[0])
    end = (len(rows) - 1) * n
    assert all(len(row) == n for row in rows)
    faces = [
        (i + k, i + (k + 1) % n, i + n + (k + 1) % n, i + n + k)
        for i in range(0, end, n)
        for k in range(n)
    ]
    if cap:
        faces.extend([tuple(reversed(range(n))), tuple(range(end, end + n))])
    mesh([p for row in rows for p in row], faces, material)


def turn(origin, profile, material, n=64, angle=0, aspect=1):
    transform = Matrix.Rotation(angle, 3, "X")
    loft(
        [
            [
                Vector(origin)
                + transform
                @ Vector((r * cos(t * tau / n), r * aspect * sin(t * tau / n), z))
                for t in range(n)
            ]
            for z, r in profile
        ],
        material,
    )


def tube(path, radius, material, n=12):
    path = list(map(Vector, path))
    rows = []
    for i, p in enumerate(path):
        t = (path[min(i + 1, len(path) - 1)] - path[max(0, i - 1)]).normalized()
        if i == 0:
            u = t.orthogonal().normalized()
        v = t.cross(u).normalized()
        u = v.cross(t)
        r = radius if isinstance(radius, float) else radius[i]
        rows.append(
            [p + r * (u * cos(k * tau / n) + v * sin(k * tau / n)) for k in range(n)]
        )
    loft(rows, material)


def key(origin, size, material, trim, variant, angle=0, wall=False):
    # A continuous grooved blade with a bevelled tip, six V cuts and a stop shoulder.
    rot = Matrix.Rotation(pi / 2 if wall else 0, 3, "X") @ Matrix.Rotation(
        angle, 3, "Z"
    )

    def pos(x, y, z):
        return Vector(origin) + rot @ Vector((x, y, z)) * size

    stations = [(-0.156, 0.004), (-0.15, 0.011)]
    for k in range(6):
        y = -0.143 + 0.012 * k
        w = 0.005 + 0.001 * ((variant * 3 + k * k + variant * k) % 7)
        stations.extend(
            [(y - 0.005, 0.012), (y - 0.001, w), (y + 0.001, w), (y + 0.005, 0.012)]
        )
    stations.extend(
        [
            (-0.067, 0.012),
            (-0.066, 0.019),
            (-0.059, 0.019),
            (-0.053, 0.014),
            (-0.038, 0.014),
        ]
    )
    rows = []
    for y, w in stations:
        section = [
            (-0.012, -0.003),
            (-0.01, -0.005),
            (w - 0.001, -0.005),
            (w, -0.003),
            (w, 0.003),
            (w - 0.001, 0.005),
            (0.002, 0.005),
            (0.0005, 0.002),
            (-0.002, 0.002),
            (-0.004, 0.005),
            (-0.008, 0.005),
            (-0.009, 0.003),
            (-0.011, 0.003),
            (-0.012, 0.002),
        ]
        rows.append([pos(x, y, z) for x, z in reversed(section)])
    loft(rows, material)
    # Rolled bow with an eccentric hole for the ring. Profiles run round the inside too.
    n = 48 if not wall else 28

    def outline(i, f, z):
        t = i * tau / n
        c, s = cos(t), sin(t)
        r = 0.04 / (abs(c) ** 4 + abs(s) ** 4) ** 0.25 if variant % 3 else 0.043
        r *= 1 + 0.046 * cos(6 * t + pi) * (variant % 2)
        return pos(
            c * (0.012 * (1 - f) + r * f),
            0.001 + 0.01 * s * (1 - f) + f * (r * s - 0.019),
            z,
        )

    levels = [
        (0, -0.003),
        (0.04, -0.006),
        (0.936, -0.006),
        (1, -0.003),
        (1, 0.003),
        (0.94, 0.006),
        (0.05, 0.006),
        (0, 0.003),
        (0, -0.003),
    ]
    loft([[outline(i, f, z) for i in range(n)] for f, z in levels], material, False)
    # Raised rolled border and grip ribs.
    tube([outline(i, 0.852, 0.006) for i in range(n + 1)], 0.0013 * size, trim, 7)
    for j in range(4):
        y = -0.024 - j * 0.005
        tube([pos(-0.022, y, 0.006), pos(0.022, y, 0.006)], 0.0011 * size, trim, 8)
