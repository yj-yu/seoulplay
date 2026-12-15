"""Pack face-only albedo, eyes and masked strands into one sRGB texture.

All coordinates start at the top left. Keep gutters for the generated mip chain.
"""

from io import BytesIO
from pathlib import Path

import numpy as np
from PIL import Image
from strands import fibres

ROOT = Path(__file__).resolve().parents[2]
SIZE = 4096
SKIN = 0
EYE = 1
BROW = 2
LASH = 3
ENAMEL = 4
INNER = 5
HAIR = 6
NECK = 7
CUTS = ["short01", "short02", "short03", "short04", "bob01", "bob02", "ponytail01", "long01"]
ALTERNATE = {
    5: ("toigo_inverted_bob_with_bangs", "BlackHair.png"),
    6: ("rehmanpolanski_hair_bun_brown", "Hair_bun_brown.png"),
}
BROWS = ["001", "002", "005", "008"]
# Face UV island in the hm08 atlas. Leave the tongue, eye sockets and neck
# on their own surfaces, with a constant tint and geometry-based occlusion.
FACE = (1308, 368, 2040, 1748)
CELL = (736, 1392)
COLLAR = (532, 44, 1024, 214)
RECT = {
    EYE: (0, 2784, 768),
    LASH: (1536, 2784, 506),
    ENAMEL: (1536, 3296, 640),
    BROW: (768, 2784, 384),
}


def texcoords(material, uv, index=0):
    uv = uv * (1, -1) + (0, 1)
    if material == SKIN:
        uv = uv * 2048 - FACE[:2] + (2, 6)
        uv += np.array(CELL) * (index % 3, index // 3)
    elif material == NECK:
        uv = uv * 2048 - COLLAR[:2] + (4, 3560)
        uv += np.array((500, 176)) * (index % 3, index // 3)
    elif material == HAIR:
        uv = np.clip(uv, 0, 1) * 928 + (2216 + 944 * (index % 2), 8 + 1024 * (index // 2))
    elif material in RECT:
        x, y, width = RECT[material]
        uv = uv * (width - 8) + (x + 4, y + 4)
        if material == BROW:
            uv += width * np.array((index % 2, index // 2))
    else:
        uv = np.zeros_like(uv)
    assert (uv >= 0).all() and (uv <= SIZE).all()
    return uv / SIZE


def bake_materials(archive):
    tex = Image.new("RGBA", (SIZE, SIZE), (0, 0, 0, 0))

    def load(name):
        return Image.open(BytesIO(archive.data(name))).convert("RGBA")

    for j, sex in enumerate(("female", "male")):
        for i, age in enumerate(("young", "middleage", "old")):
            key = f"skins/{age}_asian_{sex}/"
            png = next(s for s in archive.assets.namelist() if s.startswith(key) and s.endswith(".png"))
            face = load(png)
            assert face.size == (2048, 2048)
            collar = face.crop(COLLAR)
            collar.putalpha(255)
            tex.paste(collar, (500 * i + 4, 176 * j + 3560))
            face = face.crop(FACE)
            face.putalpha(255)
            tex.paste(face, (CELL[0] * i + 2, CELL[1] * j + 6))

    def tile(mat, name, dx=0, dy=0):
        x, y, width = RECT[mat]
        src = load(name)
        if mat == BROW:
            # Different original UV layouts. Align each pair by the centre
            # of mass of its strands so all four share one wrap mesh.
            pair = Image.new("RGBA", src.size)
            alpha = np.asarray(src.getchannel("A"), float)
            lines = np.flatnonzero((alpha > 64).any(axis=1))
            i = np.argmax(np.diff(lines))
            split = (lines[i] + lines[i + 1]) // 2
            for lo, hi, mid in [(0, split, 0.36), (split, 512, 0.66)]:
                center = np.average(np.arange(lo, hi), weights=alpha[lo:hi].sum(1))
                move = round(mid * 512 - center)
                pair.alpha_composite(src.crop((0, lo, 512, hi)), (0, lo + move))
            src = pair
        tex.paste(
            src.resize((width - 8, width - 8), Image.Resampling.LANCZOS),
            (x + 4 + dx * width, y + 4 + dy * width),
        )

    tile(EYE, "eyes/materials/brown_eye.png")
    tile(ENAMEL, "teeth/teeth_base/teeth.png")
    tile(LASH, "eyelashes/eyelashes01/eyelashes01.png")
    for i, name in enumerate(BROWS):
        tile(BROW, f"eyebrows/eyebrow{name}/eyebrow{name}.png", i % 2, i // 2)

    # Normalize pigment independently of the cut. Keep the fibre density and
    # highlights as a scalar, allowing the player to re-dye all eight grooms.
    for i, name in enumerate(CUTS):
        style, png = ALTERNATE.get(i, (name, f"{name}_diffuse.png"))
        src = load(f"hair/{style}/{png}").resize((928, 928), Image.Resampling.LANCZOS)
        raw = np.asarray(src)
        lum = np.asarray(src.convert("L"), float)
        p5, p50, p95 = np.percentile(lum[raw[:, :, 3] > 160], [5, 50, 95])
        fibre = 139 + (lum - p50) * 127 / (p95 - p5)
        value = Image.fromarray(fibre.clip(37, 246).astype("u1"))
        shade = Image.merge("RGBA", (value, value, value, src.getchannel("A")))
        tex.paste(shade, (2216 + 944 * (i % 2), 8 + 1024 * (i // 2)))

    fibres(tex)
    tex.save(ROOT / "Art/Cast/Portrait.png", compress_level=6)
