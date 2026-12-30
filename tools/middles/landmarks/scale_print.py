"""Print the enamel dial and bake wear into the foundry finishes."""

from math import cos, radians, sin
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFont

here = Path(__file__).resolve().parent
out = here / "scale_maps"
out.mkdir(exist_ok=True)
rng = np.random.default_rng(500)


def noise(n):
    a = rng.standard_normal((n, n)).astype("float32")
    return np.asarray(Image.fromarray(a).resize((2048, 2048), Image.Resampling.BICUBIC))


def save(name, rgb):
    Image.fromarray(np.clip(rgb, 0, 255).astype("uint8")).save(
        out / (name + ".jpg"), quality=94
    )


face = Image.new("RGB", (2048, 2048), "#fbe8be")
draw = ImageDraw.Draw(face)
ink = "#142f35"
red = "#a52e17"


def ring(r, w, color=ink):
    draw.ellipse((1024 - r, 1024 - r, 1024 + r, 1024 + r), outline=color, width=w)


def text(x, y, s, size, color=ink, serif=False):
    family = "Serif" if serif else "Sans"
    font = ImageFont.truetype(
        "/usr/share/fonts/truetype/dejavu/DejaVu" + family + "-Bold.ttf", size
    )
    draw.text((1024 + x, 1024 + y), s, font=font, fill=color, anchor="mm")


for r, w in [(976, 10), (952, 3), (907, 7), (900, 2), (212, 9), (195, 3)]:
    ring(r, w)
for i in range(-60, 61):
    a = radians(2.2 * i)

    def at(r, a=a):
        return 1024 + r * sin(a), 1024 - r * cos(a)

    color = red if abs(i) >= 50 or i == 0 else ink
    length, width = (143, 20) if i % 10 == 0 else (102, 10) if i % 5 == 0 else (62, 5)
    draw.line((at(906), at(906 - length)), fill=color, width=width)
    if i % 10 == 0:
        text(646 * sin(a), -646 * cos(a), str(abs(i) // 10), 132, color)
    if i < 60:
        draw.arc(
            (510, 510, 1538, 1538),
            i * 2.2 - 90,
            i * 2.2 - 87.5,
            fill=color,
            width=18 if abs(i) >= 50 else 5,
        )
text(0, -360, "T O N N E S", 67)
text(0, 315, "TANGLE", 147, serif=True)
text(0, 437, "M A R K E T", 78)
text(0, 592, "WEIGHTS  &  MEASURES", 40)
text(0, 699, "No.  0500", 60, red, True)
for d in [-1, 1]:
    draw.line((1024 + 180 * d, 1725, 1024 + 385 * d, 1725), fill=red, width=7)
y, x = np.ogrid[-1024:1024, -1024:1024]
edge = np.clip((x * x + y * y) / 1024**2, 0, 1)
grain = noise(2048)
cloud = noise(12) + 0.5 * noise(70) + 0.25 * noise(330)
save(
    "dial",
    np.asarray(face) * (1 - 0.34 * edge**8)[:, :, None]
    + (3 * grain + cloud * (4 + 12 * edge**6))[:, :, None],
)
# Worn teal paint exposes the same oxidised substrate as the brass castings.
scratch = noise(510) + 0.5 * grain
oxide = np.clip(0.26 * cloud + 0.1 * scratch, 0, 1)
chips = np.clip((scratch + 0.64 * cloud - 2.5) * 3, 0, 1)
for name, base, patina, rough, metal in [
    ("foundry", (16, 102, 96), (69, 41, 25), 0.36, 0.19),
    ("bronze", (206, 135, 62), (49, 88, 73), 0.32, 0.78),
]:
    mask = chips if name == "foundry" else oxide**1.8
    rgb = np.array(base) + (np.array(patina) - base) * mask[:, :, None]
    save(name, rgb + (grain * 4 + cloud * 7)[:, :, None])
    save(
        name + "_orm",
        255
        * np.stack(
            (
                np.ones_like(grain),
                rough + 0.32 * oxide + 0.03 * grain,
                metal + (0.52 if name == "foundry" else -0.44) * mask,
            ),
            axis=2,
        ),
    )
    dy, dx = np.gradient(0.15 * chips + 0.05 * scratch + 0.1 * oxide)
    save(
        name + "_normal", 127.5 + 127.5 * np.stack((-dx, dy, np.ones_like(dx)), axis=2)
    )
