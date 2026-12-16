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
    // A second line through the timing gates. Both drivers still have
    // to cross the real gate, but overtaking on the straight no longer
    // makes the two coupés try to occupy the same strip of asphalt.
    static constexpr double laneOffset(int event, size_t gate)
    {
        // At the wide fourth gate in Yeouido, turn from the outside
        // through the paved part of the junction. The default line
        // runs onto the narrow triangular shoulder at the exit.
        if (event == 2)
            return gate == 3 ? -11. : -3.76;
        return 3.76;
    }
    Pos approach() const
    {
        auto& gates = clock.route().gates;
        auto i = size_t(clock.passed);
        Pos before = i ? gates[i - 1].p : clock.route().start;
        Pos after = i + 1 < gates.size() ? gates[i + 1].p : gates[i].p;
        Pos tangent = after - before;
        auto normal = AfterRain::right(std::atan2(tangent.x, tangent.y));
        return gates[i].p + normal * laneOffset(clock.id, i);
    }
    // Non-contact time trials let the driver deliberately cross the
    // opponent's line. Test both oriented silhouettes, so a car in the
    // next lane remains visible and a bumper cannot enter the cockpit.
    bool clearOf(const AfterRain::Run& player) const
    {
        Pos d = car.car - player.car;
        if (d.length() > 5.4 || std::abs(car.carZ - player.carZ) > 1.4)
            return true;
        double c = std::abs(std::cos(car.yaw - player.yaw));
        double s = std::abs(std::sin(car.yaw - player.yaw));
        for (double yaw : {car.yaw, player.yaw})
        {
            Pos f = AfterRain::forward(yaw);
            double along = std::abs(d.x * f.x + d.y * f.y), across = std::abs(d.x * f.y - d.y * f.x);
            if (along >= 2.38 * (1. + c) + 1.125 * s || across >= 1.125 * (1. + c) + 2.38 * s)
                return true;
        }
        return false;
    }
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
        auto lane = start + AfterRain::right(car.yaw) * laneOffset(id, 0);
        if (car.freeForCar(lane, car.yaw) && !world.offRoad(lane))
            start = lane;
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
            auto d = approach() - car.car;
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
