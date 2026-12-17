#pragma once
#include "flight_story.h"
#include <cstdint>

// Original 8-bar river score at 48 kHz. Resonators for the plucked
// strings, a low bowed pair, a rising reply from the other bank and a
// cross-fed timber reflection. It runs on the sound queue's sample clock.
struct TheatreMusic
{
    static constexpr int rate = 48000, step = 15600, cycle = step * 96;
    static constexpr double tau = 6.283185307179586;
    struct Mode
    {
        double x = 0., y = 0., c = 0., s = 0.;
        void tune(double hz, double level, double fall, double start)
        {
            double a = tau * hz / rate, d = std::exp(-fall / rate);
            c = std::cos(a) * d;
            s = std::sin(a) * d;
            double phase = tau * hz * start;
            double gain = level * std::exp(-start * fall);
            x = std::cos(phase) * gain;
            y = std::sin(phase) * gain;
        }
        double ring()
        {
            double old = y;
            y = y * c + x * s;
            x = x * c - old * s;
            return old;
        }
    };
    struct String
    {
        Mode mode[7];
        int age = -1;
        double pan = 0.;
        void pluck(int key, double force, double position, int offset = 0)
        {
            double hz = 440. * std::exp2((key - 69.) / 12.);
            constexpr double weight[] = {.61, .294, .177, .122, .053, .049, .032};
            age = offset;
            pan = position;
            for (int i = 0; i < 7; i++)
            {
                // Stiff higher partials decay sooner. Alternate strings
                // ring through a pair of closely spaced bridge resonances.
                double n = i + 1.;
                double h = i == 6 ? hz * 1.0026 : n * hz * (1. + .000144 * n * n);
                mode[i].tune(h, weight[i] * force, i == 6 ? 1.186 : 1.45 + .39 * i * i, age / double(rate));
            }
        }
        void play(double& l, double& r)
        {
            if (age < 0 || age > rate * 4)
                return;
            double value = 0.;
            for (auto& m : mode)
                value += m.ring();
            value *= std::min(1., age / 284.);
            ++age;
            l += value * (.75 - .46 * pan);
            r += value * (.75 + .46 * pan);
        }
    };
    struct Echo
    {
        std::vector<float> channel[2] = {std::vector<float>(8941), std::vector<float>(13211)};
        unsigned index[2]{};
        double a = 0, b = 0;
        void send(double& l, double& r)
        {
            auto& x = channel[0][index[0]++];
            auto& y = channel[1][index[1]++];
            if (index[0] == channel[0].size())
                index[0] = 0;
            if (index[1] == channel[1].size())
                index[1] = 0;
            a += .39 * (x - a);
            b += .34 * (y - b);
            x = float(.416 * l + .224 * a - .497 * b);
            y = float(.416 * r + .224 * b + .497 * a);
            l += .467 * a;
            r += .467 * b;
        }
    } room;
    String strings[16]{}, button;
    // A separate set of harmonics lets the optical gate play in either
    // direction without rewinding the room, the wind or the string bed.
    String glass[3]{};
    int lastHit = -1;
    inline static constexpr int pitch[3] = {74, 81, 88};
    static const std::array<int, 3>& crossings()
    {
        static const std::array<int, 3> onsets = [] {
            std::array<int, 3> times{};
            for (int i = 0; i < 3; ++i)
                times[i] = int(std::lround(CueScan::center(i) * rate));
            return times;
        }();
        return onsets;
    }
    void strikeGlass(int bird) { glass[bird].pluck(pitch[bird], bird == 2 ? .145 : .097, (bird - 1) * .6); }
    std::uint32_t random = 37467;
    double grain = 0., foam = 0., shore = 0., flow = 0., gain = 0., pan = 0., light = 0., cursor = 0.;
    int count = -1, serial = 0, slot = 0;
    static constexpr int harmony[8][4] = {{38, 50, 57, 64}, {34, 53, 57, 62}, {41, 53, 60, 69},
                                          {36, 50, 55, 64}, {31, 50, 58, 65}, {34, 48, 53, 62},
                                          {38, 50, 57, 65}, {33, 52, 55, 62}};
    static constexpr int tune[8][12] = {
        {74, 0, 0, 0, 69, 72, 0, 0, 74, 0, 0, 0}, {0, 0, 65, 0, 69, 0, 0, 0, 0, 0, 64, 65},
        {69, 0, 0, 0, 72, 0, 77, 0, 76, 0, 0, 0}, {74, 0, 0, 0, 0, 0, 67, 0, 69, 0, 72, 0},
        {70, 0, 0, 69, 0, 0, 67, 0, 0, 0, 0, 0},  {0, 0, 65, 0, 0, 0, 62, 0, 69, 0, 72, 0},
        {77, 0, 0, 0, 74, 0, 0, 0, 69, 0, 67, 0}, {64, 0, 67, 0, 69, 0, 0, 0, 0, 0, 0, 0}};
    void strike(int n, int offset = 0)
    {
        int bar = (n / 12) % 8, k = n % 12;
        auto play = [&](int pitch, double loud, double place) {
            strings[slot++ % 16].pluck(pitch, loud, place, offset);
            slot %= 16;
        };
        if (k == 0)
            play(harmony[bar][0], .129, .0);
        if (k == 1 || k == 8 || k == 10)
            play(harmony[bar][k == 1 ? 1 : k == 8 ? 2 : 3], k == 1 ? .049 : .037, k == 8 ? .64 : -.68);
        if (auto key = tune[bar][k])
            play(key, k % 3 ? .071 : .108, .287 * std::sin(n * 1.16));
    }
    void seek(double t)
    {
        long long samples = std::llround(t * rate) % cycle;
        count = int(samples < 0 ? samples + cycle : samples);
        for (auto& str : strings)
            str.age = -1;
        for (int i = 7; i >= 0; --i)
        {
            int delay = count % step + step * i;
            if (delay > 0)
                strike((count / step + 96 - i) % 96, delay);
        }
    }
    double wind()
    {
        random = random * 1664525u + 1013904223u;
        double n = double(random >> 9) / 4194304. - 1.;
        shore += .004 * (n - shore);
        flow += .023 * (n - flow);
        foam += .224 * (n - foam);
        grain = n;
        return (flow - shore) * .038 + .008 * foam;
    }
    static double call(double t, double note, double air)
    {
        if (t < 0. || t > .664)
            return 0.;
        double rise = 1. - std::exp(-38. * t);
        double phase = tau * ((note - 46.) * t - 2.43 * rise - 64. * t * t) + .256 * std::sin(56. * t);
        double gate = std::sin(t * 4.729) * rise * (.8 + .2 * std::sin(t * 102.));
        return gate * (std::sin(phase) + .32 * std::sin(2. * phase) + .156 * std::sin(4. * phase) + .081 * air);
    }
    void render(const FlightStory& q, double head, double wet, double direction, double passage, bool muted,
                float* out, int samples)
    {
        if (muted || (wet < .001 && gain < .0005))
        {
            gain = 0.;
            light = 0.;
            count = -1;
            serial = q.sequence;
            for (auto& chime : glass)
                chime.age = -1;
            lastHit = -1;
            return;
        }
        if (q.sequence != serial)
        {
            static constexpr int cues[] = {62, 69, 76, 67, 81, 74};
            serial = q.sequence;
            button.pluck(cues[std::clamp(q.cue, 0, 5)], q.cue >= 4 ? .165 : .096, .0);
        }
        if (count < 0 || std::abs(std::remainder(head - count / double(rate), 31.2)) > .19)
            seek(head);
        int hit = q.inspecting() ? CueScan::channel(q.scan.cursor) : -1;
        if (hit >= 0 && hit != lastHit)
            strikeGlass(hit);
        lastHit = hit;
        const auto& onsets = crossings();
        double target = wet * (q.speaking() ? .43 : q.taped() ? .55 : 1.);
        double observing = q.centered() && !q.hidden ? .011 : .0;
        for (int i = 0; i < samples; ++i)
        {
            if (count % step == 0)
                strike(count / step);
            // Once found, the intervals become part of every performance.
            // Like the live birds, the short echo survives a lighting pause.
            if (q.scan.proof && !q.inspecting())
                for (int bird = 0; bird < 3; ++bird)
                    if (count == onsets[bird])
                        strikeGlass(bird);
            double l = 0., r = 0.;
            for (auto& str : strings)
                str.play(l, r);
            // The slow pair overlaps each change with a short rise.
            int current = count / (step * 12);
            double bar = (count % (step * 12)) / double(rate);
            double note = 55. * std::exp2((harmony[current][0] - 33.) / 12.);
            double bow = std::sin(tau * (2. * note * bar + .012 * std::sin(bar * 13.))) +
                         .44 * std::sin(tau * 3.006 * note * bar);
            double envelope = std::min(1., bar * 3.71) * std::min(1., (3.9 - bar) * 1.6);
            double low = .036 * envelope * (.84 * std::sin(tau * note * bar) + .515 * bow);
            l += low;
            r += low;
            room.send(l, r);
            double now = head + i / double(rate);
            double passing = std::fmod(now, Metro::Passage::season);
            if (passing < 0.)
                passing += Metro::Passage::season;
            double hush = q.applied() == FlightStory::Interval
                              ? 1. - Metro::HanFlight::Score::ramp((passing - 1.) / 1.4) *
                                         Metro::HanFlight::Score::ramp((11.8 - passing) / 1.4)
                              : 1.;
            light += .00113 * (hush - light);
            l *= .039 + .961 * light;
            r *= .039 + .961 * light;
            double breeze = wind() * (1.18 + .46 * std::sin(tau * count / cycle * 7.));
            double flutes = call(passing - 3.37, 693., grain) + .82 * call(passing - 4.06, 624., grain) +
                            .78 * call(passing - 6.63, 814., grain) + .58 * call(passing - 7.45, 852., grain);
            double wild = (.032 + .081 * (1. - light)) * flutes;
            pan += .00136 * (direction - pan);
            gain += .00081 * (target - gain);
            double lane = std::clamp(passage, -1., 1.);
            cursor += .0024 * (observing - cursor);
            double tick =
                cursor * std::sin(tau * 697. * count / rate) * (.52 + .48 * std::sin(tau * count * 4. / rate));
            l = l * (1. - .42 * pan) + wild * (.72 - .53 * lane) + breeze + tick;
            r = r * (1. + .42 * pan) + wild * (.72 + .53 * lane) + .83 * breeze + .003 * shore + tick;
            for (auto& chime : glass)
                chime.play(l, r);
            button.play(l, r);
            out[2 * i] += float(gain * l);
            out[2 * i + 1] += float(gain * r);
            count = (count + 1) % cycle;
        }
    }
};
