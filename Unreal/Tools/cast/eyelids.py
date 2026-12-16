"""Fit the closing lid, lash roots and lower waterline to each face."""

import struct

import numpy as np
from materials import LASH, TEAR
from topology import Patch, normals

# The upper and lower rims of each eye in the pinned MPFB control cage.
# Order runs from the tear duct out to the temporal corner.
LIDS = [
    (
        [63, 102, 60, 57, 54, 1, 0, 6, 9, 12, 15, 18, 21],
        [66, 69, 72, 53, 5080, 50, 47, 44, 41, 36, 33, 30, 5078, 27, 24],
    ),
    (
        [6847, 6886, 6844, 6841, 6838, 6785, 6784, 6790, 6793, 6796, 6799, 6802, 6805],
        [6850, 6853, 6856, 6837, 11695, 6834, 6831, 6828, 6825, 6820, 6817, 6814, 11693, 6811, 6808],
    ),
]


def open_rim(archive, cage, convert, skin):
    """Recover space for upward gaze in the narrower resting poses.

    Measure the aperture above each globe independently. Preserve the lid
    fold, outer corner and residual asymmetry. All shifts use the matching
    facial unit so the margin rolls back onto the eyeball.
    """
    face = convert(skin.points(cage)) * 1000
    for i, (top, bottom) in enumerate(LIDS):
        side = -1 if i == 0 else 1
        name = "r" if side < 0 else "l"
        orbit = archive.group("helper-" + name + "-eye")
        centre = abs(convert(cage[orbit])[:, 1].mean()) * 1000

        def height(controls, side=side, centre=centre):
            points = face[np.searchsorted(skin.ids, controls)]
            order = np.argsort(points[:, 1] * side)
            return np.interp(centre, points[order, 1] * side, points[order, 2])

        opening = height(top) - height(bottom)
        amount = np.clip(0.104 * (10.22 - opening), 0.0, 0.36)
        unit = archive.target("eyeWide" + ("Left" if side > 0 else "Right"))
        cage += unit * amount


def sculpt_rim(cage, convert, skin, look):
    """Give the lower rim a continuous bow, with a slight rise by the duct."""
    keys = skin.ids
    face = convert(cage) * 1000.0
    scale = (convert(np.ones((1, 3))) - convert(np.zeros((1, 3))))[0, 0] * 1000.0
    for side, (_, rim) in zip((-1, 1), LIDS, strict=True):
        x, y, z = face[keys].T
        along = face[rim, 1] * side
        order = np.argsort(along)
        floor = np.interp(y * side, along[order], face[rim, 2][order])
        u = (y * side - along[0]) / (along[-1] - along[0])
        width = np.clip(np.minimum(u + 0.06, 1.04 - u) * 6.0, 0.0, 1.0)
        w = width * np.exp(-(((z - floor) / 3.85) ** 2)) * np.clip((x - 78.0) * 0.12, 0.0, 1.0)
        center = 0.54 + look.asymmetry * side * 0.12
        bow = np.exp(-(((u - center) / 0.241) ** 2))
        curve = 0.68 - 0.98 * bow + 0.19 * np.exp(-(((u - 0.13) / 0.16) ** 2))
        cage[keys, 1] += curve * w / scale
        cage[keys, 2] += (0.29 + 0.32 * bow) * w / scale


