"""Lay out the Cycles inspection renders."""

from PIL import Image, ImageOps
from pathlib import Path
import sys

tmp = Path(".work")


def plate(label, width):
    pic = Image.open(tmp / (label + ".png")).convert("RGBA")
    pic = pic.crop(pic.getbbox())
    return pic.resize(
        (width, round(pic.height * width / pic.width)), Image.Resampling.LANCZOS
    )


def sheet(items, width, out):
    gap = width // 38
    photos = [plate(label, width - 2 * gap) for label in items]
    h = sum(p.height for p in photos) + (len(photos) + 1) * gap
    bg = Image.new("RGB", (width, h))
    y = 0
    for i, p in enumerate(photos):
        height = p.height + gap + (gap // 2 if i == 0 else 0)
        if i == len(photos) - 1:
            height = h - y
        grad = ImageOps.colorize(
            Image.linear_gradient("L"), (29, 43, 56), (69, 88, 103)
        ).resize((width, height))
        bg.paste(grad, (0, y))
        bg.paste(p, (gap, y + (height - p.height) // 2), p)
        y += height
    bg.save(out, quality=95, subsampling=0)


if "views" in sys.argv:
    for folder in Path("vehicles").glob("metro_*"):
        for angle in ("front", "back", "side"):
            sheet(
                [folder.name.removeprefix("metro_") + "_" + angle],
                1080,
                folder / ("view_" + angle + ".png"),
            )
if "render" in sys.argv:
    sheet(["metro_front", "metro_side", "goods_front", "goods_side"], 2700, "metro.jpg")
