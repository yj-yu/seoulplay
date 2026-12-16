"""Fit short transition hairs to the actual forehead beneath each hairstyle."""

import numpy as np
from scipy.ndimage import gaussian_filter1d, median_filter

ORIGIN = np.array([-7.0, 0.0, 58.0])


def rays(az, el):
    a, e = np.deg2rad(az), np.deg2rad(el)
    return np.stack([np.cos(a) * np.cos(e), np.sin(a) * np.cos(e), np.sin(e)], axis=-1)


def trace(points, tri, starts, d, uv=None, alpha=None):
    from embreex.mesh_construction import TriangleMesh
    from embreex.rtcore_scene import EmbreeScene

    scene = EmbreeScene()
    mesh = TriangleMesh(scene, points.astype("f"), tri.astype("i"))
    orig = np.broadcast_to(starts, d.shape).reshape(-1, 3).astype("f")
    directions = d.reshape(-1, 3).astype("f")
    if uv is None:
        depth = scene.run(orig, directions, query="DISTANCE")
    else:
        result = scene.run(orig, directions, output=True)
        face = result["primID"]
        depth = result["tfar"]
        u, v = result["u"], result["v"]
        bary = np.stack([1 - u - v, u, v], axis=1)
        live = face >= 0
        tex = (uv[tri[face[live]]] * bary[live, :, None]).sum(1)
        x, y = (tex * 4096).astype(int).clip(0, 4095).T
        live[live] = alpha[y, x] >= 100
        depth[~live] = 1.0e6
    del mesh
    return depth.reshape(d.shape[:-1])


def fit(head, hair, alpha, *, clearance=11.0):
    from materials import SKIN

    vertices, faces, fields = head
    locks, surface, attr = hair
    azimuth = np.arange(-86, 86.25, 0.5)
    elevation = np.arange(-36, 56.25, 0.5)
    az, el = np.meshgrid(azimuth, elevation)
    direction = rays(az, el)
    scalp = trace(vertices * 1000.0, faces[fields["kind"][faces[:, 0]] == SKIN], ORIGIN, direction)
    front = 181.0 - trace(
        locks * 1000.0,
        surface,
        ORIGIN + direction * 181.0,
        -direction,
        attr["st"] / 65535.0,
        alpha,
    )
    diff = front - scalp
    contour = np.where((diff > -0.08) & (diff < clearance), el, 99).min(axis=0)
    return azimuth, contour, scalp, front


# The usable hairline differs from the edge of the geometry. Some short
# cuts extend down to the jaw on a transparent sheet. A swept fringe can
# conceal the forehead entirely. Limit the search to exposed hair roots.
BANDS = {
    0: (-68.0, 68.0, 284),
    1: (35.0, 67.0, 62),
    2: (26.0, 72.0, 94),
    3: (-65.0, 65.0, 278),
    4: (30.0, 55.0, 60),
    6: (-75.0, 75.0, 292),
    7: (-34.0, 34.0, 123),
}


