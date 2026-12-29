"""Generate physical surface maps and the type atlas for Last Call."""

from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFont

root = Path(__file__).parent / "maps"
root.mkdir(exist_ok=True)
rng = np.random.default_rng(455)
N = 2048
y, x = np.indices((N, N), dtype=np.float32)


def noise(w, h=None):
    h = h or w
    a = rng.standard_normal((h, w), dtype=np.float32)
    return np.array(
        Image.fromarray(np.pad(a, 1, mode="wrap")).resize(
            (N, N), Image.Resampling.BICUBIC, box=(1, 1, w + 1, h + 1)
        )
    )


def save(name, arr):
    Image.fromarray(np.clip(arr, 0, 255).astype("uint8")).save(
        root / (name + ".jpg"), quality=96, subsampling=0
    )


def surface(name, col, val, relief, strength):
    save(name, val[:, :, None] * np.array(col, dtype="f"))
    a, b = [(np.roll(relief, 1, i) - np.roll(relief, -1, i)) * strength for i in (1, 0)]
    v = np.stack((a, -b, np.ones_like(a)), axis=-1)
    save(name + "_normal", 127.5 + 127.5 * v / np.linalg.norm(v, axis=2, keepdims=True))


fine = noise(N)
spots = noise(8) * 0.45 + noise(31) * 0.33 + noise(108) * 0.22 + noise(470) * 0.19
scratch = Image.new("L", (N, N))
d = ImageDraw.Draw(scratch)
for i in range(2400):
    u, v = rng.integers(N, size=2)
    d.line(
        (u, v, u + rng.normal(0, 52), v + rng.normal(0, 19)),
        int(rng.integers(20, 200)),
        1,
    )
scuff = np.asarray(scratch) / 255.0
warp = y + noise(4, 9) * 14 + noise(10, 24) * 3 + noise(54, 80) * 0.64
for u, v, r in [(371, 659, 52), (1557, 1585, 39), (1195, 358, 20)]:
    t = ((x - u) * 0.44) ** 2 + (y - v) ** 2
    warp += (y - v) * 2.6 * np.exp(-t / r**2)


def vein(w, h):
    return noise(w, h)[warp.astype("int32") % N, x.astype("int32")]


grain = vein(8, 165) * 0.11 + vein(38, 840) * 0.095 + vein(70, 1600) * 0.063
rings = np.sin(warp * 0.165 + vein(6, 39) * 1.7)
pores = np.maximum(0, vein(190, 1670) - 1.12)
grain += 0.055 * rings - 0.14 * np.maximum(0, rings - 0.72) * 3 - 0.23 * pores
surface(
    "timber",
    (139, 84, 51),
    0.95 + grain + 0.09 * spots + 0.038 * fine + 0.42 * scuff,
    grain + 0.03 * fine - 0.6 * scuff,
    0.6,
)
ox = np.clip((spots + 0.12 * fine - 0.33) * 1.3, 0, 1)
brushed = noise(18, N) * 0.045
surface(
    "alloy",
    (202, 151, 81),
    0.94 + brushed + 0.06 * fine - 0.55 * ox + 0.074 * spots - 0.47 * scuff,
    brushed + 0.045 * fine - 0.3 * ox - 0.55 * scuff,
    0.65,
)
weave = np.sin(x * np.pi / 2) * np.cos(y * np.pi / 2)
surface(
    "baize",
    (47, 86, 72),
    0.92 + 0.26 * fine + 0.13 * weave + 0.13 * spots - 0.44 * ox,
    0.3 * fine + 0.14 * weave,
    0.31,
)
surface(
    "enamel",
    (63, 120, 118),
    0.91 + 0.09 * spots + 0.06 * fine - 0.52 * ox + 0.45 * scuff,
    0.09 * fine - 0.65 * ox - 0.45 * scuff,
    0.55,
)

atlas = Image.new("RGB", (N, N), "#28211c")
d = ImageDraw.Draw(atlas)


def panel(x, y, w, h, bg, fg, lines):
    d.rectangle((x, y, x + w - 1, y + h - 1), bg)
    d.rectangle((x + 6, y + 6, x + w - 7, y + h - 7), outline=fg, width=2)
    for s, z, p, font in lines:
        f = ImageFont.truetype(
            "/usr/share/fonts/truetype/dejavu/DejaVu" + font + ".ttf", z
        )
        d.text((x + w / 2, y + h * p), s, fill=fg, font=f, anchor="mm")


