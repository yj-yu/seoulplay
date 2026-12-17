// The analytical choreography is evaluated from time, not frame count.
// Walk a complete bank at 60 Hz and bound the lamp paths in metres.
#include "HanFlight.h"
#include <cassert>
#include <iostream>

using namespace Metro::HanFlight;

int main()
{
    Score score, previous, older;
    double speed = 0., accel = 0., tight = 1e3;
    for (int tick = 0; tick <= 1872; ++tick)
    {
        score.play(tick / 60.);
        assert(score.lamps.size() == 5409);
        for (size_t i = 0; i < score.lamps.size(); ++i)
        {
            auto v = score.lamps[i];
            assert(v.x > -210 && v.x < 210 && v.y > 140 && v.y < 345 && v.z > 6. && v.z < 178.);
            assert(v.diameter > .1 && v.diameter < 1.6);
            assert(v.r >= 0 && v.g >= 0 && v.b >= 0 && v.r + v.g + v.b < 8.);
            tight = std::min<double>(tight, v.z - 3.2);
            if (tick == 0)
                continue;
            auto p = previous.lamps[i];
            speed = std::max<double>(speed, 60. * std::hypot(p.x - v.x, p.y - v.y, p.z - v.z));
            if (tick == 1)
                continue;
            auto o = older.lamps[i];
            accel = std::max<double>(
                accel, 3600. * std::hypot(o.x + v.x - 2 * p.x, o.y + v.y - 2 * p.y, o.z + v.z - 2 * p.z));
        }
        std::swap(older, previous);
        std::swap(previous, score);
    }
    assert(speed < 27. && speed > 20. && accel < 13.);
    score.play(0.);
    for (size_t i = 0; i < score.lamps.size(); i++)
    {
        auto a = previous.lamps[i], b = score.lamps[i];
        assert(std::hypot(a.x - b.x, a.y - b.y, a.z - b.z) < .0001);
        assert(std::hypot(a.r - b.r, a.g - b.g, a.b - b.b) < .0001);
    }
    std::cout << score.lamps.size() << " moving lamps, max " << speed << " m/s, minimum river clearance "
              << tight << " m\n";
}
