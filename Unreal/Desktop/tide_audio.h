#pragma once
#include "soundings.h"
#include <cmath>
#include <cstdint>

// The exhibition runs on the same clock as the 48 kHz mixer. Its two
// channels are the original hydrophones during alignment, then a near
// voice and the reflections returning from the far side of the bay.
struct TideAudio
{
    static constexpr double rate = 48000., tau = 6.283185307179586;
    double clock = 0., gain = 0., previous[2]{}, carry[2]{};
    int mode = 0, splice = 0;
    double lastAge = 0.;
    unsigned seed = 51371;
    struct Water
    {
        double low = 0., mid = 0., high = 0.;
        double sample(unsigned& state)
        {
            state = 1664525u * state + 1013904223u;
            double n = double(state >> 8) / 8388608. - 1.;
            low += .007 * (n - low);
            mid += .022 * (n - mid);
            high += .134 * (n - high);
            return .15 * low + .046 * mid + .013 * high;
        }
    } water[2];
    static double edge(double t, double duration, double attack, double release)
    {
        double a = std::clamp(std::min(t / attack, (duration - t) / release), 0., 1.);
        return a * a * (3. - 2. * a);
    }
    // Integrate a changing fundamental instead of multiplying an
    // instantaneous frequency by time. Tiny irregular glides are shared
    // by the harmonics. The youngest animal turns up earlier and faster.
    static double call(double t, double length, double hz, double bend, double arc)
    {
        if (t < 0. || t >= length)
            return 0.;
        double u = t / length;
        double w = .5 * tau * u;
        double wave = (1. - std::cos(w)) * length / (.5 * tau);
        double phase = tau * (hz * t + (.5 * bend * t * u) + arc * wave) +
                       .79 * std::sin(t * 17. + .67 * std::sin(9.4 * t)) + .11 * std::sin(28.8 * t);
        double airy = .42 + .28 * std::cos(.5 * w);
        double tone = .66 * std::sin(phase) + .28 * std::sin(phase * 2. + airy) +
                      .13 * std::sin(phase * 3. + std::sin(w)) + .05 * std::sin(phase * 5. - w);
        return edge(t, length, length * .23, length * .42) * (.84 + .16 * std::cos(13.7 * t)) * tone;
    }
    static double track(double t, Soundings::Cut cut, bool markers)
    {
        if (t < .0)
            return 0.;
        if (t < 4.)
            return .179 * call(t - .21, 2.34, 108., 38., 66.) + .12 * call(t - 2.34, 1.18, 177., -108., 29.);
        if (t >= 11. || cut == Soundings::None)
            return 0.;
        if (cut == Soundings::Reconstruction)
            return .122 * call(t - 4.32, 1.64, 234., 91., 132.) + .092 * call(t - 6.21, .79, 390., -167., 63.) +
                   .106 * call(t - 7.86, 2.12, 212., -80., 95.);
        if (!markers)
            return 0.;
        // A tactile count, suggested by the writer's mother. Only the
        // listener's receiver gets this version, never the public master.
        double part = std::fmod(t - 4., 1.);
        return .098 * edge(part, .34, .014, .31) *
               (std::sin(tau * 84. * part) + .4 * std::sin(tau * 168. * part));
    }
    void render(const Soundings& q, double distance, double pan, bool muted, float* buffer, int frames)
    {
        if (muted || q.page == Soundings::Mapo || (!q.open() && distance >= 23.))
        {
            gain = 0.;
            mode = 0;
            previous[0] = previous[1] = 0.;
            return;
        }
        const bool tuning = q.page == Soundings::Tune;
        const int state = tuning          ? 10 + 200 * q.aligned + 10 * (q.delay + 7) + (q.key + 4)
                          : q.screening() ? 500 + int(q.mix()) + 4 * int(q.headphones)
                          : q.open()      ? 600
                                          : 700 + int(q.published);
        double level = q.open() ? 1. : .56 * std::pow(1. - distance / 23., 2.);
        int stateId = q.seated() ? 900 + int(q.page) : state;
        bool rewind = q.age < lastAge;
        lastAge = q.age;
        if (stateId != mode || (q.seated() && rewind))
        {
            // Click-free edit at any cursor position, including D-pad
            // taps in the middle of a loud wave packet.
            splice = 672;
            carry[0] = previous[0];
            carry[1] = previous[1];
            mode = stateId;
            clock = tuning || q.seated() ? q.age : q.screening() ? q.playhead : q.spent;
        }
        const bool monitor = q.screening() || !q.open();
        auto cut = q.mix();
        bool markers = q.page == Soundings::Watch && q.heard;
        double strength = q.open() ? .85 : .64;
        for (int i = 0; i < frames; ++i)
        {
            double left = 0., right = 0.;
            if (tuning)
            {
                double t = std::fmod(clock, q.tape) / q.tape;
                double a = q.trace(t, 42.);
                double b = q.trace(q.offset(t), 42.);
                double fade = edge(t, 1., .015, .015);
                left = (.155 * a + .031 * b) * fade;
                right = (.155 * b + .031 * a) * fade;
            }
            else
            {
                double t = std::fmod(clock, 12.);
                double swell = .73 + .22 * std::cos(t * tau / 6.);
                left = water[0].sample(seed) * swell;
                right = water[1].sample(seed) * swell;
                if (q.seated())
                {
                    // The mother and the player's two palm rests resonate
                    // in a different register and on opposite sides.
                    constexpr double pitch[] = {146.83, 220., 246.94, 293.66, 329.63, 246.94, 220.};
                    int n = int(std::fmod(clock, 7.));
                    double s = clock - std::floor(clock);
                    double envelope = edge(s, .61, .017, .59) * std::exp(-2.7 * s);
                    double p = tau * pitch[n] * s;
                    double tick = .074 * envelope * std::sin(p * .5);
                    double a = Soundings::greeting & (1 << n)
                                   ? tick + .089 * envelope * (std::sin(p) + .16 * std::sin(2.01 * p))
                                   : 0.;
                    double b = q.notes() & (1 << n)
                                   ? tick + .085 * envelope * (std::sin(1.5 * p) + .23 * std::sin(3.01 * p))
                                   : 0.;
                    left += b + .29 * a;
                    right += a + .29 * b;
                }
                if (monitor)
                {
                    double dry = track(t, cut, markers);
                    double early = track(t - .134, cut, markers);
                    double late = track(t - .367, cut, markers);
                    double side = (q.open() ? .18 * std::sin(.64 * t) : pan * .52);
                    left += strength * ((1. - side) * dry + .20 * early + .12 * late);
                    right += strength * ((1. + side) * dry - .08 * early + .24 * late);
                }
            }
            double mix = std::min(1., double(672 - splice) / 672.);
            gain += .003 * (level - gain);
            for (int ear = 0; ear < 2; ++ear)
            {
                double next = gain * (ear ? right : left);
                previous[ear] = (1. - mix) * carry[ear] + mix * next;
                float& v = buffer[2 * i + ear];
                v = float(std::clamp(v + previous[ear], -1., 1.));
            }
            if (splice > 0)
                --splice;
            clock += 1. / rate;
        }
    }
};
