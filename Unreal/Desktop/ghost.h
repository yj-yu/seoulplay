#pragma once
#include "gl.h"
#include <iomanip>
#include <optional>
// Time-based samples in world space; replays never participate in traffic or collision.
struct Ghost
{
    struct Sample
    {
        double time;
        Pos p;
        double yaw;
        int passed;
    };
    std::vector<Sample> lap, previous;
    std::optional<Sample> current;
    fs::path path;
    double split = 0;
    bool hasSplit = false;
    void start(const fs::path& folder, const Sprint& race)
    {
        current.reset();
        previous.clear();
        lap.clear();
        hasSplit = false;
        path.clear();
        if (folder.empty() || !race.active)
            return;
        path = folder / ("ghost-v1-" + std::to_string(race.id) + ".txt");
        std::ifstream in(path);
        Sample s;
        double stamp = -1;
        while (in >> s.time >> s.p.x >> s.p.y >> s.yaw >> s.passed)
        {
            if (!(s.time > stamp && s.time <= 1801 &&
                  (race.id == Neon::id ? tileOf(s.p) == Neon::key
                                       : std::abs(s.p.x) < 20000 && std::abs(s.p.y) < 20000) &&
                  std::abs(s.yaw) < 10000 && s.passed >= 0 && s.passed <= int(race.route().gates.size())) ||
                previous.size() > 41000)
            {
                previous.clear();
                return;
            }
            previous.push_back(s);
            stamp = s.time;
        }
        if (previous.empty() || previous.back().passed != int(race.route().gates.size()) ||
            std::abs(stamp - race.best[race.id]) > .005)
            previous.clear();
    }
    void step(const Sprint& race, const AfterRain::Run& run)
    {
        current.reset();
        if (race.elapsed < 0)
            return;
        if (race.elapsed > 1800)
        {
            lap.clear();
            return;
        }
        if (race.assisted)
        {
            while (!lap.empty() && lap.back().time > race.elapsed)
                lap.pop_back();
            if (lap.empty() || lap.back().passed != race.passed)
                hasSplit = false;
        }
        if (!lap.empty() && lap.back().passed < race.passed)
        {
            auto it = std::find_if(previous.begin(), previous.end(),
                                   [&](auto& s) { return s.passed == race.passed; });
            hasSplit = it != previous.end();
            if (hasSplit)
                split = race.elapsed - it->time;
        }
        if (lap.empty() || race.elapsed >= lap.back().time + .049 || race.passed != lap.back().passed)
            lap.push_back({race.elapsed, run.car, run.yaw, race.passed});
        if (race.finished && race.record && !path.empty())
        {
            std::ofstream out(path);
            out << std::setprecision(12);
            for (auto& s : lap)
                out << s.time << ' ' << s.p.x << ' ' << s.p.y << ' ' << s.yaw << ' ' << s.passed << '\n';
        }
        auto b = std::lower_bound(previous.begin(), previous.end(), race.elapsed,
                                  [](auto& s, double t) { return s.time < t; });
        if (!race.active || b == previous.begin() || b == previous.end())
            return;
        const auto& a = *(b - 1);
        double t = (race.elapsed - a.time) / (b->time - a.time);
        current = Sample{race.elapsed, a.p + (b->p - a.p) * t,
                         a.yaw + std::remainder(b->yaw - a.yaw, 6.28318530718) * t, a.passed};
    }
};
