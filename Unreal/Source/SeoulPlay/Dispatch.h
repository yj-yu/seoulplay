#pragma once
#include "Casebook.h"
#include "Navigation.h"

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
    Casebook book;
    Directions directions;
    bool inbound() const
    {
        return story && active && directions.live();
    }
    // Starting the investigation from the street never relocates the player or the car.
    bool navigate(const RoadAtlas& roads, const AfterRain::Run& run)
    {
        if (book.ended() || book.decide())
            return false;
        Directions next;
        int district = book.lead().site;
        if (!next.plan(roads, run, assignment(district).guide.front()))
            return false;
        cancel();
        site = district;
        directions = std::move(next);
        story = active = true;
        return true;
    }
    bool story = false;
    int scans = 0;
    Pos marker() const
    {
        auto& path = job().guide;
        return path[path.size() * (scans + 1) / 3];
    }
    bool scanning() const
    {
        return active && story && !inbound() && scans < 2;
    }
    bool slow() const
    {
        return book.index() % 3 == 1;
    }
    bool stop() const
    {
        return book.index() % 3 == 2;
    }
    double dwell = 0;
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
        directions.clear();
        active = delivered = story = false;
        scans = 0;
        dwell = 0;
        waypoint = fee = 0;
        time = 0;
    }
    bool begin(int id, AfterRain::Run& run, bool caseRun = false)
    {
        if (caseRun && (book.ended() || book.decide() || id != book.lead().site))
            return false;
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
        story = caseRun;
        active = true;
        return true;
    }
    double remaining(const AfterRain::Run& run) const
    {
        return (job().door - run.player()).length();
    }
    bool ready(const AfterRain::Run& run) const
    {
        return active && !inbound() && !scanning() && !run.driving && remaining(run) < 2.85 &&
               std::abs(run.walkerZ - run.map.height(job().door)) < 1.6;
    }
    bool handOff(const AfterRain::Run& run)
    {
        if (!ready(run))
            return false;
        uint64_t bit = uint64_t(1) << site;
        fee = 18000 + (time < 75 ? 7000 : 0) + (stamps & bit ? 0 : 10000);
        if (story)
        {
            fee = 20000 + book.publicity() * 3000 + (time < 100 ? 5000 : 0);
            ++book.done;
        }
        else
            stamps |= bit;
        balance += fee;
        active = false;
        delivered = true;
        time = 0;
        return true;
    }
    void update(AfterRain::Run& run, double dt, const RoadAtlas* roads = nullptr)
    {
        if (directions.live())
        {
            if (roads)
                directions.advance(*roads, run, dt);
            return;
        }
        if (!active && !delivered)
            return;
        time += std::clamp(dt, 0., .125);
        if (delivered)
        {
            if (time > 5)
                cancel();
            return;
        }
        if (scanning())
        {
            bool inside = (run.car - marker()).length() < 13 && run.driving &&
                          std::abs(run.carZ - run.map.height(marker())) < 2.;
            double speed = std::abs(run.velocity);
            if (inside && (!slow() || speed <= 40. / 3.6) && (!stop() || speed < .6))
            {
                dwell += std::clamp(dt, 0., .125);
                if (!stop() || dwell >= 1)
                {
                    scans++;
                    dwell = 0;
                    run.energy = std::min(1., run.energy + .25);
                }
            }
            else
                dwell = 0;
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
        if (directions.live())
            return directions.target(run);
        if (scanning() && (!run.driving || waypoint + 3 >= int(job().guide.size() * (scans + 1) / 3)))
            return marker();
        const auto& road = job().guide;
        if (!run.driving || remaining(run) < 52 || waypoint + 3 >= int(road.size()))
            return job().door;
        return road[waypoint + 3];
    }
};
} // namespace Metro
