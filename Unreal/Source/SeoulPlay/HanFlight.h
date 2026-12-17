#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

// A luminous sculpture in local metres, built afresh for both direct
// and reflected views. x follows the bridge, y points over the water.
// Colours are linear and the size of each light is its luminous diameter.
namespace Metro::HanFlight
{
struct Vec
{
    double x, y, z;
    Vec operator+(Vec p) const { return {x + p.x, y + p.y, z + p.z}; }
    Vec operator-(Vec p) const { return {x - p.x, y - p.y, z - p.z}; }
    Vec operator*(double d) const { return {x * d, y * d, z * d}; }
};
struct Lamp
{
    float x, y, z, r, g, b, diameter;
};
struct Score
{
    static constexpr double tau = 6.283185307179586;
    static constexpr Vec snow{.91, .94, 1.}, pearl{1., .775, .498}, brass{1., .417, .112},
        jade{.163, .837, .824}, cobalt{.036, .231, .42}, ruby{1., .033, .009}, saffron{1., .213, .027};
    static constexpr Vec centre{19., 242., 76.};
    std::vector<Lamp> lamps;
    static constexpr double cycle = 31.2;
    double clock = 0;
    Vec pivot = {}, along = {}, right = {}, up = {};
    double phase = 0., bank = 0.;
    static Vec mix(Vec a, Vec b, double t) { return a + (b - a) * t; }
    static double wave(double x) { return .5 + .5 * std::sin(x); }
    static double ramp(double x)
    {
        double v = std::clamp(x, 0., 1.);
        return v * v * (3. - 2. * v);
    }
    void light(Vec v, Vec tone, double size = 1., double glow = 1.)
    {
        lamps.push_back({float(v.x), float(v.y), float(v.z), float(tone.x * glow), float(tone.y * glow),
                         float(tone.z * glow), float(size)});
    }
    Vec local(Vec v) const { return pivot + along * v.x + right * v.y + up * v.z; }
    void dot(Vec p, Vec tone, double size = 1., double glow = 1.) { light(local(p), tone, size, glow); }