cream = "#f6e4b4"
dark = "#29231c"
teal = "#143937"
red = "#972c1c"
ser = "Serif-Bold"
mono = "SansMono"
bold = "Sans-Bold"
for i in range(98):
    panel(
        i % 10 * 200,
        i // 10 * 60,
        200,
        60,
        "#c89550",
        dark,
        [(f"{i + 1:02}", 42, 0.47, ser)],
    )
panel(
    0,
    608,
    1024,
    240,
    teal,
    cream,
    [
        ("L A S T   C A L L   C A B S", 55, 0.32, bold),
        ("D I S P A T C H    /    4 5 5", 36, 0.71, mono),
    ],
)
panel(
    1024,
    608,
    1024,
    240,
    red,
    cream,
    [
        ("N O O D L E S", 95, 0.38, ser),
        ("HOT BROTH     •     OPEN ALL NIGHT", 32, 0.79, bold),
    ],
)
panel(
    0,
    856,
    512,
    288,
    cream,
    red,
    [
        ("LAST CALL CABS", 42, 0.2, ser),
        ("40", 119, 0.50, bold),
        ("RETURN TO DISPATCH", 27, 0.84, mono),
    ],
)
panel(
    512,
    856,
    512,
    288,
    cream,
    dark,
    [
        ("LAST CALL   /   455", 34, 0.18, mono),
        ("NIGHT SHIFT", 54, 0.43, bold),
        ("KEYS IN AT END OF SHIFT", 28, 0.68, mono),
        ("DRIVERS ONLY", 23, 0.84, bold),
    ],
)
panel(
    1024,
    856,
    512,
    288,
    teal,
    cream,
    [
        ("MIDNIGHT MENU", 39, 0.16, bold),
        ("01   Pork broth     8", 32, 0.38, mono),
        ("02   Beef noodles  10", 32, 0.59, mono),
        ("03   Dumplings      6", 32, 0.8, mono),
    ],
)
panel(
    1536,
    856,
    512,
    288,
    cream,
    dark,
    [
        ("DISPATCH", 58, 0.23, ser),
        ("METER INSPECTION", 32, 0.5, bold),
        ("455  /  07–16", 38, 0.75, mono),
    ],
)
panel(
    0,
    1152,
    640,
    880,
    cream,
    dark,
    [
        ("LAST CALL CABS", 49, 0.068, ser),
        ("NIGHT     /     FARE LEDGER", 30, 0.127, mono),
        ("CAB    PICKUP           TOTAL", 30, 0.193, mono),
    ]
    + [
        (f"{i * 3 + 2:02}     {name:14}  {i + 12:2}.50", 29, 0.25 + 0.058 * i, mono)
        for i, name in enumerate(
            [
                "STACKS",
                "LADLE",
                "GATE 04",
                "PIER 11",
                "MARKET",
                "EAST LIFT",
                "LADLE",
                "GATE 12",
                "LOWER DECK",
                "MARKET",
                "LADLE",
                "WEST LIFT",
            ]
        )
    ],
)
for i in range(14):
    d.line((24, 1340 + i * 51, 612, 1340 + i * 51), fill="#957961", width=2)
for i, name in enumerate(
    [
        "FARES   /   NIGHT",
        "ROUTES   /   455",
        "SERVICE   LOG",
        "CASH   BOOK",
        "DRIVER   FILES",
        "LOST   PROPERTY",
    ]
):
    panel(648, 1152 + i * 144, 600, 138, cream, teal, [(name, 45, 0.48, bold)])
panel(
    1256,
    1152,
    780,
    416,
    cream,
    red,
    [
        ("LAST CALL CABS", 69, 0.21, ser),
        ("KEEP CLEAR", 88, 0.49, bold),
        ("ACTIVE LIFT   /   BAY 01", 40, 0.78, mono),
    ],
)
panel(
    1256,
    1576,
    780,
    452,
    cream,
    dark,
    [
        ("LAST CALL CABS", 65, 0.14, ser),
        ("DISPATCH     /     455", 39, 0.31, mono),
        ("FARE  RECEIPT     01623", 41, 0.51, mono),
        ("NIGHT RATE      13.50", 41, 0.69, mono),
        ("PAID    •    THANK YOU", 35, 0.86, bold),
    ],
)
save(
    "print",
    np.asarray(atlas) * (0.966 + 0.044 * fine + 0.07 * spots - 0.41 * ox)[:, :, None]
    + scuff[:, :, None] * 92,
)

