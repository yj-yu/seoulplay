#pragma once
#include "CastLocations.h"
#include "CastGeometry.h"
#include "Sidewalk.h"

namespace SeoulCast
{
// Ambient walkers never become candidates for a request. Share the existing
// sidewalk survey, then measure a separate stretch on its landward side.
// Rendering them does not renumber residents, their routes or save keys.
struct FootTraffic
{
    using Resident = Metro::Sidewalk::Resident;
    using Pos = AfterRain::Pos;
    struct Route
    {
        Resident walker;
        unsigned owner{}, person{};
    };
    std::vector<Route> paths;
    static constexpr double spacing = 1.20;
    static constexpr unsigned limit = 36;

    static unsigned mix(unsigned s)
    {
        s = (s ^ (s >> 16)) * 0x7feb352du;
        s = (s ^ (s >> 15)) * 0x846ca68bu;
        return s ^ (s >> 16);
    }
    static double gap(const Resident& r, Pos pos)
    {
        auto d = pos - r.start;
        double t = std::clamp(d.x * r.axis.x + d.y * r.axis.y, 0., double(r.steps));
        return (d - r.axis * t).length();
    }

    // Derive one continuous height profile at most sixteen metres long.
    // A separate half-metre clearance check catches narrow obstacles and
    // avoids jumping over the roadway at an intersection.
    bool fit(Resident& r, const Resident& basis, const Metro::Surface& world, const Metro::Sidewalk& street,
             double offset) const
    {
        Pos right{basis.axis.y, -basis.axis.x};
        Pos origin = basis.center() + right * offset - basis.axis * 8.;
        auto free = [&](Pos q, double& z) {
            if (!world.find(Metro::tileOf(q)))
                return false;
            auto ground = world.floorAt(q);
            if (ground.road || ground.water || !world.clear(q, .49, true))
                return false;
            for (const auto& other : street.people)
                if (other.seed != basis.seed && gap(other, q) < spacing)
                    return false;
            for (const auto& other : paths)
                if (gap(other.walker, q) < spacing)
                    return false;
            for (const auto& spot : Locations::spots)
                if ((spot.resident - q).length() < 2.72)
                    return false;
            for (Pos p : {Pos{4411.3, -7567.2}, Pos{4389., -7552.}, Pos{4425., -7551.}})
                if ((p - q).length() < 2.)
                    return false;
            z = ground.h;
            return true;
        };
        int best = 0, length = 0, run = 0;
        double last = 0.;
        std::array<double, 17> heights{};
        for (int k = 0; k <= 32; ++k)
        {
            double h = 0.;
            bool safe = free(origin + basis.axis * (.5 * k), h);
            if (!safe || (run && std::abs(last - h) > .119))
                run = 0;
            if (!safe)
                continue;
            last = h;
            if (k % 2)
                continue;
            heights[k / 2] = h;
            ++run;
            if (run > length)
            {
                length = run;
                best = k / 2 - length + 1;
            }
        }
        if (length < 7)
            return false;
        r.axis = basis.axis;
        r.start = origin + basis.axis * best;
        r.steps = length - 1;
        std::copy_n(heights.begin() + best, length, r.height.begin());
        return true;
    }
    unsigned face(const Resident& r) const
    {
        // Reserve distinct faces along each block. The step and slot count
        // are coprime, so a busy block can use the whole cast before a repeat.
        unsigned first = mix(r.seed) % CommuterCount;
        std::array<bool, CommuterCount> used{};
        for (auto& other : paths)
            if ((r.center() - other.walker.center()).length() < 67.)
                used[other.person - Commuter] = true;
        for (unsigned i = 0; i < CommuterCount; ++i)
        {
            unsigned slot = (first + i * 7) % CommuterCount;
            if (!used[slot])
                return Commuter + slot;
        }
        return Commuter + first;
    }
    void survey(const Metro::Sidewalk& street, const Metro::Surface& world)
    {
        // Keep phase and wardrobe when a neighbouring city tile is loaded.
        std::erase_if(paths, [&](const Route& r) {
            for (const auto& actor : street.people)
            {
                if (actor.seed == r.owner)
                    continue;
                for (int i = 0; i <= actor.steps * 2; ++i)
                    if (gap(r.walker, actor.start + actor.axis * (.5 * i)) < spacing)
                        return true;
            }
            return std::none_of(street.people.begin(), street.people.end(),
                                [&](const auto& a) { return a.seed == r.owner; });
        });
        for (const auto& actor : street.people)
        {
            if (paths.size() >= limit)
                break;
            if (std::any_of(paths.begin(), paths.end(), [&](auto& a) { return a.owner == actor.seed; }))
                continue;
            Resident r;
            r.seed = mix(actor.seed ^ 0xd83a2b9cu);
            if (r.seed % 6 == 5)
                continue;
            double lane = 1.42 + (r.seed % 5) * .214;
            if (!fit(r, actor, world, street, lane) && !fit(r, actor, world, street, -1.46))
                continue;
            r.clock = double((r.seed >> 6) % 4677) * .01;
            paths.push_back({r, actor.seed, face(r)});
        }
    }
    void tick(const Metro::Sidewalk& street, const Metro::Surface& world, const AfterRain::Run& run, double dt,
              bool refresh)
    {
        if (refresh)
            survey(street, world);
        for (auto& route : paths)
            route.walker.update(run, dt);
    }
};
} // namespace SeoulCast
