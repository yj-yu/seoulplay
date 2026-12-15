"""Build indexed surfaces with a common cage for all cast members.

Each attribute split (material, UV) keeps a link to its smooth position.
One Catmull-Clark refinement for the near mesh. The street mesh uses the
same vertex buffer but only touches the original corners.
"""

from dataclasses import dataclass

import numpy as np
from scipy.sparse import csr_matrix, eye


def rows(i, j, w, shape):
    return csr_matrix((np.broadcast_to(w, len(i)), (i, j)), shape=shape)


def refine(quads, n, smooth):
    """Return four child quads per face and sparse weights for new vertices."""
    f = len(quads)
    pairs = np.stack((quads, np.roll(quads, -1, axis=1)), axis=2).reshape(-1, 2)
    edges, inverse, valence = np.unique(
        np.sort(pairs, axis=1), axis=0, return_inverse=True, return_counts=True
    )
    inverse = inverse.ravel()
    e = len(edges)
    face = rows(np.repeat(np.arange(f), 4), quads.ravel(), 0.25, (f, n))
    middle = rows(np.repeat(np.arange(e), 2), edges.ravel(), 0.5, (e, n))
    origin = eye(n, format="csr")
    if smooth:
        linked = rows(inverse, np.repeat(np.arange(f), 4), 1.0, (e, f))
        both = valence == 2
        mid = middle + ((linked @ face) * 0.25 - middle * 0.5).multiply(both[:, None])
        corners = rows(quads.ravel(), np.repeat(np.arange(f), 4), 1.0, (n, f))
        sides = rows(edges.ravel(), np.repeat(np.arange(e), 2), 1.0, (n, e))
        degree = np.asarray(corners.sum(axis=1)).ravel().clip(1)
        limit = (corners @ face + 2 * (sides @ middle)).multiply((1 / degree**2)[:, None])
        limit += origin.multiply((1 - 3 / degree)[:, None])
        border = np.unique(edges[~both])
        # Hold the garment opening and exposed card edges fixed.
        interior = np.ones((n, 1))
        interior[border] = 0
        origin = origin + (limit - origin).multiply(interior)
        middle = mid
    from scipy.sparse import vstack

    weights = vstack([origin, middle, face], format="csr")
    idx = inverse.reshape(-1, 4) + n
    children = np.stack(
        [
            quads,
            idx,
            np.broadcast_to(n + e + np.arange(f)[:, None], quads.shape),
            np.roll(idx, 1, axis=1),
        ],
        axis=-1,
    )
    return children.reshape(-1, 4), weights


def normals(v, tri):
    p = v[tri]
    face = np.cross(p[:, 1] - p[:, 0], p[:, 2] - p[:, 0])
    result = np.zeros_like(v)
    for ids in tri.T:
        np.add.at(result, ids, face)
    return result / np.linalg.norm(result, axis=1, keepdims=True).clip(1e-14)


@dataclass
class Patch:
    quads: np.ndarray
    uv: np.ndarray
    material: object
    subdivide: bool = False
    # Use only the accessible front portion of the teeth at a distance.
    street: bool = True

    def __post_init__(self):
        v, mapped = np.unique(self.quads[:, :, 0], return_inverse=True)
        self.ids = v
        face = mapped.reshape(-1, 4)
        coords, mapped = np.unique(self.quads[:, :, 1], return_inverse=True)
        tex = mapped.reshape(-1, 4)
        uv = self.uv[coords]
        kind = np.broadcast_to(self.material, len(face))
        coarse = face, tex, kind
        if self.subdivide:
            face, self.weights = refine(face, len(v), True)
            tex, t = refine(tex, len(uv), False)
            uv = t @ uv
            kind = np.repeat(kind, 4)
        else:
            self.weights = eye(len(v), format="csr")

        def split(q, t, k):
            return np.stack((q, t, np.broadcast_to(k[:, None], q.shape)), axis=2).reshape(-1, 3)

        corners, indices = np.unique(
            np.vstack([split(face, tex, kind), split(*coarse)]), axis=0, return_inverse=True
        )
        self.source, self.map, self.kind = corners.T
        self.coords = uv[self.map]
        triangles = indices.reshape(-1, 4)[:, [0, 1, 2, 2, 3, 0]].reshape(-1, 3)
        self.near = triangles[: len(face) * 2]
        self.far = triangles[len(face) * 2 :] if self.street else np.empty((0, 3), int)
        self.tri = self.source[self.near]
        self.weld = np.unique(self.source, return_inverse=True, return_index=True)
        self.weld = self.weld[1][self.weld[2]]

    def points(self, control):
        return self.weights @ control[self.ids]
