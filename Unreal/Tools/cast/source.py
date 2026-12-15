"""Read pinned CC0 modelling data. Never import or execute an add-on."""

import gzip
import hashlib
import io
from pathlib import Path
from zipfile import ZipFile

import numpy as np

# See Art/Cast/README.md for the upstream archives. Only the art bake needs them.
ARCHIVES = {
    "hair01": "49445d69848a313ec41a9970f6a0fe4bcf925c9f1c6ef40a76f119c2e07940c9",
    "mpfb": "d1f46f86b23b30cbbf7131773d0d849148491aa1a9ab5b09502a4c928aba7f12",
    "faceunits01": "d113107bd7eb59f3af4df6fc0ec29bfcc593f496d0b336aec14f086a80ce7146",
    "makehuman_system_assets": "b542127a8e25547c7c29c19f2d1d2adb9a664c80396ecd694095dbc8028a0107",
}


def read_obj(data):
    vertices, uv, groups = [], [], {}
    key = "default"
    for row in data.decode("utf-8", "replace").splitlines():
        if row.startswith("v "):
            vertices.append(row[2:].split()[:3])
        elif row.startswith("vt "):
            uv.append(row[3:].split()[:2])
        elif row.startswith("g "):
            key = row.split()[1]
        elif row.startswith("f "):
            face = [[int(n) - 1 for n in s.split("/")[:2]] for s in row.split()[1:]]
            groups.setdefault(key, []).append(face)
    return np.array(vertices, float), np.array(uv, float), groups


class Archive:
    def __init__(self, folder):
        self.archives = {}
        self.deltas = {}
        for name, digest in ARCHIVES.items():
            path = Path(folder) / (name + ".zip")
            with path.open("rb") as f:
                if hashlib.file_digest(f, "sha256").hexdigest() != digest:
                    raise ValueError(f"Unexpected archive {path}")
            self.archives[name] = ZipFile(path)
        self.assets = self.archives["makehuman_system_assets"]
        base = self.archives["mpfb"]
        obj = next(path for path in base.namelist() if path.endswith("/3dobjs/base.obj"))
        self.base, self.uv, self.groups = read_obj(base.read(obj))
        self.targets = {
            path.split("/")[-1].split(".")[0]: (archive, path)
            for archive in (base, self.archives["faceunits01"])
            for path in archive.namelist()
            if path.endswith((".target.gz", ".target"))
        }

    def data(self, key):
        for archive in self.archives.values():
            if key in archive.NameToInfo:
                return archive.read(key)
        raise KeyError(key)

    def target(self, key):
        if key not in self.deltas:
            self.deltas[key] = self._unpack(key)
        return self.deltas[key]

    def _unpack(self, key):
        archive, path = self.targets[key]
        data = archive.read(path)
        if path.endswith(".gz"):
            data = gzip.decompress(data)

        result = np.zeros_like(self.base)
        if not data.strip():
            return result
        rows = np.loadtxt(io.BytesIO(data), ndmin=2)
        result[rows[:, 0].astype(int)] = rows[:, 1:]
        return result

    def morph(self, sex, age, population="asian", muscle="average", weight="average"):
        return (
            self.base
            + self.target(f"{population}-{sex}-{age}")
            + self.target(f"universal-{sex}-{age}-{muscle}muscle-{weight}weight")
        )

    def group(self, key):
        return np.unique(np.array(self.groups[key])[:, :, 0])


class Attachment:
    """Bind a CC0 accessory to the control cage using MakeHuman's vertex triples."""

    def __init__(self, archive, path):
        name = path.rsplit("/", 1)[1]
        raw = archive.data(f"{path}/{name}.mhclo").decode("utf-8-sig")
        self.scale = []
        rows = []
        for line in raw.splitlines():
            row = line.split()
            if not row:
                continue
            if row[0] == "obj_file":
                obj = row[1]
            elif row[0] in ("x_scale", "y_scale", "z_scale"):
                self.scale.append(("xyz".index(row[0][0]), int(row[1]), int(row[2]), float(row[3])))
            elif row[0].isnumeric() and len(row) == 9:
                rows.append(row)
            elif row[0].isnumeric() and len(row) == 1:
                rows.append([row[0], 0, 0, 1, 0, 0, 0, 0, 0])
        points, self.uv, groups = read_obj(archive.data(f"{path}/{obj}"))
        assert len(rows) == len(points), (name, len(rows), len(points))
        self.quads = np.concatenate([np.asarray(q) for q in groups.values()])
        data = np.array(rows, float)
        self.indices = data[:, :3].astype(int)
        self.weight = data[:, 3:6]
        self.offset = data[:, 6:]

    def fit(self, cage):
        scale = np.ones(3)
        for axis, lo, hi, span in self.scale:
            scale[axis] = abs(cage[lo, axis] - cage[hi, axis]) / span
        return (cage[self.indices] * self.weight[:, :, None]).sum(1) + self.offset * scale
