#pragma once
#include "Metro.h"
#include <queue>
#include <functional>
#include <limits>

namespace Metro
{
// The small road graph remains resident while individual terrain tiles come and go.
struct RoadAtlas
{
    struct Waypoint
    {
        Pos p;
        double height;
    };
    std::vector<Waypoint> places;
    std::vector<unsigned> offsets, arcs;
    static constexpr unsigned mask = (1u << 20) - 1;
    bool load(const uint8_t* src, size_t size)
    {
        Reader r{src, size};
        if (r.dword() != 0x314e5053)
            return false;
        unsigned count = r.dword();
        if (!count || count > mask || size < 8 + 15 * size_t(count))
            return false;
        RoadAtlas data;
        data.places.reserve(count);
        data.offsets.reserve(count + 1);
        data.arcs.reserve((size - 8 - count * 11) / 4);
        for (unsigned i = 0; i < count; i++)
        {
            double x = int32_t(r.dword()) * .1, y = int32_t(r.dword()) * .1;
            double z = r.dm();
            unsigned links = r.byte();
            if (!links || std::abs(x) > 25000 || std::abs(y) > 25000)
                return false;
            data.places.push_back({{x, y}, z});
            data.offsets.push_back(unsigned(data.arcs.size()));
            for (unsigned j = 0; j < links; j++)
            {
                unsigned arc = r.dword();
                if ((arc & mask) >= count || !(arc >> 20))
                    return false;
                data.arcs.push_back(arc);
            }
        }
        if (!r.ok || r.i != size)
            return false;
        data.offsets.push_back(unsigned(data.arcs.size()));
        *this = std::move(data);
        return true;
    }
    unsigned nearest(Pos p, double z = AfterRain::NoLevel) const
    {
        unsigned found = 0;
        double best = 1e20;
        for (unsigned i = 0; i < places.size(); i++)
        {
            const auto& w = places[i];
            Pos d = w.p - p;
            double dz = z == AfterRain::NoLevel ? 0 : std::min(10., std::abs(z - w.height));
            double score = d.x * d.x + d.y * d.y + 36 * dz * dz;
            if (score < best)
            {
                best = score;
                found = i;
            }
        }
        return found;
    }
    // A* uses metres for the lower bound. The baked link weights favour arteries.
    std::vector<Waypoint> route(Pos start, double z, Pos dest, double yaw) const
    {
        if (places.empty())
            return {};
        unsigned source = nearest(start, z), goal = nearest(dest);
        std::vector<unsigned> prev(places.size(), mask),
            cost(places.size(), std::numeric_limits<unsigned>::max());
        using Item = std::pair<unsigned, unsigned>;
        std::priority_queue<Item, std::vector<Item>, std::greater<Item>> open;
        auto estimate = [&](unsigned i) { return unsigned((places[i].p - places[goal].p).length() * 10); };
        cost[source] = 0;
        open.emplace(estimate(source), source);
        while (!open.empty())
        {
            auto [f, i] = open.top();
            open.pop();
            if (i == goal)
                break;
            if (f != cost[i] + estimate(i))
                continue;
            auto entering = i == source ? AfterRain::forward(yaw) : places[i].p - places[prev[i]].p;
            entering = entering * (1. / std::max(.01, entering.length()));
            for (unsigned k = offsets[i]; k < offsets[i + 1]; k++)
            {
                unsigned j = arcs[k] & mask;
                auto d = places[j].p - places[i].p;
                double alignment = (entering.x * d.x + entering.y * d.y) / std::max(.01, d.length());
                unsigned penalty = alignment < -.6 ? 480 : alignment < .62 ? 175 : alignment < .91 ? 36 : 0;
                unsigned value = cost[i] + (arcs[k] >> 20) + penalty;
                if (value >= cost[j])
                    continue;
                cost[j] = value;
                prev[j] = i;
                open.emplace(value + estimate(j), j);
            }
        }
        std::vector<Waypoint> result;
        for (unsigned i = goal; i != mask; i = prev[i])
        {
            result.push_back(places[i]);
            if (i == source)
            {
                std::reverse(result.begin(), result.end());
                return result;
            }
        }
        return {};
    }
};
struct Directions
{
    std::vector<RoadAtlas::Waypoint> path;
    std::vector<double> remaining;
    Pos destination;
    size_t at = 0;
    double left = 0, untilTurn = 0, bend = 0, cooldown = 0, rerouted = 0;
    struct Turn
    {
        size_t node;
        double angle;
    };
    std::vector<Turn> turns;
    double following = 0, interval = 0;
    bool wrongWay = false;

