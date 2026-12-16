#pragma once
#include "CastHandset.h"

namespace SeoulCast::Acting
{
struct Palm
{
    double twist{}, pitch{}, spread{}, curl{}, lead{};
    bool holding{};
    Handset::Gesture phone{};
    bool pinch = false;
    double bank = 0.;
};
struct Hands
{
    Palm palm[2]{};
};

// The source hand isn't axis aligned. Curl about the metacarpal row,
// keeping the length of each phalanx through flexion and opposition.
inline Transform hinge(Point pivot, Point axis, double angle)
{
    float c = float(std::cos(angle)), s = float(std::sin(angle));
    auto sweep = [&](Point v, float along) {
        auto out = v * c;
        out += axis.cross(v) * s;
        out += axis * ((1.f - c) * along);
        return out;
    };
    Transform t{sweep({1, 0, 0}, axis.x), sweep({0, 1, 0}, axis.y), sweep({0, 0, 1}, axis.z), {}};
    t.offset = pivot - t.dir(pivot);
    return t;
}

using Fingers = std::array<Transform, HandJoints>;
inline Fingers articulate(const HandRig& rig, unsigned side, const Palm& palm, bool slim)
{
    const auto& h = rig.pivot[side];
    const double sign = side ? 1. : -1.;
    const double grip = std::clamp(palm.curl, .0, 1.);
    const double space = palm.spread * (1. - .64 * grip);
    const auto& fit = grasp(side, slim);
    Fingers bone;
    const bool reading = side == 0 && palm.phone.active;
    const bool fitted = reading || palm.pinch;
    bone[0] = reading ? palm.phone.wristPose(h[0]) : turn(h[0], palm.pitch, palm.twist, palm.bank);
    // Opposition takes the thumb pad across the knuckles. The two
    // outer segments close independently of the palm's axial rotation.
    const double thumb[] = {-.076 - .25 * grip + .27 * space, -.072 - .048 * grip, -.63 * grip + .13 * space,
                            -.071 * grip, -.47 * grip};
    auto touch = palm.phone;
    if (palm.pinch)
    {
        touch.touch = 1.;
        touch.swipe = .5;
    }
    const auto swipe = fitted ? touch.thumb(slim) : std::array<double, 5>{};
    const auto* opposition = fitted ? swipe.data() : palm.holding ? fit.thumb : thumb;
    bone[1] = compose(bone[0], turn(h[1], opposition[0], sign * opposition[1]));
    bone[2] = compose(bone[1], turn(h[2], opposition[2], sign * opposition[3]));
    bone[3] = compose(bone[2], turn(h[3], opposition[4]));
    Point row = h[4] - h[13];
    row.z = 0.f;
    const Point across = row.unit();
    constexpr double fan[] = {.171, .05, -.061, -.161};
    constexpr double stagger[] = {-.065, -.016, .044, .074};
    for (unsigned digit = 0; digit < 4; ++digit)
    {
        const double extend = digit == 0 ? palm.lead : .0;
        const double close = grip * (1. - extend);
        const double rest = stagger[digit] * (1. - close);
        const double bend[] = {
            .979 * close + rest + .11 - .089 * extend, 1.317 * close + rest + .047 - .042 * extend,
            .788 * close + .5 * rest - .014 - .055 * extend, fan[digit] * (space - .33 - .34 * close)};
        const double* joint = fitted         ? Handset::fit(slim).fingers[digit]
                              : palm.holding ? fit.fingers[digit]
                                             : bend;
        const unsigned base = 4 + digit * 3;
        auto flex = [&](unsigned k) { return hinge(h[base + k], across, -sign * joint[k]); };
        auto proximal = compose(turn(h[base], joint[3]), flex(0));
        bone[base] = compose(bone[0], proximal);
        bone[base + 1] = compose(bone[base], flex(1));
        bone[base + 2] = compose(bone[base + 1], flex(2));
    }
    return bone;
}
} // namespace SeoulCast::Acting
