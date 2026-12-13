#pragma once
#include "city.h"
#include "Motor.h"
// Phase-continuous synthesis, shared by the live mixer and offline captures.
struct Audio
{
    SDL_AudioDeviceID device = 0;
    Metro::Motor motor;
    // Stereo street noise follows camera yaw. Smooth all gains across queued buffers.
    double passing[2]{}, road[2]{}, air[2]{}, beat = 0, heel = 0, signal = 0, phase = 0, hz = 0;
    int lastStep = 0;
    double scrub = 0, sweep = 0;
    bool arrived = false;
    double cuePan = 0, announced = -1;
    Request::Phase previous = Request::Idle;
    void ambience(const Game& g, float* out, int count)
    {
        bool quiet = g.mute || g.map || g.paused || g.flying;
        double gain[2]{};
        if (!quiet)
        {
            auto rightAxis = right(g.look);
            for (auto& c : g.flow.cars)
            {
                auto d = c.p - g.sim.player();
                double metres = std::hypot(d.length(), c.h - g.sim.playerZ());
                if (metres >= 72.)
                    continue;
                double pan = (rightAxis.x * d.x + rightAxis.y * d.y) / std::max(1., metres);
                double amp =
                    (c.bus ? .18 : .115) * std::min(1., .15 + c.speed * .064) / (1. + metres * metres * .015);
                gain[0] += amp * (1. - pan * .82);
                gain[1] += amp * (1. + pan * .82);
            }
        }
        auto& nav = g.dispatch.directions;
        // Distance remaining at the junction stays fixed while the car approaches.
        // A second nearby turn can start before the previous chime has faded.
        double mark = nav.left - nav.untilTurn;
        if (!nav.live() || !g.sim.driving || !nav.bend || nav.wrongWay)
            announced = -1;
        else if (!quiet && std::abs(mark - announced) > .5 &&
                 nav.untilTurn < std::clamp(2.6 * g.sim.velocity, 46., 145.))
        {
            announced = mark;
            cuePan = nav.bend > 0 ? .62 : -.62;
            hz = 587.;
            signal = .045;
        }
        if (g.arrived > 0 && !arrived)
        {
            cuePan = 0;
            hz = 784.;
            signal = .062;
        }
        if (previous != g.request.phase)
        {
            cuePan = 0;
            if (g.request.phase == Request::Collect)
            {
                hz = 659.;
                signal = .055;
            }
            if (g.request.phase == Request::Complete)
            {
                hz = 988.;
                signal = .091;
            }
            if (g.request.phase == Request::Late)
            {
                hz = 247.;
                signal = .07;
            }
        }
        arrived = g.arrived > 0;
        previous = g.request.phase;
        int stride = int(g.sim.stride / 3.14159265);
        if (!g.sim.driving && stride != lastStep)
            heel = .27;
        lastStep = stride;
        for (int i = 0; i < count; i++)
        {
            phase = std::fmod(phase + hz * .0001308996939, 12.566370614);
            beat = std::fmod(beat + .0104, 6.283185307);
            scrub += ((g.replay.playing ? 1. : 0.) - scrub) * .003;
            sweep = std::fmod(
                sweep + (180. +
                         650. * std::clamp((g.replay.start - g.race.elapsed) / RaceRewind::duration, 0., 1.)) *
                            .0001308996939,
                6.2831853);
            double cue = scrub * (.051 * std::sin(sweep) + .018 * std::sin(2 * sweep)) +
                         (std::sin(phase) + .33 * std::sin(phase * 1.5)) * signal;
            for (int j = 0; j < 2; j++)
            {
                passing[j] += (std::min(.26, gain[j]) - passing[j]) * .0008;
                double noise = motor.noise();
                road[j] += (noise - road[j]) * .028;
                air[j] += (noise - air[j]) * .32;
                double mix = passing[j] * (road[j] + air[j] * .26) + cue * (1. + (j ? cuePan : -cuePan)) +
                             heel * (air[j] + .36 * std::sin(beat));
                if (!quiet)
                    out[i * 2 + j] = float(std::clamp(out[i * 2 + j] + mix, -.96, .96));
            }
            heel *= .99885;
            signal *= .99977;
        }
    }
    void open()
    {
        if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0)
            return;
        SDL_AudioSpec format{};
        format.channels = 2;
        format.freq = 48000;
        format.format = AUDIO_F32SYS;
        format.samples = 512;
        device = SDL_OpenAudioDevice(nullptr, 0, &format, nullptr, 0);
        if (device)
            SDL_PauseAudioDevice(device, 0);
    }
    ~Audio()
    {
        if (device)
            SDL_CloseAudioDevice(device);
    }
    void mix(const Game& g, int count, std::ostream* track = nullptr)
    {
        if (!device && !track)
            return;
        if (device)
        {
            int buffered = int(SDL_GetQueuedAudioSize(device) / (2 * sizeof(float)));
            count = std::max(0, 3600 - buffered);
        }
        if (count <= 0)
            return;
        std::vector<float> buf(count * 2);
        motor.render(g.sim, g.race, g.weather == 2, g.brake, g.flash > .5,
                     g.paused || g.map || g.mute || g.flying || g.replay.busy(), buf.data(), count);
        ambience(g, buf.data(), count);
        if (track)
            track->write((char*)buf.data(), buf.size() * sizeof(float));
        if (device)
            SDL_QueueAudio(device, buf.data(), Uint32(buf.size() * sizeof(float)));
    }
};
