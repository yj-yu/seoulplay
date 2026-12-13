#include "StreetSim.h"
#include <cassert>
#include <cstdio>
#include <iostream>
#include <fstream>
#include <iomanip>
using namespace AfterRain;

// Feed only inputs, steering into a set of lane waypoints. Never teleport.
int main(int argc, char** argv)
{
    Run s;
    char kind;
    while (std::cin >> kind)
    {
        if (kind == 'b')
        {
            Box b{};
            std::cin >> b.x0 >> b.y0 >> b.x1 >> b.y1;
            s.map.blocks.push_back(b);
        }
        else
        {
            Pos p{};
            std::cin >> p.x >> p.y;
            s.map.poles.push_back(p);
        }
    }
    assert(s.map.blocks.size() == 12);
    assert(!s.map.clear({-42, -44}, 1.));
    assert(s.map.clear(s.walker, .31));
    assert(!s.driving && s.step == 1);
    constexpr double dt = 1. / 60;
    auto walk = [&](Pos to) {
        for (int k = 0; k < 500; k++)
        {
            const auto dir = to - s.walker;
            if (dir.length() < .18)
                return;
            s.advance({1, 0, std::atan2(dir.x, dir.y)}, dt);
        }
        std::cerr << "Foot blocked " << s.walker.x << "," << s.walker.y << " to " << to.x << "," << to.y
                  << "\n";
        std::abort();
    };
    walk({10.25, -45.5});
    assert(s.interact() && s.step == 2);
    walk({7.48, -37});
    assert(s.interact() && s.driving && s.step == 3);
    std::ofstream output;
    if (argc == 2)
    {
        output.open(argv[1]);
        assert(output);
        output << "x,y,yaw,steer,roll,speed,bus_a,bus_b,bus_c\n" << std::setprecision(12);
    }
    auto drive = [&](Controls keys) {
        if (output.is_open())
        {
            output << s.car.x << ',' << s.car.y << ',' << s.yaw << ',' << s.steer << ',' << s.roll << ','
                   << s.velocity;
            for (const auto& bus : s.buses)
                output << ',' << bus.p.y;
            output << '\n';
        }
        s.advance(keys, dt);
    };
    for (Pos to : std::vector<Pos>{
             {5.7, -7.5}, {4.8, .4}, {-4, 3.4}, {-146, 3.2}, {-249, 3.2}, {-257, 2.2}, {-258, -7}, {-258, -46}})
    {
        for (int k = 0; k <= 2000; k++)
        {
            Pos dir = to - s.car;
            if (dir.length() < 5.)
                break;
            if (k == 2000)
            {
                std::cerr << "Car blocked " << s.car.x << "," << s.car.y << " to " << to.x << "," << to.y
                          << "\n";
                return 1;
            }
            double delta = std::remainder(std::atan2(dir.x, dir.y) - s.yaw, 6.283185307);
            double target = std::clamp(dir.length() * .45, 5., 17.);
            if (std::abs(delta) > .35)
                target = 5;
            drive({std::clamp((target - s.velocity) * .7, -1., 1.), std::clamp(delta * 1.6, -1., 1.)});
            assert(s.map.clear(s.car, 1));
            if (s.velocity > 4)
                assert(!s.interact());
        }
    }
    for (int i = 0; i < 70; i++)
        drive({0, 0, 0, false, true});
    assert(s.step == 6 && s.interact() && !s.driving);
    walk({s.walker.x, s.car.y - 4.5});
    walk({-246, s.car.y - 4.5});
    walk({-245.55, -46});
    assert(s.interact() && s.completed == 1 && s.credits == 35000);
    std::printf("Finished in %.2f simulation seconds. Distance to cinema %.2fm.\n", s.best,
                (s.walker - Pos{-245, -46}).length());
    s.reset();
    assert(!s.driving && s.step == 1 && s.credits == 35000);
    assert(s.interact());
    for (int i = 0; i < 120; i++)
        s.advance({1, 0, 0, true}, dt);
    assert(s.velocity > 15 && s.energy < 1);
    for (int i = 0; i < 260; i++)
        s.advance({0, 0, 0, false, true}, dt);
    assert(!s.boosting && s.velocity == 0);
}
