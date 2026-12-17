#pragma once
#include "resonance.h"
#include "tide_audio.h"

// Three original instruments. Keep clocks in integer samples so the track
// boundaries and reverb are independent of the audio device's buffer size.
struct RecitalAudio
{
    using Pos = AfterRain::Pos;
    static constexpr int hz = 48000, cycle = 8 * hz;
    static constexpr double tau = 6.283185307179586;
    std::array<float, 3271> first{};
    std::array<float, 4657> second{};
    int index = 0;
    unsigned long long total = 0;
    unsigned state = 17839;
    double low = 0, mid = 0, wash = 0, gain[3][2]{};
    bool playing = false, train = false;
    double noise()
    {
        state = state * 1664525u + 1013904223u;
        return double(state >> 8) * (.5 / 4194304.) - 1.;
    }
    static double ping(double angle, double t, double decay)
    {
        return std::min(1., t * 290.) * std::exp(-t * decay) * std::sin(angle);
    }
    static double sound(int channel, int key, double t, double grit)
    {
        double b = t * tau;
        if (channel == 0)
        {
            // A damped two-note bell in the accessible bus ramp.
            constexpr double h[] = {392., 493.883, 587.33, 329.63, 392., 493.883, 659.25, 587.33};
            double a = b * h[key];
            return .087 * (ping(a, t, 4.34) + .36 * ping(a * 2.005, t, 7.3) + .19 * ping(a * 3.83, t, 12.7) +
                           .26 * ping(a * .5, t, 3.66));
        }
        if (channel == 1)
        {
            // Roller, type bed, followed by the carriage return.
            double a = b * (51.91 + (key % 2) * 13.5) + 2.47 * (1. - std::exp(-92 * t));
            double pop = .089 * ping(a, t, 12.) + .041 * ping(a * 2.03, t, 14.) + .096 * ping(571. * b, t, 76.);
            double latch = std::max(0., t - .135);
            double pull = std::min(1., t * 17.) * std::exp(-t * 8.);
            return pop + .031 * ping(latch * 313. * tau, latch, 37.) +
                   grit * (.089 * pull + .205 * std::exp(-latch * 71.) * std::min(latch * 1700., 1.));
        }
        // Brass handbell with an inharmonic upper partial and a second
        // lighter strike on the off beat of the cart's smaller wheel.
        constexpr double ring[] = {659.255, 587.33, 493.88, 440., 493.88, 587.33, 392., 493.88};
        double a = b * ring[key];
        double tap = std::max(0., t - .109);
        return .078 * ping(a, t, 4.91) + .037 * ping(a * 2.317, t, 7.89) + .024 * ping(a * 4.732, t, 13.8) +
               .029 * ping(tap * tau * ring[key] * 1.008, tap, 5.);
    }

    void render(const Resonance& r, bool carriage, double now, Pos right, bool muted, float* out, int frames)
    {
        if ((!r.inside() && !carriage) || muted || frames <= 0)
        {
            if (playing)
                *this = {};
            return;
        }
        bool relay = carriage || r.quantised();
        double to[3][2]{};
        int slot[3][8];
        for (int i = 0; i < 3; i++)
        {
            Pos delta = r.head[i] - r.feet;
            double d = delta.length();
            double pan = carriage
                             ? .42 * (i - 1)
                             : std::clamp((delta.x * right.x + delta.y * right.y) / std::max(.02, d), -.9, .9);
            double level = r.active(i) ? .79 : .19 * std::exp(-.97 * std::max(0., d - 1.09));
            if (r.page == Resonance::Audition)
                level = i == r.source ? 1.22 : 0.;
            if (carriage)
                level = (r.saved & (1 << i)) ? .54 : 0.;
            for (int ear = 0; ear < 2; ear++)
                to[i][ear] = level * std::sqrt(.5 + (ear - .5) * pan);
            for (int k = 0; k < 8; k++)
                slot[i][k] = int(std::round(r.onset(i, k, relay) * hz));
        }
        double head = std::fmod(std::max(.0, now), 8.);
        int start = int(std::llround(head * hz)) % cycle;
        // If the video skipped ahead or the device underruns, start at
        // the current audible loop position. Otherwise never lose a sample.
        int behind = (start - index + cycle) % cycle;
        if (!playing || train != carriage || std::min(behind, cycle - behind) > int(.16 * hz))
        {
            if (playing)
                *this = {};
            index = start;
            playing = true;
            train = carriage;
        }
        for (int f = 0; f < frames; f++)
        {
            double t = double(index) / hz;
            double white = noise();
            low += .007 * (white - low);
            mid += .182 * (white - mid);
            wash += .0027 * (mid - wash);
            double air = carriage ? 0. : .187 * low + .332 * wash + .019 * mid;
            double ocean = carriage ? 0.
                                    : .096 * TideAudio::call(t - .12, 4.808, 72., 64., 38.) +
                                          .049 * TideAudio::call(t - 5.01, 2.64, 174., -103., 36.);
            double mix[] = {air + ocean, air + .86 * ocean};
            for (int i = 0; i < 3; i++)
            {
                int k = 7;
                while (k > 0 && slot[i][k] > index)
                    --k;
                if (index < slot[i][k])
                    k = 7;
                auto note = [&](int key) {
                    int gap = index - slot[i][key];
                    double age = double(gap < 0 ? gap + cycle : gap) / hz;
                    return age > 1.69 ? 0. : sound(i, key, age, mid - low);
                };
                double y = note(k) + note((k + 7) % 8);
                for (int ear = 0; ear < 2; ear++)
                {
                    double& q = gain[i][ear];
                    q += .0036 * (to[i][ear] - q);
                    mix[ear] += y * q;
                }
            }
            auto& a = first[total % first.size()];
            auto& b = second[total % second.size()];
            double l = a, rr = b;
            a = float(mix[0] + .27 * l + .46 * rr);
            b = float(mix[1] - .37 * l + .29 * rr);
            mix[0] += .28 * l + .18 * rr;
            mix[1] += .27 * rr + .16 * l;
            double ease = std::min(1., total / 760.);
            for (int ear = 0; ear < 2; ear++)
            {
                float& sample = out[f * 2 + ear];
                sample = float(std::clamp(sample + mix[ear] * ease, -.95, .95));
            }
            index = (index + 1) % cycle;
            total++;
        }
    }
};
