#pragma once
#include "gl.h"
#include <deque>

// Distance-based emission prevents gaps in tyre streaks at a low display rate.
struct Tread
{
    struct Mark
    {
        V a, b;
        double born, strength;
    };
    struct Puff
    {
        V initial, drift;
        double born, life, width, density;
        bool spray;
    };
    std::deque<Mark> marks;
    std::deque<Puff> puffs;
    double next = 0;
    unsigned seed = 2481;
    double randUnit()
    {
        seed = seed * 1664525u + 1013904223u;
        return double(seed >> 8) / 16777216.;
    }
    void step(const AfterRain::Run& s, Pos before, double yaw, double level, double time, double dt, bool brake,
              bool rain)
    {
        while (!marks.empty() && time - marks.front().born > 11.)
            marks.pop_front();
        while (!puffs.empty() && time - puffs.front().born > 1.21)
            puffs.pop_front();
        double speed = std::abs(s.velocity);
        if (!s.driving || speed < 5. || dt <= 0)
            return;
        double slip = std::clamp(std::abs(s.slip) * .18 + (brake ? .83 : 0.) - .23, 0., 1.);
        double mist = rain ? std::clamp((speed - 5.) / 32., 0., 1.) : slip;
        if (slip < .01 && mist < .01)
            return;
        Pos shift = s.car - before;
        if (shift.length() > 10.)
            return;
        double gap = std::max(.01, shift.length());
        for (double side : {-.91, .91})
        {
            Pos start = before - forward(yaw) * 1.425 + right(yaw) * side;
            Pos end = s.car - forward(s.yaw) * 1.425 + right(s.yaw) * side;
            V from = at(start, s.map.height(start, level) + .045),
              to = at(end, s.map.height(end, s.carZ) + .045);
            if (std::abs(from.z - to.z) > 1.6)
                continue;
            if (slip > .01 && gap > .02)
                marks.push_back({from, to, time, slip * (rain ? .41 : 1.)});
            for (double t = next; t < gap; t += .38)
            {
                double u = t / gap, r = randUnit();
                auto origin = from + (to - from) * u + Up * .12;
                V drift = at(right(s.yaw)) * (side * (rain ? 1.7 : .47) * (.56 + r)) -
                          at(forward(s.yaw)) * (speed * (rain ? .15 : .045)) + Up * (.41 + .64 * r);
                puffs.push_back({origin, drift, time - (1 - u) * dt, (rain ? .48 : .91) + .24 * randUnit(),
                                 .14 + .17 * r, mist * (rain ? .23 : .32), rain});
            }
        }
        next = std::fmod(next - gap + .38 * 28, .38);
        while (marks.size() > 1500)
            marks.pop_front();
        while (puffs.size() > 420)
            puffs.pop_front();
    }
};
