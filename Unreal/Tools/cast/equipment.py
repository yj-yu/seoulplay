"""Write the headgear, bags and service robot hardware needed in the Unreal street scene."""

import struct
import sys
from io import BytesIO
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[2]
# These generators are pure Python and independent of the Blender exporter.
sys.path.insert(0, str(ROOT / "Desktop"))
from people import residents

NAMES = (
    "Specs",
    "Round",
    "Lens",
    "Phones",
    "Helmet",
    "SlimHelmet",
    "CityPack",
    "Gear1",
    "BotHead",
    "BotBody",
    "BotID03",
    "BotID07",
    "BotCargo",
    "BotHipL",
    "BotKneeL",
    "BotBootL",
    "BotArmL",
    "BotHandL",
    "BotHipR",
    "BotKneeR",
    "BotBootR",
    "BotArmR",
    "BotHandR",
    "Canopy",
    "MarketBag",
    "Case",
    "Gear3",
    "Gear2",
    "Handset",
)


def bake():
    f = BytesIO()
    residents(f)
    f.seek(0)
    parts = {}
    groups = {key: bytearray() for key in NAMES}
    while header := f.read(40):
        name, _, _, _, count = struct.unpack("<24s3fI", header)
        name = name.split(b"\0")[0].decode("ascii").removeprefix("Local")
        data = f.read(count * 36)
        key = name.removesuffix("Glass")
        if key in groups:
            groups[key].extend(data)
    for name, data in groups.items():
        count = len(data) // 36
        points = np.frombuffer(
            data,
            dtype=[
                ("p", "<f4", 3),
                ("n", "<f4", 3),
                ("tex", "<f4", 2),
                ("rgba", "u1", 4),
            ],
        )
        reduced = np.zeros(
            count, dtype=[("p", "<i2", 3), ("n", "<i2", 3), ("rgba", "u1", 4)]
        )
        assert np.max(abs(points["p"])) < 0.99
        reduced["p"] = np.rint(points["p"] * 32000)
        # Loft normals are the sum of the two neighbouring ring normals.
        # Normalize before int16 packing, matching the desktop fragment shader.
        normals = points["n"].astype(float)
        lengths = np.linalg.norm(normals, axis=1, keepdims=True)
        reduced["n"] = np.rint(normals * 32767 / np.maximum(lengths, 1e-7))
        reduced["rgba"] = points["rgba"]
        # Sample the colour of the lens barrel at the concentric rings.
        # Unreal lights this surface with real reflections. The portable
        # desktop shader evaluates the iris per pixel with parallax.
        lenses = points["rgba"][:, 3] == 29
        if np.any(lenses):
            radius = np.linalg.norm(points["tex"][lenses], axis=1)
            albedo = np.where(radius[:, None] < 0.38, [10, 15, 22], [28, 62, 79])
            reduced["rgba"][lenses, :3] = albedo
        unique, index = np.unique(reduced, return_inverse=True)
        assert len(unique) < 65535
        tri = index.reshape(-1, 3)
        a, b, c = unique["p"][tri].astype(float).transpose(1, 0, 2)
        normal = np.cross(b - a, c - a)
        valid = np.linalg.norm(normal, axis=1) > 1.0
        # Some of the procedural lathe profiles wind in reverse. Keep every
        # outward face consistent before adapting to UE's front face order.
        reverse = (normal * unique["n"][tri].mean(1)).sum(1) < 0
        tri[reverse] = tri[reverse, ::-1]
        tri = tri[valid]
        parts[name] = (
            struct.pack("<II", len(unique), tri.size)
            + unique.tobytes()
            + tri.astype("<u2").tobytes()
        )
        print(name, len(unique), len(tri))
    out = struct.pack("<4sI", b"SPP1", len(NAMES)) + b"".join(
        parts[name] for name in NAMES
    )
    (ROOT / "Content/Seoul/Cast/Equipment.bin").write_bytes(out)


if __name__ == "__main__":
    bake()
