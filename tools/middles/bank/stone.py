"""Tileable mineral grain, pores, lime deposits and runoff for the bank."""

from pathlib import Path

import numpy as np
from PIL import Image

root = Path(__file__).parent / "maps"
root.mkdir(exist_ok=True)
rng = np.random.default_rng(465)
n = 2048


def field(w, h):
    a = rng.standard_normal((h, w), dtype="f")
    return np.asarray(
        Image.fromarray(np.pad(a, 1, mode="wrap")).resize(
            (n, n), Image.Resampling.BICUBIC, box=(1, 1, w + 1, h + 1)
        )
    )


def write(name, arr):
    Image.fromarray(np.clip(arr, 0, 255).astype("uint8")).save(
        root / (name + ".jpg"), quality=95, subsampling=0
    )


fine = field(n, n)
cloud = field(7, 8) * 0.47 + field(29, 31) * 0.28 + field(132, 126) * 0.21
pores = np.maximum(0, field(584, 592) + 0.37 * fine - 1.46)
streak = np.maximum(0, field(94, 5) + 0.38 * cloud - 0.59)
h = 0.076 * fine + 0.25 * field(312, 313) - 0.77 * pores + 0.071 * cloud
shade = (
    1
    + 0.094 * cloud
    + 0.047 * fine
    - 0.179 * pores
    - 0.103 * streak
    + 0.045 * field(6, 127)
)
write("stone", shade[:, :, None] * np.array([186, 166, 133], dtype="f"))
a, b = np.gradient(h)
v = np.stack((-b, a, np.ones_like(a)), axis=2)
write("relief", 127.5 + 127.5 * v / np.linalg.norm(v, axis=2, keepdims=True))
