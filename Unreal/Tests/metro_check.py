"""Verify the shipped Seoul packs without installing Unreal Engine."""

import hashlib
import json
import struct
import subprocess
import sys
import tempfile
from itertools import pairwise
from pathlib import Path

root = Path(__file__).resolve().parents[1]
folder = root / "Content/Seoul/Metro"
meta = json.loads((folder / "index.json").read_text(encoding="utf8"))
assert set(meta["packs"]) == {p.name for p in folder.glob("m_*.bin")}
assert len(meta["packs"]) == 68 and meta["sourceChunks"] == 2622
assert meta["buildings"] + len(meta["degenerate"]) + sum(c["b"] for c in meta["excluded"]) == 660526
assert meta["roads"] + sum(c["r"] for c in meta["excluded"]) == 193158
assert sum((folder / name).stat().st_size for name in meta["packs"]) == meta["bytes"]
for name, digest in meta["packs"].items():
    raw = (folder / name).read_bytes()
    assert hashlib.sha256(raw).hexdigest() == digest, name
    assert raw[:4] == b"SPM1"
    offsets = struct.unpack_from("<65I", raw, 4)
    assert offsets[0] == 264 and offsets[-1] == len(raw)
    assert all(0 <= b - a <= 2097152 for a, b in pairwise(offsets))
heroes = json.loads((folder / "landmarks.json").read_text(encoding="utf8"))
assert len({s["id"] for s in heroes}) == 41 and all(s["triangles"] > 0 for s in heroes)
assert {s["file"] for s in heroes} == {p.name for p in folder.glob("h_*.bin")}
for name in ["SeoulWall", "SeoulOffice", "SeoulMap", "StreetSigns", "Pavilion", "Diner", "SeoulTrees", "PhoneHud"]:
    assert (root / "Art" / (name + ".png")).read_bytes()[:8] == b"\x89PNG\r\n\x1a\n"
for name, width, height in (("StreetSigns", 512, 4096), ("Pavilion", 1024, 4096), ("Diner", 512, 1024)):
    header = (root / "Art" / (name + ".png")).read_bytes()[:24]
    assert struct.unpack_from(">II", header, 16) == (width, height)
print("Verified", len(heroes), "landmarks and", len(meta["packs"]), "packs.", flush=True)
with tempfile.TemporaryDirectory() as work:
    exe = Path(work) / "metro"
    flags = ["-fsanitize=undefined", "-fno-sanitize-recover=all"] if "--sanitize" in sys.argv else []
    compile_flags = [
        "g++",
        "-std=c++20",
        "-O2",
        "-Werror",
        "-Wall",
        "-Wextra",
        "-Wshadow",
        *flags,
        "-I",
        "Source/SeoulPlay",
    ]
    for test in ("metro", "navigation", "street_tree", "station_shelter", "station_kitchen", "haeon", "han_stage", "han_flight", "crane_passage", "cue_frame", "palace", "architecture", "duel", "hannam", "circuit"):
        subprocess.run([*compile_flags, f"Tests/{test}.cpp", "-o", str(exe)], cwd=root, check=True)
        subprocess.run([exe], cwd=root, check=True)
