#pragma once
#include "CastMotion.h"

namespace SeoulCast::Rainwear
{
// Mean wind and fall speed of the street particles. Project back into
// the moving actor's local frame before testing the actual canopy grip.
// Feet still pick up road spray even under a fully open umbrella.
struct Rain
{
    Point head{}; // face exposure, stable seed, animation clock
    Point coat{}; // left shoulder, right shoulder, road spray

    static Rain sample(bool outside, bool covered, bool slim, const Motion& walk, unsigned seed, double yaw,
                       double speed, double seconds)
    {
        if (!outside)
            return {};
        const float pace = float(std::clamp(speed, 0., 7.));
        Rain result{{1.f, float((seed * 131u) % 997u), float(seconds)}, {1.f, 1.f, .37f + .089f * pace}};
        if (!covered)
            return result;
        const auto bones = pose(walk, true);
        const auto mount = grip(slim);
        const auto crown = bones[11].apply(mount.apply({0, 0, .82f}) + pivots[11]);
        const float forward = float(.675 * std::sin(yaw) - .21 * std::cos(yaw)) - pace;
        const float side = float(.675 * std::cos(yaw) + .21 * std::sin(yaw));
        auto exposure = [&](Point at, float residual) {
            const Point offset = bones[1].apply(at) - crown;
            double accumulated = 0.;
            // Average fast, upright drops with finer driving spray.
            for (float terminal : {4.9f, 6.5f, 8.1f})
            {
                const float rise = std::max(0.f, -offset.z) / terminal;
                const double radius = std::hypot(offset.x - forward * rise, offset.y - side * rise);
                accumulated += Motion::ease((radius - .46) / .26);
            }
            return residual + (1.f - residual) * float(accumulated / 3.);
        };
        result.head.x = exposure({.115f, 0, 1.615f}, .075f);
        result.coat.x = exposure({.018f, -.223f, 1.38f}, .128f);
        result.coat.y = exposure({.018f, .223f, 1.38f}, .128f);
        return result;
    }
};
} // namespace SeoulCast::Rainwear
