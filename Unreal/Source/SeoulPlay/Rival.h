#pragma once
#include "CityLife.h"
namespace Metro
{
// A non-contact rival uses the same tyre, grade and collision model as the player.
// Run the driver at 60 Hz so the AI path does not depend on the graphics frame rate.
struct Rival
{
    AfterRain::Run car;
    Sprint clock;
    double accumulator = 0, split = 0;
    std::vector<double> times;
    int playerGate = 0;
    bool comparison = false;
    bool begin(int id, Surface& world)
    {
        car.map.surface = &world;
        car.buses.clear();
        accumulator = split = 0;
        times.assign(course(id).gates.size(), 0.);
        playerGate = 0;
        comparison = false;
        if (!clock.begin(id, world, car))
            return false;
        // Stagger the grid so both cars are visible from the chase camera.
        auto start = car.car + AfterRain::forward(car.yaw) * 8.;
        if (car.freeForCar(start, car.yaw) && !world.offRoad(start))
        {
            car.car = start;
            car.carZ = world.elevation(start);
        }
        return true;
    }
    void tick(const Sprint& player, double dt)
    {
        constexpr double pace[] = {29., 38., 32., 34., 42.};
        constexpr double step = 1. / 60;
        accumulator += std::clamp(dt, 0., .125);
        while (accumulator + 1e-10 >= step && clock.active)
        {
            auto d = clock.goal().p - car.car;
            double e = std::remainder(std::atan2(d.x, d.y) - car.yaw, 6.283185307);
            int before = clock.passed;
            double speed = std::min(pace[clock.id], clock.limit());
            clock.advance(car,
                          {car.velocity < speed        ? 1.
                           : car.velocity > speed + 2. ? -1.
                                                       : 0.,
                           std::clamp(e * 3., -1., 1.)},
                          step);
            if (before != clock.passed)
                times[before] = clock.elapsed;
            accumulator -= step;
        }
        if (playerGate != player.passed)
        {
            playerGate = player.passed;
            comparison = playerGate > 0 && times[playerGate - 1] > 0;
            split = comparison ? player.elapsed - times[playerGate - 1] : 0;
        }
    }
    bool ahead(const Sprint& player, const AfterRain::Run& run) const
    {
        if (clock.passed != player.passed)
            return clock.passed > player.passed;
        if (player.finished)
            return clock.elapsed < player.elapsed;
        return (car.car - player.goal().p).length() < (run.car - player.goal().p).length();
    }
};
} // namespace Metro
