// Independent of a renderer. The optical clock and both lenses must agree
// with the same three moving birds that the player follows on the pier.
#include "CueFrame.h"
#include "../Desktop/cue_scan.h"
#include <cassert>
#include <iostream>

int main()
{
    using namespace SeoulCast::Optic;
    Frame shape;
    auto& m = shape.mesh;
    assert(shape.solid > 0 && shape.solid % 3 == 0 && m.size() % 3 == 0);
    int finishCount[7]{};
    auto point = [](auto v) { return Point{v.x, v.y, v.z}; };
    for (size_t i = 0; i < m.size(); i += 3)
    {
        Point a = point(m[i]), b = point(m[i + 1]), c = point(m[i + 2]);
        Point n = (b - a).cross(c - a);
        assert(std::hypot(n.x, n.y, n.z) > 1e-12);
        for (size_t j = i; j < i + 3; j++)
        {
            auto v = m[j];
            assert(std::abs(std::hypot(v.nx, v.ny, v.nz) - 1.) < 1e-5);
            assert(v.finish == m[i].finish && v.finish >= float(Carbon) && v.finish <= float(Glass));
            assert(std::abs(v.y) < .085 && v.x < .12 && v.x > -.012 && v.z < .059 && v.z > .009);
            ++finishCount[int(v.finish)];
            bool sheet = i >= size_t(shape.solid);
            assert(sheet == (v.finish == float(Glass)));
            if (sheet)
            {
                int side = v.y > 0 ? 1 : -1;
                double y = side * v.y * 1e3 - 33.5, z = v.z * 1e3 - 34.5;
                auto q = Frame::lens({0., y, z}, side) * .001 - point(v);
                assert(std::hypot(q.x, q.y, q.z) < 1e-6);
                assert(std::abs(v.u - y / 26.2) < 1e-5 && std::abs(v.v - z / 18.42) < 1e-5);
                assert(v.nx > .934);
                // Outward normal follows the derivative of the actual glass.
                assert(std::abs(v.ny / v.nx - side * (y / Frame::curvature + .089)) < .0001);
                assert(std::abs(v.nz / v.nx - .91 * z / Frame::curvature) < .0001);
            }
        }
    }
    for (int count : finishCount)
        assert(count > 0);
    std::cout << m.size() / 3 << " spectacle triangles, two fitted curved surfaces and seven finishes OK\n";
    using S = CueScan;
    for (int i = 0; i < 3; i++)
    {
        double t = S::center(i);
        assert(t > S::start && t < S::finish);
        assert(i == 0 || t > S::center(i - 1) + .5);
        assert(std::abs(S::position(i, t)) < 1.e-8 && S::strength(i, t) > .99999);
        assert(S::channel(t) == i);
    }
    for (double dt : {1. / 120., 1. / 24., 1. / 15., .125})
    {
        S gate;
        gate.begin();
        assert(!gate.mark() && !gate.proof && gate.warning > 0. && gate.rejected < 0);
        gate.tick(1.);
        assert(gate.held && gate.cursor == S::start);
        gate.toggle();
        int next = 0;
        for (int i = 0; i < 10. / dt && next < 3; i++)
        {
            gate.tick(dt);
            int at = S::channel(gate.cursor);
            if (at == next)
            {
                assert(gate.mark() == (at == 2));
                assert(gate.held && gate.proof == (at == 2));
                gate.toggle();
                ++next;
            }
        }
        assert(next == 3);
        for (double dx : {-.115, .115})
        {
            gate.jog(dx * 100.);
            assert(gate.held);
            assert(gate.cursor == (dx < 0 ? S::start : S::finish));
            gate.toggle();
            gate.tick(dt);
            assert(gate.cursor > S::start && gate.cursor < S::start + .15 && gate.proof);
        }
        gate.begin();
        assert(!gate.held && gate.proof && !gate.mark() && gate.proof);
    }
    std::cout << "Optical gate precision, three crossings, seek, repeat and wrap OK\n";
}
