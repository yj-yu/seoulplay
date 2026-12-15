#pragma once
#include "CastMotion.h"
#include "Metro.h"

namespace SeoulCast
{
// Convert metre-scale surface samples back into the actor's unscaled
// coordinate system. Positive local Y points to the wearer's right.
inline Motion::Support footing(const Metro::Surface& world, const Motion& pose, AfterRain::Pos p, double height,
                               double yaw, double scale, double distance)
{
    Motion::Support result{};
    double blend = Motion::ease((24. - distance) / 6.);
    if (blend == 0.)
        return result;
    auto f = AfterRain::forward(yaw) * scale, r = AfterRain::right(yaw) * scale;
    for (int j = 0; j < 2; ++j)
    {
        auto center = p + r * (j ? .092 : -.092) + f * pose.leg[j].reach;
        constexpr double at[] = {-.064, .0, .086, .182};
        constexpr double edge = .036;
        double h[4][2];
        double across = 0.;
        for (int k = 0; k < 4; ++k)
        {
            for (int i = 0; i < 2; ++i)
            {
                auto q = center + f * at[k] + r * (i ? edge : -edge);
                double dz = world.foothold(q, height) - height;
                h[k][i] = std::clamp(dz / scale, -.17, .258) * blend;
            }
            across += (h[k][1] - h[k][0]) * .25;
        }
        auto& s = result[j];
        s.across = std::clamp(across / (edge * 2), -.156, .156);
        double grade = .5 * (h[3][1] + h[3][0] - h[0][1] - h[0][0]) / (at[3] - at[0]);
        s.forward = std::clamp(grade, -.24, .24);
        // Select the highest support point so an edge cannot cut through
        // a flat sole. A lifted foot retains its arc above the same plane.
        s.floor = -.17;
        for (int k = 0; k < 4; ++k)
            for (int i = 0; i < 2; ++i)
                s.floor = std::max(s.floor, h[k][i] - s.forward * at[k] - s.across * (i ? edge : -edge));
    }
    return result;
}
} // namespace SeoulCast
