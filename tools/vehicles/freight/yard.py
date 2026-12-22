"""Shipyard hardware shared by the extra-large fleet. All dimensions in metres."""

import sys
from pathlib import Path

import bpy
from mathutils import Matrix, Vector

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "civic"))
from civic import Workshop
from finish import finish, preview
from highline import build as export

PALETTE = {
    "Oxide": (0.47, 0.106, 0.045),
    "Sand": (0.60, 0.456, 0.239),
    "Baltic": (0.036, 0.18, 0.27),
    "Salt": (0.59, 0.633, 0.605),
    "Jade": (0.029, 0.244, 0.212),
    "Steel": (0.185, 0.223, 0.246),
    "Brass": (0.78, 0.352, 0.03),
    "Rubber": (0.017, 0.023, 0.027),
}


def build(model, design, paint, accent, lift=(0.083, 0.73, 1), scale=(1, 1, 1)):
    def assemble(h):
        design(Ship(h), h)
        for obj in bpy.context.scene.objects:
            obj.data.transform(Matrix.Diagonal((*scale, 1)))
        finish(h, accent, PALETTE)

    def studio(scene):
        preview(scene)
        scene.view_settings.exposure = 0.67
        scene.cycles.samples = 5
        if model != "skiff":
            lamp = bpy.data.lights.new("Reflected city light", "AREA")
            lamp.energy = 5500
            lamp.size = 19
            obj = bpy.data.objects.new("Reflected city light", lamp)
            scene.collection.objects.link(obj)
            obj.location = (-4, -7, -13)
            obj.rotation_euler = Vector((4, 7, 13)).to_track_quat("-Z", "Y").to_euler()

    export(
        model,
        assemble,
        paint,
        accent,
        lift,
        tall=True,
        preview=studio,
        below=model != "skiff",
    )