def close(cage, action, convert):
    # Work in millimetres, accounting for each face's scale and asymmetry.
    rest = convert(cage) * 1000.0
    scale = (convert(np.ones((1, 3))) - convert(np.zeros((1, 3))))[0, 0] * 1000.0
    delta = action.copy()
    for side, (upper, lower) in zip([-1, 1], LIDS, strict=True):
        y = rest[:, 1] * side
        z = rest[:, 2]
        x = rest[:, 0]
        region = (y > 9) & (y < 53) & (z > 17) & (z < 57) & (x > 68)
        dy = action[:, 1] * scale

        def sample(knots, values, y=y):
            order = np.argsort(y[knots])
            return np.interp(y, y[knots][order], values[knots][order])

        bottom = sample(lower, z)
        top = sample(upper, z)
        height = np.maximum(0.0, top - bottom)
        target = np.clip(height * 0.14, 0.0, 1.31)
        # The upper lid rides over the cornea, ending against the raised
        # rim rather than continuing down through the lower lid.
        squeeze = np.maximum(0.5, -sample(upper, dy))
        k = np.clip((height - target + 0.48) / squeeze, 0.42, 1.07)
        upper_move = np.where(dy < -0.035, dy * k, dy)
        low = np.exp(-(((z - bottom) / 3.67) ** 2)) * np.clip((x - 83) * 0.22, 0.0, 1.0)
        lift = target * low * np.clip(1.0 + dy, 0.0, 1.0)
        delta[region, 1] = (upper_move + lift)[region] / scale
        delta[region, 2] *= (0.52 + 0.42 * k)[region]
    return cage + delta


def pack(channels):
    data = np.stack([channels[i] for i in sorted(channels)])
    use = np.flatnonzero(np.any(data != 0, axis=(0, 2)))
    assert len(use) and use[-1] < 65535
    return struct.pack("<I", len(use)) + use.astype("<u2").tobytes() + data[:, use].tobytes()


# The next loop reaches the front surface of the lid.
EDGE = [
    (
        [4868, 4872, 4867, 4866, 4865, 4847, 4848, 4849, 4850, 4851, 4852, 4853, 4854],
        [4869, 4870, 4871, 4864, 5128, 4863, 4862, 4861, 4860, 4859, 4858, 4857, 5127, 4856, 4855],
    ),
    (
        [11486, 11490, 11485, 11484, 11483, 11465, 11466, 11467, 11468, 11469, 11470, 11471, 11472],
        [
            11487,
            11488,
            11489,
            11482,
            11743,
            11481,
            11480,
            11479,
            11478,
            11477,
            11476,
            11475,
            11742,
            11474,
            11473,
        ],
    ),
]
UPPER = 86
LOWER = 42
BENDS = 4
SECTIONS = 44
TEAR_BANDS = 6
TEAR_STEPS = 16


def strips(count, steps, kind, lower):
    """Curved ribbons. U measures distance along a fibre or meniscus."""
    rows = np.arange(count * (steps + 1) * 2).reshape(count, steps + 1, 2)
    i = rows[:, :-1, 0].ravel()
    quads = np.stack([i, i + 1, i + 3, i + 2], axis=1)
    uv = np.empty((rows.size, 2))
    uv[:, 0] = np.broadcast_to(np.linspace(0, 1, steps + 1)[:, None], rows.shape).ravel()
    uv[:, 1] = float(not lower)
    return quads, uv, np.full(len(i), kind)


def patch():
    q, uv, k = [], [], []
    start = 0
    for _ in LIDS:
        for count, steps, mat, lower in (
            (UPPER, BENDS, LASH, False),
            (LOWER, BENDS, LASH, True),
            (2, SECTIONS, TEAR, True),
        ):
            faces, st, m = strips(count, steps, mat, lower)
            q.append(faces + start)
            uv.append(st)
            k.append(m)
            start += len(st)
        # Share the curved surface across rows for an unbroken reflection.
        # Its UVs stay on the upper half of the neutral detail swatch.
        i = np.arange((TEAR_STEPS + 1) * (TEAR_BANDS + 1)).reshape(TEAR_STEPS + 1, -1)
        faces = np.stack(
            [i[:-1, :-1], i[:-1, 1:], i[1:, 1:], i[1:, :-1]], axis=2
        ).reshape(-1, 4)
        a, b = np.indices(i.shape)
        uv.append(
            np.column_stack(
                [a.ravel() / TEAR_STEPS, 1.0 - 0.44 * b.ravel() / TEAR_BANDS]
            )
        )
        q.append(faces + start)
        k.append(np.full(len(faces), TEAR))
        start += i.size
    faces = np.vstack(q)
    return Patch(
        np.stack([faces, faces], axis=-1), np.vstack(uv), np.concatenate(k), street=False
    ), fit


