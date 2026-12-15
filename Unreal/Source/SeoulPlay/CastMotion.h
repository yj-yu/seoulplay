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
        double reach{}, ankle{}, pitch{}, ground{}, bank{}, grade{};
    };
    Leg leg[2];
    double height{}, lean{}, twist{}, headPitch{}, breath{}, move{}, running{};

    // Per-person upper body accents are additive. They never change the
    // contact solver, stride length or timing of the existing footstep events.
    double armBias[2]{}, bendBias[2]{}, spread[2]{}, inward[2]{};
    double roll{}, counterRoll{};
    void commute(unsigned seed, double clock, double stride, bool tote)
    {
        double phase = (seed % 81) * .53;
        double tempo = .81 + (seed % 13) * .033;
        double breathShift = std::sin(clock * tempo + phase);
        double carry = std::sin(stride - .48);
        double weight = (1. - move) * breathShift;
        double frame = ((seed >> 8) % 13) / 12.;
        lean += -.059 * frame + .019 * weight;
        twist += .061 * weight + (.43 - frame) * .034;
        headPitch += .014 + .028 * breathShift - .043 * frame;
        for (int i = 0; i < 2; ++i)
        {
            double side = i ? 1. : -1.;
            double curve = std::sin(.88 * clock + phase + .51 * i);
            double range = .21 * ((seed >> (i * 4)) % 8) / 7. - .06;
            armBias[i] = range * leg[i].swing + side * weight * .06 - curve * .047;
            bendBias[i] = .055 + .078 * curve + .145 * frame;
            spread[i] = side * (.043 + .026 * frame + .018 * weight);
        }
        if (tote)
        {
            // Left arm abducts to clear the leg and the bag follows the
            // shoulder with a smaller, delayed swing. Lead with the free arm.
            armBias[0] += -.056 - shoulder(0) - .15 * move * carry + .019 * weight;
            bendBias[0] += .141 - elbow(0) - .023 * std::sin(stride - .91) * move;
            spread[0] = -.193 + .012 * std::sin(stride) * move;
            twist *= .67;
            lean += .012;
        }
    }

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

    struct SolePlane
    {
        double floor{}, forward{}, across{};
    };
    using Support = std::array<SolePlane, 2>;
    void plant(const Support& surfaces)
    {
        // Offset each ankle in its own support plane. Solve both knees
        // once more, retaining the same along-track point for a planted foot.
        height += .5 * (surfaces[0].floor + surfaces[1].floor);
        for (int i = 0; i < 2; ++i)
        {
            const auto& surface = surfaces[i];
            Leg& l = leg[i];
            l.ground = surface.floor;
            l.grade = std::atan(surface.forward);
            l.bank = std::atan(surface.across);
            l.pitch += l.grade;
            l.ankle += l.ground + (l.ankle - l.clearance) * (1. / (std::cos(l.grade) * std::cos(l.bank)) - 1.);
            height = std::min(height, l.ankle + std::sqrt(.8465 * .8465 - l.reach * l.reach) - .946);
        }
        for (auto& l : leg)
            solve(l, .946 + height);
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
    double shoulder(int side) const
    {
        return -.124 - .275 * running - (.31 + .34 * running) * leg[side].swing + armBias[side];
    }
    double elbow(int side) const
    {
        return .215 + .227 * move + running * (.72 - .146 * leg[side].swing) + bendBias[side];
    }
};

inline Transform turn(Point pivot, double pitch, double yaw = 0., double roll = 0.)
{
    float c = float(std::cos(yaw)), s = float(std::sin(yaw)), u = float(std::cos(pitch)),
          v = float(std::sin(pitch));
    Transform t{{c * u, s * u, v}, {-s, c, 0}, {-c * v, -s * v, u}, pivot};
    if (roll)
    {
        float a = float(std::cos(roll)), b = float(std::sin(roll));
        Point y = t.axisY, z = t.axisZ;
        t.axisY = y * a;
        t.axisY += z * b;
        t.axisZ = z * a - y * b;
    }
    t.offset = pivot - t.dir(pivot);
    return t;
}
inline void bindCollar(Expression& face, double pitch, double yaw, double roll = 0.)
{
    const auto head = turn({}, pitch, yaw, roll);
    face.collar = {head.axisX, head.axisY, head.axisZ};
}
inline Transform compose(const Transform& a, const Transform& b)
{
    return {a.dir(b.axisX), a.dir(b.axisY), a.dir(b.axisZ), a.apply(b.offset)};
}

