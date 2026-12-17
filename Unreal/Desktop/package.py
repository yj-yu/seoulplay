"""Assemble a standalone distribution; omit the editor, source FBXs, caches and saves."""

import argparse
import zipfile
from pathlib import Path

from lettering import check as check_lettering

here = Path(__file__).resolve().parent
root = here.parent
args = argparse.ArgumentParser()
args.add_argument("exe", type=Path)
args.add_argument("output", type=Path)
args.add_argument("--sdl", type=Path, help="unpacked SDL2 MinGW SDK root")
args.add_argument("--zig", type=Path, help="Zig installation directory")
opt = args.parse_args()
win = opt.exe.suffix.lower() == ".exe"
if win and not (opt.sdl and opt.zig):
    args.error("Windows distribution needs --sdl and --zig")
assert len(list((root / "Content/Seoul/Metro").glob("m_*.bin"))) == 68
assert (root / "Content/Seoul/Metro/roadwork.bin").read_bytes()[:4] == b"SPR3"
assert (root / "Content/Seoul/Metro/navigation.bin").read_bytes()[:4] == b"SPN1"
check_lettering()
required = [
    "glyphs.bin",
    "vehicles.bin",
    *[
        s + ".raw"
        for s in [
            "Plate",
            "CoachAtlas",
            "Portrait",
            "SkinNormal",
            "Epidermis",
            "Cloth",
            "ClothNormal",
            "Transit",
            "gallery",
            "airwave",
            "rail",
            "SeoulWall",
            "Granite",
            "Shoprooms",
            "QuarterSigns",
            "NightStops",
            "RiverDisplay",
            "SeoulMap",
            "SeoulOffice",
            "asphalt",
            "font",
            "trees",
            "signs",
            "prints",
            "roadNormal",
            "phone",
        ]
    ],
]
with zipfile.ZipFile(opt.output, "w", zipfile.ZIP_DEFLATED, compresslevel=6) as archive:

    def add(path, dest):
        assert path.is_file() and path.stat().st_size > 0, path
        archive.write(path, "SeoulPlay/" + str(dest))

    add(opt.exe, "SeoulPlay.exe" if win else "SeoulPlay")
    if win:
        add(opt.sdl / "x86_64-w64-mingw32/bin/SDL2.dll", "SDL2.dll")
        add(opt.sdl / "LICENSE.txt", "Licenses/SDL2.txt")
        add(opt.zig / "LICENSE", "Licenses/Zig.txt")
        for lib in ["libcxx", "libcxxabi"]:
            add(opt.zig / "lib" / lib / "LICENSE.TXT", "Licenses/" + lib + ".txt")
    for package in ["fonts-noto-cjk", "fonts-dejavu-core"]:
        add(Path("/usr/share/doc") / package / "copyright", "Licenses/" + package + ".txt")
    add(root / "Content/Seoul/Attribution.txt", "Licenses/Seoul.txt")
    add(root.parent / "NOTICE.txt", "Licenses/Assets.txt")
    add(here / "PLAY.txt", "PLAY.txt")
    add(here / "Concourse.vol", "Desktop/Concourse.vol")
    add(here / "Haeon.vol", "Desktop/Haeon.vol")
    add(here / "HanStage.vol", "Desktop/HanStage.vol")
    for name in required:
        add(here / "data" / name, "Desktop/data/" + name)
    for section in ("Heads", "Hair", "Expressions"):
        path = f"Content/Seoul/Cast/{section}.bin"
        add(root / path, path)
    add(root / "Content/Seoul/Cast/Wardrobe.bin", "Content/Seoul/Cast/Wardrobe.bin")
    for folder in [root / "Content/Seoul/Metro", here / "shaders"]:
        for file in sorted(folder.iterdir()):
            if file.suffix in {".bin", ".grid", ".json", ".vert", ".frag", ".glsl"}:
                add(file, file.relative_to(root))
with zipfile.ZipFile(opt.output) as archive:
    assert archive.testzip() is None
print(opt.output, opt.output.stat().st_size)
