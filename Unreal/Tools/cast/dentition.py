"""Round the anterior teeth, seat both arches and articulate only the mandible."""

import numpy as np
from materials import ENAMEL
from scipy.sparse import csr_matrix
from scipy.sparse.csgraph import connected_components
from source import Attachment
from topology import Patch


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
