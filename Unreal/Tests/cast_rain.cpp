#include "CastRain.h"
#include <cassert>
#include <cstdio>

int main()
{
    using namespace SeoulCast;
    using Rainwear::Rain;
    unsigned n = 0, exposed = 0;
    double delta = 0., minimum = 1., maximum = 0., left = 0., right = 0.;
    for (unsigned cut = 0; cut < 8; ++cut)
        for (double speed : {0., 1.42, 2.8, 5.5})
            for (int step = 0; step <= 72; ++step)
            {
                double t = step / 20.;
                auto m = Motion::sample(t * speed * 4.17, std::min(1., speed), speed, 4.17, 1., t, cut);
                unsigned seed = 325921u + cut;
                double prev = 0.;
                for (unsigned view = 0; view <= 48; ++view)
                {
                    double yaw = view * 6.283185307179586 / 48.;
                    auto dry = Rain::sample(false, true, cut & 1, m, seed, yaw, speed, t);
                    assert(dry.head.x == 0.f && dry.head.y == 0.f && dry.head.z == 0.f);
                    assert(dry.coat.x == 0.f && dry.coat.y == 0.f && dry.coat.z == 0.f);
                    auto open = Rain::sample(true, false, cut & 1, m, seed, yaw, speed, t);
                    auto rain = Rain::sample(true, true, cut & 1, m, seed, yaw, speed, t);
                    assert(open.coat.x == 1.f && open.coat.y == 1.f && open.head.x == 1.f);
                    assert(open.coat.z == rain.coat.z && rain.coat.z >= .37f && rain.coat.z <= 1.f);
                    assert(rain.head.y == open.head.y && rain.head.z == float(t));
                    for (float val : {rain.head.x, rain.coat.x, rain.coat.y})
                        assert(val >= 0.f && val <= 1.f);
                    minimum = std::min(minimum, double(rain.head.x));
                    maximum = std::max(maximum, double(rain.head.x));
                    left += rain.coat.x;
                    right += rain.coat.y;
                    if (rain.coat.x > rain.coat.y + .12)
                        ++exposed;
                    if (view)
                        delta = std::max(delta, std::abs(prev - rain.coat.x));
                    prev = rain.coat.x;
                    ++n;
                }
            }
    // The umbrella is in the right hand. Its opposite shoulder leaves
    // the dry area first. Angles must blend instead of toggling a mask.
    assert(maximum < .25 && minimum >= .07);
    assert(left > right + .005 * n && exposed > n / 50 && delta < .05);
    auto a = Rain::sample(true, true, false, {}, 33, 0., 0., 1.);
    auto b = Rain::sample(true, true, false, {}, 33, 0., 7., 2.);
    assert(a.coat.z < b.coat.z && a.head.y == b.head.y && a.head.z != b.head.z);
    auto c = Rain::sample(true, true, false, {}, 34, 0., 7., 2.);
    assert(b.head.y != c.head.y);
    std::printf("%u views, face %.4f..%.4f, shoulder %.3f / %.3f, %u asymmetric, max step %.4f\n", n, minimum,
                maximum, left / n, right / n, exposed, delta);
}
