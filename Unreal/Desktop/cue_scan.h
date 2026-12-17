#pragma once
#include "Passage.h"

// The stage crew's narrow optical gate at the side of the river. Sample
// geometry, not prerecorded beat times. The ring reader merges the two
// trailing IDs; its independent optical channel still sees three crossings.
struct CueScan
{
    static constexpr double start = 4.12, finish = 8.64;
    static constexpr double lensX = 4.19, lensY = 8.24;
    double cursor = start, warning = 0.;
    bool held = false, proof = false;
    int rejected = -1;

    static double position(int id, double t)
    {
        auto d = Metro::Passage::path(id, t);
        return (d.x - lensX) / (d.y - lensY);
    }
    static double strength(int id, double t)
    {
        double x = position(id, t) / .046;
        return std::exp(-.5 * x * x);
    }
    static int channel(double t)
    {
        for (int i = 0; i < 3; ++i)
            if (std::abs(position(i, t)) <= .049)
                return i;
        return -1;
    }
    static double center(int id)
    {
        double lo = start, hi = finish;
        for (int i = 0; i < 36; ++i)
        {
            double t = (lo + hi) * .5;
            if (position(id, t) < 0.)
                lo = t;
            else
                hi = t;
        }
        return (lo + hi) * .5;
    }
    void begin()
    {
        cursor = start;
        held = false;
        warning = 0.;
        rejected = -1;
    }
    void jog(double seconds)
    {
        cursor = std::clamp(cursor + seconds, start, finish);
        held = true;
        warning = 0.;
    }
    void toggle()
    {
        held = !held;
        warning = 0.;
    }
    void tick(double elapsed)
    {
        warning = std::max(0., warning - elapsed);
        if (!held)
            cursor = start + std::fmod(cursor - start + .54 * elapsed, finish - start);
    }
    bool mark()
    {
        held = true;
        rejected = channel(cursor);
        if (rejected != 2)
        {
            warning = 2.6;
            return false;
        }
        warning = 0.;
        proof = true;
        return true;
    }
};