class Ship(Workshop):
    def belly(self, length, y, z):
        """Paired lift cells, protected plumbing, access covers and position lights."""
        h = self.h
        b = self.block
        n = round(length / 2.55)
        for i in range(n):
            x = length * ((i + 0.5) / n - 0.5)
            b("Steel", h.trim, (x, y, z + 0.071), (2.18, 1.54, 0.68), 0.17, True, True)
            b("Lift duct", h.glass, (x, y, z - 0.23), (1.94, 1.28, 0.35), 0.125, True)
            b(
                "Cell",
                h.lift,
                (x, y, z - 0.39),
                (1.63, 0.97, 0.31 if h.far else 0.17),
                0.068,
                True,
                True,
            )
            b("Rubber", h.glass, (x, y, z - 0.459), (0.95, 0.44, 0.08), 0.031, True)
            if not h.far:
                for dx in (-0.81, 0.81):
                    b(
                        "Steel",
                        h.trim,
                        (x + dx, y + 0.828, z - 0.07),
                        (0.204, 0.43, 0.56),
                        0.048,
                        True,
                    )
                b("Hatch", h.glass, (x, 0, z - 0.02), (2.32, 1.36, 0.41), 0.084)
                b("Steel", h.trim, (x, 0, z - 0.244), (2.08, 1.14, 0.129), 0.041)
                b("Lamp", h.head, (x + 0.73, 0, z - 0.317), (0.164, 0.72, 0.058), 0)
        for offset, mat in ((-0.98, h.trim), (0.98, h.glass)):
            b(
                "Conduit",
                mat,
                (0, y + offset, z - 0.09),
                (length, 0.29, 0.45),
                0.122,
                True,
            )
        for i in range(n + 1):
            x = length * (i / n - 0.5)
            b("Steel", h.trim, (x, y, z + 0.11), (0.16, 2.55, 0.69), 0.039, True)
            b(
                "Fog",
                h.tail,
                (x, y + 1.29, z + 0.02),
                (0.27, 0.154, 0.194),
                0.039,
                True,
                True,
            )
            if h.far:
                b(
                    "Fog mount",
                    h.glass,
                    (x, y + 0.81, z + 0.152),
                    (0.27, 1.16, 0.64),
                    0,
                    True,
                    True,
                )

    def deck(self, L, w, stations):
        """L is half length, w half beam. The cargo floor is at z=3.8."""
        h = self.h
        b = self.block
        h.form(
            "Keel",
            h.paint,
            [
                (-L, 0, 2.41, w * 0.72, 1.17),
                (-L + 2, 0, 2.26, w, 1.58),
                (L - 4, 0, 2.26, w, 1.58),
                (L, 0, 2.75, w * 0.61, 0.93),
            ],
            power=0.46,
        )
        b(
            "Flatbed",
            h.glass,
            (0, 0, 3.62),
            (2 * L - 3, w * 1.91, 0.4),
            0.14,
            major=True,
        )
        b(
            "Rub rail",
            h.glass,
            (-0.52, w - 0.05, 2.38),
            (2 * L - 5.2, 0.32, 0.73),
            0.08,
            True,
        )
        b(
            "Stripe",
            h.trim,
            (-0.52, w + 0.089, 2.45),
            (2 * L - 5.4, 0.104, 0.17),
            0.04,
            True,
        )
        for sign, mat in [(-1, h.tail), (1, h.head)]:
            b(
                "Mask",
                h.glass,
                (sign * (L - 0.07), 0, 2.63),
                (0.39, w * 1.2, 1.04),
                0.14,
            )
            b(
                "Navigation",
                mat,
                (sign * (L + 0.1), w * 0.414, 2.76),
                (0.29, w * 0.29, 0.31),
                0.09,
                True,
                True,
            )
            for i in range(5):
                b(
                    "Grille",
                    h.glass,
                    (sign * (L + 0.149), 0.29 * (i - 2), 2.49),
                    (0.11, 0.145, 0.63),
                    0,
                )
        self.belly(2 * L - 8, w * 0.482, 0.77)
        for x in stations:
            self.engine(x, w)
        for i in range(int((2 * L - 6) // 2)):
            b(
                "Marker",
                h.tail,
                (-L + 2.94 + i * 2, w + 0.15, 2.45),
                (0.29, 0.108, 0.16),
                0,
                True,
            )

    def engine(self, x, y):
        h = self.h
        b = self.block
        h.form(
            "Lift duct",
            h.glass,
            [
                (x - 2.14, y, 1.43, 1.01, 0.94),
                (x - 1.27, y, 1.53, 1.31, 1.3),
                (x + 0.94, y, 1.46, 1.27, 1.14),
                (x + 2.2, y, 1.32, 0.63, 0.65),
            ],
            True,
            0.52,
        )
        b(
            "Ion plenum",
            h.lift,
            (x - 0.17, y, 0.26),
            (3.17, 1.94, 0.52),
            0.2,
            True,
            True,
        )
        b(
            "Armour",
            h.paint,
            (x - 0.08, y + 0.96, 1.64),
            (3.28, 0.69, 1.47),
            0.24,
            True,
            True,
        )
        b("Steel", h.trim, (x - 0.1, y + 1.29, 1.64), (2.66, 0.13, 0.92), 0.045, True)
        b("Rubber", h.trim, (x - 0.1, y + 1.362, 1.64), (2.43, 0.09, 0.73), 0.032, True)
        if not h.far:
            h.jets(x - 2.21, y, 1.45, 0.843, 0.716)
            for i in range(6):
                b(
                    "Fin",
                    h.trim,
                    (x - 1.1 + 0.397 * i, y + 1.416, 1.65),
                    (0.115, 0.146, 0.65),
                    0.025,
                    True,
                )

    def bridge(self, x, z, w):
        """Wraparound observation deck with a mast, bridge wings and range lights."""
        h = self.h
        b = self.block
        b(
            "Wheelhouse",
            h.paint,
            (x, 0, z + 0.66),
            (4.07, 1.72 * w, 1.62),
            0.31,
            major=True,
        )
        h.form(
            "Observation gallery",
            h.glass,
            [
                (x - 2.02, 0, z + 1.81, w * 0.83, 0.63),
                (x - 0.5, 0, z + 1.91, w, 0.74),
                (x + 1.39, 0, z + 1.88, w, 0.69),
                (x + 2.23, 0, z + 1.88, w * 0.81, 0.54),
            ],
            power=0.38,
        )
        b("Brow", h.trim, (x, 0, z + 2.58), (4.41, w * 1.87, 0.416), 0.166, major=True)
        b("Radar", h.glass, (x - 0.86, 0, z + 2.95), (1.37, 1.66, 0.57), 0.143)
        b(
            "Mast",
            h.glass,
            (x - 0.86, 0, z + 3.55),
            (0.222, 0.222, 1.86),
            0.05,
            major=True,
        )
        b("Scanner", h.trim, (x - 0.86, 0, z + 4.19), (0.57, 2.79, 0.24))
        b("Beacon", h.tail, (x - 0.86, 0, z + 4.48), (0.26, 0.26, 0.19))
        b(
            "Wheelhouse door",
            h.glass,
            (x - 2.028, 0, z + 0.56),
            (0.129, 0.914, 1.52),
            0.03,
        )
        for sign in (-1, 1):
            for i in range(-3, 4):
                if i:
                    b(
                        "Cabin light",
                        h.head,
                        (x + sign * 2.033, i * 0.716, z + 0.62),
                        (0.085, 0.451, 0.225),
                        0.012,
                    )
        for end in (-2.02, 2.23):
            for i in range(-3, 4):
                b(
                    "Window post",
                    h.trim,
                    (x + end, w * 0.192 * i, z + 1.86),
                    (0.125, 0.083, 1.34),
                    0,
                )
        for dx in (-1.18, -0.36, 0.46, 1.28):
            b(
                "Port",
                h.glass,
                (x + dx, w * 0.852, z + 0.72),
                (0.57, 0.12, 0.34),
                0.045,
                True,
            )
        if not h.far:
            for dx in (-0.51, 0.34, 1.25):
                h.band(
                    "Observation gallery",
                    "Window post",
                    h.trim,
                    [(x + dx, -2.5, 2.73), (x + dx + 0.084, -2.5, 2.73)],
                    0.042,
                    7,
                )

    def rail(self, x, y, z, length):
        h = self.h
        for dz in (0.48, 1):
            self.block(
                "Safety rail", h.trim, (x, y, z + dz), (length, 0.083, 0.083), 0, True
            )
        n = int(length / 2) + 1
        for i in range(n + 1):
            self.block(
                "Post",
                h.trim,
                (x + length * (i / n - 0.5), y, z + 0.43),
                (0.09, 0.09, 1.22),
                0,
                True,
            )
