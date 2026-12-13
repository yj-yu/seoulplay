"""Four deciduous tree cutouts with branching silhouettes and sun-facing leaf clusters."""

import random, math
from PIL import Image, ImageDraw


def grove():
    rng = random.Random(2404)
    atlas = Image.new("RGBA", (2048, 768))
    for i, palette in enumerate([(151, 177, 57), (94, 141, 45), (65, 124, 61), (142, 164, 39)]):
        tile = Image.new("RGBA", (512, 768), (*palette, 0))
        canvas = ImageDraw.Draw(tile)
        tips = []

        def branch(x, y, angle, length, width, level):
            end = x + length * math.sin(angle), y - length * math.cos(angle)
            canvas.line((x, y, *end), fill=(76, 62, 50), width=max(1, round(width)))
            if level == 0:
                tips.append((end[0], end[1], rng.uniform(0.62, 1.06)))
                return
            for side in [-1, 1]:
                d = side * rng.uniform(0.14, 0.83)
                branch(*end, angle * 0.65 + d, length * rng.uniform(0.55, 0.85), width * 0.72, level - 1)

        canvas.polygon([(242, 768), (249, 480), (263, 480), (270, 768)], fill=(84, 73, 60))
        for j in range(17):
            branch(256, 560 - j * 9, rng.uniform(-1.31, 1.31), rng.uniform(71, 108), 11, 5)
        tips.sort(key=lambda p: -p[1])
        for x, y, shade in tips:
            for _ in range(78):
                a = rng.random() * 6.28
                r = rng.random() ** 0.54
                u = x + r * math.cos(a) * 37
                v = y + r * math.sin(a) * 32
                k = shade * rng.uniform(0.54, 1.23) * (1 - (v - y) * 0.012) * (1.21 - v * 0.0011)
                col = tuple(min(255, round(c * k)) for c in palette)
                canvas.ellipse((u - 4, v - 4, u + 4, v + 3), fill=col)
        atlas.paste(tile, (i * 512, 0))
    return atlas
