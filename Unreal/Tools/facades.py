"""Make repeatable four-bay building materials. Alpha is a glazing mask."""

from pathlib import Path
import random
from PIL import Image, ImageDraw

art = Path(__file__).resolve().parents[1] / "Art"
for name, glass in [("SeoulOffice", True), ("SeoulWall", False)]:
    rng = random.Random(134 + glass)
    im = Image.new("RGBA", (1024, 1024))
    pen = ImageDraw.Draw(im)
    for x in range(0, 1024, 256):
        for y in range(0, 1024, 256):

            def rect(x1, y1, x2, y2, v, mask=0):
                c = (v, v, v) if type(v) == int else v
                pen.rectangle((x + x1, y + y1, x + x2, y + y2), (*c, mask))

            tone = rng.randrange(215, 239)
            rect(0, 0, 255, 255, 155)
            rect(2, 1, 254, 253, tone)
            rect(2, 2, 254, 5, 249)
            gap = 5 if glass else 38
            top = 6 if glass else 49
            low = 201 if glass else 188
            rect(gap - 4, top - 3, 259 - gap, low + 5, 110)
            rect(gap, top, 255 - gap, low, 41)
            for pane in range(2):
                lo, hi = (gap + 4, 125) if not pane else (130, 251 - gap)
                v = rng.randrange(48, 103)
                for row in range(top + 4, low - 4):
                    u = int(v * (1 - (row - top) / 580))
                    rect(lo, row, hi, row, (u - 12, u + 13, u + 34), 255)
                if rng.random() < 0.46:
                    for row in range(top + 4, top + rng.randrange(20, 104), 5):
                        rect(lo, row, hi, row + 3, (v + 46, v + 48, v + 51), 110)
            rect(gap, top, 255 - gap, top + 5, 28)
            rect(gap - 3, low, 258 - gap, low + 3, 231)
            rect(gap - 3, low + 4, 258 - gap, low + 7, 119)
            if glass:
                rect(1, low + 8, 254, 248, (99, 128, 140))
                rect(2, 241, 254, 248, (66, 89, 99))
                rect(1, 0, 5, 255, 143)
            elif rng.random() < 0.26:
                rect(150, low + 11, 223, low + 51, 126)
                rect(153, low + 11, 223, low + 46, 239)
                for row in range(low + 14, low + 46, 4):
                    rect(160, row, 200, row + 1, 91)
    im.save(art / (name + ".png"))
