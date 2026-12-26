"""Paint existing panels. All coordinates are in the vehicle's local metres."""

from math import sin
import bmesh

# A replacement panel on one side. Mixed-route fleets share a single livery.
REPAIRS = {
    "Hatch": (0.12, 0.34, 0.41),
    "Locker": (0.31, 0.11, 0.065),
    "Door leaf": (0.51, 0.60, 0.57),
    "Case": (0.035, 0.26, 0.24),
    "Cowl": (0.55, 0.22, 0.04),
    "Clamp": (0.16, 0.28, 0.32),
    "Brace": (0.46, 0.21, 0.045),
    "Support": (0.13, 0.27, 0.25),
    "Saddle": (0.24, 0.095, 0.045),
    "Twist lock": (0.09, 0.31, 0.29),
}
SCRAP = {
    "Repair": (0.06, 0.39, 0.42),
    "Hopper rim": (0.36, 0.087, 0.025),
    "Packer": (0.38, 0.32, 0.18),
    "Chute": (0.09, 0.08, 0.035),
    "Bin lifter": (0.45, 0.16, 0.028),
}
RUST = (0.19, 0.048, 0.017)


def prepare(mesh, name, far, paint):
    if name in REPAIRS or name == "Reinforcement":
        x, y, _ = mesh.vertices[0].co
        if name == "Reinforcement":
            return (0.047, 0.27, 0.31) if (x < -1) == (y > 0) else RUST
        if y > 0 and (x < 0 or name == "Locker"):
            return REPAIRS[name]
    if name in {"Compactor", "Packer"}:
        if not far:
            # Sample run-off between the hoops without moving the surface.
            bm = bmesh.new()
            bm.from_mesh(mesh)
            if name == "Packer":
                edges = min(bm.faces, key=lambda f: f.calc_center_median().x).edges
                cuts = 30
            else:
                edges = bm.edges
                cuts = 2
            bmesh.ops.subdivide_edges(
                bm, edges=list(edges), cuts=cuts, use_grid_fill=True
            )
            bm.to_mesh(mesh)
            bm.free()
        if name == "Compactor":
            return paint
    return SCRAP.get(name)


def stain(name, pos, color):
    x, y, z = pos
    # Irregular oxidation and faded paint. The same point gets the same value
    # on neighbouring faces, even after a rebuild.
    variation = sin(x * 133.7 + y * 79.1 + z * 113.5) * 43758.5453 % 1
    if name in SCRAP or name in {
        "Compactor",
        "Structural hoop",
        "Roller",
        "Reinforcement",
    }:
        color = residue(name, pos, color)
        scale = 0.59 + 0.59 * variation
        return tuple(c * scale for c in color)
    return residue(name, pos, color)


def residue(name, pos, color):
    x, y, z = pos
    if name == "Compactor":
        # Corrosion follows the lower seam and bleeds down from the hoop bolts.
        edge = 1.43 + 0.17 * sin(11 * x + y) + 0.12 * sin(23 * x)
        if z < edge or (x < -3.13 and z < 2.85 + 0.29 * sin(15 * y)):
            return RUST if z > edge - 0.26 else (0.095, 0.031, 0.016)
        for seam in (-3.0, -1.88, -0.76, 0.36, 1.48):
            d = abs(x - seam - 0.08 * sin(7 * seam + y))
            if z < 3.12 and d < 0.044 + 0.13 * (z - 1.48):
                return RUST if d < 0.14 else (0.29, 0.1, 0.037)
    elif name in {"Packer", "Hopper rim", "Bin lifter", "Chute", "Roller", "Fork"}:
        if name == "Packer":
            # Uneven runoff from the lip down to the compaction teeth.
            for centre, end in [
                (-0.84, 2.58),
                (-0.59, 2.39),
                (-0.46, 2.62),
                (0.13, 2.49),
                (0.68, 2.35),
                (0.88, 2.72),
            ]:
                if z > end and abs(y - centre) < 0.034 + 0.48 * (z - 2.59) ** 2:
                    return (0.072, 0.041, 0.009)
            return RUST if z > 2.89 + 0.046 * sin(19 * y) else color
        if z < 1.28:
            return (0.085, 0.078, 0.021)
        if sin(12 * y + 5 * z + 3 * x) > 0.1:
            return RUST
    elif name in {"Case", "Saddle", "Support", "Twist lock", "Strap"}:
        if sin(7 * x + 3 * y + z) > 0.62:
            return RUST
    return color
