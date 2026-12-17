#pragma once
#include "RiverStops.h"
#include "CityLife.h"

// Distances run from the Gangnam crossing toward Nonhyeon in both
// directions. The two curb lines of the surveyed divided road are not
// parallel. In particular the return carriageway bends east near 600 m.
namespace Metro::RiverStops
{
constexpr int serviceLane = -42;
constexpr double axle = 2.83, clearance = 1.435, frontDoor = 3.925;
struct Knot
{
    double metres, up, down;
};
constexpr Knot curb[] = {
    {0, 18.315, -18.31},   {45, 18.315, -18.31},  {62, 18.69, -18.29},   {83, 20.4, -18.23},
    {96, 21.05, -18.25},   {118, 23.04, -19.35},  {148, 23.59, -19.1},   {192, 23.63, -19.12},
    {264, 23.87, -19.76},  {298, 24.21, -20.06},  {331, 25.29, -20.2},   {352, 25.94, -19.63},
    {384, 27.71, -19.49},  {425, 27.83, -19.92},  {480, 26.06, -19.54},  {526, 26.44, -17.42},
    {577, 26.57, -15.08},  {628, 25.77, -10.56},  {653, 25.52, -9.93},   {691, 25.35, -10.08},
    {731, 25.58, -10.56},  {749, 25.42, -11.23},  {778, 23.35, -14.06},  {805, 22.58, -14.85},
    {844, 22.58, -13.97},  {887, 23.43, -12.91},  {910, 24.96, -12.45},  {944, 27.45, -12.98},
    {997, 28.29, -14.86},  {1028, 27.69, -16.28}, {1083, 24.91, -18.44}, {1130, 23.82, -18.68},
    {1179, 24.06, -18.61}, {1205, 24.31, -16.97}, {1236, 24.52, -14.23}, {1297, 24.72, -14.36},
    {1337, 24.69, -14.68}, {1389, 24.12, -14.99}, {1447, 24.06, -15.16}, {1490, 24.08, -15.26}};

inline double ease(double v)
{
    v = std::clamp(v, 0., 1.);
    return v * v * (3. - 2. * v);
}
inline double stopLine(int id)
{
    const auto& s = stops[id];
    // Front door at x=1.8 m, rear door at x=-3.1 m.
    return s.along - (frontDoor - 1.8 - clearance * s.grade) * s.sign() / std::sqrt(1. + s.grade * s.grade);
}

inline double roadSide(double t, int dir)
{
    constexpr int last = int(sizeof(curb) / sizeof(curb[0])) - 1;
    auto value = [&](int i) { return dir > 0 ? curb[i].up : curb[i].down; };
    auto slope = [&](int i) {
        int a = std::max(0, i - 1), b = std::min(last, i + 1);
        return (value(b) - value(a)) / (curb[b].metres - curb[a].metres);
    };
    int a = 0;
    while (a + 1 < last && curb[a + 1].metres < t)
        ++a;
    double span = curb[a + 1].metres - curb[a].metres;
    double v = std::clamp((t - curb[a].metres) / span, 0., 1.);
    double s = value(a) + (value(a + 1) - value(a)) * ease(v) +
               span * v * (1. - v) * ((1. - v) * slope(a) - v * slope(a + 1));
    double line = s - dir * 1.95;
    for (int j = dir > 0 ? 0 : 4; j < (dir > 0 ? 4 : 8); j++)
    {
        const auto& stop = stops[j];
        double d = t - stop.along;
        if (std::abs(d) > 28.)
            continue;
        double fixed = stop.edge + stop.grade * d - dir * clearance * std::sqrt(1. + stop.grade * stop.grade);
        line += (fixed - line) * (1. - ease((std::abs(t - stopLine(j)) - 3.1) / 19.));
    }
    return line;
}
inline Pos track(double t, int dir)
{
    return crossing + north * t + east * roadSide(t, dir);
}

// Sample the actual axle supports. Averaging both wheel pairs filters
// survey quantisation while retaining the climbs and descents. No route
// point owns a reference to a tile after the streaming window advances.
inline Flow::Car chassis(const Surface& world, double t, int dir, double speed, double travel)
{
    Flow::Car bus{};
    auto a = track(t - dir * axle, dir), b = track(t + dir * axle, dir);
    auto p = track(t, dir);
    auto f = (b - a) * (1. / (b - a).length());
    auto r = Pos{f.y, -f.x};
    auto level = [&](Pos q) {
        double h = 0.;
        for (double x : {-.42, .42})
            for (double y : {-.98, .98})
                h += world.elevation(q + f * x + r * y);
        return h * .25;
    };
    const double z0 = level(a), z1 = level(b);
    double grade = (z1 - z0) / (2. * axle);
    bus.p = p;
    bus.h = (z0 + z1) * .5;
    bus.yaw = std::atan2(f.x, f.y);
    bus.bus = true;
    bus.lane = serviceLane;
    bus.roll = travel / .355;
    bus.cruise = 13.45;
    bus.speed = speed;
    bus.along = 12.;
    bus.path = {p - f * 12., p + f * 12., f, bus.h - 12. * grade, bus.h + 12. * grade, 24., 1.36, 1, 2};
    return bus;
}
struct Motion
{
    int dir = 1;
    double t = 0., speed = 0., travel = 0., decel = 0.;
    bool waiting = false;
    void pullIn(int id)
    {
        dir = stops[id].sign();
        t = stopLine(id) - 15. * dir;
        speed = 5.97;
        travel = decel = 0.;
        waiting = cleared = false;
    }
    // Detect the approach to the intersection from its actual light plan.
    // If amber appears inside the safe stopping distance, clear the
    // junction on this phase. Once the front clears the line, do not
    // try to stop the rest of the vehicle on a later change to red.
    bool cleared = false;
    double signalLimit(const std::vector<Signal>& lights, double now, double dist)
    {
        if (cleared || t < 630. || t > 900.)
            return dist;
        for (const auto& s : lights)
        {
            if (dir * Flow::dot(s.axis, north) < .92)
                continue;
            double u = Flow::dot(s.p - crossing, north);
            if (u < 736. || u > 804.)
                continue;
            double left = dir * (u - t) - 6.77;
            if (left < -.03 || left >= dist)
                continue;
            int state = s.lens(now);
            if (state == 2 || (state == 1 && speed > 1. && left < speed * speed / 5.7 + 1.1))
            {
                if (left < .5 || state == 1)
                    cleared = true;
                continue;
            }
            dist = std::max(.0, left);
        }
        return dist;
    }
    // Fixed substeps keep braking, wheel rotation and the contact with
    // the curb stable under both low and high display refresh rates.
    bool advance(double destination, double dt, const std::vector<Signal>& lights, double now)
    {
        double left = std::max(.0, dir * (destination - t));
        while (dt > 1.e-8 && left > 1.e-5)
        {
            double step = std::min(dt, 1. / 120.);
            double available = signalLimit(lights, now - dt, left);
            double target = std::min(13.45, std::sqrt(4.18 * std::max(.0, available - .05)));
            if (available < .065)
                target = std::min(available * 7., .31);
            double next = std::clamp(target, speed - 2.96 * step, speed + 1.89 * step);
            double d = std::min(available, .5 * (speed + next) * step);
            if (available < .012)
            {
                d = available;
                next = 0.;
            }
            double accel = (next - speed) / step;
            decel += (std::clamp(-accel / 2.96, -1., 1.) - decel) * (1. - std::exp(-step * 6.));
            t += dir * d;
            travel += d;
            speed = next;
            waiting = available + .01 < left && speed < .11;
            left -= d;
            dt -= step;
        }
        if (left >= 1.e-5)
            return false;
        t = destination;
        speed = 0.;
        waiting = false;
        return true;
    }
};
} // namespace Metro::RiverStops
