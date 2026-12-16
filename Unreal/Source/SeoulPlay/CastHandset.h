#pragma once
#include "CastMotion.h"

// A pocket transit display held in the left hand. All coordinates are
// in the same neutral space as the two hands in Wardrobe.bin.
namespace SeoulCast::Handset
{
constexpr bool carries(unsigned id)
{
    switch (id)
    {
    case 49:
    case 50:
    case 52:
    case 55:
    case 57:
    case 60:
    case 65:
    case 66:
    case 69:
    case 72:
        return true;
    default:
        return false;
    }
}

constexpr unsigned route(unsigned id)
{
    return id % 4;
}

constexpr unsigned finish(unsigned id)
{
    constexpr unsigned shell[] = {0xaba297, 0x293a46, 0x29535a, 0xb85c39, 0x84645a, 0x59604a, 0x313133};
    return shell[(id * 31 + 1) % std::size(shell)];
}

// Each fit puts four pads behind the shell. The opposition chain in
// front of the glass has three sampled poses and a correction at mid-drag.
struct Fit
{
    Point center;
    double pitch, incline, bank;
    double fingers[4][4], down[5], up[5], away[5], arc[5];
};
inline const Fit& fit(bool slim)
{
    static constexpr Fit shapes[] = {{{.020820f, -.189164f, .778118f},
                                      -2.13088,
                                      -.3926,
                                      .00452,
                                      {{.90107, .27523, .10996, -.29912},
                                       {1.09333, .24449, .14711, -.14682},
                                       {1.14209, .30681, .11106, -.00016},
                                       {1.4299, .22843, .03868, -.08722}},
                                      {-.1204, .07656, -.5195, -.16902, -.19393},
                                      {.27271, .16013, -.51447, -.63, .08302},
                                      {.27686, .40659, -.78223, -.46385, -.5052},
                                      {.00832, .01052, .00648, .00974, .00139}},
                                     {{.024441f, -.177274f, .777657f},
                                      -2.13712,
                                      -.38668,
                                      -.01998,
                                      {{.94428, .24317, .04388, -.19603},
                                       {1.14005, .22256, .09864, -.12216},
                                       {1.14951, .3381, .13817, .00524},
                                       {1.42529, .26353, .08531, -.01375}},
                                      {-.27475, -.01983, -.28906, .08184, -.00397},
                                      {-.38052, -.04207, .022, .6024, .07715},
                                      {-.37186, .05873, .06835, .4984, -.641},
                                      {-.01938, -.01484, -.00336, -.00241, .00072}}};
    return shapes[slim];
}
inline Transform device(bool slim)
{
    const auto& f = fit(slim);
    auto m = compose(turn({}, 0., 0., f.incline), turn({}, f.pitch, 0., f.bank));
    m.offset = f.center;
    return m;
}

inline Transform arm(const Motion& walk)
{
    return compose(turn(pivots[5], walk.shoulder(0), 0., walk.spread[0]),
                   turn(pivots[6], walk.elbow(0), walk.inward[0]));
}

struct Gesture
{
    bool active{};
    double lift{}, attention{}, touch{}, swipe{}, scroll{}, beat{}, bias{};
    static Gesture sample(unsigned id, unsigned seed, double clock, double stride, double gait)
    {
        if (!carries(id))
            return {};
        // Different walking speeds, reading intervals and leading arms.
        // The eyes meet the next stop before the thumb moves. The last
        // glance returns to the street while the elbow is still raised.
        double span = 8.45 + .31 * ((seed >> 5) % 11);
        double t = std::fmod(clock * (.88 + .03 * (id % 9)) + .71 * (seed % 17), span);
        auto beat = [t](double start, double length) { return Motion::ease((t - start) / length); };
        double lift = beat(.32, .94) - beat(5.20, 1.11);
        double look = beat(.98, .48) - beat(4.78, .43);
        double first = beat(2.08, .32), second = beat(3.68, .44);
        double firstTouch = beat(1.82, .22) - beat(2.47, .23);
        double lastTouch = beat(3.33, .29) - beat(4.21, .24);
        double swing = std::sin(stride - .6) * gait;
        double wave = .69 * swing + .31 * std::sin(clock * 2.11);
        return {true,
                lift,
                look,
                firstTouch + lastTouch,
                t < 3. ? first : second,
                (first + second) * (1. - beat(6.32, .53)),
                wave,
                double((seed >> 3) % 13) / 6. - 1.};
    }

    void pose(Motion& m) const
    {
        if (!active)
            return;
        auto mix = [&](double low, double high) { return low + (high - low) * lift; };
        // Keep shoulder and elbow rotations relative to the existing
        // gait, leaving the free hand and both floor contacts intact.
        m.armBias[0] += mix(-.057 - .16 * beat, .429 + .045 * bias + .016 * beat) - m.shoulder(0);
        m.bendBias[0] += mix(.52 + .068 * beat, 1.623 - .024 * bias - .026 * beat) - m.elbow(0);
        m.spread[0] = mix(-.14 + .019 * beat, -.024 + .012 * bias);
        m.inward[0] = mix(.106, .374 + .017 * beat);
        m.twist *= 1. - .52 * lift;
        m.lean -= .045 * attention;
        m.headPitch += (-.516 + .023 * bias + .012 * beat - m.headPitch) * attention;
        m.counterRoll += .047 * attention;
    }
    double yaw(double glance) const { return glance + (-.172 + .016 * beat - glance) * attention; }
    void attend(Expression& face, double glance, double pitch, double distance) const
    {
        double x = .26 * glance, z = -.008 - pitch;
        face.attend(x + attention * (-.06 + .017 * swipe - x), z + attention * (-.195 + .022 * swipe - z));
        face.focus(distance, glance);
        face.convergence += float(attention * (.014 - face.convergence));
    }
    double brightness() const { return active ? .067 + .91 * lift + .081 * touch : 0.; }
    Transform wristPose(Point pivot) const
    {
        return turn(pivot, -.124 - .486 * lift + .013 * beat, -.037 - .119 * lift, -.126 * lift);
    }
    std::array<double, 5> thumb(bool slim) const
    {
        const auto& f = fit(slim);
        std::array<double, 5> result;
        for (unsigned i = 0; i < result.size(); ++i)
        {
            double slide = f.down[i] + (f.up[i] - f.down[i]) * swipe + 4. * swipe * (1. - swipe) * f.arc[i];
            result[i] = f.away[i] + (slide - f.away[i]) * touch;
        }
        return result;
    }
};
} // namespace SeoulCast::Handset
