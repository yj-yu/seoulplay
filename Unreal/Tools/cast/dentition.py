"""Round the anterior teeth, seat both arches and articulate only the mandible."""

import numpy as np
from materials import ENAMEL
from scipy.sparse import csr_matrix
from scipy.sparse.csgraph import connected_components
from source import Attachment
from topology import Patch

# Paired control points along the two inner lip rims on the MPFB base.
# Signed weights in percent. The centre closes via mouthClose, but pushing
# that pose further to meet at the corners folds the lower lip inside out.
# Keep the adjustment local to the commissures and release it with the jaw.
# fmt: off
_CONTACT = (
    (  416,  7176, -14),
    (  417,  7177,  -6),
    (  418,  7178, -47),
    (  419,  7179, -21),
    (  420,  7180, -79),
    (  421,  7181, -26),
    (  430,  7190, -27),
    (  431,  7191, -13),
    (  433,  7193, -70),
    (  434,  7194, -12),
    (  436,  7196, -94),
    (  499,  7248, -11),
    (  524,  7269, -73),
    (  525,  7270, -24),
    (  528,  7273, -87),
    ( 3730, 10398, -62),
    ( 3731, 10399, -57),
    ( 3732, 10400, -42),
    ( 3733, 10401, -28),
    ( 3734, 10402, -14),
    (  435,  7195,  39),
    (  437,  7197,  82),
    (  438,  7198,  59),
    (  442,  7202,   8),
    (  443,  7203,  65),
    (  444,  7204,  93),
    (  445,  7205,  75),
    (  446,  7206,  78),
    (  475,  7230,  21),
    (  476,  7231,  11),
    (  502,  7251,  23),
    (  503,  7252,  22),
    (  510,  7258,   5),
    (  519,  7266,  20),
    (  526,  7271,  44),
    (  529,  7274,  24),
    (  530,  7275,  44),
    (  536,  7281,  16),
    ( 3706, 10374,  16),
    ( 3707, 10375,  41),
    ( 3708, 10376,  33),
    ( 3709, 10377,  25),
)
# fmt: on


def lip_contact(archive):
    overlap = np.zeros_like(archive.base)
    for left, right, weight in _CONTACT:
        overlap[[left, right], 1] = 0.000102 * weight
    return overlap


def arches(archive):
    part = Attachment(archive, "teeth/teeth_base")
    # Leave the posterior molars out of the close-up mesh. Classify whole
    # connected shells by their original anchors. A few gum vertices use cross-arch weights.
    q = part.quads
    q = q[part.fit(archive.base)[q[:, :, 0], 2].mean(1) > 1.21]
    mesh = Patch(q, part.uv, ENAMEL, subdivide=True, street=False)
    tri = mesh.tri
    graph = csr_matrix(
        (np.ones(tri.size), (tri.ravel(), np.roll(tri, 1, axis=1).ravel())),
        shape=(mesh.weights.shape[0],) * 2,
    )
    count, group = connected_components(graph, directed=False)
    original = group[: len(mesh.ids)]
    reference = np.isin(part.indices[mesh.ids, 0], archive.group("helper-lower-teeth"))
    sizes = np.bincount(original)
    low = np.bincount(original, weights=reference) > sizes * 0.5
    lower = low[group]
    crown = sizes[group] < 160
    assert count >= 20 and lower.any() and (~lower).any()

    def fit(rest, convert, look, opened):
        p = convert(mesh.points(part.fit(rest)))
        x, y, z = p.T
        # Sit the cutting edge just below the centre of this individual's
        # upper lip. Keep a small overbite and clearance between the arcs.
        seam = convert(rest[[537]])[0, 2]
        mid = crown & (abs(y) < 0.006)
        stop = seam - (0.00228 - 0.00057 * look.age)
        z[~lower] += stop - z[mid & ~lower].min()
        z[lower] += stop + 0.00155 - z[mid & lower].max()
        x[lower] -= 0.00032
        # Vary the length and tilt by a fraction of a millimetre per tooth.
        # All copies on opposite sides of a UV seam share the same motion.
        phase = group * 7.17 + 14.0 * look.asymmetry + 2.0 * look.chin
        exposed = np.clip(1.0 - abs(z - stop) / 0.009, 0.0, 1.0) * crown
        z += exposed * (0.00017 + 0.00030 * look.age) * np.sin(phase)
        x += exposed * (0.00012 + 0.00022 * look.age) * np.cos(phase)
        if opened:
            # The head joint carries the upper teeth. Rotate the complete
            # lower arch around a transverse hinge below the ear canal.
            angle = 0.136
            c, s = np.cos(angle), np.sin(angle)
            u, v = x[lower] - 0.006, z[lower] + 0.007
            x[lower] = 0.006 + c * u + s * v
            z[lower] = -0.007 - s * u + c * v
        return p

    return mesh, fit
