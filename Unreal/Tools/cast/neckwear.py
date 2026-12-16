"""Poplin shirt facing and four woven tie patterns for the two formal suits.

Both charts share the free squares below the first two shoe islands. The
coordinates on the blade and knot are fitted separately so the grain turns
at the fold. Each pattern has a gutter to keep filtered edges on the silk.
"""

import numpy as np
from PIL import Image
from scipy.interpolate import PchipInterpolator
from scipy.sparse import csr_matrix
from scipy.sparse.csgraph import connected_components
from topology import Patch

ATLAS = 4096
SILK = (3584, 512)
POPLIN = (3584, 1536)
CLOTH = 0


def atlas(diffuse, relief):
    rng = np.random.default_rng(20350529)

    def fabric(dye, height, x, y):
        dy, dx = np.gradient(height)
        normal = np.stack([-dx, dy, np.ones_like(dx)], axis=2)
        normal /= np.linalg.norm(normal, axis=2, keepdims=True)
        image = Image.fromarray(dye.clip(0, 255).round().astype("u1"))
        bump = Image.fromarray(((0.5 + 0.5 * normal) * 255).round().astype("u1"))
        diffuse.paste(image, (x, y))
        relief.paste(bump, (x, y))

    y, x = np.mgrid[:512, :512]
    warp = np.sin(x * 2.34 + y * 0.076) * np.cos(y * 2.52)
    fuzz = rng.standard_normal(x.shape)
    roll = np.sin(0.13 * y + 0.08 * x) + 0.42 * np.cos(0.176 * x - 0.205 * y)
    yarn = 3.3 * warp + 3.1 * fuzz + 3.6 * roll
    fabric(
        (214.0, 216.0, 220.0) + yarn[..., None],
        0.094 * warp + 0.031 * fuzz + 0.18 * roll,
        *POPLIN,
    )

    y, x = np.mgrid[:512, :128]
    for i, base in enumerate(((34, 49, 76), (81, 36, 48), (36, 62, 63), (50, 51, 59))):
        twill = np.sin(x * 1.63 + y * 2.39) + 0.52 * np.cos(x * 2.41 - y * 1.27)
        lint = rng.standard_normal(x.shape)
        if i == 0:
            phase = (y + 0.83 * x + 24) % 71
            # Copper and blue tramlines with a narrow dark selvage.
            line = np.exp(-(((phase - 12) / 1.64) ** 4))
            second = np.exp(-(((phase - 19) / 2.48) ** 4))
            first, last = (186, 142, 93), (105, 133, 156)
        elif i == 1:
            phase = (x + 8 * (y // 24 % 2)) % 16
            radius = np.abs(phase - 8) + 0.77 * np.abs(y % 24 - 12)
            line = np.exp(-(((radius - 3.4) / 0.91) ** 2))
            second = np.exp(-((radius / 1.85) ** 2))
            first, last = (137, 88, 83), (199, 166, 123)
        elif i == 2:
            phase = (y - 0.74 * x + 17) % 92
            line = np.exp(-(((phase - 18) / 10) ** 6))
            second = np.exp(-(((phase - 35) / 1.47) ** 4))
            first, last = (53, 93, 92), (181, 176, 139)
        else:
            phase = np.abs((x % 18) - 9)
            line = 0.5 + 0.5 * np.sin(y * 0.647 + phase * 0.79)
            second = np.exp(-(((y % 23 - 11) / 1.18) ** 2))
            first, last = (74, 77, 89), (68, 73, 81)
        color = base + line[..., None] * (np.asarray(first) - base)
        color += second[..., None] * (np.asarray(last) - base)
        color *= 1.0 + (0.18 * twill + 0.06 * lint)[..., None]
        height = 0.078 * twill + 0.027 * lint + 0.095 * line + 0.042 * second
        fabric(color, height, SILK[0] + 128 * i, SILK[1])


def facing(mesh, tex, pos, slim):
    # The original collar and shirt form one separate UV island. Keep
    # both levels of its curved surface and give it a clean poplin weave.
    i, j = mesh.near.ravel(), np.roll(mesh.near, 1, axis=1).ravel()
    matrix = csr_matrix((np.ones(len(i)), (i, j)), shape=(len(tex), len(tex)))
    _, groups = connected_components(matrix, directed=False)
    sample = np.argmin(np.linalg.norm(tex * ATLAS - (2505, 2005), axis=1))
    panel = groups == groups[sample]
    assert panel.sum() > 2000 and panel.sum() < 2400
    for tri in (mesh.near, mesh.far):
        cross = panel[tri]
        assert np.all(cross[:, :1] == cross)
    ink = tex[panel]
    tex[panel] = (
        np.asarray(POPLIN) + 8.0 + 496 * (ink - ink.min(0)) / np.ptp(ink, axis=0)
    ) / ATLAS
    # Ease the placket under the knot and the centre of the blade.
    # Move geometric vertices, including the coincident UV boundaries.
    source = np.unique(mesh.source[panel])
    x, y, z = pos[source].T * 1000
    level = z - 12 * slim
    inset = 7.0 * np.exp(-((y / 13.4) ** 2)) * np.exp(-(((level - 1447) / 9.5) ** 2))
    inset += 4.7 * np.exp(-((y / 19.7) ** 4)) * np.exp(-(((level - 1390) / 53) ** 4))
    pos[source, 0] -= 0.001 * inset * np.clip((x - 68) / 10, 0.0, 1.0)
    return panel


# Z, front, half width and thickness in mm. The back of the blade is
# buried in the placket. A fold tucks it under the jacket at the waist.
BLADE = (
    (1208, 122, 16, 9),
    (1235, 141, 24, 10),
    (1259, 146, 28, 11),
    (1298, 142, 29, 11),
    (1320, 139, 27, 12),
    (1340, 136, 25, 12),
    (1360, 130, 24, 12),
    (1380, 123, 22, 13),
    (1394, 118, 20, 15),
    (1406, 117, 17, 17),
    (1417, 115, 13, 19),
    (1435, 102, 8, 16),
)
KNOT = (
    (1417, 109, 9, 8),
    (1419, 116, 11, 13),
    (1422, 119, 13, 19),
    (1427, 118, 14.2, 21),
    (1437, 114, 17.1, 24),
    (1447, 108, 21.6, 24),
    (1450, 106, 21.8, 24),
    (1451.5, 101, 20.2, 21),
    (1451.95, 95, 16, 16),
    (1452.25, 87, 9, 10),
    (1452.5, 81, 6, 6),
)


def tie(slim, knot, joints):
    profile = np.array(KNOT if knot else BLADE, dtype=float)
    if slim:
        # Narrow collar and higher knot on the second shirt block.
        profile[:, 0] += 12
        profile[:, 2] *= 0.90
        if knot:
            profile[:, 1] -= 8.0
        else:
            profile[:, 1] += np.interp(
                profile[:, 0] - 12, [1232, 1320, 1400, 1435], [6, 5, -4.1, -7]
            )
    n = 40
    levels = len(profile) * 2 + 1 if knot else 39
    v = np.linspace(0.0, 1.0, levels)[:, None]
    theta = np.arange(n) * np.pi * 2 / n
    z, front, width, depth = PchipInterpolator(
        np.linspace(0, 1, len(profile)), profile
    )(v).transpose(2, 0, 1)
    c, s = np.cos(theta), np.sin(theta)
    wrap = np.sign(c) * np.abs(c) ** (0.77 if knot else 0.42)
    x = front - (1 - wrap) * depth * 0.5
    y = width * s + 0.68 * np.sin(z * 0.05)
    z = z + np.zeros_like(y)
    if knot:
        lip = np.exp(-(((v - 0.74) / 0.22) ** 2))
        z += 1.16 * s + np.maximum(0, c) ** 2 * (
            1.19 * np.sin(v * np.pi * 2) + 3.0 * lip
        )
        x += 1.75 * lip * np.maximum(0, c)
        u = 0.5 - y / 63.0
        w = 0.12 + (1.0 - v) * 0.17 + s * 0.095
    else:
        # The tucked blade dimples under the knot and fans into two folds.
        mouth = np.exp(-(((z - (1410 + 12 * slim)) / 21) ** 2))
        dip = np.exp(-(((s - 0.06) / 0.27) ** 2))
        x -= 3.64 * mouth * dip * np.maximum(0.0, c)
        x += 0.61 * np.cos(5.0 * s + z * 0.064)
        u = 0.5 + y / 72.0
        w = 0.05 + (1448 + 12 * slim - z) / 264.0
    pts = np.stack([x, y, z], axis=2).reshape(-1, 3) / 1000
    chart = (
        np.stack([SILK[0] + 8 + 112 * u, SILK[1] + 8 + 496 * w], axis=-1).reshape(-1, 2)
        / ATLAS
    )
    grid = np.arange(len(pts)).reshape(-1, n)

    def faces(step):
        q = grid[::step, ::step]
        return np.stack(
            [q[:-1], np.roll(q[:-1], -1, 1), np.roll(q[1:], -1, 1), q[1:]], axis=2
        ).reshape(-1, 4)

    quads = faces(1)
    mesh = Patch(np.stack((quads, quads), -1), chart, CLOTH)
    mesh.far = faces(2)[:, [0, 1, 2, 2, 3, 0]].reshape(-1, 3)
    weights = np.zeros((len(pts), joints))
    weights[:, 1] = 1
    return mesh, pts, weights, mesh.coords
