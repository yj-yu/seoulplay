#pragma once
#include "Wardrobe.h"

namespace SeoulCast
{
// Local-space gait, in metres and radians. The existing simulation owns
// position and stride (including its footstep sounds). Only the pose changes.
struct Motion
{
    struct Leg
    {
        double hip{}, knee{}, boot{}, swing{}, clearance{};
        double reach{}, ankle{}, pitch{};
    };
    Leg leg[2];
    double height{}, lean{}, twist{}, headPitch{}, breath{}, move{}, running{};

    static double ease(double x)
    {
        double t = std::clamp(x, 0., 1.);
        return t * t * (3. - 2. * t);
    }

    static double sole(double angle, bool slim)
    {
        // Support height of the sole about the ankle, sampled every 0.15 rad.
        constexpr double high[] = {.221, .215, .207, .196, .178, .158, .135, .117, .116, .121};
        constexpr double low[] = {.215, .209, .204, .195, .179, .160, .138, .117, .101, .096};
        auto& table = slim ? low : high;
        double t = std::clamp(7. + angle / .15, 0., 9.);
        int i = std::min(8, int(t));
        return table[i] + (table[i + 1] - table[i]) * (t - i);
    }
    // Absolute X relative to the hip, absolute height above ground.
    static void solve(Leg& l, double pelvis)
    {
        constexpr double upper2 = .432 * .432 + .012 * .012, lower2 = .415 * .415 + .019 * .019;
        const double down = pelvis - l.ankle;
        const double len = std::sqrt(l.reach * l.reach + down * down);
        const double a = std::sqrt(upper2), b = std::sqrt(lower2);
        const double aim = std::atan2(l.reach, down);
        const double u = std::acos(std::clamp((len * len + upper2 - lower2) / (2. * len * a), -1., 1.));
        const double v = std::acos(std::clamp((len * len + lower2 - upper2) / (2. * len * b), -1., 1.));
        l.hip = aim + u - std::atan2(.012, .432);
        l.knee = aim - v - std::atan2(-.019, .415) - l.hip;
        l.boot = l.pitch - l.hip - l.knee;
    }

