#include "NightService.h"
#include "road_plan.h"
#include <iostream>
#include <cassert>
#include <iterator>
#include <set>
using namespace Metro;
using namespace Metro::RiverStops;

int main()
{
    Surface world;
    std::set<Key> keys;
    for (int dir : {1, -1})
        for (int t = 0; t <= 1480; t += 5)
            for (int side : {-1, 1})
                keys.insert(tileOf(track(t, dir) + east * (57. * side)));
    std::vector<Signal> lights;
    for (auto key : keys)
    {
        std::ifstream f("Content/Seoul/Metro/" + filename(key), std::ios::binary);
        std::vector<uint8_t> bytes(std::istreambuf_iterator<char>(f), {});
        auto tile = std::make_shared<Tile>();
        assert(tile->read(key, bytes.data(), bytes.size(), roadPlan()));
        StreetType::Collection signs;
        install(*tile, signs);
        lights.insert(lights.end(), tile->signals.begin(), tile->signals.end());
        world.tiles[key] = tile;
    }
    int bad = 0, hits = 0, good = 0, driver = 0;
    double curvature = 0., height = 0.;
    for (int dir : {1, -1})
    {
        double previous = 0.;
        for (int i = 12 * 4; i <= 1462 * 4; i++)
        {
            auto bus = chassis(world, i * .25, dir, 5., i * .25);
            auto f = AfterRain::forward(bus.yaw), r = AfterRain::right(bus.yaw);
            assert(bus.bus && bus.lane == serviceLane);
            if (previous)
                curvature = std::max(curvature, std::abs(bus.yaw - previous) / .25);
            previous = bus.yaw;
            for (double x : {-4.7, -2.83, 0., 2.83, 4.7})
                for (double y : {-1.23, 1.23})
                {
                    Pos q = bus.p + f * x + r * y;
                    if (world.offRoad(q))
                    {
                        if (bad < 4)
                            std::cerr << "Off road " << dir << " " << i * .25 << " " << x << " " << y << "\n";
                        bad++;
                    }
                    if (!world.clear(q, .21))
                    {
                        if (hits < 4)
                            std::cerr << "Obstruction " << dir << " " << i * .25 << " " << x << " " << y
                                      << "\n";
                        hits++;
                    }
                    good++;
                    if (std::abs(x) == 2.83)
                    {
                        double deviation = world.elevation(q) - bus.path.height(bus.along + x);
                        height = std::max(height, std::abs(deviation));
                        if (std::abs(deviation) > .25)
                            driver++;
                    }
                }
        }
    }
    std::cerr << good << " test points. " << bad << " unpaved, " << hits << " blocked. Peak curvature "
              << curvature << " elevation error " << height << " gaps " << driver << " lights " << lights.size()
              << "\n";
    for (const auto& s : stops)
    {
        auto car = chassis(world, stopLine(s.id), s.sign(), 0., 0.);
        auto f = AfterRain::forward(car.yaw), r = AfterRain::right(car.yaw);
        assert(Flow::dot(f, s.axis()) > .99999);
        assert((car.p + f * frontDoor + r * clearance - s.at(1.8, 0.)).length() < .012);
    }
    int waits = 0, passes = 0;
    for (int dir : {-1, 1})
        for (int hz : {15, 30, 60, 144})
            for (int phase = 0; phase < 36; phase += 2)
            {
                int a = dir > 0 ? 0 : 7;
                RiverStops::Motion drive;
                drive.pullIn(a);
                double now = phase;
                for (int k = 0; k < 4; k++)
                {
                    double dt = 1. / hz;
                    int id = a + dir * k;
                    double last = 0.;
                    bool waited = false;
                    for (int frame = 0;; ++frame)
                    {
                        double t = drive.t;
                        double speed = drive.speed;
                        now += dt;
                        bool at = drive.advance(stopLine(id), dt, lights, now);
                        if (dir * (drive.t - t) < -1.e-8 || drive.speed > 13.46 || frame > hz * 120)
                            std::abort();
                        assert(std::abs(drive.speed - speed) < 2.97 * dt + .36);
                        if (drive.waiting)
                            waited = true;
                        for (auto& signal : lights)
                        {
                            if (dir * Flow::dot(signal.axis, north) < .92)
                                continue;
                            auto t0 = Flow::dot(signal.p - crossing, north) - dir * 4.96;
                            if (dir * (t - t0) < 0 && dir * (drive.t - t0) >= 0)
                            {
                                if (signal.lens(now) == 0)
                                    std::cerr << "Red " << dir << " " << now << " " << t0 << "\n";
                                assert(signal.lens(now) != 0);
                                ++passes;
                            }
                        }
                        assert(last <= drive.travel);
                        last = drive.travel;
                        if (at)
                            break;
                    }
                    waits += int(waited);
                    assert(drive.t == stopLine(id) && drive.speed == 0.);
                    now += 3.42;
                }
            }
    assert(waits > 0 && passes == 144);
    std::cerr << "Braking and boarding verified at 15/30/60/144 Hz, " << passes << " junction crossings, "
              << waits << " traffic-light waits.\n";
    assert(!bad && !hits && !driver);
}
