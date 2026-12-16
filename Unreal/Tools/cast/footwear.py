"""Share ankle flexion between the boot shaft and the denim above it."""

import numpy as np
from outerwear import ease


def fit(points, weights, boot):
    x, y, z = points.T
    side = np.where(y < 0, -1, 1)
    if boot:
        # Fit the upper leather under the cloth. Leave the heel, tread
        # and toe box unchanged, including the support points for the IK.
        inside = ease((z - 0.061) / 0.057)
        x -= (x + 0.008) * inside * 0.225
        y += (side * 0.105 - y) * inside * 0.31
    else:
        # The forward hem rises over the instep and flares around the ankle.
        z += 0.021 * ease((0.121 - z) / 0.055) * ease((x + 0.070) / 0.097)
        flare = 1.0 - ease((z - 0.115) / 0.123)
        x += (x + 0.007) * 0.045 * flare
        y += (y - side * 0.095) * 0.061 * flare

    # The sole is rigid. The boot shaft bends with the calf. Fade back to
    # the garment's own cage weights above the highest boot top.
    foot = 1.0 - ease((z - 0.067) / 0.133)
    share = 1.0 - ease((z - 0.223) / 0.097)
    ankle = np.where(y < 0, 4, 9)
    weights *= 1.0 - share[:, None]
    row = np.arange(len(y))
    weights[row, ankle] += share * foot
    weights[row, ankle - 1] += share * (1.0 - foot)
