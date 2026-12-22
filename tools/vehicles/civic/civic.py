"""Civic hardware. Positions and full dimensions in metres."""

import sys
from pathlib import Path

import bmesh
from finish import finish, preview
from mathutils import Vector

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "highline"))
from highline import Hull
from highline import build as export_vehicle

__all__ = ["Workshop", "build"]


def build(model, design, paint, trim, lift):
    def assemble(h):
        design(h)
        finish(h, trim)

    export_vehicle(model, assemble, paint, trim, lift, tall=True, preview=preview)


class Workshop:
    def __init__(self, hull):
        self.h = hull

    def block(
        self, name, mat, at, size, r=0.035, pair=False, major=False, rotation=None
    ):
        """Rounded panel or structural member. Only major parts survive at distance."""
        if self.h.far and not major:
            return
        mesh = bmesh.new()
        bmesh.ops.create_cube(mesh, size=1)
        for v in mesh.verts:
            for axis, d in enumerate(size):
                v.co[axis] *= d
        if r and not self.h.far:
            bmesh.ops.bevel(
                mesh,
                geom=list(mesh.edges),
                offset=min(r, min(size) * 0.42),
                segments=2 if major else 1,
                affect="EDGES",
            )
        mesh.verts.index_update()
        faces = [tuple(v.index for v in f.verts) for f in mesh.faces]
        points = [
            Vector(at) + (rotation @ v.co if rotation else v.co) for v in mesh.verts
        ]
        mesh.free()
        for s in (1, -1) if pair else (1,):
            Hull.mesh(name, mat, [(x, y * s, z) for x, y, z in points], faces, False)

    def bar(self, name, mat, a, b, width, pair=False, major=False):
        axis = Vector(b) - Vector(a)
        self.block(
            name,
            mat,
            (Vector(a) + Vector(b)) / 2,
            (width, width, axis.length + 0.03),
            width * 0.22,
            pair,
            major,
            Vector((0, 0, 1)).rotation_difference(axis),
        )

    def pods(self, stations, y, length=0.88):
        h = self.h
        for x in stations:
            for name, mat, z, height, w in [
                ("Lift duct", h.glass, 0.36, 0.36, 0.35),
                ("Ion skirt", h.lift, 0.102, 0.102, 0.29),
            ]:
                h.form(
                    name,
                    mat,
                    [
                        (x - length, y, z, w * 0.72, height * 0.77),
                        (x, y, z, w, height),
                        (x + length, y, z, w * 0.54, height * 0.62),
                    ],
                    True,
                    0.42,
                )
            if not h.far:
                if x == stations[0]:
                    h.jets(x - length - 0.025, y, 0.35, 0.222, 0.174)
                for dx in (-0.36, -0.16, 0.04):
                    self.block(
                        "Cooling vane",
                        h.trim,
                        (x + dx, y + 0.32, 0.342),
                        (0.07, 0.084, 0.28),
                        0.012,
                        True,
                    )

    def cab(self, nose, width, base=1):
        """High visibility operator bubble with a wraparound brow."""
        h = self.h
        h.form(
            "Cockpit",
            h.glass,
            [
                (nose - 2.12, 0, base + 0.46, width * 0.82, 0.65),
                (nose - 1.67, 0, base + 0.68, width, 0.88),
                (nose - 0.75, 0, base + 0.65, width, 0.81),
                (nose - 0.08, 0, base + 0.2, width * 0.78, 0.3),
            ],
            power=0.42,
        )
        self.block(
            "Visor",
            h.paint,
            (nose - 1.39, 0, base + 1.48),
            (1.38, width * 1.86, 0.174),
            0.1,
            major=True,
        )
        self.block(
            "Beacon base",
            h.glass,
            (nose - 1.42, 0, base + 1.592),
            (0.36, width * 1.61, 0.11),
        )
        self.block(
            "Rotator",
            h.tail,
            (nose - 1.42, width * 0.56, base + 1.603),
            (0.31, width * 0.42, 0.119),
            0.05,
            True,
            True,
        )
        if not h.far:
            h.band(
                "Cockpit",
                "Pillar",
                h.paint,
                [(nose - 1.74, -1.61, 3.52), (nose - 1.62, -1.61, 3.52)],
                0.036,
                8,
            )
            h.band(
                "Cockpit",
                "Gasket",
                h.trim,
                [
                    (nose - 1.73, -0.52, -0.19),
                    (nose - 0.8, -0.65, -0.34),
                    (nose - 0.09, -0.9, -0.42),
                ],
                0.03,
            )
            h.band(
                "Cockpit",
                "Windscreen mullion",
                h.trim,
                [(nose - 0.91, 4.966, 5), (nose - 0.08, 4.95, 5)],
                0.023,
                1,
            )
            self.block(
                "Center seal",
                h.trim,
                (nose - 0.081, 0, base + 0.226),
                (0.052, 0.061, 0.546),
            )
            # Separate the side windows from the windscreen along its raked edge.
            h.band(
                "Cockpit",
                "A post",
                h.trim,
                [(nose - 0.785, -0.56, 3.05), (nose - 0.712, -0.56, 3.18)],
                0.022,
                8,
            )
            h.band(
                "Cockpit",
                "Wiper blade",
                h.glass,
                [(nose - 0.206, 3.05, 4.89), (nose - 0.178, 3.05, 4.89)],
                0.028,
                6,
            )
            h.band(
                "Cockpit",
                "Wiper arm",
                h.trim,
                [(nose - 0.196, 4.23, 4.33), (nose - 0.084, 3.13, 3.24)],
                0.042,
                2,
            )
            self.block(
                "Pivot",
                h.glass,
                (nose - 0.077, width * 0.636, base + 0.441),
                (0.087, 0.094, 0.085),
                0.012,
                True,
            )
            for dx in (-1.505, -0.91):
                h.band(
                    "Cockpit",
                    "Sill catch",
                    h.glass,
                    [(nose + dx, -0.6, -0.11), (nose + dx + 0.069, -0.6, -0.11)],
                    0.049,
                )
        self.block(
            "Lamp socket",
            h.glass,
            (nose - 0.064, width * 0.58, base - 0.11),
            (0.17, 0.61, 0.24),
            0.06,
            True,
        )
        self.block(
            "Beam",
            h.head,
            (nose + 0.011, width * 0.58, base - 0.11),
            (0.094, 0.45, 0.108),
            0.032,
            True,
            True,
        )
        for z in (0.826, 0.943, 1.06):
            self.block("Grille", h.glass, (nose, 0, z), (0.064, 0.68, 0.051))

    def chassis(self, rear, nose, w):
        h = self.h
        h.form(
            "Sled",
            h.paint,
            [
                (rear, 0, 0.87, w * 0.87, 0.37),
                (rear + 0.56, 0, 0.85, w, 0.49),
                (nose - 1.6, 0, 0.85, w, 0.52),
                (nose, 0, 0.93, w * 0.79, 0.32),
            ],
            power=0.4,
        )
        self.block(
            "Rub rail",
            h.glass,
            ((rear + nose) / 2, w - 0.04, 0.81),
            (nose - rear - 1.2, 0.15, 0.24),
            0.06,
            True,
        )
        self.block(
            "Rear sill",
            h.glass,
            (rear, 0, 0.82),
            (0.18, w * 1.78, 0.35),
            0.072,
            major=True,
        )
        self.block(
            "Tail",
            h.tail,
            (rear - 0.094, w * 0.66, 0.84),
            (0.095, 0.47, 0.135),
            0.032,
            True,
            True,
        )
        for i in range(-2, 3):
            self.bar(
                "Warning stripe",
                h.trim,
                (rear - 0.1, 0.21 * i - 0.06, 0.72),
                (rear - 0.1, 0.21 * i + 0.06, 0.91),
                0.08,
            )

        if not h.far:
            for x in (
                rear + 1.04,
                rear + 1.31,
                (nose + rear) / 2,
                nose - 1.8,
                nose - 1.53,
            ):
                self.block(
                    "Rail bolt",
                    h.trim,
                    (x, w + 0.037, 0.81),
                    (0.063, 0.038, 0.064),
                    0.009,
                    True,
                )
            for x in (rear + 0.99, nose - 1.73):
                self.block(
                    "Reflective tab",
                    h.trim,
                    (x + 0.137, w + 0.038, 0.81),
                    (0.158, 0.038, 0.05),
                    0,
                    True,
                )
