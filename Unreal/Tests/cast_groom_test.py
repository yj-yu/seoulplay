"""Run with the character bake dependencies. Uses a synthetic scalp in millimetres."""

import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "Tools/cast"))
import lengths
import shape_hair
from partings import Parting
from profiles import PEOPLE
from strands import STEPS, Comb


def test_crown():
    # A long curtain which formerly used one span to cover the whole
    # crest. Hold the neighbours in place while the crest is re-sampled.
    start = np.array([[-33, 18, 150], [-27, 44, 157], [-35, 76, 132], [-38, 95, 95]])
    tail = np.linspace(start[-1], [-94, 104, -264], 10)[1:]
    path = np.vstack([start, tail]) * 0.001
    width = [0.0012, 0.0, 0.0]
    long = np.stack([path - width, path + width], axis=1)
    source = np.stack([long, long * 0.21, long])
    result = source.copy()
    shape_hair.soften(result.reshape(-1, 3))
    np.testing.assert_allclose(source[:, [0, -1]], result[:, [0, -1]], atol=1.0e-12)
    np.testing.assert_array_equal(result[1], source[1])
    for index in (0, 2):
        points = result[index].mean(axis=1)
        old = np.linalg.norm(path[1] - path[0])
        assert np.linalg.norm(points[1] - points[0]) < old * 0.67
        assert np.linalg.norm(points[3] - points[0]) > old
        assert np.max(np.abs(points[:, 2])) <= 0.265
        np.testing.assert_allclose(
            np.diff(result[index], axis=1), np.diff(source[index], axis=1), atol=1.0e-12
        )
    assert not np.array_equal(result[0], result[2])


def fixture(key, original):
    shell = np.array([[0.061, 0.019, 0.132], [0.067, 0.013, 0.111]])
    cut = PEOPLE[key].cut
    assert cut in (2, 4)
    part = Parting.__new__(Parting)
    part.cut = cut
    part.comb = Comb(cut, key, shell)
    part.number = key
    part.t = np.linspace(0.0, 1.0, STEPS + 1)[None, :]
    part.bundle = np.sin(part.t * np.pi)
    part.rand = np.random.default_rng(6851 + 72 * key).uniform
    part.skin = np.full((259, 181), 88.0)
    part.cap = part.skin + 8.0
    part.comb.locks.append(np.broadcast_to(shell, (13, 2, 3)).copy())
    part.comb.swatches.append(2)
    if original:
        part.swept()
    else:
        shape_hair.layers(part, shell)
    return part.comb.mesh()


def test_layouts():
    # Each style has just one UV and index stream, shared by people
    # with different bangs. Enforce the same contract for every layout.
    for key in shape_hair.LAYOUT:
        reference = fixture(key, True)
        points, uv, near, far = fixture(key, False)
        for before, after in zip(reference[1:], (uv, near, far)):
            np.testing.assert_array_equal(before, after)
        np.testing.assert_array_equal(points, fixture(key, False)[0])
        assert np.isfinite(points).all()
        assert np.max(np.abs(points)) < 0.23
        # The street buffer drops alternate locks. Both sides of the
        # part must survive even if the high-detail geometry is absent.
        for topology in (near, far):
            idx = np.unique(topology.ravel())
            front = points[idx]
            bangs = front[(front[:, 0] > 0.062) & (front[:, 2] < 0.118)]
            assert len(bangs) > 88
            for sign in (-1, 1):
                assert np.count_nonzero(sign * bangs[:, 1] > 0.021) > len(bangs) * 0.1


def test_lengths():
    assert set(lengths.STYLES) == {k for k, p in PEOPLE.items() if p.cut == 7}
    heights = []
    for key, style in lengths.STYLES.items():
        shell = np.array([[-0.035, 0.019, 0.16], [-0.205, 0.067, -0.37]])
        part = Parting.__new__(Parting)
        part.cut = 7
        part.comb = Comb(7, key, shell)
        part.number = key
        part.t = np.linspace(0.0, 1.0, STEPS + 1)[None, :]
        part.bundle = np.sin(part.t * np.pi)
        part.rand = np.random.default_rng(6851 + 72 * key).uniform
        lengths.nape(part, 0.0)
        points, _, near, street = part.comb.mesh()
        shape_hair.soften(points)
        assert np.isfinite(points).all()
        style.body(shell)
        np.testing.assert_array_equal(shell[0], [-0.035, 0.019, 0.16])
        assert abs(shell[1, 2]) < style.length * 0.001
        assert 0 < len(street) < len(near)
        # Even the distant ribbons need all the spans over the shoulders.
        active = np.unique(street // (2 * (STEPS + 1)))
        assert len(np.unique(street)) == len(active) * 2 * (STEPS + 1)
        centers = points.reshape(-1, STEPS + 1, 2, 3).mean(axis=2)
        tip = centers[:, -1, 2]
        assert np.std(tip) > 0.018
        assert np.max(np.linalg.norm(np.diff(centers, axis=1), axis=-1)) < 0.123
        heights.append(round(float(tip.mean()), 3))
    assert len(set(heights)) >= 6


if __name__ == "__main__":
    test_crown()
    test_layouts()
    test_lengths()
    print(
        f"{len(lengths.STYLES)} long styles and both mesh levels for {len(shape_hair.LAYOUT)} fringe layouts passed."
    )