def curve(ring, t):
    # Arc length sampling along a C1 curve. The inner and temporal corners
    # have more control points in much less space than the centre of the lid.
    distance = np.r_[0.0, np.linalg.norm(np.diff(ring, axis=0), axis=1).cumsum()]
    distance /= distance[-1]
    i = np.clip(np.searchsorted(distance, t) - 1, 0, len(ring) - 2)
    h = (distance[i + 1] - distance[i])[:, None]
    u = (t[:, None] - distance[i, None]) / h
    v = np.gradient(ring, distance, axis=0)
    return (1 - u) ** 2 * ((1 + 2 * u) * ring[i] + u * h * v[i]) + u**2 * (
        (3 - 2 * u) * ring[i + 1] - (1 - u) * h * v[i + 1]
    )


def fibres(rim, side, lower, shut, look):
    count = LOWER if lower else UPPER
    rng = np.random.default_rng(716 + int(side) + 4 * int(lower))
    u = (np.arange(count) + rng.uniform(0.04, 0.96, count)) / count
    t = (0.154 + 0.773 * u) if lower else (0.117 + 0.835 * u)
    root = curve(rim, t)
    # Upper lashes sweep up and out. Small clumps share an inclination,
    # with tiny irregular gaps and shorter, finer strands at the tear duct.
    arc = np.sin(np.pi * u**1.35)
    k = 0.70 + 0.30 * arc
    length = 2.38 if lower else 4.72 + 1.17 * (1.0 - look.masculine)
    length *= 1.0 - 0.13 * look.age
    height = length * k * rng.uniform(0.68, 1.20, count)
    start = rng.normal(0.0, 0.092, count) + (0.017 if not lower else -0.18)
    start += -0.77 * shut if not lower else -0.08 * shut
    bend = (0.42 if lower else 0.96 - 0.17 * look.masculine) * rng.uniform(0.80, 1.16, count)
    flutter = 0.156 * np.sin(102.0 * t + side) + rng.normal(0.0, 0.11, count)
    sweep = side * (0.13 + 0.83 * u - 0.26 * (1.0 - u) ** 2 + flutter)
    sign = -1 if lower else 1
    f = np.linspace(0.0, 1.0, BENDS + 1)[None, :]
    a = start[:, None] + sign * bend[:, None] * (f * 0.56)
    d = height[:, None] * f
    c = np.cos(a)
    base = np.array(root)
    base[:, 0] -= rng.uniform(0.0, 0.26, count)
    base[:, 2] += rng.uniform(-0.10, 0.13, count) * sign
    guide = (
        base[:, None, :]
        + np.stack([c * np.cos(sweep[:, None]), c * np.sin(sweep[:, None]), np.sin(a)], axis=-1)
        * d[:, :, None]
    )
    # A skewed cross section keeps the silhouette fine at oblique angles.
    across = np.stack([-np.sin(sweep), np.cos(sweep), rng.normal(0.09, 0.22, count)], axis=1)
    radius = (0.062 if lower else 0.086) * rng.uniform(0.78, 1.21, count)
    width = radius[:, None] * (1.0 - 0.86 * f**1.36)
    return (
        guide[:, :, None, :]
        + across[:, None, None, :]
        * width[:, :, None, None]
        * np.array([-1.0, 1.0])[None, None, :, None]
    )


