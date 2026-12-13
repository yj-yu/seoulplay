"""Offline content validation plus C++ driving simulation."""

from pathlib import Path
import json, subprocess, tempfile, math, sys

root = Path(__file__).resolve().parents[1]
world = json.loads((root / "Content/Seoul/City.json").read_text())
art = json.loads((root / "Art/palette.json").read_text())
meshes = art["meshes"]
for key, names in meshes.items():
    with (root / "Art/Meshes" / (key + ".fbx")).open("rb") as f:
        assert f.read(18).startswith(b"Kaydara FBX Binary"), key
    assert names and all(n in art["materials"] for n in names), key
for m in art["materials"].values():
    for k in ["tex", "nor"]:
        if m[k]:
            assert any((d / m[k]).is_file() for d in [root / "Art", root.parent / "assets"]), m
assert all("Rider" + name in meshes for name in world["parts"])
assert len(world["parts"]) == 12
# Street-level interactions must be directly outside their respective shops.
for name, x, y in [("Shop02", 12, -45.5), ("Shop11", -243, -45.5)]:
    assert any(n[0] == name and abs(n[1] - x) < 0.01 and abs(n[2] - y) < 0.01 for n in world["nodes"])
spec = ["b " + " ".join(map(str, b)) for b in world["blocks"]]
for name, x, y, z, yaw, *scale in world["nodes"]:
    assert name in meshes and all(v > 0 for v in scale)
    if name in {"Lamp", "Post", "Signal"}:
        spec.append(f"p {x} {y}")
    if name.startswith("Shop"):
        # Front faces must border a street. A wrong yaw blocks the roadway.
        theta = math.radians(yaw)
        xx, yy = x + 5 * math.sin(theta), y - 5 * math.cos(theta)
        assert (
            min(min(abs(xx - u) for u in world["roadsX"]), min(abs(yy - v) for v in world["roadsY"]))
            <= 7.01
        )
print(len(meshes), "mesh assets,", len(world["nodes"]), "instances checked")
with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp) / "drive"
    subprocess.run(
        [
            "g++",
            "-std=c++20",
            "-Wall",
            "-Wextra",
            "-Werror",
            "-fsanitize=undefined",
            "-I" + str(root / "Source/SeoulPlay"),
            str(root / "Tests/drive.cpp"),
            "-o",
            str(exe),
        ],
        check=True,
    )
    args = [exe]
    if "--replay" in sys.argv:
        out = root / "Tools/_work/chase.csv"
        out.parent.mkdir(exist_ok=True)
        args.append(out)
    subprocess.run(args, input="\n".join(spec), text=True, check=True)
