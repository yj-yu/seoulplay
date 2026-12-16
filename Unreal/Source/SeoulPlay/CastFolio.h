#pragma once
#include "CastHands.h"

namespace SeoulCast::Retail
{
// A sleeve, order pad or book. Its two covers are 9.3 mm apart, the
// same pinch thickness as the reader already fitted to the five pads.
struct Folio
{
    float width = 0, height = 0;
    Transform frame;
    static Folio select(unsigned room)
    {
        switch (room)
        {
        case 1:
            return {.251f, .251f, {}};
        case 0:
        case 3:
        case 10:
        case 12:
            return {.193f, .239f, {}};
        case 2:
        case 6:
        case 7:
        case 8:
        case 13:
        case 15:
            return {.144f, .209f, {}};
        case 4:
        case 14:
            return {.144f, .179f, {}};
        default:
            return {};
        }
    }

    static double dot(Point a, Point b) { return double(a.x) * b.x + double(a.y) * b.y + double(a.z) * b.z; }
    static Point invert(const Transform& r, Point v)
    {
        return {float(dot(v, r.axisX)), float(dot(v, r.axisY)), float(dot(v, r.axisZ))};
    }
    static Transform relative(const Transform& a, const Transform& b)
    {
        return {invert(a, b.axisX), invert(a, b.axisY), invert(a, b.axisZ), {}};
    }

    // Solve one side and reflect it. The wrist must follow the rigid
    // edge, rather than a chord between two keyed elbow rotations.
    void hold(Motion& m, Acting::Hands& hands, bool slim, double lift)
    {
        if (!width)
            return;
        frame = turn({}, -.795 + .541 * lift);
        frame.offset = {float(.367 - .016 * lift), 0.f, float(1.074 + .248 * lift)};
        const auto fit = Handset::device(slim);
        const auto wristAxes = compose(frame, relative(fit, Transform{}));
        const Point grip = frame.apply({0, .035f - width * .5f, 0});
        const Point wrist{.006f, slim ? -.219f : -.235f, .877f};
        const Point upper = pivots[6] - pivots[5], lower = wrist - pivots[6];
        const Point goal = grip - wristAxes.dir(fit.offset - wrist) - pivots[5];

        // Bend in the plane of the forearm. The sleeve width determines
        // the natural elbow opening. Match the exact shoulder-wrist span.
        double inward = .49 - 1.13 * (width - .144) - (slim ? .026 : 0.) + .012 * lift;
        const auto a = invert(turn({}, 0., inward), upper);
        double c = a.x * lower.x + a.z * lower.z, s = a.z * lower.x - a.x * lower.z;
        double adjacent = .5 * (dot(goal, goal) - dot(upper, upper) - dot(lower, lower)) - a.y * lower.y;
        double elbow = std::atan2(s, c) + std::acos(std::clamp(adjacent / std::hypot(c, s), -1., 1.));
        auto forearm = turn({}, elbow, inward);
        auto reach = upper + forearm.dir(lower);
        double spread =
            std::asin(std::clamp(double(goal.y) / std::hypot(double(reach.y), double(reach.z)), -1., 1.)) -
            std::atan2(reach.y, -reach.z);
        auto tilted = turn({}, 0., 0., spread).dir(reach);
        double shoulder = std::atan2(goal.z, goal.x) - std::atan2(tilted.z, tilted.x);
        const auto local = relative(compose(turn({}, shoulder, 0., spread), forearm), wristAxes);
        for (int i = 0; i < 2; ++i)
        {
            double mirror = i ? -1. : 1.;
            m.armBias[i] += shoulder - m.shoulder(i);
            m.bendBias[i] += elbow - m.elbow(i);
            m.spread[i] = spread * mirror;
            m.inward[i] = inward * mirror;
            auto& p = hands.palm[i];
            p.pinch = true;
            p.pitch = std::asin(local.axisX.z);
            p.twist = mirror * std::atan2(local.axisX.y, local.axisX.x);
            p.bank = mirror * std::atan2(local.axisY.z, local.axisZ.z);
        }
    }
};
} // namespace SeoulCast::Retail
