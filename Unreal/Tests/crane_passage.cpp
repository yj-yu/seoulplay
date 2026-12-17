// A held-out sweep, including the family crossing and the far turn.
#include "Passage.h"
#include <cassert>
#include <iostream>

using namespace Metro::Passage;
int main()
{
    Flock f;
    double high = 0, low = 99, velocity = 0, separation = 100;
    for (int i = 0; i < 625; i++)
    {
        double t = i * .1;
        f.fly(t);
        assert(f.mesh.size() == 24132 * 3);
        for (int id = 0; id < family; ++id)
        {
            Bird bird(id, t);
            auto p = bird.position;
            assert(std::abs(length(bird.front) - 1.) < 1.e-9);
            assert(std::abs(length(cross(bird.up, bird.right)) - 1.) < 1.e-9);
            double vel = length(path(id, t + .01) - path(id, t - .01)) * 50.;
            assert(vel > 6.);
            velocity = std::max(velocity, vel);
            assert(length(Bird(id, t + season).position - p) < 1.e-8);
            separation = std::min(separation, length(path((id + 1) % family, t) - p));
            assert(length(bird.wing(1., 0.) - bird.wing(-1., 0.)) < .148);
        }
        for (size_t j = 0; j < f.mesh.size(); j += 3)
        {
            auto point = [&](int k) {
                auto v = f.mesh[j + k];
                assert(std::abs(length({v.nx, v.ny, v.nz}) - 1.) < .001);
                assert(v.x > -155 && v.x < 155 && v.y > 40 && v.y < 360 && v.z > 23 && v.z < 60);
                return Vec{v.x, v.y, v.z};
            };
            Vec a = point(0), b = point(1), c = point(2);
            double area = length(cross(b - a, c - a));
            assert(area > 1.e-9 && area < .07);
            low = std::min(low, a.z);
            high = std::max(high, a.z);
        }
    }
    assert(velocity < 17.5 && separation > 10.);
    std::cout << f.mesh.size() / 3 << " bird triangles, height " << low << " to " << high << ", separation "
              << separation << " m, max " << velocity << " m/s\n";
}