# Green and blue are the glTF roughness and metallic channels.
for name, rough, metal in [
    ("timber", 0.776 + 0.15 * grain + 0.046 * spots - 0.134 * scuff, 0),
    (
        "alloy",
        0.619 + 0.218 * ox + 0.089 * brushed + 0.05 * spots - 0.163 * scuff,
        0.78 - 0.54 * ox,
    ),
    ("baize", 0.923 + 0.032 * fine + 0.032 * spots, 0),
    ("enamel", 0.748 + 0.192 * ox + 0.051 * spots, 0.092 + 0.31 * scuff),
]:
    save(
        name + "_orm",
        255
        * np.stack(
            (
                np.ones_like(fine),
                np.clip(rough, 0.47, 0.98),
                np.broadcast_to(metal, fine.shape),
            ),
            axis=2,
        ),
    )

# The top half is a wax-crayon cab drawing, the bottom half is used for notes.
stock = Image.new("RGB", (1024, 1024), "#f2dfac")
pen = ImageDraw.Draw(stock)


def crayon(points, col, width=5):
    for _ in range(4):
        pen.line(
            [(a + rng.integers(-4, 5), b + rng.integers(-4, 5)) for a, b in points],
            fill=col,
            width=width,
            joint="curve",
        )


blue = "#39557a"
orange = "#de8925"
for i in range(17):
    a = i * 62
    h = int(rng.integers(318, 481))
    crayon([(a, 506), (a + 4, h), (a + 51, h - 3), (a + 55, 510)], blue, 3)
    for yy in range(h + 17, 500, 32):
        crayon([(a + 16, yy), (a + 32, yy + 3)], orange, 4)
for k in range(16):
    a = k * np.pi / 8
    crayon(
        [
            (888 + np.cos(a) * 67, 104 + np.sin(a) * 67),
            (888 + np.cos(a) * 97, 104 + np.sin(a) * 97),
        ],
        orange,
    )
for r in range(10, 66, 6):
    pen.ellipse((888 - r, 104 - r, 888 + r, 104 + r), outline=orange, width=7)
cab = [
    (208, 323),
    (235, 196),
    (341, 179),
    (395, 100),
    (587, 83),
    (652, 172),
    (775, 198),
    (803, 302),
    (726, 332),
    (208, 323),
]
pen.polygon(cab, "#ffca35")
for j in range(200):
    u = int(rng.integers(241, 765))
    v = int(rng.integers(208, 315))
    pen.line((u, v, u + 17, v - 12), fill=orange, width=3)
crayon(cab, blue)
for shape in [
    [(360, 177), (407, 109), (492, 105), (498, 173)],
    [(517, 105), (582, 96), (634, 174), (514, 180)],
]:
    pen.polygon(shape, "#abcacf")
    crayon(shape + [shape[0]], blue, 3)
for x0 in (306, 678):
    crayon([(x0 - 44, 329), (x0 - 27, 352), (x0 + 40, 351), (x0 + 56, 326)], blue)
    for t in (-20, 1, 26):
        crayon([(x0 + t, 364), (x0 + t - 13, 393)], "#3ab5b9")
for k in range(19):
    u = 250 + k * 27
    pen.rectangle((u, 239 + 14 * (k % 2), u + 26, 253 + 14 * (k % 2)), blue)
crayon([(436, 89), (442, 57), (539, 49), (547, 87)], blue)
for k in range(3):
    crayon([(35, 179 + 41 * k), (193, 203 + 34 * k)], blue, 2)
crayon(
    [
        (799, 381),
        (754, 345),
        (758, 331),
        (776, 331),
        (795, 347),
        (811, 322),
        (835, 326),
        (841, 344),
        (799, 383),
    ],
    red,
    5,
)
for k in range(2):
    u = k * 512
    pen.rectangle((u, 512, u + 511, 1023), ["#ead380", "#c3d4bf"][k])
    for v in range(598, 1024, 57):
        pen.line((u + 26, v, u + 486, v - 1), fill="#8c9c8d", width=2)
    for j, s in enumerate(
        [
            ["Ozzie —", "Milk on your", "way back?", "    — N"],
            ["Nana,", "I fixed the lamp.", "  Ozzie"],
        ][k]
    ):
        f = ImageFont.truetype("/usr/share/fonts/truetype/lato/Lato-Italic.ttf", 52)
        pen.text((u + 47, 541 + j * 113), s, font=f, fill=blue)
    pen.arc((u + 259, 787, u + 501, 1031), 12, 288, fill="#b99a65", width=4)
save(
    "keepsakes",
    np.asarray(stock)
    * (0.98 + 0.043 * fine[:1024, :1024] + 0.025 * spots[:1024, :1024])[:, :, None],
)