    void crane()
    {
        // One banking axis and three separately timed joints per wing.
        phase = 2. * tau * clock / cycle;
        double turn = -.739 + .179 * std::sin(phase * .5 + .2);
        bank = .141 * std::cos(phase * .5 + .77);
        double pitch = .099 + .042 * std::cos(phase + .64);
        Vec nose{std::cos(turn), std::sin(turn), 0.}, flank{-nose.y, nose.x, 0.}, zenith{0., 0., 1.};
        along = nose * std::cos(pitch) + zenith * std::sin(pitch);
        auto normal = zenith * std::cos(pitch) - nose * std::sin(pitch);
        right = flank * std::cos(bank) + normal * std::sin(bank);
        up = normal * std::cos(bank) - flank * std::sin(bank);
        pivot =
            centre + Vec{19. * std::sin(phase * .5 - .3), 5. * std::sin(phase * .5), -4.63 * std::cos(phase)};

        for (int side : {-1, 1})
            wing(double(side));
        // A tapered breast and a fan of short tail feathers.
        for (int j = 0; j < 21; j++)
        {
            double t = j / 20., x = 25. - t * 51.;
            double w = std::sin(t * 2.95 + .13) * (.99 - .33 * t);
            for (int k = 0; k < 24; k++)
            {
                double a = (k + .5 * (j % 2)) * tau / 24.;
                double c = std::cos(a);
                double y = std::sin(a) * (2.24 + 9.35 * w);
                double z = (2.14 + 10.27 * w) * c;
                dot({x, y, z - .7}, mix(pearl, snow, .44 + .4 * c), .75, .42 + .39 * std::abs(c));
            }
        }
        for (int j = -6; j <= 6; j++)
        {
            double s = j / 6.;
            for (int k = 1; k <= 15; ++k)
            {
                double t = k / 15.;
                dot({-18. - t * (25. - 6. * s * s), s * (5. + 5. * t),
                     3. - t * (3. + 2. * s * s) + std::sin(t * 3.4 - .12) * 3.7},
                    mix(snow, j % 2 ? jade : cobalt, ramp(t)), .894, .88);
            }
        }
        for (int s : {-1, 1})
        {
            for (int k = 0; k < 33; ++k)
            {
                double t = k / 32.;
                dot({-16. - 67. * t, s * (2.93 + 2.6 * t), -6. + .76 * std::sin(t * 4.1 + phase - .9)},
                    mix(jade, brass, t), .91, .64);
            }
            for (int j = -1; j <= 1; j++)
                for (int k = 1; k <= 4; k++)
                    dot({-83. - 1.75 * k, s * 5.56 + j * k * .63, -6. + j * k * .431}, brass, .8, .62);
        }
        throat();
    }
    // Long arched neck. The bill, eye and scarlet crown follow the head.
    void throat()
    {
        auto line = [&](double t) {
            double bend = std::sin(t * 3.85);
            return Vec{21. + 43. * t, 1.15 * t * std::sin(phase * .5 - t),
                       1.33 + 6. * t - 3.55 * bend + 1.6 * std::sin(phase - t) * t};
        };
        for (int j = 0; j <= 27; j++)
        {
            double t = j / 27.;
            Vec p = line(t);
            double r = 3.05 + 2.25 * std::exp(-8. * t);
            for (int k = 0; k < 12; k++)
            {
                double a = k * tau / 12.;
                auto tone = k < 3 || k >= 10 ? pearl : mix(jade, cobalt, ramp(t * 2.));
                dot(p + Vec{0., r * std::sin(a), r * std::cos(a)}, tone, .76, .723);
            }
        }
        Vec head = line(1.) + Vec{3.2, 0., 1.03};
        for (int i = 0; i < 11; i++)
        {
            double a = 3.14159 * (i + .5) / 11.;
            for (int j = 0; j < 18; ++j)
            {
                double b = j * tau / 18.;
                Vec p{7.2 * std::cos(a), std::sin(a) * 4.95 * std::sin(b), std::sin(a) * 4.96 * std::cos(b)};
                bool crown = p.z > 2.4 && p.x < 4.21 && p.x > -5.34;
                bool cheek = p.z > -.79;
                auto tint = crown ? ruby : cheek ? cobalt : snow;
                dot(head + p, tint, crown ? 1.05 : .74, crown ? 1.63 : .72);
            }
        }
        for (int side : {-1, 1})
        {
            dot(head + Vec{2.16, 5. * side, 1.03}, pearl, 1.45, 2.5);
            for (int i = 0; i < 14; ++i)
            {
                double t = i / 13.;
                dot(head + Vec{6.46 + 20.5 * t, side * (1. - t) * .5, .22 - 1.05 * t + side * (1. - t) * 1.21},
                    mix(brass, pearl, t), .97 - .34 * t, 1.06);
            }
        }
    }
    void wing(double side)
    {
        const double muscle = phase + .073 * side + .97;
        const double shoulder = .31 + .495 * std::cos(muscle);
        const double elbow = .193 + .716 * std::cos(muscle - .76);
        const double wrist = -.074 + .875 * std::cos(muscle - 1.61);
        auto leading = [&](double span) {
            // Arc length along the bones, with a small forward kink at
            // the wrist. Root position stays on the shoulder as it rotates.
            Vec p{15., side * 5., 2.14};
            auto extend = [&](double angle, double length, double sweep) {
                double ds = std::clamp(span, 0., length);
                span -= length;
                p = p + Vec{ds * sweep, side * ds * std::cos(angle), ds * std::sin(angle)};
            };
            extend(shoulder, 26., -.29);
            extend(elbow, 29., .448);
            extend(wrist, 24., -.276);
            return p;
        };
        for (int j = 0; j <= 45; ++j)
        {
            double u = j / 45.;
            dot(leading(78. * u), mix(snow, pearl, u), 1.11, 1.17);
        }
        for (int j = 0; j < 33; ++j)
        {
            double u = j / 32.;
            auto root = leading(u * 76.);
            double fan = ramp((u - .53) * 2.11);
            double sweep = -42. + 9. * ramp(u * 1.7) + 27.3 * fan;
            double ext = 8. * std::sin(u * 3.1) + 28. * fan;
            double tip = wrist - .363 + .345 * std::cos(muscle - 2.46);
            double load = std::sin(muscle - .4 - 1.46 * u);
            double dz = -5.8 + 7.35 * load + std::sin(tip) * ext;
            Vec barb{sweep, side * (ext * std::cos(tip) + .296 * load), dz};
            // The shorter coverts lie above the shafts. The primaries
            // spread out from the wrist and flex last on the downstroke.
            for (int k = 1; k <= 18; ++k)
            {
                double t = k / 18.;
                Vec v = root + barb * t;
                v.z += (3.35 + 1.86 * u) * std::sin(t * 3.84) - 2.56 * std::pow(t, 3.);
                auto base = mix(snow, pearl, .5 + .5 * std::sin(3.14 * u));
                auto rim = mix(jade, cobalt, .54 + .4 * std::cos((u - .1) * 6.28));
                double outer = ramp((t + .239 * u - .54) * 2.41);
                double sheen = wave(10. * u + phase * 2. - 1.85 * t);
                Vec tone = mix(base, rim, outer);
                if (k == 18)
                    tone = mix(brass, pearl, sheen);
                double size = (k == 18 ? 1.24 : .91) * (1. - .23 * t);
                dot(v, tone, size, .753 + .35 * sheen);
                if (k <= 9)
                {
                    auto offset = Vec{-.64, side * 1.053, 2.03 - .18 * k};
                    dot(v + offset, mix(pearl, snow, u), .78, .752);
                }
                else if (j >= 18 && k < 18)
                {
                    auto offset = Vec{.751, side * 1.53, 1.07} * std::sin((t - .5) * 6.28);
                    dot(v + offset, mix(cobalt, jade, 1. - u), .66, .563);
                }
            }
        }
    }
    // Strata of mist and a grain of orange light over the far bank.
    void moon()
    {
        Vec sun = {-153., 323., 134.};
        for (int k = 0; k < 930; ++k)
        {
            double u = std::sqrt((k + .5) / 930.), theta = 2.39996323 * k;
            double rise = u * std::sin(theta);
            Vec p = sun + Vec{u * 38. * std::cos(theta), -11. * std::sqrt(1. - u * u), rise * 38.};
            light(p, mix(saffron, brass, .5 + .5 * rise), 1.25, .403 + .221 * wave(.329 * k + .5 * phase));
        }
        for (int i = 0; i < 151; i++)
        {
            double t = i * tau / 151.;
            light(sun + Vec{39.6 * std::cos(t), 0., 39.6 * std::sin(t)}, brass, 1.11, .93);
        }
    }
    void water()
    {
        for (int j = 0; j < 7; ++j)
            for (int i = 0; i < 123; ++i)
            {
                double u = i / 122.;
                double theta = u * 13. - phase * 2. + .47 * j;
                double w = std::sin(3.14159 * u);
                Vec p{-137. + 311. * u, 197. + 14. * j + 8.65 * std::cos(theta),
                      13.8 + j * 3.11 + 4.12 * std::sin(theta) + 2.91 * std::sin(2. * theta - .53 * j)};
                double glint = std::pow(wave(theta + .3 * j), 5.);
                light(p, mix(cobalt, j == 0 ? pearl : jade, glint), 1.03, w * (.37 + .84 * glint));
            }
    }
    void play(double t)
    {
        lamps.clear();
        if (lamps.capacity() < 6000)
            lamps.reserve(6000);
        clock = t;
        crane();
        moon();
        water();
    }
};
} // namespace Metro::HanFlight