    static Motion sample(double stride, double amount, double speed, double radiansPerMetre, double scale,
                         double clock, unsigned outfit, double seat = 0.)
    {
        constexpr double tau = 6.283185307179586;
        Motion m;
        m.move = std::clamp(amount, 0., 1.);
        m.running = ease((speed - 2.25) / 3.9) * m.move;
        m.breath = .009 * std::sin(clock * 2.31) + .003 * std::sin(clock * 3.72);
        if (seat > 0.)
        {
            m.height = 0.;
            m.lean = -.066 + m.breath;
            m.headPitch = .053;
            for (int i = 0; i < 2; ++i)
            {
                auto& l = m.leg[i];
                l.reach = i ? .463 : .397;
                l.ankle = .118;
                solve(l, seat / scale);
            }
            return m;
        }

        const double metres = tau / (radiansPerMetre * scale);
        const double stance = std::min(.56 - .235 * m.running, (.76 - .075 * m.running) / metres);
        const double step = stance * metres;
        double phase = stride / tau;
        phase -= std::floor(phase);
        const double pulse = std::sin(tau * phase);
        m.height = .017 + m.move * (-.019 + .015 * pulse * pulse) + m.running * (.054 * pulse * pulse - .062);
        for (int i = 0; i < 2; ++i)
        {
            Leg& l = m.leg[i];
            double t = phase + i * .5;
            if (t >= 1.)
                t -= 1.;
            double travel = t / stance;
            double toe = -.455 - .23 * m.running;
            const double heel = .128 - .104 * m.running;
            const double lead = .465 - .139 * m.running;
            double x = step * (lead - travel);
            if (t <= stance)
            {
                // Flat in mid-stance. Roll from heel to toe as weight transfers.
                l.pitch = heel * (1. - ease(travel / .24)) + toe * ease((travel - .63) / .37);
            }
            else
            {
                double u = (t - stance) / (1. - stance);
                double arc = std::sin(u * tau * .5);
                // Match the derivative at both ends, then fold the trailing leg.
                x = step * (lead - 1. + ease(u)) - .078 * std::sin(u * tau) * (.53 + .47 * arc);
                l.pitch = toe + (heel - toe) * ease((u - .14) / .69) - (.156 + .141 * m.running) * arc;
                l.clearance = arc * arc * (.062 + m.running * .24) * (1. + .36 * std::cos(u * tau * .5));
            }
            l.swing = x * m.move / (step * .5);
            l.reach = -.007 + x * m.move;
            l.pitch *= m.move;
            l.clearance *= m.move;
            l.ankle = sole(l.pitch, (outfit & 1) != 0) + l.clearance;
            // Limit the pelvis with *both* feet before solving either knee.
            // This keeps the planted sole on the ground during double support.
            m.height = std::min(m.height, l.ankle + std::sqrt(.8465 * .8465 - l.reach * l.reach) - .946);
        }
        for (auto& l : m.leg)
            solve(l, .946 + m.height);

        m.lean = m.breath - .041 * m.move - .16 * m.running - .02 * m.running * pulse * pulse;
        m.twist = (m.leg[1].swing - m.leg[0].swing) * (.048 + .039 * m.running);
        m.headPitch = .024 * std::sin(clock * 2.03) - m.lean * .76;
        return m;
    }
    double shoulder(int side) const { return -.124 - .275 * running - (.31 + .34 * running) * leg[side].swing; }
    double elbow(int side) const { return .215 + .227 * move + running * (.72 - .146 * leg[side].swing); }
};

inline Transform turn(Point pivot, double pitch, double yaw = 0.)
{
    float c = float(std::cos(yaw)), s = float(std::sin(yaw)), u = float(std::cos(pitch)),
          v = float(std::sin(pitch));
    Transform t{{c * u, s * u, v}, {-s, c, 0}, {-c * v, -s * v, u}, pivot};
    t.offset = pivot - t.dir(pivot);
    return t;
}
inline Transform compose(const Transform& a, const Transform& b)
{
    return {a.dir(b.axisX), a.dir(b.axisY), a.dir(b.axisZ), a.apply(b.offset)};
}

// Fist-relative attachment shared with the standalone hand rig. The
// ferrule leans back and inwards, leaving the sight line below the hem.
namespace Rainwear
{
constexpr double Shoulder = .14;
constexpr double Elbow = 1.77;
constexpr unsigned dye(unsigned seed)
{
    constexpr unsigned palette[] = {0x293746, 0xb65d38, 0x344d48, 0xd3c1a2, 0x4b5669, 0x763341,
                                    0x19212c, 0x687455, 0x3b6076, 0x8f785d, 0x333238, 0x295451};
    return palette[((seed ^ (seed >> 11)) * 2654435761u >> 16) % std::size(palette)];
}
inline Transform grip()
{
    float s = float(std::sin(.106)), c = float(std::cos(.106));
    Transform roll{{1, 0, 0}, {0, c, s}, {0, -s, c}, {}};
    auto base = compose(turn({}, .151 - Shoulder - Elbow), roll);
    base.offset = {.004f, 0.f, -.312f};
    return base;
}
} // namespace Rainwear

inline Palette pose(const Motion& motion, bool umbrella = false)
{
    Palette out;
    out[0].offset.z = float(motion.height);
    out[1] = compose(out[0], turn(pivots[1], motion.lean, motion.twist));
    for (int i = 0; i < 2; ++i)
    {
        const auto& l = motion.leg[i];
        int j = 2 + 5 * i;
        out[j] = compose(out[0], turn(pivots[j], l.hip));
        out[j + 1] = compose(out[j], turn(pivots[j + 1], l.knee));
        out[j + 2] = compose(out[j + 1], turn(pivots[j + 2], l.boot));
        bool hold = umbrella && i == 1;
        out[j + 3] = compose(out[1], turn(pivots[j + 3], hold ? Rainwear::Shoulder : motion.shoulder(i)));
        out[j + 4] = compose(out[j + 3], turn(pivots[j + 4], hold ? Rainwear::Elbow : motion.elbow(i)));
    }
    return out;
}
} // namespace SeoulCast
