"""Pack 16 Cycles sets into one mipmapped, alpha-weighted room atlas."""

import argparse
from pathlib import Path

import numpy as np
from fascia import fascia
from PIL import Image

# Each cell has its own guard band. These bounds are shared by
# Desktop/shaders/shoproom.glsl and the Unreal custom material.
CELLS = {
    "rear": (0, 0, 1024, 384),
    "counter": (0, 384, 1024, 384),
    "near": (0, 768, 1024, 384),
    "left": (0, 1152, 512, 320),
    "right": (512, 1152, 512, 320),
    "floor": (0, 1472, 512, 320),
    "roof": (512, 1472, 512, 320),
    "fascia": (0, 1792, 1024, 256),
}
BORDER = 8


def pack_layer(image, w, h, cutout):
    if image.size != (w, h):
        raise ValueError(f"Expected {w}×{h}, got {image.size}")
    im = image.convert("RGBA")
    if not cutout:
        im.putalpha(255)
    # Store premultiplied pigment. Trilinear mips of a branch crossing
    # the view should blend with the shelf behind, without dark fringes.
    pigment = im.convert("RGBa").resize(
        (w - 2 * BORDER, h - 2 * BORDER), Image.Resampling.LANCZOS
    )
    layer = np.pad(
        np.asarray(pigment), ((BORDER, BORDER), (BORDER, BORDER), (0, 0)), mode="edge"
    )
    # Lanczos can ring beyond the physical range at a bright hard edge.
    if cutout:
        np.minimum(layer[..., :3], layer[..., 3:4], out=layer[..., :3])
    return Image.fromarray(layer)


def room(folder, index):
    tile = Image.new("RGBA", (1024, 2048))
    for name, (x, y, w, h) in CELLS.items():
        src = (
            fascia(index) if name == "fascia" else Image.open(folder / (name + ".png"))
        )
        tile.paste(pack_layer(src, w, h, name in ("near", "counter")), (x, y))
    return tile


def assemble(folder):
    sheet = Image.new("RGBA", (4096, 8192))
    for i in range(16):
        sheet.paste(room(folder / str(i), i), (i % 4 * 1024, i // 4 * 2048))
    return sheet


if __name__ == "__main__":
    args = argparse.ArgumentParser()
    args.add_argument("folder", type=Path)
    root = Path(__file__).resolve().parents[2]
    assemble(args.parse_args().folder).save(
        root / "Art/Shoprooms.png", compress_level=7
    )
