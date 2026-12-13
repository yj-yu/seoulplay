#pragma once
#include "Rival.h"
#include <deque>

namespace Metro
{
// Only racing actors are restored. The city surface outlives a race; clear the
// history before changing courses. Charges and the record flag never roll back.
struct RaceRewind
{
    static constexpr int charges = 2;
    static constexpr double duration = 4., settle = .9;
    struct Frame
    {
        Sprint player;
        AfterRain::Run car;
        Rival opponent;
    };
    std::deque<Frame> frames;
    int used = 0;
    double start = 0, cursor = 0, ready = 0;
    bool playing = false;
    bool busy() const
    {
        return playing || ready > 0;
    }
    void reset()
    {
        frames.clear();
        used = 0;
        playing = false;
        start = cursor = ready = 0;
    }
    void remember(const Sprint& race, const AfterRain::Run& run, const Rival& rival)
    {
        if (!race.active || race.elapsed < 0 || used == charges || busy())
            return;
        while (!frames.empty() && race.elapsed - frames.front().player.elapsed > duration)
            frames.pop_front();
        // Bound memory and vector copies even on high refresh displays.
        if (frames.empty() || race.elapsed - frames.back().player.elapsed >= 1. / 90.)
            frames.push_back({race, run, rival});
    }
    bool available(const Sprint& race) const
    {
        return race.active && !busy() && used < charges && !frames.empty() &&
               race.elapsed - frames.front().player.elapsed >= .5;
    }
    void press(Sprint& race)
    {
        if (!race.active)
            return;
        if (playing)
        {
            if (start - race.elapsed > .05)
            {
                playing = false;
                ready = settle;
            }
            return;
        }
        if (!available(race))
            return;
        ++used;
        race.assisted = true;
        start = cursor = race.elapsed;
        playing = true;
    }
    // Returns true while normal simulation must be suspended. Destructively
    // discard the abandoned future so the next rewind follows the new line.
    bool tick(Sprint& race, AfterRain::Run& run, Rival& rival, double dt)
    {
        if (!race.active || !busy())
            return false;
        if (!playing)
        {
            ready = std::max(0., ready - dt);
            return true;
        }
        cursor -= 2. * std::clamp(dt, 0., .125);
        while (frames.size() > 1 && frames.back().player.elapsed > cursor)
            frames.pop_back();
        const auto& state = frames.back();
        race = state.player;
        race.assisted = true;
        run = state.car;
        rival = state.opponent;
        if (frames.size() == 1)
        {
            playing = false;
            ready = settle;
        }
        return true;
    }
};
} // namespace Metro
