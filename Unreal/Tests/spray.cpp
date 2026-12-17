#include "tread.h"
#include <cassert>
#include <iostream>

static Tread run(unsigned rate, bool rain, bool brake, double speed = 26.)
{
    AfterRain::Run car;
    car.driving = true;
    car.carZ = 0.;
    car.velocity = speed;
    double dt = 1. / rate;
    Tread track;
    for (unsigned k = 0; k < rate * 6; k++)
    {
        auto old = car.car;
        car.car = old + forward(car.yaw) * (car.velocity * dt);
        track.step(car, old, car.yaw, 0, (k + 1) * dt, dt, brake, rain);
        assert(track.marks.size() <= 1500 && track.wakes.size() <= 960);
        assert(track.drops.size() <= 1260 && track.puffs.size() <= 420);
    }
    return track;
}

int main()
{
    for (unsigned hz : {20, 30, 60, 120, 144})
    {
        auto straight = run(hz, true, false);
        auto brake = run(hz, false, true);
        auto dry = run(hz, false, false);
        assert(dry.marks.empty() && dry.wakes.empty() && dry.drops.empty() && dry.puffs.empty());
        assert(!brake.marks.empty() && brake.wakes.empty() && brake.drops.empty());
        assert(straight.marks.empty() && !straight.wakes.empty() && !straight.drops.empty());
        double length = 0.;
        for (size_t i = 0; i < straight.wakes.size(); ++i)
        {
            const auto& m = straight.wakes[i];
            assert(m.strength > 0. && m.strength <= 1. && m.born >= 6. - Tread::refill);
            if (i >= 2)
            {
                V gap = m.a - straight.wakes[i - 2].b;
                assert(gap.dot(gap) < 1.e-10);
            }
            length += std::abs(m.b.y - m.a.y);
        }
        assert(std::abs(length - 2. * 26. * Tread::refill) < 52. / hz + .001);
        auto reverse = run(hz, true, false, -13.);
        for (auto& d : reverse.drops)
        {
            assert(d.drift.y < 0 && d.drift.z > 0 && d.radius > 0);
        }
        AfterRain::Run still;
        still.driving = true;
        still.velocity = 13.;
        straight.step(still, still.car + Pos{15., 0.}, 0, 0, 9., 1. / hz, false, true);
        assert(straight.drops.empty() && straight.wakes.empty() && straight.puffs.empty());
        reverse.step(still, still.car, 0, 0, 6., 1. / hz, false, false);
        assert(reverse.wakes.empty() && reverse.drops.empty() && reverse.puffs.empty());
    }
    auto high = run(240, true, true, 70.);
    assert(high.wakes.size() == 960 && high.marks.size() == 1500);
    std::cout
        << "Continuous rain tracks, jump rejection, reverse and bounded spray from 20 to 240 Hz verified.\n";
}
