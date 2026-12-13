#pragma once
#include "Metro.h"

namespace Metro
{
// Ambient paths stay on the dry, accessible side of kerbs. Cache height samples so
// the walk cycle does not have to query the whole road surface every frame.
struct Sidewalk
{
    struct Resident
    {
        Pos start, axis;
        std::array<double, 17> height{};
        int steps = 0;
        unsigned seed = 0;
        double clock = 0;
        Pos point;
        double h = 0, yaw = 0, gait = 0, stride = 0, glance = 0;
        Pos center() const
        {
            return start + axis * (steps * .5);
        }
        void update(const AfterRain::Run& player, double dt)
        {
            const double speed = 1.06 + .06 * (seed % 11);
            const double duration = steps / speed + 2.6 + (seed >> 4) % 5;
            clock = std::fmod(clock + dt, duration * 2);
            const bool returning = clock >= duration;
            const double t = returning ? clock - duration : clock;
            const double travel = std::clamp(t * speed, 0., double(steps));
            const double x = returning ? steps - travel : travel;
            point = start + axis * x;
            int i = std::min(steps - 1, int(x));
            h = height[i] + (height[i + 1] - height[i]) * (x - i);
            double turn = std::clamp((t - duration + .86) / .86, 0., 1.);
            yaw = std::atan2(axis.x, axis.y) + (returning + turn * turn * (3. - 2. * turn)) * 3.14159265359;
            gait = std::min({1., travel * 2.5, (steps - travel) * 2.5});
            stride = (x * (returning ? -1 : 1)) * 5.14 + seed % 23;
            auto delta = player.player() - point;
            auto d = delta.length();
            double look = std::remainder(std::atan2(delta.x, delta.y) - yaw, 6.2831853);
            glance = std::clamp(look, -.94, .94) * std::clamp((10. - d) * .22, 0., 1.) +
                     std::sin(clock * 1.7 + seed % 17) * (.25 - .18 * gait);
        }
    };
    std::vector<Resident> people;
    Pos last{};
    bool sampled = false;
    static unsigned hash(Pos p)
    {
        unsigned h =
            unsigned(int(std::floor(p.x * 5))) * 2654435761u ^ unsigned(int(std::floor(p.y * 5))) * 2246822519u;
        h = (h ^ (h >> 16)) * 0x7feb352du;
        return h ^ (h >> 15);
    }
    void discover(const Surface& world, Pos p)
    {
        sampled = true;
        last = p;
        std::erase_if(people, [&](const auto& r) { return (r.center() - p).length() > 122; });
        std::vector<Resident> candidates;
        world.nearby(p, 135, [&](const Tile& t, float, float) {
            for (auto& s : t.roads)
            {
                if (s.kind > 3 || (s.flags & 1) || s.half < 2.9)
                    continue;
                Pos d{s.b.x - s.a.x, s.a.z - s.b.z};
                if (d.length() < 2)
                    continue;
                Pos axis = d * (1. / d.length());
                Pos middle{t.east + .5 * (s.a.x + s.b.x), -t.south - .5 * (s.a.z + s.b.z)};
                if ((middle - p).length() > 120)
                    continue;
                for (double side : {1., -1.})
                {
                    if (side < 0 && (s.flags & 2))
                        continue;
                    Resident r;
                    r.axis = axis * side;
                    unsigned seed = hash(middle + r.axis);
                    r.seed = seed;
                    r.start = middle + Pos{r.axis.y, -r.axis.x} * (s.half + 1.76 + .22 * (seed % 7));
                    if ((r.start - p).length() < 4 || (r.start - p).length() > 108)
                        continue;
                    candidates.push_back(r);
                }
            }
        });
        std::sort(candidates.begin(), candidates.end(), [&](const auto& a, const auto& b) {
            return (a.start - p).length() < (b.start - p).length();
        });
        for (auto r : candidates)
        {
            if (people.size() >= 48)
                break;
            if (std::any_of(people.begin(), people.end(),
                            [&](const auto& other) { return (other.center() - r.start).length() < 9.; }))
                continue;
            auto safeHeight = [&](Pos q, double& h) {
                auto floor = world.floorAt(q);
                h = floor.h;
                return !floor.water && !floor.road && world.clear(q, .54, true);
            };
            double base;
            if (!safeHeight(r.start, base))
                continue;
            std::array<double, 17> heights{};
            heights[8] = base;
            int lo = 8, hi = 8;
            for (int sign : {1, -1})
            {
                for (int k = 8 + sign; k >= 0 && k < 17; k += sign)
                {
                    if (!safeHeight(r.start + r.axis * (k - 8), heights[k]) ||
                        std::abs(heights[k] - heights[k - sign]) > .21)
                        break;
                    lo = std::min(lo, k);
                    hi = std::max(hi, k);
                }
            }
            if (hi - lo < 5)
                continue;
            r.start = r.start + r.axis * (lo - 8);
            r.steps = hi - lo;
            std::copy(heights.begin() + lo, heights.begin() + hi + 1, r.height.begin());
            // Leave a gap between neighbouring paths, including at intersections.
            if (std::any_of(people.begin(), people.end(), [&](const auto& other) {
                    return (other.center() - r.center()).length() < 1.6 + .5 * (r.steps + other.steps);
                }))
                continue;
            r.clock = (r.seed % 4301) * .01;
            people.push_back(r);
        }
    }
    void tick(const Surface& world, const AfterRain::Run& run, double dt)
    {
        if (!sampled || (run.player() - last).length() > 26)
            discover(world, run.player());
        for (auto& r : people)
            r.update(run, dt);
    }
};
} // namespace Metro
