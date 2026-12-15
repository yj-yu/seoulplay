#pragma once
#include "gl.h"

// A planted heel is stationary in the world. Record the contact once as
// its leg enters support, then let the water move independently of its shoe.
// Drawing the same pose for a photo, or opening a conversation, never makes
// an additional splash. This is presentation state, unrelated to saves.
struct Puddles
{
    struct Shoe
    {
        uint64_t key;
        V point;
        double phase;
    };
    struct Wave
    {
        V point, axis;
        double start, force;
    };
    std::vector<Shoe> previous, current;
    std::vector<Wave> waves;
    std::array<Mat, 12> inputs{};
    double now{}, elapsed{};
    int count{};

    void begin(double clock, bool wet)
    {
        elapsed = clock - now;
        now = clock;
        previous.swap(current);
        current.clear();
        count = 0;
        if (!wet || elapsed < 0. || elapsed > .24)
            previous.clear();
        if (!wet || elapsed < 0.)
            waves.clear();
        std::erase_if(waves, [&](const Wave& w) { return now - w.start > .54; });
    }

    void step(uint64_t actor, int foot, V point, V axis, double stride, double amount, double running)
    {
        constexpr double tau = 6.283185307179586;
        auto id = actor * 2 + unsigned(foot);
        double phase = stride / tau + .5 * foot;
        phase -= std::floor(phase);
        current.push_back({id, point, phase});
        if (amount < .52 || elapsed <= 0. || phase > .46)
            return;
        auto old = std::find_if(previous.begin(), previous.end(), [&](const Shoe& s) { return s.key == id; });
        if (old == previous.end())
            return;
        const double advance = 1. + phase - old->phase;
        V delta = point - old->point;
        if (advance > std::min(.49, 3.5 * elapsed + .008) || delta.dot(delta) > .97)
            return;
        // Time within the step matters at 20 Hz as well as at 120 Hz.
        double age = elapsed * phase / advance;
        waves.push_back({point, axis, now - age, (.57 + .43 * running) * amount});
    }

    void collect(V eye)
    {
        count = 0;
        for (const auto& wave : waves)
        {
            V p = wave.point - eye;
            if (p.dot(p) > 11. * 11.)
                continue;
            Mat& input = inputs[count++];
            input = Mat::axes(p, wave.axis);
            input.v[12] = float(now - wave.start);
            input.v[13] = float(wave.force);
            if (count == int(inputs.size()))
                break;
        }
    }

    void upload(Program& shader) const
    {
        shader.set("footfalls", count);
        if (count)
            UniformMatrix4fv(shader.loc("heels[0]"), count, GL_TRUE, inputs.front().v);
    }
};
