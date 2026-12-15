"""Fit the brows, lash roots and hair guides to the finished facial surface."""

import numpy as np
from materials import BROW
from topology import Patch


def smooth(x, a, b):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def hair(points, cut):
    # Lift the swept locks, leaving the temporal hairline and roots in place.
    # Bend in head space to preserve the curve of each individual hair card.
    x, y, z = points.copy().T
    if cut in (1, 2, 4):
        mask = smooth(x, 0.007, 0.077) * (1.0 - smooth(z, 0.032, 0.105))
        sweep = mask * (-0.87 + 0.61 * smooth(y, 0.006, 0.064))
        c, s = np.cos(sweep), np.sin(sweep)
        points[:, 0] = x * c - y * s
        points[:, 1] = x * s + y * c
        points[:, 2] += 0.013 * mask
        # Keep the hair above the temples outside the forehead.
        radius = np.hypot(points[:, 0], points[:, 1])
        extend = smooth(x, 0.048, 0.094) * (1.0 - smooth(z, 0.066, 0.116))
        points[:, :2] *= (1 + extend * np.maximum(0.0, 0.089 / radius.clip(0.001) - 1))[:, None]
    if cut == 5:
        # Lift the rigid edge behind the fine fringe. Relax the vertical
        # curtains into the jaw and part the ends just above the collar.
        edge = smooth(x, 0.048, 0.093) * smooth(z, 0.033, 0.051) * (1.0 - smooth(z, 0.053, 0.105))
        points[:, 2] += edge * (0.022 + 0.009 * np.sin(43 * y + 2.1))
        taper = 1.0 - smooth(z, -0.092, 0.064)
        points[:, 1] += taper * (0.004 * np.sin(41 * z + 21 * x) + 0.071 * y)
        points[:, 0] -= 0.012 * taper
    if cut == 7:
        low = np.clip(-z - 0.09, 0.0, None)
        points[:, 2] += low * 0.49
        points[:, 0] -= np.minimum(low * 0.47, 0.085)
    return points


def shorten_lashes(archive, lash):
    # Four five-row strips. Root indices are the vertices on the margin of the
    # eyelid. Scale the length of each strip along its own strand direction.
    remap = np.arange(len(lash.indices))
    scale = np.ones((len(remap), 1))
    edges = set()
    for face in lash.quads[:, :, 0]:
        for a, b in zip(face, np.roll(face, -1)):
            edges.add((a, b))
            edges.add((b, a))
    for side in ("l", "r"):
        for layer in (1, 2):
            ids = np.flatnonzero(
                np.isin(lash.indices[:, 0], archive.group(f"helper-{side}-eyelashes-{layer}"))
            )
            # The two ends are corners connected by the shorter (four-edge)
            # sides of the strip. Find the long edge closest to the eyeball.
            joints = {i: {b for a, b in edges if a == i} for i in ids}
            corners = [i for i in ids if len(joints[i]) == 2]
            sides = []
            for i in corners:
                for j in sorted(joints[i]):
                    path = [i, j]
                    while path[-1] not in corners:
                        follow = [k for k in joints[path[-1]] if k != path[-2] and len(joints[k]) < 4]
                        if len(follow) != 1:
                            raise ValueError("Unexpected lash grid")
                        path.append(follow[0])
                    if len(path) > 5:
                        sides.append(path)
            ref = lash.fit(archive.base)
            root = min(sides, key=lambda q: ref[q, 2].mean())
            visited = set(root)
            row = root
            for _ in range(4):
                row = [next(k for k in joints[b] if k not in visited) for b in row]
                visited.update(row)
                remap[row] = root
                scale[row] = 0.27 if layer == 1 else 0.56

    def fit(p):
        v = lash.fit(p)
        return v[remap] + (v - v[remap]) * scale

    return fit


def brow_patch():
    span, rows = 48, 12
    lines = np.arange((span + 1) * (rows + 1) * 2).reshape(2, rows + 1, span + 1)
    a = lines[:, :-1, :-1].ravel()
    faces = np.stack([a, a + 1, a + span + 2, a + span + 1], axis=1)
    bands, h, w = np.indices(lines.shape)
    # Restrict the mesh to the two alpha strips in the atlas.
    uv = np.stack([w / span, 1.0 - (0.30 * bands + 0.253 + 0.261 * h / rows)], axis=-1).reshape(-1, 2)
    return Patch(np.stack((faces, faces), axis=-1), uv, BROW), lambda p: p


def project(triangles, yz):
    # Evaluate the actual piecewise linear surface, including overhangs above
    # the eye sockets. Delaunay interpolation would span concave eyelid folds.
    a, b, c = triangles[:, 0], triangles[:, 1], triangles[:, 2]
    lo = triangles[:, :, 1:].min(1)
    hi = triangles[:, :, 1:].max(1)
    vx, vy = (b[:, 1:] - a[:, 1:]).T
    wx, wy = (c[:, 1:] - a[:, 1:]).T
    det = vx * wy - vy * wx
    result = np.full(len(yz), -np.inf)
    for start in range(0, len(yz), 128):
        p = yz[start : start + 128]
        i, j = np.where(
            (p[:, 0, None] >= lo[:, 0])
            & (p[:, 0, None] <= hi[:, 0])
            & (p[:, 1, None] >= lo[:, 1])
            & (p[:, 1, None] <= hi[:, 1])
            & (np.abs(det) > 1.0e-12)
        )
        x, y = (p[i] - a[j, 1:]).T
        v = (x * wy[j] - y * wx[j]) / det[j]
        w = (y * vx[j] - x * vy[j]) / det[j]
        u = 1.0 - v - w
        mask = (u >= -1.0e-6) & (v >= -1.0e-6) & (w >= -1.0e-6)
        depth = a[j, 0] * u + b[j, 0] * v + c[j, 0] * w
        np.maximum.at(result, start + i[mask], depth[mask])
    return result


def fit_brows(piece, skin, skin_vertices, look, delta):
    u, v = piece.uv[piece.ids].T
    side = np.where(piece.ids < len(piece.ids) // 2, -1.0, 1.0)
    h = 1.0 - v - np.where(side < 0, 0.36, 0.66)
    y = side * 0.034 - (u - 0.5) * 0.049
    z = 0.051 - h * (0.083 + look.masculine * 0.011) + (0.23 - np.abs(y) * 6.0) * 0.004
    z += look.eyes * 0.007
    if delta:
        z += (1.0 - smooth(np.abs(y), 0.03, 0.068)) * 0.0038 + 0.0008
    tri = skin_vertices[skin.tri]
    use = (
        (tri[:, :, 0].max(1) > 0.013) & (tri[:, :, 2].max(1) > z.min()) & (tri[:, :, 2].min(1) < z.max())
    )
    x = project(tri[use], np.column_stack((y, z)))
    assert np.isfinite(x).all(), look.name
    return np.column_stack([x + 0.00076, y, z])
