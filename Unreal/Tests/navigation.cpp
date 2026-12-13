// Sample the full car footprint on every inter-district approach at sub-metre intervals.
#include "Dispatch.h"
#include "Sidewalk.h"
#include "../Tools/network_world.h"
#include <cassert>
#include <iostream>
using namespace Metro;

int main()
{
    Surface world;
    loadNetworkWorld(world);
    RoadAtlas atlas;
    std::ifstream file("Content/Seoul/Metro/navigation.bin", std::ios::binary | std::ios::ate);
    assert(file);
    std::vector<uint8_t> raw(size_t(file.tellg()));
    file.seekg(0);
    file.read(reinterpret_cast<char*>(raw.data()), raw.size());
    assert(file && atlas.load(raw.data(), raw.size()));
    assert(!atlas.load(raw.data(), raw.size() - 1));
    assert(atlas.places.size() > 300000);
    AfterRain::Run car;
    assert(world.spawn(position(sites[3].lat, sites[3].lon), car));
    {
        // Densely sampled city blocks: right turn, then a left after 40 m.
        Directions nav;
        for (int i = 0; i <= 24; ++i)
        {
            Pos point = i <= 8    ? Pos{0., 5. * i}
                        : i <= 16 ? Pos{5. * (i - 8), 40.}
                                  : Pos{40., 40. + 5. * (i - 16)};
            nav.path.push_back({point, 0});
            nav.remaining.push_back(120. - 5 * i);
        }
        nav.indexTurns();
        auto probe = car;
        probe.car = {0, 0};
        probe.yaw = 0;
        nav.measure(probe);
        assert(nav.turns.size() == 2 && nav.untilTurn == 40 && nav.bend > 1.5 && nav.following < -1.5 &&
               nav.interval == 40);
        assert(!nav.advice(10, false).slow && nav.advice(35, false).slow && nav.advice(35, false).kmh == 40);
        probe.yaw = 3.14;
        nav.measure(probe);
        assert(nav.wrongWay && !nav.following && !nav.advice(45, false).slow);
        nav.at = 9;
        probe.car = {5, 40};
        probe.yaw = 1.57;
        nav.measure(probe);
        assert(nav.bend < -1.5 && !nav.following && nav.untilTurn == 35);
        nav.at = 21;
        probe.car = {40, 65};
        probe.yaw = 0;
        nav.measure(probe);
        assert(!nav.bend && !nav.advice(20, false).slow);
        assert(nav.advice(20, true).stop && nav.advice(20, true).slow && !nav.advice(0, true).slow);
        nav.clear();
        assert(nav.turns.empty() && !nav.advice(20, true).stop);
    }
    size_t residents = 0;
    for (auto& place : sites)
    {
        AfterRain::Run visitor;
        assert(world.spawn(position(place.lat, place.lon), visitor));
        Sidewalk street;
        street.tick(world, visitor, 0);
        residents += street.people.size();
        for (auto& person : street.people)
        {
            for (int i = 0; i <= person.steps; i++)
            {
                auto p = person.start + person.axis * i;
                auto floor = world.floorAt(p);
                assert(!floor.water && !floor.road && world.clear(p, .54, true));
            }
            for (int i = 0; i < 90; i++)
            {
                person.update(visitor, .5);
                assert(std::isfinite(person.h) && std::isfinite(person.yaw));
                assert((person.point - person.center()).length() <= person.steps * .5 + .001);
            }
        }
    }
    std::cout << residents << " pedestrian tracks across 34 spawn areas verified\n";
    Dispatch job;
    assert(job.navigate(atlas, car));
    {
        AfterRain::Run probe = car;
        auto test = job.directions;
        double distance = test.untilTurn;
        assert(test.bend > .7 && distance > 20);
        for (int i = 0; i < 10; ++i)
        {
            probe.car = probe.car + AfterRain::forward(probe.yaw) * .5;
            test.advance(atlas, probe, .05);
            assert(test.untilTurn < distance && test.bend > .7);
            distance = test.untilTurn;
        }
    }
    auto goal = job.directions.destination;
    auto detour = atlas.places[atlas.nearest(assignment(4).guide.front())];
    auto original = car;
    car.car = detour.p;
    car.carZ = detour.height;
    job.update(car, 2.1, &atlas);
    assert(job.directions.rerouted > 0 && (job.directions.destination - goal).length() < .01);
    car.car = goal;
    car.carZ = job.directions.path.back().height + 8;
    job.update(car, .1, &atlas);
    assert(job.inbound());
    car = original;
    double total = 0;
    size_t points = 0;
    for (auto& lead : leads)
    {
        assert(job.book.lead().site == lead.site);
        auto& guide = assignment(lead.site).guide;
        assert(job.navigate(atlas, car));
        auto path = job.directions.path;
        total += job.directions.left;
        auto start = car.car;
        for (auto pt : path)
        {
            auto delta = pt.p - start;
            int steps = std::max(1, int(std::ceil(delta.length() / .9)));
            double yaw = std::atan2(delta.x, delta.y);
            for (int i = 1; i <= steps; i++)
            {
                auto p = start + delta * (double(i) / steps);
                auto h = world.floorAt(p, car.carZ);
                assert(h.road && std::abs(car.carZ - h.h) <= 1.15);
                assert(car.freeForCar(p, yaw, car.carZ));
                ++points;
                car.car = p;
                car.carZ = h.h;
                car.yaw = yaw;
            }
            if (job.inbound())
            {
                job.update(car, .1, &atlas);
                assert(!job.directions.rerouted && job.time == 0);
            }
            start = pt.p;
        }
        assert(!job.inbound() && job.scanning() && job.scans == 0);
        // Local scans and choices have their own tests. Resume from the previous last stop.
        ++job.book.done;
        if (job.book.decide())
            assert(job.book.choose(false));
        car.car = guide.back();
        car.carZ = world.elevation(car.car);
        auto dir = car.car - guide[guide.size() - 2];
        car.yaw = std::atan2(dir.x, dir.y);
    }
    assert(job.book.ended() && total > 150000);
    std::cout << atlas.places.size() << " road nodes, " << points << " samples across " << total
              << " metres, 25 arrivals, detour and grade filtering verified\n";
}
