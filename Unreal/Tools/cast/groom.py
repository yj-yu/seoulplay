"""Fit the brows, lash roots and hair guides to the finished facial surface."""

import numpy as np
from eyelids import strips
from materials import BRISTLE, BROW
from profiles import KEY, LANDMARKS
from strands import BROW_GUIDES, brow_line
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
        points[:, :2] *= (1 + extend * np.maximum(0.0, 0.089 / radius.clip(0.001) - 1))[
            :, None
        ]
    if cut in (2, 4):
        # Retain a fitted cap below the part. Trim the free edge above
        # the temple so the tapered fringe determines the silhouette.
        lift = smooth(x, 0.026, 0.079) * (1.0 - smooth(z, 0.039, 0.109))
        points[:, 2] += 0.016 * lift
        radius = np.linalg.norm(points[:, :2], axis=1).clip(0.001)
        limit = 0.104 if cut == 4 else 0.097
        pull = np.maximum(0.0, radius - limit) * lift
        points[:, :2] *= (1.0 - pull / radius)[:, None]
    if cut == 5:
        # Lift the rigid edge behind the fine fringe. Relax the vertical
        # curtains into the jaw and part the ends just above the collar.
        edge = smooth(x, 0.048, 0.093) * smooth(z, 0.033, 0.051) * (1.0 - smooth(z, 0.053, 0.105))
        points[:, 2] += edge * (0.022 + 0.009 * np.sin(43 * y + 2.1))
        taper = 1.0 - smooth(z, -0.092, 0.064)
        points[:, 1] += taper * (0.003 * np.sin(41 * z + 21 * x) + 0.031 * y)
        points[:, 0] -= 0.012 * taper
    if cut == 7:
        low = np.clip(-z - 0.09, 0.0, None)
        points[:, 2] += low * 0.49
        points[:, 0] -= np.minimum(low * 0.47, 0.085)
    return points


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
    return on_brow(skin, skin_vertices, look, delta, y, h)


def on_brow(skin, skin_vertices, look, delta, y, h):
    # Bend both the atlas and its raised fibres around the same orbital ridge.
    # The camber peaks above the iris. Width, rise and length vary continuously
    # even between people with the same four patterns of hair growth.
    marks = LANDMARKS[look]
    side = np.sign(y)
    along = np.clip((np.abs(y) - 0.012) / 0.044, 0.0, 1.0)
    arch = 4.0 * along * (1.0 - along)
    depth = 0.089 + 0.019 * look.masculine + 0.022 * marks.fold - 0.009 * look.age
    z = 0.051 - h * depth + (0.23 - np.abs(y) * 6.0) * 0.004
    z += look.eyes * 0.007
    z += (marks.height + marks.slope * (along - 0.39)) * 0.01
    z += (0.0027 * look.cheek + 0.0040 * marks.lobe + side * 0.0031 * look.asymmetry) * arch
    z += (along - 0.58) * side * look.asymmetry * 0.009
    length = 0.009 * marks.cheek + 0.0048 * look.fullness + side * look.asymmetry * 0.004
    y = y + side * (0.0043 * marks.spacing + 0.0034 * marks.aperture * (along - 0.45) + length * along)
    if delta:
        z += (1.0 - smooth(np.abs(y), 0.03, 0.068)) * 0.0038 + 0.0008
    tri = skin_vertices[skin.tri]
    use = (
        (tri[:, :, 0].max(1) > 0.013) & (tri[:, :, 2].max(1) > z.min()) & (tri[:, :, 2].min(1) < z.max())
    )
    x = project(tri[use], np.column_stack((y, z)))
    assert np.isfinite(x).all(), look.name
    return np.column_stack([x + 0.00076, y, z])


BROW_HAIRS = 157
BENDS = 3


def guard_seeds(piece):
    """A stable pigment sample along both edges from the root to the tip."""
    strands = piece.source // (2 * (BENDS + 1))
    rng = np.random.default_rng(55913)
    return rng.integers(0, 255, 2 * BROW_HAIRS, dtype="u1")[strands]


def guard_patch():
    q, uv, k = strips(BROW_HAIRS * 2, BENDS, BRISTLE, False)
    return Patch(np.stack([q, q], axis=-1), uv, k, street=False), fit_guards


def fit_guards(skin, face, look, raised):
    # Follow the same growth pattern as the undercoat but let a few hairs
    # break the silhouette at the bridge, arch and tail. Project the spline
    # points individually so no strand cuts straight through the brow bone.
    arch, drop, thick, turn, _ = BROW_GUIDES[look.brow]
    result = []
    for side in (-1, 1):
        rng = np.random.default_rng(861 + KEY[look] * 19 + side)

        def roll(lo, hi, rng=rng):
            return rng.uniform(lo, hi, (BROW_HAIRS, 1))

        # Individual mostly upright roots, crossing fibres, then fanned
        # outliers at the tail. Reuse the exact same roots in every pose.
        at = roll(-0.021, 0.914)
        at += np.maximum(0.0, 0.119 - at) * roll(0.0, 0.33)
        bush = np.exp(-np.maximum(at, 0) * 9.5)
        row = np.clip(0.298 * rng.normal(size=at.shape), -0.76, 0.76)
        free = roll(0.0, 1.0) < 0.074 + look.age * 0.074
        lean = 0.94 + 0.13 * look.masculine + 0.12 * look.age
        strand = roll(0.049, 0.162) * (1.0 - 0.427 * bush) * lean
        strand = np.minimum(strand, roll(0.986, 1.056) - at)
        slope = roll(-0.135, 0.156) - 0.418 * bush - 0.683 * row + free * roll(-0.374, 0.23)
        f = np.linspace(0.0, 1.0, BENDS + 1)[None, :]
        t = at + f * strand
        guide = (arch, drop, thick, turn + side * look.asymmetry * 0.063, 0)
        h, depth = brow_line(t, side, guide)
        curl = roll(0.035, 0.141) + free * 0.062
        level = h + (row + f * slope - curl * np.sin(f * np.pi)) * depth
        y = side * (0.034 + (0.061 + 0.88 * t - 0.5) * 0.049)
        p = on_brow(skin, face, look, raised, y.ravel(), level.ravel()).reshape(BROW_HAIRS, -1, 3)
        lift = roll(0.00032, 0.00091) + free * 0.00063
        p[:, :, 0] += 0.00039 * np.sin(f * np.pi) + lift * f - 0.00015
        tangent = np.gradient(p, axis=1)
        across = np.cross(tangent, [1.0, 0.0, 0.0])
        across /= np.linalg.norm(across, axis=2, keepdims=True).clip(1.0e-8)
        half = roll(0.000055, 0.000097) * (1.0 - 0.73 * f**1.42)
        width = across * half[:, :, None]
        result.append(np.stack((p - width, p + width), axis=2).reshape(-1, 3))
    return np.vstack(result)
