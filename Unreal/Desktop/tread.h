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
    // Displaced water changes the reflective film. It does not burn the
    // dark rubber of a skid mark into a straight line of normal driving.
    static constexpr double refill = 2.16;
    std::deque<Mark> marks, wakes;
    struct Drop
    {
        V p, drift;
        double born, radius;
    };
    std::deque<Puff> puffs;
    std::deque<Drop> drops;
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
        if (!rain)
        {
            wakes.clear();
            drops.clear();
            std::erase_if(puffs, [](const Puff& puff) { return puff.spray; });
        }
        while (!drops.empty() && time - drops.front().born > .58)
            drops.pop_front();
        while (!wakes.empty() && time - wakes.front().born > refill)
            wakes.pop_front();
        while (!marks.empty() && time - marks.front().born > 11.)
            marks.pop_front();
        while (!puffs.empty() && time - puffs.front().born > 1.21)
            puffs.pop_front();
        double speed = std::abs(s.velocity);
        if (!s.driving || speed < (rain ? 2.5 : 5.) || dt <= 0)
            return;
        double slip = std::clamp(std::abs(s.slip) * .18 + (brake ? .83 : 0.) - .23, 0., 1.);
        double mist = rain ? std::clamp((speed - 2.5) / 28., 0., 1.) : slip;
        if (slip < .01 && mist < .01)
            return;
        Pos shift = s.car - before;
        if (shift.length() > 10. || shift.length() < .0001)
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
            if (rain)
                wakes.push_back({from, to, time, std::min(1., .17 + mist * 1.15)});
            if (slip > .01 && gap > .02)
                marks.push_back({from, to, time, slip * (rain ? .41 : 1.)});
            for (double t = next; t < gap; t += .38)
            {
                double u = t / gap, r = randUnit();
                auto origin = from + (to - from) * u + Up * .12;
                const V axis = at(forward(s.yaw)), sideward = at(right(s.yaw)) * side;
                const double born = time - (1 - u) * dt;
                V drift = sideward * (rain ? 1.1 + r * 1.45 : .47 * (.56 + r)) -
                          axis * (s.velocity * (rain ? .14 : .045)) + Up * (.41 + .64 * r);
                puffs.push_back({origin, drift, born, (rain ? .46 : .91) + .24 * randUnit(), .14 + .17 * r,
                                 mist * (rain ? .178 : .32), rain});
                if (rain)
                {
                    // Coarse spray is carried by air. Larger beads leave
                    // the shoulder in a fan and fall back under gravity.
                    for (int k = 0; k < 4; ++k)
                    {
                        double f = .25 + .75 * randUnit();
                        V out = sideward * (.45 + (3. * mist + .73) * randUnit()) -
                                axis * (s.velocity * (.09 + .33 * randUnit())) + Up * ((.84 + 1.53 * mist) * f);
                        drops.push_back({origin + sideward * (.16 * randUnit()), out, born, .004 + .007 * f});
                    }
                }
            }
        }
        next = std::fmod(next - gap + .38 * 28, .38);
        while (wakes.size() > 960)
            wakes.pop_front();
        while (drops.size() > 1260)
            drops.pop_front();
        while (marks.size() > 1500)
            marks.pop_front();
        while (puffs.size() > 420)
            puffs.pop_front();
    }
};
