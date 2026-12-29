"""Sun-bleached duck cloth, common twill normal and colourways."""

from pathlib import Path

import numpy as np
from PIL import Image

out = Path(__file__).parent / "maps"
out.mkdir(exist_ok=True)
rng = np.random.default_rng(485)
n = 1024
y, x = np.mgrid[:n, :n]


def noise(w, h):
    return np.asarray(
        Image.fromarray(rng.standard_normal((h, w), dtype="f")).resize(
            (n, n), Image.Resampling.BICUBIC
        )
    )


warp = np.sin(x * 1.57 + noise(15, 15) * 0.38)
weft = np.cos(y * 1.57 + noise(19, 19) * 0.44)
grain = warp * weft + 0.43 * noise(n, n)
h = 0.14 * grain + noise(48, 12) * 0.9 + noise(320, 220) * 0.2
v, u = np.gradient(h)
xyz = np.stack([-u, -v, np.ones_like(h)], axis=2)


def write(name, a):
    Image.fromarray(np.uint8(np.clip(a, 0, 255))).save(
        out / (name + ".jpg"), quality=94
    )


write("twill", 127.5 * (1 + xyz / np.linalg.norm(xyz, axis=2, keepdims=True)))
for name, color in [
    ("madder", [166, 51, 30]),
    ("curry", [221, 145, 46]),
    ("indigo", [51, 80, 102]),
    ("pine", [39, 119, 106]),
    ("flax", [218, 190, 142]),
]:
    dirt = (
        noise(13, 18) * 0.06
        + noise(98, 44) * 0.043
        + noise(162, 4) * 0.027
        + 0.073 * grain
    )
    dirt -= np.maximum(noise(160, 160) - 1.68, 0) * 0.36
    write(
        name,
        (1 + dirt[:, :, None]) * color + np.maximum(noise(29, 43), 0)[:, :, None] * 10,
    )