    // Collapse samples of one junction to its sharpest heading change. Keep
    // opposite turns separate even when they occur on adjacent short blocks.
    void indexTurns()
    {
        turns.clear();
        for (size_t i = 1; i + 1 < path.size(); ++i)
        {
            size_t a = i, b = i;
            while (a && remaining[a] - remaining[i] < 15)
                --a;
            while (b + 1 < path.size() && remaining[i] - remaining[b] < 15)
                ++b;
            auto u = path[i].p - path[a].p, v = path[b].p - path[i].p;
            if (u.length() < 4 || v.length() < 4)
                continue;
            double angle = std::remainder(std::atan2(v.x, v.y) - std::atan2(u.x, u.y), 6.2831853);
            if (std::abs(angle) <= .70)
                continue;
            if (!turns.empty() && turns.back().angle * angle > 0 &&
                remaining[turns.back().node] - remaining[i] < 24)
            {
                if (std::abs(angle) > std::abs(turns.back().angle))
                    turns.back() = {i, angle};
            }
            else
                turns.push_back({i, angle});
        }
    }
    struct Advice
    {
        double distance = 0;
        int kmh = 0;
        bool slow = false, stop = false;
    };
    Advice advice(double speed, bool delivery) const
    {
        Advice result;
        if (!live() || wrongWay)
            return result;
        // Leave room for the player's reaction and use less than full braking.
        auto consider = [&](double distance, int kmh, bool stop) {
            double target = kmh / 3.6;
            double braking = .75 * speed + std::max(0., speed * speed - target * target) / 32.;
            bool slow = speed > target + (stop ? 1.2 : 1.5) && distance <= braking + 3.;
            if ((!result.kmh && !result.stop) || (slow && !result.slow))
                result = {distance, kmh, slow, stop};
        };
        if (bend)
            consider(untilTurn, std::abs(bend) > 2.29 ? 20 : std::abs(bend) > 1.18 ? 40 : 60, false);
        if (delivery && left < 160)
            consider(std::max(0., left - 10.), 0, true);
        return result;
    }
    bool live() const
    {
        return !path.empty();
    }
    void clear()
    {
        *this = Directions{};
    }
    bool plan(const RoadAtlas& atlas, const AfterRain::Run& car, Pos goal)
    {
        auto next = atlas.route(car.car, car.carZ, goal, car.yaw);
        if (next.empty())
            return false;
        path = std::move(next);
        at = 0;
        destination = goal;
        remaining.resize(path.size());
        remaining.back() = (path.back().p - goal).length();
        for (size_t i = path.size() - 1; i > 0; --i)
            remaining[i - 1] = remaining[i] + (path[i].p - path[i - 1].p).length();
        indexTurns();
        cooldown = 2.;
        rerouted = 0;
        measure(car);
        return true;
    }
    Pos target(const AfterRain::Run& car) const
    {
        if (!car.driving)
            return car.car;
        double horizon = std::clamp(18. + .68 * car.velocity, 16., 52.);
        for (size_t i = at; i < path.size(); ++i)
            if ((path[i].p - car.car).length() > horizon)
                return path[i].p;
        return destination;
    }
    void measure(const AfterRain::Run& car)
    {
        // Project between samples. Adding the distance back to the nearest node
        // makes the turn countdown increase as a driver passes that node.
        double separation = (path[at].p - car.car).length();
        left = separation + remaining[at];
        for (size_t i = at ? at - 1 : 0; i <= at && i + 1 < path.size(); ++i)
        {
            Pos delta = path[i + 1].p - path[i].p, offset = car.car - path[i].p;
            double length = remaining[i] - remaining[i + 1];
            if (length < .001)
                continue;
            double along = std::clamp((offset.x * delta.x + offset.y * delta.y) / length, 0., length);
            double gap = (offset - delta * (along / length)).length();
            if (gap <= separation + .0001)
            {
                separation = gap;
                left = remaining[i] - along + std::max(0., gap - 6.);
            }
        }
        bend = following = interval = 0;
        wrongWay = false;
        untilTurn = left;
        for (size_t j = at; j < path.size(); j++)
        {
            Pos d = path[j].p - car.car;
            if (d.length() < 14.)
                continue;
            double err = std::remainder(std::atan2(d.x, d.y) - car.yaw, 6.2831853);
            if (std::abs(err) > 2.29)
            {
                wrongWay = true;
                bend = err;
                untilTurn = 0;
            }
            break;
        }
        if (bend)
            return;
        auto it = std::lower_bound(turns.begin(), turns.end(), at,
                                   [](const Turn& turn, size_t node) { return turn.node < node; });
        if (it == turns.end() || left - remaining[it->node] > 220)
            return;
        bend = it->angle;
        untilTurn = std::max(0., left - remaining[it->node]);
        if (it + 1 != turns.end())
        {
            interval = remaining[it->node] - remaining[(it + 1)->node];
            if (interval <= 125)
                following = (it + 1)->angle;
        }
    }
    // Retain progress on parallel carriageways. Re-plan only after leaving the corridor.
    bool advance(const RoadAtlas& atlas, const AfterRain::Run& car, double dt, bool allowArrival = true)
    {
        if (!live() || !car.driving)
            return false;
        rerouted = std::max(0., rerouted - dt);
        cooldown = std::max(0., cooldown - dt);
        if (allowArrival && (destination - car.car).length() < 21 &&
            std::abs(car.carZ - path.back().height) < 3.)
        {
            clear();
            return true;
        }
        double best = 1e10;
        size_t nearestStep = at;
        for (size_t i = at; i < path.size() && remaining[at] - remaining[i] < 125; i++)
        {
            double d =
                (car.car - path[i].p).length() + std::max(0., std::abs(car.carZ - path[i].height) - 1.5) * 6.;
            if (d < best)
            {
                nearestStep = i;
                best = d;
            }
        }
        at = nearestStep;
        if (best > 25 && cooldown <= 0)
        {
            if (plan(atlas, car, destination))
                rerouted = 1.65;
            else
                cooldown = 2;
        }
        else
            measure(car);
        return false;
    }
};
} // namespace Metro