def hairline(comb, head, hair, alpha, *, far_temple=False):
    if comb.cut not in BANDS:
        return
    from scipy.ndimage import map_coordinates

    # On the swept side of the crop the shell can stand 15 mm off the
    # scalp. Sample through that thickness while keeping the roots on skin.
    lifted = far_temple and comb.cut == 1
    az, edge, skin, front = fit(head, hair, alpha, clearance=18.0 if lifted else 11.0)
    start, end, count = BANDS[comb.cut]
    if far_temple:
        # Swept fringes can expose the other side in a profile or over
        # the shoulder. Trace the actual second contour, since the part
        # and the clipped sides of the stock cut are rarely symmetric.
        assert start > 0
        start, end = -end, -start
    usable = (az >= start) & (az <= end) & (edge < 90)
    if not usable.any():
        raise ValueError(f"No visible hairline in cut {comb.cut}")
    # Cancel small holes between neighbouring cards. Keep the recessed
    # temples and the asymmetry of the parting.
    lo = np.interp(abs(az), [0, 26, 38, 49, 61], [15, 13, 7, -2, -26])
    hi = np.interp(abs(az), [0, 26, 39, 54, 69], [37, 36, 32, 21, 7])
    es = az[(az >= start) & (az <= end)]
    clipped = np.interp(az, az[usable], edge[usable]).clip(lo, hi)
    elevation = gaussian_filter1d(median_filter(clipped, 7), 1.55)[(az >= start) & (az <= end)]
    curve = np.column_stack([es, elevation])
    arc = np.r_[0, np.cumsum(np.linalg.norm(np.diff(curve, axis=0), axis=1))]
    r = comb.rng.uniform
    # Densities stay deterministic. A hairstyle must have identical index
    # streams even when the visible length of the hairline changes.
    s = (np.arange(count) + r(0.0, 1.0, count)) * arc[-1] / count

    def sample(cc):
        return np.column_stack([np.interp(cc, arc, q) for q in curve.T])

    anchor = sample(s)
    tangent = sample(s + 2.0) - sample(s - 2.0)
    tangent /= np.linalg.norm(tangent, axis=1)[:, None].clip(1.0e-5)
    normal = np.column_stack([-tangent[:, 1], tangent[:, 0]])
    sign = np.tanh((anchor[:, 0] + (7 if comb.cut == 0 else -2)) * 0.19)
    # Curl up into the mass of hair. Reverse direction below the temple
    # so the short hairs in front of the ear grow downwards.
    side = np.clip((abs(anchor[:, 0]) - 36) / 18, 0.0, 1.0)
    sweep = sign * np.interp(side, [0, 0.55, 1], [2.6, -1.0, -4.0])
    sweep += r(-1.8, 1.8, count)
    irregular = 0.64 * np.sin(0.37 * s) + 0.45 * np.cos(0.72 * s + 2.0)
    root = r(0.89, 3.3, count) + irregular
    off = np.column_stack([-root, -root * 0.46, r(1.7, 3.8, count), r(5.0, 9.0, count)])
    track = np.array([0.0, 0.16, 0.66, 1.0])[None, :] * sweep[:, None]
    guide = anchor[:, None] + normal[:, None] * off[:, :, None] + tangent[:, None] * track[:, :, None]
    coord = np.array([(guide[:, :, 1] + 36) * 2, (guide[:, :, 0] + 86) * 2])
    a = map_coordinates(skin, coord, order=1, mode="nearest")
    b = map_coordinates(front, coord, order=1, mode="nearest")
    v = rays(guide[:, :, 0], guide[:, :, 1])
    rise = (b - a).clip(0, 18 if lifted else 12)
    depth = a + np.array([-0.32, 0.78, 1.57, -1.1]) + rise * np.array([0.0, 0.0, 0.95, 1.0])
    paths = ORIGIN + v * depth[:, :, None]
    assert np.isfinite(paths).all() and np.max(np.abs(paths)) < 200
    for j, path in enumerate(paths):
        comb.add(path / comb.scale, r(2.65, 4.65), True, r(0.28, 1.08), twist=r(-0.36, 0.36))
        comb.swatches[-1] = 16 + (j * 5 + j // 11) % COUNT


# A small strip between the first two rows of grooms. Short roots have a
# much sparser alpha mask than the broad locks higher up the scalp.
ORIGIN_UV = np.array([2224, 944])
TILE = np.array([112, 80])
COUNT = 16


def fibres(atlas):
    from PIL import Image

    r = np.random.default_rng(34840)
    t = np.linspace(0.0, 1.0, TILE[1])[:, None]
    x = np.linspace(-1.0, 1.0, TILE[0])[None]
    for k in range(COUNT):
        band = np.zeros((TILE[1], TILE[0]))
        shade = band + 124.0
        bend = r.uniform(-0.10, 0.10)
        for _ in range(r.integers(9, 16)):
            across = r.uniform(-0.81, 0.81)
            start = r.uniform(0.01, 0.34) + 0.07 * abs(across)
            end = r.uniform(0.68, 1.0)
            path = across * (1.0 - t * 0.16) + bend * t + r.uniform(-0.12, 0.12) * np.sin(t * np.pi)
            size = r.uniform(0.017, 0.040) * (0.7 + 0.3 * np.sin(t * np.pi))
            thickness = np.exp(-(((x - path) / size) ** 2))
            taper = np.clip(np.minimum(t - start, end - t) * 12, 0.0, 1.0)
            line = thickness * taper
            shade = shade * (1.0 - line) + line * r.uniform(84, 186)
            band += line
        tone = shade * (0.78 + 0.22 * np.sin(t * np.pi))
        alpha = np.clip(band * (2.2 if k < 10 else 1.62), 0.0, 1.0)
        tile = np.dstack([tone, tone, tone, alpha * 255.0]).clip(0, 255).astype("u1")
        atlas.paste(Image.fromarray(tile), tuple(ORIGIN_UV + [k * TILE[0], 0]))
