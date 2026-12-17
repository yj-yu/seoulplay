#pragma once
#include "hand_story.h"
#include <array>

// Finger stops are pitched across the palm. The pressure pad gives a
// short double reply and the shared reader answers with an open fifth.
// The early timber reflections continue through the return to the street.
struct HandAudio
{
    static constexpr double rate = 48000., tau = 6.283185307179586;
    using H = HandStory;
    std::array<float, 1471> left{};
    std::array<float, 1907> right{};
    unsigned serial = 0;
    uint32_t seed = 0x2e343;
    size_t sample = 0;
    int strike = 0;
    double age = 4., spin = 0., low = 0., air = 0., motor = 0., lastPressure = 0., clock = 0.;
    double noise()
    {
        seed = seed * 1664525u + 1013904223u;
        return double(seed >> 8) * (1. / 8388608.) - 1.;
    }
    static double ring(double t, double hz, double damp)
    {
        if (t < 0. || t > 1.16)
            return 0.;
        double a = tau * t * hz;
        return std::min(1., 834. * t) * std::exp(-t * damp) *
               (std::sin(a) + .31 * std::sin(2.727 * a) + .115 * std::sin(4.869 * a));
    }
    static double tap(int note, double t, bool local)
    {
        if (note < 0)
            return .082 * (ring(t, 169., 19.) + ring(t - .11, 126.2, 16.));
        if (note == 6 || note == 8)
        {
            if (note == 8 && local)
                return .092 * (ring(t, 243., 10.) + ring(t - .2, 243., 9.)) + .037 * ring(t - .29, 729., 5.);
            return .065 * (ring(t, 494., 6.3) + ring(t - .115, 740., 5.8) +
                           (note == 8 ? ring(t - .278, 988., 5.) : 0.));
        }
        if (note == 7)
            return .042 * ring(t, 1250., 31.);
        constexpr double hz[] = {247., 329.63, 369.99, 440., 493.88, 554.37};
        return .074 * ring(t, hz[std::clamp(note, 0, 5)], 18.) + .047 * ring(t - .028, 98., 47.);
    }
    void render(const H& q, double proximity, double pan, bool mute, float* out, int count)
    {
        if (q.sequence != serial)
        {
            serial = q.sequence;
            age = 0.;
            strike = q.instrument;
        }
        if (!q.open() && proximity <= .00001 && age >= 1.54 && air + motor < .00001)
            return;
        double side = strike >= 1 && strike <= 5 && !q.street() ? (strike - 3) * .28 : 0.;
        double room = q.street() ? .22 : 1.;
        double target = q.open() ? room : std::clamp(proximity, .0, 1.);
        double movement = 0.;
        if (q.page == H::Calibrate)
            for (int i = 0; i < 5; ++i)
            {
                int n = q.preview ? H::readings[q.record][i] : q.grip[i];
                movement += std::abs(q.flex[i] - .406 * n);
            }
        // Also retain the short motor transient if an update covered
        // a complete finger movement while the previous audio queued.
        double pressure = q.squeeze();
        movement += std::abs(pressure - lastPressure);
        lastPressure = pressure;
        double speed = std::clamp(movement * .99, 0., 1.);
        for (int i = 0; i < count; i++)
        {
            double n = noise();
            low += .058 * (n - low);
            air += .00037 * (target - air);
            double flick = strike >= 1 && strike <= 5 && !q.street() ? std::max(0., 1. - age * 14.) : 0.;
            motor += .0038 * (std::max(speed, flick) - motor);
            spin = std::fmod(spin + (247. + 323. * motor) / rate, 1.);
            double casing = .013 * motor * (std::sin(tau * spin) + .36 * std::sin(3.1 * tau * spin) + .83 * n);
            double ping = age < 1.52 ? tap(strike, age, q.method == H::Local) : 0.;
            double ambience = (.017 * low + .002 * std::sin(91.2 * tau * clock)) * air;
            double l = left[sample % left.size()], r = right[sample % right.size()];
            double a = ping + casing;
            left[sample % left.size()] = float(.184 * a * room + .194 * r);
            right[sample % right.size()] = float(.19 * a * room + .227 * l);
            if (!mute)
            {
                out[2 * i] += float(a * (1. - side) + ambience * (1. - .48 * pan) + l);
                out[2 * i + 1] += float(a * (1. + side) + ambience * (1. + .48 * pan) + r);
            }
            ++sample;
            age += 1. / rate;
            clock += 1. / rate;
        }
    }
};
