#pragma once
#include "Metro.h"

namespace Metro
{
struct Assignment
{
    Pos door;
    std::vector<Pos> guide;
};
inline const Assignment& assignment(int site)
{
    static const Assignment data[] = {
#include "ContractRoutes.inl"
    };
    static_assert(sizeof(data) / sizeof(data[0]) == SiteCount);
    return data[site];
}
// The driving line is guidance, not a checkpoint lock. Taking a different route is legal.
struct Dispatch
{
    int site = 0, waypoint = 0, fee = 0;
    int64_t balance = 0;
    uint64_t stamps = 0;
    double time = 0;
    bool active = false, delivered = false;
    const Assignment& job() const
    {
        return assignment(site);
    }
    int count() const
    {
        int n = 0;
        for (int i = 0; i < SiteCount; i++)
            if (stamps & (uint64_t(1) << i))
                ++n;
        return n;
    }
    void cancel()
    {
        active = delivered = false;
        waypoint = fee = 0;
        time = 0;
    }
    bool begin(int id, AfterRain::Run& run)
    {
        site = id;
        cancel();
        auto& road = job().guide;
        Pos d = road[1] - road[0];
        double yaw = std::atan2(d.x, d.y);
        if (!run.freeForCar(road[0], yaw))
            return false;
        run.car = road[0];
        run.carZ = run.map.height(run.car);
        run.yaw = run.heading = yaw;
        run.velocity = run.steer = run.slip = run.roll = 0;
        run.energy = 1;
        run.boosting = false;
        run.driving = true;
        active = true;
        return true;
    }
    double remaining(const AfterRain::Run& run) const
    {
        return (job().door - run.player()).length();
    }
    bool ready(const AfterRain::Run& run) const
    {
        return active && !run.driving && remaining(run) < 2.85 &&
               std::abs(run.walkerZ - run.map.height(job().door)) < 1.6;
    }
    bool handOff(const AfterRain::Run& run)
    {
        if (!ready(run))
            return false;
        uint64_t bit = uint64_t(1) << site;
        fee = 18000 + (time < 75 ? 7000 : 0) + (stamps & bit ? 0 : 10000);
        balance += fee;
        stamps |= bit;
        active = false;
        delivered = true;
        time = 0;
        return true;
    }
    void update(const AfterRain::Run& run, double dt)
    {
        if (!active && !delivered)
            return;
        time += std::clamp(dt, 0., .125);
        if (delivered)
        {
            if (time > 5)
                cancel();
            return;
        }
        auto& road = job().guide;
        double best = 1e10;
        for (int i = 0; i < int(road.size()); ++i)
        {
            double distance = (road[i] - run.player()).length();
            if (distance < best)
            {
                waypoint = i;
                best = distance;
            }
        }
    }
    Pos target(const AfterRain::Run& run) const
    {
        const auto& road = job().guide;
        if (!run.driving || remaining(run) < 52 || waypoint + 3 >= int(road.size()))
            return job().door;
        return road[waypoint + 3];
    }
};
} // namespace Metro
