#pragma once
#include "gl.h"
#include "night_ride.h"

namespace NightView
{
inline void frame(Camera& camera, const NightRide& q, const Metro::Surface& world, double aspect)
{
    using B = NightRide;
    using namespace Metro::RiverStops;
    auto view = [&](V eye, V aim, double lens) {
        V d = aim - eye;
        if (q.page == B::Running)
        {
            V unit = d.norm();
            V side = Up.cross(unit).norm();
            double dip = std::clamp(std::asin(std::clamp(unit.z, -1., 1.)) - q.pitch, -1.36, 1.36);
            V along = side.cross(Up);
            d = (along * std::cos(q.yaw) + side * std::sin(q.yaw)) * std::cos(dip) + Up * std::sin(dip);
        }
        camera.view(eye, d, aspect, lens);
    };
    const auto& s = q.stop();
    if (!q.active())
    {
        auto eye = s.at(1.12, .893), look = s.at(2.24, 3.41);
        double z = world.elevation(s.curb());
        return view(at(eye, z + 1.619), at(look, z + 1.566), 1.636);
    }
    const auto& coach = q.vehicle;
    double pitch = std::atan2(coach.path.h1 - coach.path.h0, coach.path.len);
    V f = at(AfterRain::forward(coach.yaw)), r = at(AfterRain::right(coach.yaw));
    auto local = [&](double x, double y, double z) {
        return at(coach.p, coach.h + .018) + f * (x * std::cos(pitch) - z * std::sin(pitch)) + r * y +
               Up * (z * std::cos(pitch) + x * std::sin(pitch));
    };
    if (q.page == B::Calling || q.page == B::Doors)
    {
        auto eye = s.at(5.8, 2.43);
        V target = local(q.page == B::Calling ? 3.84 : 3.45, .732, 1.559);
        return view(at(eye, world.elevation(eye) + 1.5), target, 1.65);
    }
    if (q.page == B::Arrive)
    {
        const auto& stop = q.end();
        auto eye = stop.at(-5.24, 1.64);
        return view(at(eye, world.elevation(eye) + 1.498), local(-.72, 1.087, 1.39), 1.57);
    }
    if (q.speaking())
    {
        if (q.page == B::Talk && q.passenger)
            return view(local(.864, -.215, 1.656), local(-.524, -.892, 1.567), 3.41);
        return view(local(2.268, .063, 1.635), local(1.801, .91, 1.548), 2.35);
    }
    if (q.reviewing())
    {
        if (q.page == B::Check && !q.focus)
            return view(local(2.303, .137, 1.973), local(3.338, -.005, 2.328), 2.02);
        auto person = B::meeting();
        // Zoom through the dash lens. The small reflective cuff is visible
        // independently of the booking feed.
        V lens = local(4.94, .84, 2.329);
        return view(lens, at(person, world.elevation(person) + 1.16), q.page == B::Check ? 18.4 : 8.18);
    }
    if (q.page == B::Collect && q.age >= 2.712)
    {
        double t = ease((q.age - 2.712) / 3.07);
        return view(local(-2.333, .04, 1.923), local(3.944 - 4.418 * t, .32 - 1.107 * t, 1.694 - .336 * t),
                    1.645);
    }
    if (q.page == B::Collect || q.page == B::Closing)
        return view(local(2.817, .218, 1.764), local(3.967, 1.448, 1.368), 1.4);
    if (q.page == B::Leaving)
        return view(local(.576, .148, 1.678), local(-.63, -.905, 1.501), 2.155);
    double j = q.roll + .015 * q.sway;
    if (q.camera == B::Street)
        return view(local(8.3, 3.167, 1.182), local(2.36, .061, 1.474), 1.65);
    if (q.camera == B::Window)
        return view(local(.471, .502, 1.682 + j), local(1.72, 3.592, 1.532 + 2. * j), 1.468);
    if (q.camera == B::Aisle)
        return view(local(-2.17, .074, 2.048 + j), local(3.663, .186, 1.314 + 2. * j), 1.359);
    return view(local(3.71, .086, 1.862 + j), local(8.592, .116, 1.486 + 2. * j), 1.376);
}
} // namespace NightView