def caruncle(upper, lower, side, shut, look):
    """Fold a small crescent of tissue between the inner lid margins.

    Work in millimetres on the actual subdivided skin. Sample both sides at
    the same lateral position so a closing upper lid slides over the mound.
    The last column curls back into the sclera rather than ending in a seam.
    """
    u = np.linspace(0.0, 1.0, TEAR_STEPS + 1)[:, None]
    v = np.linspace(0.0, 1.0, TEAR_BANDS + 1)[None, :]
    start = min(upper[0, 1] * side, lower[0, 1] * side) - 0.25
    width = 3.65 + 0.32 * look.age - 0.43 * look.asymmetry * side
    # The medial fold blends into the lower rim. Tuck its upper end
    # underneath the lid so the boundary does not form a vertical wall.
    y = start + u * (width + 0.29 * np.cos(np.pi * 1.37 * v) - 0.79 * v**1.6)

    def sample(rim):
        across = side * rim[:6, 1]
        order = np.argsort(across)
        return [np.interp(y, across[order], rim[:6, axis][order]) for axis in (0, 2)]

    front, ceiling = sample(upper)
    back, floor = sample(lower)
    height = np.maximum(ceiling - floor, 0.48)
    z = floor + (v * 1.08 - 0.06) * height
    crown = np.sin(np.pi * v)
    # Rounded caruncle, a drainage groove and the plica semilunaris.
    arc = u + 0.12 * (v - 0.47) - 0.057 * crown
    mound = 0.68 * np.exp(-(((arc - 0.39) / 0.32) ** 2))
    fold = 0.38 * np.exp(-(((arc - 0.73) / 0.104) ** 2))
    rise = (mound + fold) * crown
    x = back + v * (front - back) + 0.123 + rise
    x -= 0.44 * np.maximum(1 - 8 * u, 0) + 0.87 * np.maximum(6 * (u - 0.81), 0)
    if shut:
        x -= 1.53 + 0.5 * rise
        z = floor + (v - 0.75) * 0.24
    return np.stack([x, y * side, z], axis=2)


def fit(skin, face, look, shut):
    p = face * 1000.0
    out = []
    for index, side in enumerate((-1, 1)):
        up, down = (p[np.searchsorted(skin.ids, k)] for k in EDGE[index])
        margin = p[np.searchsorted(skin.ids, LIDS[index][1])]
        out.append(fibres(up, side, False, shut, look))
        out.append(fibres(down, side, True, shut, look))
        # The fluid hugs the lower rim. Two curved facets catch light at
        # different viewing angles, fading naturally into the inner duct.
        t = np.linspace(0.029, 0.925, SECTIONS + 1)
        row = curve(margin * 0.978 + down * 0.022, t)
        w = np.sin(np.pi * t) ** 0.52
        lo = row + w[:, None] * (0.039, 0.0, -0.12)
        mid = row + w[:, None] * (0.158, 0.0, 0.026)
        hi = row + w[:, None] * (-0.05, 0.0, 0.159)
        out.extend([np.stack([lo, mid], axis=1), np.stack([mid, hi], axis=1)])
        ceiling = p[np.searchsorted(skin.ids, LIDS[index][0])]
        out.append(caruncle(ceiling, margin, side, shut, look))
    return np.vstack([v.reshape(-1, 3) for v in out]) * 0.001


def channel(skin, lash, rest, shut, convert, total, scale, look):
    """Replace only action zero. Other expressions remain a shared stream."""
    face, _ = skin
    hairs, bind = lash
    closed = np.zeros((total, 6), dtype="i1")
    start = total - len(hairs.kind)
    a = convert(face.points(rest))
    b = convert(face.points(shut))
    for i, part, p, q in [
        (0, face, a, b),
        (start, hairs, bind(face, a, look, False), bind(face, b, look, True)),
    ]:
        motion = (q - p) * scale
        slope = (normals(q, part.tri) - normals(p, part.tri)) * 63
        at = np.column_stack([motion, slope])[part.source]
        closed[i : i + len(at)] = np.rint(at).clip(-127, 127)
    return closed
