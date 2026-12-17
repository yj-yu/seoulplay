"""Bake the shared branch and skyline texture from StreetCrown.h."""

import os
import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory

from PIL import Image

root = Path(__file__).resolve().parents[1]
asset = root / "Art" / "SeoulTrees.png"
size = (2048, 2048)


def grove():
    with Image.open(asset) as atlas:
        if atlas.size != size or atlas.mode != "RGBA":
            raise ValueError("Run python3 Desktop/foliage.py to refresh the canopy atlas")
        return atlas.copy()


def regenerate():
    with TemporaryDirectory() as work:
        program = Path(work) / "grove"
        plate = Path(work) / "trees.rgba"
        subprocess.run(
            [
                os.environ.get("CXX", "c++"),
                "-std=c++20",
                "-O2",
                "-ISource/SeoulPlay",
                "Tools/grove.cpp",
                "-o",
                program,
            ],
            cwd=root,
            check=True,
        )
        subprocess.run([program, plate], check=True)
        pixels = plate.read_bytes()
        if len(pixels) != 4 * size[0] * size[1]:
            raise ValueError("Incomplete canopy atlas")
        Image.frombytes("RGBA", size, pixels).save(asset, optimize=True)


if __name__ == "__main__":
    regenerate()