// Measured around the paired straps (left) and cork handle (right).
// Local handle centre and a fitted grasp for each palm width. Angles
// are thumb pitch/yaw in opposition, then three bends and a splay
// angle for each digit. The same fit places the actual prop.
struct Grasp
{
    Point center;
    double thumb[5];
    double fingers[4][4];
};
inline const Grasp& grasp(unsigned side, bool slim)
{
    static constexpr Grasp fits[] = {
        {{.003f, -0.21256f, 0.79970f},
         {-0.3147, -0.0957, -0.9073, -0.214, -0.1685},
         {{1.0026, 0.5117, 0.6085, 0.1999},
          {1.0405, 0.8307, 0.7149, -0.0829},
          {0.942, 0.8577, 0.7106, -0.0488},
          {0.9053, 0.6767, 0.5411, -0.0663}}},
        {{.003f, -0.20276f, 0.79946f},
         {-0.2714, -0.1249, -0.6388, -0.2576, -0.3599},
         {{1.0149, 0.5878, 0.6442, 0.1856},
          {1.0248, 1.0168, 0.6199, -0.0701},
          {0.9582, 0.99, 0.6333, -0.0329},
          {0.9962, 0.6484, 0.5591, -0.0182}}},
        {{.009f, 0.20524f, 0.79811f},
         {-0.2783, 0.0634, -1.1071, -0.0285, 0.0466},
         {{1.0044, 0.3082, 0.4942, -0.2345},
          {1.0824, 0.4253, 0.7246, -0.0106},
          {1.026, 0.485, 0.6611, 0.0045},
          {0.9916, 0.3396, 0.4816, -0.0355}}},
        {{.009f, 0.19612f, 0.79710f},
         {-0.24, 0.0409, -0.8349, -0.0145, -0.1492},
         {{0.9202, 0.4138, 0.5422, -0.1054},
          {1.0425, 0.624, 0.677, -0.0419},
          {0.9981, 0.6437, 0.6248, 0.0126},
          {0.9879, 0.4112, 0.4193, -0.0028}}},
    };
    return fits[(side ? 2 : 0) + int(slim)];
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
inline Transform grip(bool slim)
{
    float s = float(std::sin(.106)), c = float(std::cos(.106));
    Transform roll{{1, 0, 0}, {0, c, s}, {0, -s, c}, {}};
    auto base = compose(turn({}, .151 - Shoulder - Elbow), roll);
    base.offset = grasp(1, slim).center - pivots[11];
    return base;
}
} // namespace Rainwear

namespace Market
{
constexpr bool carrying(unsigned key)
{
    return key == 51 || key == 58 || key == 61 || key == 67 || key == 71;
}
constexpr bool paper(unsigned key) { return key == 61 || key == 67; }
// Handle between the curled fingers and thumb, in left forearm coordinates.
inline Transform grip(bool slim)
{
    auto t = turn({}, -.056, .072, .193);
    t.offset = grasp(0, slim).center - pivots[6];
    return t;
}
} // namespace Market

inline Palette pose(const Motion& motion, bool umbrella = false)
{
    Palette out;
    out[0].offset.z = float(motion.height);
    out[1] = compose(out[0], turn(pivots[1], motion.lean, motion.twist, motion.roll));
    for (int i = 0; i < 2; ++i)
    {
        const auto& l = motion.leg[i];
        int j = 2 + 5 * i;
        out[j] = compose(out[0], turn(pivots[j], l.hip));
        out[j + 1] = compose(out[j], turn(pivots[j + 1], l.knee));
        out[j + 2] = compose(out[j + 1], turn(pivots[j + 2], l.boot, 0., l.bank));
        bool hold = umbrella && i == 1;
        out[j + 3] = compose(out[1], turn(pivots[j + 3], hold ? Rainwear::Shoulder : motion.shoulder(i), 0.,
                                          hold ? 0. : motion.spread[i]));
        out[j + 4] = compose(out[j + 3], turn(pivots[j + 4], hold ? Rainwear::Elbow : motion.elbow(i),
                                              hold ? 0. : motion.inward[i]));
        std::fill_n(out.begin() + wrist(i), HandJoints, out[j + 4]);
    }
    return out;
}
} // namespace SeoulCast
