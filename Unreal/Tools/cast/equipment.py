"""Write only the headgear and bags needed in the Unreal street scene."""

import struct
import sys
from io import BytesIO
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[2]
# These generators are pure Python and independent of the Blender exporter.
sys.path.insert(0, str(ROOT / "Desktop"))
from people import residents

NAMES = ("Specs", "Phones", "Helmet", "CityPack", "Gear1")


def bake():
    f = BytesIO()
    residents(f)
    f.seek(0)
    parts = {}
    while header := f.read(40):
        name, _, _, _, count = struct.unpack("<24s3fI", header)
        name = name.split(b"\0")[0].decode("ascii").removeprefix("Local")
        data = f.read(count * 36)
        if name not in NAMES:
            continue
        points = np.frombuffer(
            data, dtype=[("p", "<f4", 3), ("n", "<f4", 3), ("tex", "<f4", 2), ("rgba", "u1", 4)]
        )
        reduced = np.zeros(count, dtype=[("p", "<i2", 3), ("n", "<i2", 3), ("rgba", "u1", 4)])
        assert np.max(abs(points["p"])) < 0.99
        reduced["p"] = np.rint(points["p"] * 32000)
        reduced["n"] = np.rint(points["n"] * 32767)
        reduced["rgba"] = points["rgba"]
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
            struct.pack("<II", len(unique), tri.size) + unique.tobytes() + tri.astype("<u2").tobytes()
        )
        print(name, len(unique), len(tri))
    out = struct.pack("<4sI", b"SPP1", len(NAMES)) + b"".join(parts[name] for name in NAMES)
    (ROOT / "Content/Seoul/Cast/Equipment.bin").write_bytes(out)


if __name__ == "__main__":
    bake()
