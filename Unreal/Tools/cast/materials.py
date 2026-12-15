"""Pack face-only albedo, eyes and masked strands into one sRGB texture.

All coordinates start at the top left. Keep gutters for the generated mip chain.
"""

from io import BytesIO
from pathlib import Path

import numpy as np
from dermis import pigment
from PIL import Image
from strands import eyebrows, fibres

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
TONGUE = 8
TEAR = 9
BRISTLE = 10
CUTS = [
    "short01",
    "short02",
    "short03",
    "short04",
    "bob01",
    "bob02",
    "ponytail01",
    "long01",
]
ALTERNATE = {
    5: ("toigo_inverted_bob_with_bangs", "BlackHair.png"),
    6: ("rehmanpolanski_hair_bun_brown", "Hair_bun_brown.png"),
}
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
    TONGUE: (2064, 2784, 136),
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
        uv = np.clip(uv, 0, 1) * 928 + (
            2216 + 944 * (index % 2),
            8 + 1024 * (index // 2),
        )
    elif material in (LASH, BRISTLE, TEAR):
        # The new individual hairs and tear film are modelled in geometry.
        # Keep them on the opaque neutral swatch, off the old SPH3 lash mask.
        uv = 64.0 * uv + (2100.0, 2968.0)
    elif material in RECT:
        x, y, width = RECT[material]
        uv = uv * (width - 8) + (x + 4, y + 4)
        if material == BROW:
            uv += width * np.array((index % 2, index // 2))
    elif material == INNER:
        # The animateable mouth lining shares the eyes material in UE.
        # Keep its solid tint independent of the face texture's outer edge.
        uv = np.full_like(uv, (2132, 3000))
    else:
        raise ValueError(f"Unmapped surface {material}")
    assert (uv >= 0).all() and (uv <= SIZE).all()
    return uv / SIZE


def hair_sheet(i):
    return 2216 + 944 * (i % 2), 8 + 1024 * (i // 2)


def hair_pigment(value, mask):
    """R stores pigment. GB encode the double angle of the local gradient.

    Smoothing the structure tensor over a few fibres gives a stable axis at
    crossed wisps and avoids 180 degree interpolation seams in the mip chain.
    """
    from scipy.ndimage import gaussian_filter

    lum = np.asarray(value, dtype="f") / 255.0
    covered = np.asarray(mask, dtype="f") / 255.0
    y, x = np.gradient(gaussian_filter(lum, 0.73))
    xx, yy, xy = [gaussian_filter(q * covered, 5.1) for q in (x * x, y * y, x * y)]
    angle = np.stack([xx - yy, 2.0 * xy], axis=-1)
    angle /= (xx + yy + 2.0e-5)[:, :, None]
    # Quantize the smooth directions separately from the fibre luminance.
    gb = np.rint(127.5 + angle * 126.0).astype("u1")
    return Image.fromarray(np.dstack([value, gb, mask]))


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
            surface = np.array(face.crop(FACE))
            surface[:, :, 3] = 255
            pigment(surface, i, j)
            tex.paste(Image.fromarray(surface), (CELL[0] * i + 2, CELL[1] * j + 6))

    def tile(mat, src, dx=0, dy=0):
        x, y, width = RECT[mat]
        tex.paste(
            src.resize((width - 8, width - 8), Image.Resampling.LANCZOS),
            (x + 4 + dx * width, y + 4 + dy * width),
        )

    tile(EYE, load("eyes/materials/brown_eye.png"))
    tile(ENAMEL, load("teeth/teeth_base/teeth.png"))
    tile(TONGUE, load("tongue/tongue01/tongue01_diffuse.png"))
    tex.paste((255, 255, 255, 255), (2064, 2932, 2200, 3068))
    tile(LASH, load("eyelashes/eyelashes01/eyelashes01.png"))
    for i in range(4):
        tile(BROW, eyebrows(i), i % 2, i // 2)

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
        tex.paste(hair_pigment(value, src.getchannel("A")), hair_sheet(i))

    fibres(tex)
    tex.save(ROOT / "Art/Cast/Portrait.png", compress_level=6)
